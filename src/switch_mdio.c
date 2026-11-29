/* SPDX-License-Identifier: GPL-2.0 */
/*
 * switch_mdio.c: in-process userspace backend over the mdio-netlink
 * generic netlink channel (genl family "mdio"), no per-register fork.
 *
 * Each upper-level register access is compiled into a small byte-code
 * program the mdio-netlink kernel module evaluates atomically under the
 * MDIO bus lock, including paged-window selection, so a 32-bit switch
 * register read/write costs a single netlink round trip.
 */
#include <linux/types.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/wait.h>

#include <libmnl/libmnl.h>
#include <linux/genetlink.h>
#include <linux/mdio.h>

#include "mdio-netlink.h"
#include "switch_netlink.h"
#include "switch_ioctl.h"

#define CORE_BUS    "mdio-bus"
#define PHY_BUS     "mt7530-0"
#define SWITCH_PHY  31

/* byte-code helpers (mirror mdio-tools user API) */
#define REG(_r) (((uint32_t)MDIO_NL_ARG_REG << 16) | ((uint16_t)(_r)))
#define IMM(_n) (((uint32_t)MDIO_NL_ARG_IMM << 16) | ((uint16_t)(_n)))
#define INSN(_op, _a0, _a1, _a2)				\
	((struct mdio_nl_insn) {					\
		.op = MDIO_NL_OP_ ## _op,				\
		.arg0 = (_a0), .arg1 = (_a1), .arg2 = (_a2)		\
	})

static uint16_t mdio_family;
static struct mnl_socket *sock;
static unsigned int portid;
static unsigned int seqnum;

static int attr_parse_cb(const struct nlattr *attr, void *data)
{
	struct nlattr **tb = data;

	tb[mnl_attr_get_type(attr)] = (struct nlattr *)attr;
	return MNL_CB_OK;
}

/* resolve the id of genl family "mdio" using a throwaway socket */
static int family_id_cb(const struct nlmsghdr *nlh, void *data)
{
	struct genlmsghdr *genl = mnl_nlmsg_get_payload(nlh);
	struct nlattr *tb[CTRL_ATTR_MAX + 1] = {};

	(void)data;
	mnl_attr_parse(nlh, sizeof(*genl), attr_parse_cb, tb);
	if (!tb[CTRL_ATTR_FAMILY_ID])
		return MNL_CB_ERROR;
	mdio_family = mnl_attr_get_u16(tb[CTRL_ATTR_FAMILY_ID]);
	return MNL_CB_OK;
}

static void try_modprobe(void)
{
	pid_t pid = fork();

	if (pid == 0) {
		execl("/sbin/modprobe", "modprobe", "mdio-netlink", NULL);
		_exit(1);
	}
	if (pid > 0)
		waitpid(pid, NULL, 0);
}

static int resolve_family(void)
{
	char b[512] __attribute__((aligned(NLMSG_ALIGNTO)));
	struct nlmsghdr *nlh;
	struct genlmsghdr *genl;
	struct mnl_socket *nl;
	unsigned int nportid, nseq;
	int rlen;

	if (mdio_family)
		return 0;

	try_modprobe();

	nlh = mnl_nlmsg_put_header(b);
	nlh->nlmsg_type = GENL_ID_CTRL;
	nlh->nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
	genl = mnl_nlmsg_put_extra_header(nlh, sizeof(*genl));
	genl->cmd = CTRL_CMD_GETFAMILY;
	genl->version = 1;
	mnl_attr_put_u16(nlh, CTRL_ATTR_FAMILY_ID, GENL_ID_CTRL);
	mnl_attr_put_strz(nlh, CTRL_ATTR_FAMILY_NAME, "mdio");

	nl = mnl_socket_open(NETLINK_GENERIC);
	if (!nl)
		return -1;
	if (mnl_socket_bind(nl, 0, MNL_SOCKET_AUTOPID) < 0) {
		mnl_socket_close(nl);
		return -1;
	}
	nseq = time(NULL);
	nlh->nlmsg_seq = nseq;
	nportid = mnl_socket_get_portid(nl);
	if (mnl_socket_sendto(nl, nlh, nlh->nlmsg_len) < 0) {
		mnl_socket_close(nl);
		return -1;
	}
	while ((rlen = mnl_socket_recvfrom(nl, b, sizeof(b))) > 0) {
		if (mnl_cb_run(b, rlen, nseq, nportid,
			       family_id_cb, NULL) <= 0)
			break;
	}
	mnl_socket_close(nl);

	return mdio_family ? 0 : -1;
}

