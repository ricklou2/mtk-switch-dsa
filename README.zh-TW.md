# mtk-switch-dsa

[English](README.en.md) | [简体中文](README.md) | **繁體中文**

**版本：**1.0

完整命令語法見[命令用法參考 USAGE.md](USAGE.zh-TW.md)。

在 DSA（Distributed Switch Architecture）核心上執行的 MediaTek MT753x `switch` 組態工具，採純使用者空間實作，不依賴任何私有核心驅動，也無需修改核心。

## 計畫背景

MediaTek 舊 SDK 中的 `switch` 命令，原本透過兩個私有 generic netlink family（`mt753x`、`mt753x_dsa`）或 ioctl 與核心溝通。這些介面由私有核心修補程式提供，主線 / DSA 核心中並不存在，因此舊工具無法直接在新核心上執行。

本計畫保留舊工具全部的上層業務邏輯（VLAN、ACL、MAC、QoS、MIB、PHY 等 16 大類功能），僅置換底層通道：在程序內透過 `mdio-netlink` 模組提供的通用 netlink 位元組碼介面讀寫暫存器，一次 netlink 往返即可完成分頁暫存器的完整存取。

## 特性

- **零核心改動**：不打修補、不依賴私有驅動，與 DSA 驅動並存。
- **功能完整**：上層 `switch_fun.c` / `switch_753x.c` 邏輯原樣保留，16 大類功能全部可用。
- **程序內存取**：以 libmnl 傳送位元組碼，由核心持有 MDIO 匯流排鎖原子執行，避免逐暫存器 fork 程序的額外負荷。
- **全靜態建置**：可靜態連結為單一 aarch64 執行檔，部署簡單。
- **效能**：全表走訪（如 `vlan dump`，4094 項）約 1.6 秒完成。

## 運作原理

`mdio-netlink` 是 mdio-tools 提供的核心模組，註冊名為 `mdio` 的 generic netlink family，可接收一段位元組碼程式，支援 `READ` / `WRITE` / `AND` / `OR` / `ADD` / `JEQ` / `JNE` / `EMIT` 等指令。

- 交換晶片核心暫存器位於 `mdio-bus` 的 PHY 31，採分頁視窗（寫入暫存器 31 選頁，暫存器 r 為低字，暫存器 16 為高字）。「選頁 + 讀低字 + 讀高字」會編入同一條位元組碼程式，由核心原子執行。
- 內部 PHY 位於 `mt7530-0` 匯流排，clause 22 使用 `phy` 定址，clause 45 使用 `mmd` 定址（PHY id 高位元區分 c22 / c45）。

## 測試平台

> **本計畫僅在 MediaTek MT7981（Filogic 820）的 netis n30pro 路由器上測試通過。**
>
> 核心版本 Linux 6.12（DSA），交換晶片為 MT7531。其他平台 / 晶片 / 核心版本未經驗證，可能需要調整。

## 相依項目

- 核心：啟用 DSA，並載入 `mdio-netlink` 模組（genl family `mdio`）。
- 使用者空間：[libmnl](https://www.netfilter.org/projects/libmnl/)（開發標頭檔與程式庫）。
- 交叉編譯器：aarch64 OpenWrt musl toolchain。

## 建置

### OpenWrt 交叉編譯（靜態）

在 OpenWrt 建置目錄中，將下列路徑取代為實際的 toolchain 與 staging 目錄：

```sh
cd src
make CC=/path/to/staging_dir/toolchain-aarch64_cortex-a53_gcc-14.3.0_musl/bin/aarch64-openwrt-linux-musl-gcc \
     CFLAGS="-O2 -w -I/path/to/staging_dir/target-aarch64_cortex-a53_musl/usr/include" \
     LDFLAGS="-static -L/path/to/staging_dir/target-aarch64_cortex-a53_musl/usr/lib" \
     LDLIBS="-lmnl"
```

### 本機編譯（glibc，系統已安裝 libmnl）

```sh
cd src
make
```

靜態本機建置：

```sh
cd src
make STATIC=1
```

## 預編譯執行檔

`bins/switch` 是已編譯完成的 aarch64 全靜態執行檔（musl），可直接複製到 MT7981 裝置使用，無需自行建置：

```sh
scp bins/switch root@router:/usr/sbin/switch
```

## 部署

將自行建置的 `switch` 執行檔複製到裝置，並放入可執行路徑：

```sh
scp switch root@router:/tmp/switch
# 在裝置上
cp /tmp/switch /usr/sbin/switch
chmod +x /usr/sbin/switch
```

## 使用範例

```sh
switch devs                    # 檢視裝置型號
switch reg r 0x781c            # 讀取核心暫存器（晶片 ID 應為 0x75310001）
switch phy cl22 r 0 1          # clause 22 讀取 PHY 暫存器
switch phy cl45 r 0 31 0       # clause 45 讀取
switch esw_cnt get             # 檢視 MIB 計數器
switch esw_cnt clear           # 清除 MIB 計數器
switch vlan dump               # 走訪 VLAN 表
switch phy 0                   # 匯出連接埠 0 的全部 PHY 暫存器
```

全部 16 大類命令的完整語法見 [USAGE.zh-TW.md](USAGE.zh-TW.md)；不帶參數執行 `switch` 亦可檢視內建說明。

## 注意事項

本工具是與 DSA 驅動並存的**旁側除錯通道**：

- 讀取操作始終準確。
- DSA 驅動在鏈路變化、下發 VLAN / STP 組態時會重寫相關暫存器，可能覆蓋手動寫入的值，這是 DSA 架構本身的行為。
- 會改變轉發行為的寫入命令（如 `vlan set`、`reg w`），請在了解後果並備妥回滾步驟後再執行。

## 授權

GPL-2.0，詳見 [LICENSE](LICENSE)。原始碼以 MediaTek SDK 為基礎，版權歸原作者所有。
