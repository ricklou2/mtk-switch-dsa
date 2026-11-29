# mtk-switch-dsa

[English](README.en.md) | [繁體中文](README.zh-TW.md) | **简体中文**

**版本：**1.0

完整命令语法见 [命令用法参考 USAGE.md](USAGE.md)。

在 DSA（Distributed Switch Architecture）内核上运行的 MediaTek MT753x `switch` 配置工具，纯用户态实现，不依赖任何私有内核驱动，也无需修改内核。

## 项目背景

MediaTek 老 SDK 中的 `switch` 命令原本通过两个私有 generic netlink family（`mt753x`、`mt753x_dsa`）或 ioctl 与内核通信。这些接口由私有内核补丁提供，主线 / DSA 内核中并不存在，因此老工具无法直接在新内核上运行。

本项目保留了老工具的全部上层业务逻辑（VLAN、ACL、MAC、QoS、MIB、PHY 等 16 大类功能），仅替换底层通道：在进程内通过 `mdio-netlink` 模块提供的通用 netlink 字节码接口读写寄存器，一次 netlink 往返即可完成分页寄存器的完整访问。

## 特性

- **零内核改动**：不打补丁、不依赖私有驱动，与 DSA 驱动并存。
- **功能完整**：上层 `switch_fun.c` / `switch_753x.c` 逻辑原样保留，16 大类功能全部可用。
- **进程内访问**：基于 libmnl 发送字节码，由内核持 MDIO 总线锁原子执行，避免逐寄存器 fork 进程的开销。
- **全静态构建**：可静态链接为单个 aarch64 二进制，部署简单。
- **性能**：全表遍历（如 `vlan dump`，4094 项）约 1.6 秒完成。

## 工作原理

`mdio-netlink` 是 mdio-tools 提供的内核模块，注册名为 `mdio` 的 generic netlink family，接收一段字节码程序，支持 `READ` / `WRITE` / `AND` / `OR` / `ADD` / `JEQ` / `JNE` / `EMIT` 等指令。

- 交换芯片核心寄存器位于 `mdio-bus` 的 PHY 31，采用分页窗口（写寄存器 31 选页，寄存器 r 为低字，寄存器 16 为高字）。「选页 + 读低字 + 读高字」被编入同一条字节码程序，由内核原子执行。
- 内部 PHY 位于 `mt7530-0` 总线，clause 22 使用 `phy` 寻址，clause 45 使用 `mmd` 寻址（PHY id 高位区分 c22 / c45）。

## 测试平台

> **本项目仅在 MediaTek MT7981（Filogic 820）的 netis n30pro 路由器上测试通过。**
>
> 内核版本 Linux 6.12（DSA），交换芯片为 MT7531。其他平台 / 芯片 / 内核版本未经验证，可能需要调整。

## 依赖

- 内核：启用 DSA，并加载 `mdio-netlink` 模块（genl family `mdio`）。
- 用户态：[libmnl](https://www.netfilter.org/projects/libmnl/)（开发头文件与库）。
- 交叉编译器：aarch64 OpenWrt musl toolchain。

## 构建

### OpenWrt 交叉编译（静态）

在 OpenWrt 构建目录中，将下面路径替换为实际的 toolchain 与 staging 目录：

```sh
cd src
make CC=/path/to/staging_dir/toolchain-aarch64_cortex-a53_gcc-14.3.0_musl/bin/aarch64-openwrt-linux-musl-gcc \
     CFLAGS="-O2 -w -I/path/to/staging_dir/target-aarch64_cortex-a53_musl/usr/include" \
     LDFLAGS="-static -L/path/to/staging_dir/target-aarch64_cortex-a53_musl/usr/lib" \
     LDLIBS="-lmnl"
```

### 本地编译（glibc，需系统已安装 libmnl）

```sh
cd src
make
```

静态本地构建：

```sh
cd src
make STATIC=1
```

## 预编译二进制

`bins/switch` 是已编译好的 aarch64 全静态二进制（musl），可直接复制到 MT7981 设备使用，无需自行编译：

```sh
scp bins/switch root@router:/usr/sbin/switch
```

## 部署

将自行构建的 `switch` 二进制复制到设备并加入可执行路径：

```sh
scp switch root@router:/tmp/switch
# 在设备上
cp /tmp/switch /usr/sbin/switch
chmod +x /usr/sbin/switch
```

## 用法示例

```sh
switch devs                    # 查看设备型号
switch reg r 0x781c            # 读核心寄存器（芯片 ID 应为 0x75310001）
switch phy cl22 r 0 1          # clause 22 读 PHY 寄存器
switch phy cl45 r 0 31 0       # clause 45 读
switch esw_cnt get             # 查看 MIB 计数
switch esw_cnt clear           # 清零 MIB 计数
switch vlan dump               # 遍历 VLAN 表
switch phy 0                   # 导出端口 0 的全部 PHY 寄存器
```

全部 16 大类命令的完整语法见 [USAGE.md](USAGE.md)；不带参数运行 `switch` 也可查看内置帮助。

## 注意事项

本工具是与 DSA 驱动并存的**旁路调试通道**：

- 读操作始终准确。
- DSA 驱动在链路变化、下发 VLAN / STP 配置时会重写相关寄存器，可能覆盖手动写入的值，这是 DSA 架构本身的行为。
- 会改变转发行为的写命令（如 `vlan set`、`reg w`）请在了解后果并准备好回滚步骤后再执行。

## 许可证

GPL-2.0，详见 [LICENSE](LICENSE)。源代码基于 MediaTek SDK，版权归原作者所有。

---

## Donate

**English:** If you would like to donate to me:

**简体中文：** 如果你想捐赠支持我：

**繁體中文：** 如果你想捐贈支持我：

- USDT (BEP20): `0xf411865df639a6c39ba628856c4b193a3f7779a0`
- USDT (TRC20): `TCcHxQaE9As3a2nUBPYXXgue4HsPeHot8s`
- USDT (ERC20): `0xf411865df639a6c39ba628856c4b193a3f7779a0`
- HKD (FPS): Bank `930 EPAYLINKS TECHNOLOGY CO., LIMITED`; Account `ricklou2@outlook.com`