static int ensure_sock(void)
{
	if (sock)
		return 0;
	if (resolve_family())
		return -1;
	sock = mnl_socket_open(NETLINK_GENERIC);
	if (!sock)
		return -1;
	if (mnl_socket_bind(sock, 0, MNL_SOCKET_AUTOPID) < 0) {
		mnl_socket_close(sock);
		sock = NULL;
		return -1;
	}
	portid = mnl_socket_get_portid(sock);
	return 0;
}

struct xfer_ctx {
	uint32_t *out;
	int cap;
	int cnt;
	int err;
};

static int xfer_cb(const struct nlmsghdr *nlh, void *data)
{
	struct xfer_ctx *x = data;
	struct genlmsghdr *genl = mnl_nlmsg_get_payload(nlh);
	struct nlattr *tb[MDIO_NLA_MAX + 1] = {};

	mnl_attr_parse(nlh, sizeof(*genl), attr_parse_cb, tb);

	if (tb[MDIO_NLA_ERROR])
		x->err = (int)mnl_attr_get_u32(tb[MDIO_NLA_ERROR]);
	if (tb[MDIO_NLA_DATA]) {
		uint32_t *d = mnl_attr_get_payload(tb[MDIO_NLA_DATA]);
		int n = mnl_attr_get_payload_len(tb[MDIO_NLA_DATA]) /
			sizeof(uint32_t);
		int k;

		for (k = 0; k < n; k++)
			if (x->cnt < x->cap)
				x->out[x->cnt++] = d[k];
	}
	return MNL_CB_OK;
}

/* send a program; returns number of emitted u32 collected, or -1 */
static int do_xfer(const char *bus, struct mdio_nl_insn *insns, int ninsn,
		   uint32_t *out, int cap)
{
	char b[2048] __attribute__((aligned(NLMSG_ALIGNTO)));
	struct nlmsghdr *nlh;
	struct genlmsghdr *genl;
	struct xfer_ctx ctx = { .out = out, .cap = cap };
	unsigned int nseq;
	int rlen;

	if (ensure_sock())
		return -1;

	nlh = mnl_nlmsg_put_header(b);
	nlh->nlmsg_type = mdio_family;
	/* no NLM_F_ACK: mdio-netlink terminates with its own NLMSG_DONE,
	 * so the receive loop drains the queue with no leftover ACK. */
	nlh->nlmsg_flags = NLM_F_REQUEST;
	genl = mnl_nlmsg_put_extra_header(nlh, sizeof(*genl));
	genl->cmd = MDIO_GENL_XFER;
	genl->version = 1;
	mnl_attr_put_strz(nlh, MDIO_NLA_BUS_ID, bus);
	mnl_attr_put(nlh, MDIO_NLA_PROG, ninsn * sizeof(*insns), insns);
	mnl_attr_put_u16(nlh, MDIO_NLA_TIMEOUT, 1000);

	nseq = ++seqnum;
	nlh->nlmsg_seq = nseq;
	if (mnl_socket_sendto(sock, nlh, nlh->nlmsg_len) < 0)
		return -1;

	while ((rlen = mnl_socket_recvfrom(sock, b, sizeof(b))) > 0) {
		if (mnl_cb_run(b, rlen, nseq, portid, xfer_cb, &ctx) <= 0)
			break;
	}

	if (ctx.err)
		return -1;
	return ctx.cnt;
}

