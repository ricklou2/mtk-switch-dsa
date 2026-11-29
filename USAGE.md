# switch 命令用法参考

[English](USAGE.en.md) | [繁體中文](USAGE.zh-TW.md) | **简体中文**

本参考列出 `switch` 全部 16 大类命令。方括号 `[ ]` 表示需要替换的参数；不带参数运行 `switch` 可查看内置帮助。

## 1. 基本操作

```sh
switch devs                  # 列出交换设备 ID 与型号
switch sysctl               # 显示访问内核驱动的方式（netlink / ioctl）
switch reset                # 软复位交换状态机与寄存器
switch reg r [offset]       # 读寄存器
switch reg w [offset] [value]   # 写寄存器
switch reg d [offset]       # 导出（dump）寄存器
switch dev [devid] reg r [addr]    # 按指定 devid 读
switch dev [devid] reg w [addr] [value]   # 按指定 devid 写
switch dev [devid] reg d [addr]    # 按指定 devid 导出
```

## 2. PHY 操作

```sh
switch phy                  # 导出全部 PHY 寄存器（clause 22）
switch phy [phy_addr]       # 导出指定端口的 PHY 寄存器
switch phy cl22 r [port] [reg]             # clause 22 读
switch phy cl22 w [port] [reg] [value]     # clause 22 写
switch phy cl45 r [port] [dev] [reg]           # clause 45 读
switch phy cl45 w [port] [dev] [reg] [value]   # clause 45 写
switch phy fc [port] [0|1]      # 端口流控开关
switch phy an [port] [0|1]      # 自动协商开关
switch trreg r [port] [ch] [node] [data]            # token-ring 读
switch trreg w [port] [ch] [node] [data] [hi] [lo]  # token-ring 写
switch crossover [port] [auto|mdi|mdix]   # 交叉线 / MDI-MDIX 模式
```

## 3. MAC 操作

```sh
switch dump                 # 导出 MAC 表
switch clear                # 清空 MAC 表
switch add [mac] [portmap]                      # 添加表项
switch add [mac] [portmap] [vlan id]            # 带 VLAN
switch add [mac] [portmap] [vlan id] [age]      # 带老化时间
switch del mac [mac] vid [vid]    # 按 VLAN 删除
switch del mac [mac] fid [fid]    # 按 FID 删除
switch search mac [mac] vid [vid]   # 按 VLAN 搜索
switch search mac [mac] fid [fid]   # 按 FID 搜索
switch filt [mac] [portmap] [vlan id] [age]   # 添加源地址过滤项
switch arl aging [0|1] [1~65536]   # ARL 老化开关与超时
switch macctl fc [enable|disable]  # 全局流控
```

## 4. MIB 计数

```sh
switch esw_cnt get          # 查看 MIB 计数器
switch esw_cnt clear        # 清零 MIB 计数器
switch output_queue_cnt get # 输出队列计数
switch free_page get        # 系统空闲页计数
```

## 5. ACL 功能

```sh
switch acl enable [port] [0|1]            # 端口 ACL 开关
switch acl etype add [ethtype] [portmap]  # 丢弃指定以太类型
switch acl dmac add [mac] [portmap]       # 丢弃指定目的 MAC
switch acl dip add [dip] [portmap]        # 丢弃指定目的 IP
switch acl port add [sport] [portmap]     # 丢弃指定 L4 源端口
switch acl L4 add [2bytes] [portmap]      # 按 L4 两字节负载丢弃
switch acl acltbl-add [idx] [vawd1] [vawd2]    # ACL 表项
switch acl masktbl-add [idx] [vawd1] [vawd2]   # 掩码表项
switch acl ruletbl-add [idx] [vawd1] [vawd2]   # 规则表项
switch acl ratetbl-add [idx] [vawd1] [vawd2]   # 速率表项
switch acl dip meter [dip] [portmap] [kbps]                  # 限速
switch acl dip trtcm [dip] [portmap] [CIR] [CBS] [PIR] [PBS] # TrTCM
switch acl dip modup [dip] [portmap] [pri]                   # 修改优先级
switch acl dip pppoe [dip] [portmap]                         # PPPoE 头处理
```

