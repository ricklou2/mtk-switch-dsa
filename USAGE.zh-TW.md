# switch 指令用法參考

[English](USAGE.en.md) | **繁體中文** | [简体中文](USAGE.md)

本參考列出 `switch` 全部 16 大類指令。方括號 `[ ]` 表示需要替換的參數；不帶參數執行 `switch` 可檢視內建說明。

## 1. 基本操作

```sh
switch devs                  # 列出交換裝置 ID 與型號
switch sysctl               # 顯示存取核心驅動的方式（netlink / ioctl）
switch reset                # 軟重設交換狀態機與暫存器
switch reg r [offset]       # 讀取暫存器
switch reg w [offset] [value]   # 寫入暫存器
switch reg d [offset]       # 傾印（dump）暫存器
switch dev [devid] reg r [addr]    # 依指定 devid 讀取
switch dev [devid] reg w [addr] [value]   # 依指定 devid 寫入
switch dev [devid] reg d [addr]    # 依指定 devid 傾印
```

## 2. PHY 操作

```sh
switch phy                  # 傾印全部 PHY 暫存器（clause 22）
switch phy [phy_addr]       # 傾印指定連接埠的 PHY 暫存器
switch phy cl22 r [port] [reg]             # clause 22 讀取
switch phy cl22 w [port] [reg] [value]     # clause 22 寫入
switch phy cl45 r [port] [dev] [reg]           # clause 45 讀取
switch phy cl45 w [port] [dev] [reg] [value]   # clause 45 寫入
switch phy fc [port] [0|1]      # 連接埠流量控制開關
switch phy an [port] [0|1]      # 自動協商開關
switch trreg r [port] [ch] [node] [data]            # token-ring 讀取
switch trreg w [port] [ch] [node] [data] [hi] [lo]  # token-ring 寫入
switch crossover [port] [auto|mdi|mdix]   # 交叉線 / MDI-MDIX 模式
```

## 3. MAC 操作

```sh
switch dump                 # 傾印 MAC 表
switch clear                # 清空 MAC 表
switch add [mac] [portmap]                      # 新增表項
switch add [mac] [portmap] [vlan id]            # 帶 VLAN
switch add [mac] [portmap] [vlan id] [age]      # 帶老化時間
switch del mac [mac] vid [vid]    # 依 VLAN 刪除
switch del mac [mac] fid [fid]    # 依 FID 刪除
switch search mac [mac] vid [vid]   # 依 VLAN 搜尋
switch search mac [mac] fid [fid]   # 依 FID 搜尋
switch filt [mac] [portmap] [vlan id] [age]   # 新增來源位址過濾項
switch arl aging [0|1] [1~65536]   # ARL 老化開關與逾時
switch macctl fc [enable|disable]  # 全域流量控制
```

## 4. MIB 計數

```sh
switch esw_cnt get          # 檢視 MIB 計數器
switch esw_cnt clear        # 歸零 MIB 計數器
switch output_queue_cnt get # 輸出佇列計數
switch free_page get        # 系統空閒頁計數
```

## 5. ACL 功能

```sh
switch acl enable [port] [0|1]            # 連接埠 ACL 開關
switch acl etype add [ethtype] [portmap]  # 丟棄指定乙太類型
switch acl dmac add [mac] [portmap]       # 丟棄指定目的 MAC
switch acl dip add [dip] [portmap]        # 丟棄指定目的 IP
switch acl port add [sport] [portmap]     # 丟棄指定 L4 來源埠
switch acl L4 add [2bytes] [portmap]      # 依 L4 兩位元組負載丟棄
switch acl acltbl-add [idx] [vawd1] [vawd2]    # ACL 表項
switch acl masktbl-add [idx] [vawd1] [vawd2]   # 遮罩表項
switch acl ruletbl-add [idx] [vawd1] [vawd2]   # 規則表項
switch acl ratetbl-add [idx] [vawd1] [vawd2]   # 速率表項
switch acl dip meter [dip] [portmap] [kbps]                  # 限速
switch acl dip trtcm [dip] [portmap] [CIR] [CBS] [PIR] [PBS] # TrTCM
switch acl dip modup [dip] [portmap] [pri]                   # 修改優先權
switch acl dip pppoe [dip] [portmap]                         # PPPoE 標頭處理
```