/* ---- core switch registers: paged window, one atomic program ---- */
static int core_read(unsigned int reg, unsigned int *val)
{
	unsigned int page = (reg >> 6) & 0x3ff;
	unsigned int r = (reg >> 2) & 0xf;
	struct mdio_nl_insn insns[] = {
		INSN(WRITE, IMM(SWITCH_PHY), IMM(31), IMM(page)),
		INSN(READ,  IMM(SWITCH_PHY), IMM(r),  REG(0)),
		INSN(READ,  IMM(SWITCH_PHY), IMM(16), REG(1)),
		INSN(EMIT,  REG(0), 0, 0),
		INSN(EMIT,  REG(1), 0, 0),
	};
	uint32_t out[2];

	if (do_xfer(CORE_BUS, insns, 5, out, 2) < 2)
		return -1;
	*val = ((out[1] & 0xffff) << 16) | (out[0] & 0xffff);
	return 0;
}

static int core_write(unsigned int reg, unsigned int val)
{
	unsigned int page = (reg >> 6) & 0x3ff;
	unsigned int r = (reg >> 2) & 0xf;
	struct mdio_nl_insn insns[] = {
		INSN(WRITE, IMM(SWITCH_PHY), IMM(31), IMM(page)),
		INSN(WRITE, IMM(SWITCH_PHY), IMM(r),  IMM(val & 0xffff)),
		INSN(WRITE, IMM(SWITCH_PHY), IMM(16),
		     IMM((val >> 16) & 0xffff)),
	};
	uint32_t out[1];

	return do_xfer(CORE_BUS, insns, 3, out, 0) < 0 ? -1 : 0;
}

/* ---- clause 22 PHY ---- */
static int cl22_read(unsigned int port, unsigned int reg, unsigned int *val)
{
	struct mdio_nl_insn insns[] = {
		INSN(READ, IMM(port), IMM(reg), REG(0)),
		INSN(EMIT, REG(0), 0, 0),
	};
	uint32_t out[1];

	if (do_xfer(PHY_BUS, insns, 2, out, 1) < 1)
		return -1;
	*val = out[0];
	return 0;
}

static int cl22_write(unsigned int port, unsigned int reg, unsigned int val)
{
	struct mdio_nl_insn insns[] = {
		INSN(WRITE, IMM(port), IMM(reg), IMM(val & 0xffff)),
	};
	uint32_t out[1];

	return do_xfer(PHY_BUS, insns, 1, out, 0) < 0 ? -1 : 0;
}

/* ---- clause 45 PHY ---- */
static int cl45_read(unsigned int port, unsigned int dev,
		     unsigned int reg, unsigned int *val)
{
	uint16_t c45 = mdio_phy_id_c45(port, dev);
	struct mdio_nl_insn insns[] = {
		INSN(READ, IMM(c45), IMM(reg), REG(0)),
		INSN(EMIT, REG(0), 0, 0),
	};
	uint32_t out[1];

	if (do_xfer(PHY_BUS, insns, 2, out, 1) < 1)
		return -1;
	*val = out[0];
	return 0;
}

static int cl45_write(unsigned int port, unsigned int dev,
		      unsigned int reg, unsigned int val)
{
	uint16_t c45 = mdio_phy_id_c45(port, dev);
	struct mdio_nl_insn insns[] = {
		INSN(WRITE, IMM(c45), IMM(reg), IMM(val & 0xffff)),
	};
	uint32_t out[1];

	return do_xfer(PHY_BUS, insns, 1, out, 0) < 0 ? -1 : 0;
}

/* ---- full PHY register dump ---- */
static void dump_extend(int port, int local, int page)
{
	unsigned int r31, temp;
	int i;

	r31 = (local ? (1u << 15) : 0) | ((page & 7) << 12);
	cl22_write(port, 31, r31);

	if (local)
		printf("\n\nLocal Register Port %d Page %d\n===============",
		       port, page);
	else
		printf("\n\nGlobal Register Page %d\n===============", page);

	for (i = 16; i < 32; i++) {
		if (i % 8 == 0)
			printf("\n");
		cl22_read(port, i, &temp);
		printf("%02d: %04X ", i, temp);
	}
	printf("\n");
}