## 6. DIP 表

```sh
switch dip dump             # 导出 DIP 表
switch dip clear            # 清空 DIP 表
switch dip add [dip] [portmap]   # 添加 DIP 表项
switch dip del [dip]             # 删除 DIP 表项
```

## 7. SIP 表

```sh
switch sip dump             # 导出 SIP 表
switch sip clear            # 清空 SIP 表
switch sip add [sip] [dip] [portmap]   # 添加 SIP 表项
switch sip del [sip] [dip]             # 删除 SIP 表项
```

## 8. VLAN 表

```sh
switch vlan dump                # 导出 VLAN 表（可加 egtag 查看出口标签）
switch vlan set [fid] [vid] [portmap] [stag] [eg_con] [egtagPortMap]
switch vlan vid [idx] [active] [vid] [portmap] [egtag] [ivl] [fid] [stag]
switch vlan pvid dump           # 查看各端口 PVID
switch vlan pvid [port] [pvid]  # 设置端口 PVID
switch vlan acc-frm [port] [0~3]    # 可接受帧类型
switch vlan port-attr [port] [0~3]  # 端口属性
switch vlan port-mode [port] [0~3]  # 端口模式
switch vlan eg-tag-pvc [port] [0~7] # 出口标签 PVC
switch vlan eg-tag-pcr [port] [0~3] # 出口标签 PCR
```

## 9. 限速

```sh
switch ratectl [0|1] [port] [rate]   # 入口(1)/出口(0)限速
switch ingress-rate on [port] [Kbps]  # 开启入口限速
switch ingress-rate off [port]        # 关闭入口限速
switch egress-rate on [port] [Kbps]   # 开启出口限速
switch egress-rate off [port]         # 关闭出口限速
```

## 10. IGMP

```sh
switch igmpsnoop on [leaky] [wan_num]  # 开启 IGMP 侦听
switch igmpsnoop off                   # 关闭 IGMP 侦听
switch igmpsnoop enable [port]         # 端口使能
switch igmpsnoop disable [port]        # 端口关闭
```

## 11. QoS

```sh
switch qos sch [port] [queue] [min|max] [0|1|2]  # 调度类型（rr/sp/wfq）
switch qos base [port] [base]          # 优先级基准（端口/标签/DSCP/ACL/ARL/STAG）
switch qos port-weight [port] [q0] [q1] [q2] [q3] [q4] [q5] [q6] [q7]
switch qos port-prio [port] [prio]     # 端口优先级
switch qos dscp-prio [dscp] [prio]     # DSCP 到优先级
switch qos prio-qmap [port] [prio] [queue]  # 优先级到队列映射
```

## 12. 端口镜像

```sh
switch mirror monitor [port]                  # 监控端口
switch mirror target [port] [0~3]             # 镜像目标与方向（关/rx/tx/all）
switch mirror enable [0|1] [port]             # 镜像开关
switch mirror port-based [port] [tx] [rx] [acl] [vlan] [igmp]
```

## 13. STP

```sh
switch stp [port] [fid] [state]   # 生成树状态：0 丢弃 / 1 监听 / 2 学习 / 3 转发
```

## 14. 冲突池（collision pool）

```sh
switch collision-pool enable [0|1]
switch collision-pool mac dump
switch collision-pool dip dump
switch collision-pool sip dump
```

## 15. PFC（优先级流控）

```sh
switch pfc enable [port] [0|1]
switch pfc rx_counter [port]   # 接收计数
switch pfc tx_counter [port]   # 发送计数
```

## 16. EEE（802.3az）

```sh
switch eee enable [0|1] [portMap]
switch eee dump [port]
```
