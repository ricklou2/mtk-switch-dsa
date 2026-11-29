# switch Command Reference

**English** | [繁體中文](USAGE.zh-TW.md) | [简体中文](USAGE.md)

This reference covers all 16 command groups of `switch`. Brackets `[ ]` denote parameters you must replace. Run `switch` with no arguments to see the built-in help.

## 1. Basic Operations

```sh
switch devs                  # List switch device IDs and models
switch sysctl               # Show how the kernel driver is accessed (netlink / ioctl)
switch reset                # Soft reset the switch FSM and registers
switch reg r [offset]       # Read a register
switch reg w [offset] [value]   # Write a register
switch reg d [offset]       # Dump a register
switch dev [devid] reg r [addr]    # Read by device ID
switch dev [devid] reg w [addr] [value]   # Write by device ID
switch dev [devid] reg d [addr]    # Dump by device ID
```

## 2. PHY Operations

```sh
switch phy                  # Dump all PHY registers (clause 22)
switch phy [phy_addr]       # Dump PHY registers of a given port
switch phy cl22 r [port] [reg]             # Clause 22 read
switch phy cl22 w [port] [reg] [value]     # Clause 22 write
switch phy cl45 r [port] [dev] [reg]           # Clause 45 read
switch phy cl45 w [port] [dev] [reg] [value]   # Clause 45 write
switch phy fc [port] [0|1]      # Port flow control toggle
switch phy an [port] [0|1]      # Auto-negotiation toggle
switch trreg r [port] [ch] [node] [data]            # Token-ring read
switch trreg w [port] [ch] [node] [data] [hi] [lo]  # Token-ring write
switch crossover [port] [auto|mdi|mdix]   # Crossover / MDI-MDIX mode
```

## 3. MAC Operations

```sh
switch dump                 # Dump the MAC table
switch clear                # Clear the MAC table
switch add [mac] [portmap]                      # Add an entry
switch add [mac] [portmap] [vlan id]            # Add with VLAN
switch add [mac] [portmap] [vlan id] [age]      # Add with aging time
switch del mac [mac] vid [vid]    # Delete by VLAN
switch del mac [mac] fid [fid]    # Delete by FID
switch search mac [mac] vid [vid]   # Search by VLAN
switch search mac [mac] fid [fid]   # Search by FID
switch filt [mac] [portmap] [vlan id] [age]   # Add a source-address filter entry
switch arl aging [0|1] [1~65536]   # ARL aging toggle and timeout
switch macctl fc [enable|disable]  # Global flow control
```

## 4. MIB Counters

```sh
switch esw_cnt get          # Show MIB counters
switch esw_cnt clear        # Reset MIB counters
switch output_queue_cnt get # Output queue counters
switch free_page get        # System free-page counters
```

## 5. ACL

```sh
switch acl enable [port] [0|1]            # Enable/disable ACL on a port
switch acl etype add [ethtype] [portmap]  # Drop a given Ethernet type
switch acl dmac add [mac] [portmap]       # Drop a given destination MAC
switch acl dip add [dip] [portmap]        # Drop a given destination IP
switch acl port add [sport] [portmap]     # Drop a given L4 source port
switch acl L4 add [2bytes] [portmap]      # Drop on an L4 two-byte payload
switch acl acltbl-add [idx] [vawd1] [vawd2]    # ACL table entry
switch acl masktbl-add [idx] [vawd1] [vawd2]   # Mask table entry
switch acl ruletbl-add [idx] [vawd1] [vawd2]   # Rule table entry
switch acl ratetbl-add [idx] [vawd1] [vawd2]   # Rate table entry
switch acl dip meter [dip] [portmap] [kbps]                  # Rate limiting
switch acl dip trtcm [dip] [portmap] [CIR] [CBS] [PIR] [PBS] # TrTCM
switch acl dip modup [dip] [portmap] [pri]                   # Modify priority
switch acl dip pppoe [dip] [portmap]                         # PPPoE header handling
```

## 6. DIP Table

```sh
switch dip dump             # Dump the DIP table
switch dip clear            # Clear the DIP table
switch dip add [dip] [portmap]   # Add a DIP entry
switch dip del [dip]             # Delete a DIP entry
```

## 7. SIP Table

```sh
switch sip dump             # Dump the SIP table
switch sip clear            # Clear the SIP table
switch sip add [sip] [dip] [portmap]   # Add a SIP entry
switch sip del [sip] [dip]             # Delete a SIP entry
```

## 8. VLAN Table

```sh
switch vlan dump                # Dump the VLAN table (add egtag to show egress tags)
switch vlan set [fid] [vid] [portmap] [stag] [eg_con] [egtagPortMap]
switch vlan vid [idx] [active] [vid] [portmap] [egtag] [ivl] [fid] [stag]
switch vlan pvid dump           # Show PVID of each port
switch vlan pvid [port] [pvid]  # Set the PVID of a port
switch vlan acc-frm [port] [0~3]    # Accepted frame type
switch vlan port-attr [port] [0~3]  # Port attribute
switch vlan port-mode [port] [0~3]  # Port mode
switch vlan eg-tag-pvc [port] [0~7] # Egress tag PVC
switch vlan eg-tag-pcr [port] [0~3] # Egress tag PCR
```

## 9. Rate Limiting

```sh
switch ratectl [0|1] [port] [rate]   # Egress(0)/ingress(1) rate control
switch ingress-rate on [port] [Kbps]  # Enable ingress rate
switch ingress-rate off [port]        # Disable ingress rate
switch egress-rate on [port] [Kbps]   # Enable egress rate
switch egress-rate off [port]         # Disable egress rate
```

## 10. IGMP

```sh
switch igmpsnoop on [leaky] [wan_num]  # Enable IGMP snooping
switch igmpsnoop off                   # Disable IGMP snooping
switch igmpsnoop enable [port]         # Enable on a port
switch igmpsnoop disable [port]        # Disable on a port
```

## 11. QoS

```sh
switch qos sch [port] [queue] [min|max] [0|1|2]  # Scheduling (rr/sp/wfq)
switch qos base [port] [base]          # Priority basis (port/tag/DSCP/ACL/ARL/STAG)
switch qos port-weight [port] [q0] [q1] [q2] [q3] [q4] [q5] [q6] [q7]
switch qos port-prio [port] [prio]     # Port priority
switch qos dscp-prio [dscp] [prio]     # DSCP to priority
switch qos prio-qmap [port] [prio] [queue]  # Priority to queue mapping
```

## 12. Port Mirroring

```sh
switch mirror monitor [port]                  # Monitor port
switch mirror target [port] [0~3]             # Mirror target and direction (off/rx/tx/all)
switch mirror enable [0|1] [port]             # Mirroring toggle
switch mirror port-based [port] [tx] [rx] [acl] [vlan] [igmp]
```

## 13. STP

```sh
switch stp [port] [fid] [state]   # Spanning-tree state: 0 discard / 1 listening / 2 learning / 3 forwarding
```

## 14. Collision Pool

```sh
switch collision-pool enable [0|1]
switch collision-pool mac dump
switch collision-pool dip dump
switch collision-pool sip dump
```

## 15. PFC (Priority Flow Control)

```sh
switch pfc enable [port] [0|1]
switch pfc rx_counter [port]   # Receive counters
switch pfc tx_counter [port]   # Transmit counters
```

## 16. EEE (802.3az)

```sh
switch eee enable [0|1] [portMap]
switch eee dump [port]
```
