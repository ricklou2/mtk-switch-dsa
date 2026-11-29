# mtk-switch-dsa

**English** | [简体中文](README.md) | [繁體中文](README.zh-TW.md)

**Version:** 1.0

For the complete command syntax, see the [USAGE reference](USAGE.en.md).

A MediaTek MT753x `switch` configuration tool running on a DSA (Distributed Switch Architecture) kernel. It is implemented entirely in user space, with no dependency on any private kernel driver and no kernel modification required.

## Background

The `switch` command from the older MediaTek SDK originally communicated with the kernel through two private generic netlink families (`mt753x` and `mt753x_dsa`) or via ioctl. These interfaces are provided by out-of-tree kernel patches and do not exist on mainline / DSA kernels, so the legacy tool cannot run on a modern kernel as-is.

This project keeps the entire upper-layer business logic of the legacy tool (16 functional groups, including VLAN, ACL, MAC, QoS, MIB and PHY), and replaces only the transport: registers are read and written in-process through the generic netlink byte-code interface exposed by the `mdio-netlink` module. A paged register access completes in a single netlink round trip.

## Features

- **No kernel changes**: no patches, no private driver; coexists with the DSA driver.
- **Full functionality**: the upper-layer `switch_fun.c` / `switch_753x.c` logic is kept unchanged, with all 16 functional groups available.
- **In-process access**: byte-code is sent via libmnl and executed atomically by the kernel under the MDIO bus lock, avoiding the cost of forking a process per register.
- **Fully static build**: can be statically linked into a single aarch64 binary for easy deployment.
- **Performance**: a full-table walk (e.g. `vlan dump`, 4094 entries) finishes in about 1.6 seconds.

## How It Works

`mdio-netlink` is a kernel module shipped with mdio-tools. It registers a generic netlink family named `mdio` that accepts a byte-code program supporting `READ`, `WRITE`, `AND`, `OR`, `ADD`, `JEQ`, `JNE` and `EMIT` instructions.

- The switch core registers live at PHY 31 on `mdio-bus` and use a paged window (register 31 selects the page, register r holds the low word and register 16 holds the high word). "Select page + read low word + read high word" is compiled into a single byte-code program and executed atomically by the kernel.
- The internal PHYs live on the `mt7530-0` bus. Clause 22 uses `phy` addressing and clause 45 uses `mmd` addressing (the high bit of the PHY id distinguishes c22 from c45).

## Tested Platform

> **This project has only been tested on the netis n30pro router based on the MediaTek MT7981 (Filogic 820).**
>
> Kernel: Linux 6.12 (DSA); switch chip: MT7531. Other platforms, chips and kernel versions are unverified and may require adjustments.

## Dependencies

- Kernel: DSA enabled, with the `mdio-netlink` module loaded (genl family `mdio`).
- User space: [libmnl](https://www.netfilter.org/projects/libmnl/) (development headers and library).
- Cross compiler: an aarch64 OpenWrt musl toolchain.

## Building

### OpenWrt cross build (static)

From an OpenWrt build tree, replace the paths with your actual toolchain and staging directories:

```sh
cd src
make CC=/path/to/staging_dir/toolchain-aarch64_cortex-a53_gcc-14.3.0_musl/bin/aarch64-openwrt-linux-musl-gcc \
     CFLAGS="-O2 -w -I/path/to/staging_dir/target-aarch64_cortex-a53_musl/usr/include" \
     LDFLAGS="-static -L/path/to/staging_dir/target-aarch64_cortex-a53_musl/usr/lib" \
     LDLIBS="-lmnl"
```

### Native build (glibc, libmnl installed on the system)

```sh
cd src
make
```

For a static native build:

```sh
cd src
make STATIC=1
```

## Prebuilt Binary

`bins/switch` is a prebuilt, fully static aarch64 binary (musl). You can copy it directly to an MT7981 device without building:

```sh
scp bins/switch root@router:/usr/sbin/switch
```

## Deployment

Copy the `switch` binary you built yourself to the device and place it on the executable path:

```sh
scp switch root@router:/tmp/switch
# on the device
cp /tmp/switch /usr/sbin/switch
chmod +x /usr/sbin/switch
```

## Usage Examples

```sh
switch devs                    # show device model
switch reg r 0x781c            # read a core register (chip ID should be 0x75310001)
switch phy cl22 r 0 1          # clause 22 PHY register read
switch phy cl45 r 0 31 0       # clause 45 read
switch esw_cnt get             # show MIB counters
switch esw_cnt clear           # clear MIB counters
switch vlan dump               # walk the VLAN table
switch phy 0                   # dump all PHY registers of port 0
```

For the complete syntax of all 16 functional groups, see [USAGE.en.md](USAGE.en.md). Running `switch` with no arguments also shows the built-in help.

## Caveats

This tool is a **side-band debug channel** that coexists with the DSA driver:

- Reads are always accurate.
- The DSA driver rewrites the relevant registers on link changes and when applying VLAN / STP configuration, which may overwrite manually written values. This is inherent to the DSA architecture.
- Write commands that change forwarding behavior (such as `vlan set` or `reg w`) should only be used once you understand the consequences and have a rollback plan.

## License

GPL-2.0; see [LICENSE](LICENSE). The source code is based on the MediaTek SDK, with copyright held by the original authors.