static int do_phy_dump(int phy_addr)
{
	int i, offset, p;
	unsigned int value;

	if (phy_addr == 32) {
		for (i = 0; i < 5; i++) {
			printf("\n[Port %d]=============", i);
			for (offset = 0; offset < 16; offset++) {
				if (offset % 8 == 0)
					printf("\n");
				cl22_read(i, offset, &value);
				printf("%02d: %04X ", offset, value);
			}
		}
	} else {
		printf("\n[Port %d]=============", phy_addr);
		for (offset = 0; offset < 16; offset++) {
			if (offset % 8 == 0)
				printf("\n");
			cl22_read(phy_addr, offset, &value);
			printf("%02d: %04X ", offset, value);
		}
	}
	printf("\n");

	if (phy_addr == 32) {
		for (i = 0; i < 5; i++) {
			for (p = 0; p < 5; p++)
				dump_extend(i, 0, p);
			for (p = 0; p < 4; p++)
				dump_extend(i, 1, p);
		}
	} else {
		for (p = 0; p < 5; p++)
			dump_extend(phy_addr, 0, p);
		for (p = 0; p < 4; p++)
			dump_extend(phy_addr, 1, p);
	}
	return 0;
}

/* ---- netlink-family wrappers (active path, nl_init_flag == true) ---- */
int mt753x_netlink_init(const char *name)
{
	(void)name;
	return 0;
}

void mt753x_netlink_free(void) {}

void mt753x_list_swdev(struct mt753x_attr *arg, int cmd)
{
	(void)arg;
	(void)cmd;
	printf("Switch ID 0, model MT7531 (mdio-netlink backend)\n");
}

int reg_read_netlink(struct mt753x_attr *arg, unsigned int offset,
		     unsigned int *value)
{
	(void)arg;
	return core_read(offset, value);
}

int reg_write_netlink(struct mt753x_attr *arg, unsigned int offset,
		      unsigned int value)
{
	(void)arg;
	return core_write(offset, value);
}

int phy_cl22_read_netlink(struct mt753x_attr *arg, unsigned int port_num,
			  unsigned int phy_addr, unsigned int *value)
{
	(void)arg;
	return cl22_read(port_num, phy_addr, value);
}

int phy_cl22_write_netlink(struct mt753x_attr *arg, unsigned int port_num,
			   unsigned int phy_addr, unsigned int value)
{
	(void)arg;
	return cl22_write(port_num, phy_addr, value);
}

int phy_cl45_read_netlink(struct mt753x_attr *arg, unsigned int port_num,
			  unsigned int phy_dev, unsigned int phy_addr,
			  unsigned int *value)
{
	(void)arg;
	return cl45_read(port_num, phy_dev, phy_addr, value);
}

int phy_cl45_write_netlink(struct mt753x_attr *arg, unsigned int port_num,
			   unsigned int phy_dev, unsigned int phy_addr,
			   unsigned int value)
{
	(void)arg;
	return cl45_write(port_num, phy_dev, phy_addr, value);
}

int phy_dump_netlink(struct mt753x_attr *arg, int phy_addr)
{
	(void)arg;
	return do_phy_dump(phy_addr);
}

/* ---- ioctl wrappers (symbols must resolve; same backend) ---- */
int switch_ioctl_init(void) { return 0; }
void switch_ioctl_fini(void) {}

int reg_read_ioctl(unsigned int offset, unsigned int *value)
{
	return core_read(offset, value);
}

int reg_write_ioctl(unsigned int offset, unsigned int value)
{
	return core_write(offset, value);
}

int phy_dump_ioctl(unsigned int phy_addr)
{
	return do_phy_dump((int)phy_addr);
}

int mii_mgr_cl22_read_ioctl(unsigned int port_num, unsigned int reg,
			    unsigned int *value)
{
	return cl22_read(port_num, reg, value);
}

int mii_mgr_cl22_write_ioctl(unsigned int port_num, unsigned int reg,
			     unsigned int value)
{
	return cl22_write(port_num, reg, value);
}

int mii_mgr_cl45_read_ioctl(unsigned int port_num, unsigned int dev,
			    unsigned int reg, unsigned int *value)
{
	return cl45_read(port_num, dev, reg, value);
}

int mii_mgr_cl45_write_ioctl(unsigned int port_num, unsigned int dev,
			     unsigned int reg, unsigned int value)
{
	return cl45_write(port_num, dev, reg, value);
}