## 6. DIP 表

```sh
switch dip dump             # 傾印 DIP 表
switch dip clear            # 清空 DIP 表
switch dip add [dip] [portmap]   # 新增 DIP 表項
switch dip del [dip]             # 刪除 DIP 表項
```

## 7. SIP 表

```sh
switch sip dump             # 傾印 SIP 表
switch sip clear            # 清空 SIP 表
switch sip add [sip] [dip] [portmap]   # 新增 SIP 表項
switch sip del [sip] [dip]             # 刪除 SIP 表項
```

## 8. VLAN 表

```sh
switch vlan dump                # 傾印 VLAN 表（可加 egtag 檢視出口標籤）
switch vlan set [fid] [vid] [portmap] [stag] [eg_con] [egtagPortMap]
switch vlan vid [idx] [active] [vid] [portmap] [egtag] [ivl] [fid] [stag]
switch vlan pvid dump           # 檢視各連接埠 PVID
switch vlan pvid [port] [pvid]  # 設定連接埠 PVID
switch vlan acc-frm [port] [0~3]    # 可接受幀類型
switch vlan port-attr [port] [0~3]  # 連接埠屬性
switch vlan port-mode [port] [0~3]  # 連接埠模式
switch vlan eg-tag-pvc [port] [0~7] # 出口標籤 PVC
switch vlan eg-tag-pcr [port] [0~3] # 出口標籤 PCR
```

## 9. 限速

```sh
switch ratectl [0|1] [port] [rate]   # 入口(1)/出口(0)限速
switch ingress-rate on [port] [Kbps]  # 開啟入口限速
switch ingress-rate off [port]        # 關閉入口限速
switch egress-rate on [port] [Kbps]   # 開啟出口限速
switch egress-rate off [port]         # 關閉出口限速
```

## 10. IGMP

```sh
switch igmpsnoop on [leaky] [wan_num]  # 開啟 IGMP 監聽
switch igmpsnoop off                   # 關閉 IGMP 監聽
switch igmpsnoop enable [port]         # 連接埠致能
switch igmpsnoop disable [port]        # 連接埠關閉
```

## 11. QoS

```sh
switch qos sch [port] [queue] [min|max] [0|1|2]  # 排程類型（rr/sp/wfq）
switch qos base [port] [base]          # 優先權基準（連接埠/標籤/DSCP/ACL/ARL/STAG）
switch qos port-weight [port] [q0] [q1] [q2] [q3] [q4] [q5] [q6] [q7]
switch qos port-prio [port] [prio]     # 連接埠優先權
switch qos dscp-prio [dscp] [prio]     # DSCP 對應優先權
switch qos prio-qmap [port] [prio] [queue]  # 優先權對佇列對應
```

## 12. 連接埠鏡像

```sh
switch mirror monitor [port]                  # 監控連接埠
switch mirror target [port] [0~3]             # 鏡像目標與方向（關/rx/tx/all）
switch mirror enable [0|1] [port]             # 鏡像開關
switch mirror port-based [port] [tx] [rx] [acl] [vlan] [igmp]
```

## 13. STP

```sh
switch stp [port] [fid] [state]   # 生成樹狀態：0 丟棄 / 1 監聽 / 2 學習 / 3 轉發
```

## 14. 衝突池（collision pool）

```sh
switch collision-pool enable [0|1]
switch collision-pool mac dump
switch collision-pool dip dump
switch collision-pool sip dump
```

## 15. PFC（優先權流量控制）

```sh
switch pfc enable [port] [0|1]
switch pfc rx_counter [port]   # 接收計數
switch pfc tx_counter [port]   # 傳送計數
```

## 16. EEE（802.3az）

```sh
switch eee enable [0|1] [portMap]
switch eee dump [port]
```
