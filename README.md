# BootWeb — 网页版 U-Boot 恢复台

**BootWeb** 是专为 **`ZX279131`（F7610 / F7610U / F4610U / F7610M0）**、**`ZX279132`（G7615 / HX5-FM1Pro）** 与 **`ZX279133`（G7615AV5 / G7611V2 / Star SG350H）** 编写的**免拆机、裸机运行**极简引导器与 Web 恢复控制台（类 Breed / 网页不死 U-Boot 体验），以及配套的 Windows / Linux 自动识别免拆安装工具（256 MiB SPI-NAND）。

> 相关固件源码仓库：https://github.com/czghzh/openwrt

---

## 界面预览

### 1. Windows 一键刷机工具

![BootWeb Windows 一键刷机工具](docs/windows-flasher-ui.png)

### 2. BootWeb 网页恢复台

![BootWeb 恢复台](docs/bootweb-ui.jpg)

---

## 核心特性

1. **免拆安装、零变砖写保护**：
   - 不替换原厂 RSA 校验链中的引导主体，仅将 `50~75 KiB` 左右的裸机 `bootweb.uImage` / `bootweb-g7615.uImage` / `bootweb-133.uImage` / `bootweb-sg350h.uImage` 写入空闲 `middleware` / `middle`（`mtd6`；SG350H 为 `others` `mtd7`）分区，并在原厂 U-Boot 环境变量区配置引导指令与 `.flags=bootcmd:sr` 保护锁护栏。
   - 内核与闪存驱动内置物理块写保护白名单，严格禁止擦写引导主体、`others`、`parameter-tags`/`parameter_tags`（设备参数）、`wlan`（Wi-Fi 校准）、`usercfg`（原厂配置）与 `kernel1`（原厂主系统）。
2. **开箱即用网页恢复台（`http://192.168.1.1/`）**：
   - 裸机直接驱动 **`ZX279131` / `ZX279132`（含 G7615 2.5G + 3×1G LAN） / `ZX279133`（G7615AV5 2.5G + 3×1G LAN 与 G7611V2 4×1G LAN）** 交换机 / NP / PP DMA / MDIO（自动清除原厂 U-Boot 对 PHY 设置的掉电标志），网线插入任意 LAN 口即可连接。
   - 内置轻量 DHCP 服务（自动为电脑下发 `192.168.1.100/24`）及流式 HTTP / TCP 栈，支持浏览器直接上传大容量固件。
3. **一键「重建 UBI」释放大空间 + 运行时设备树兼容**：
   - 首次刷机前可在恢复台一键点击 **「重建 UBI」**，将原厂拆分的多段后端应用/数据分区整理为完整连续的大 UBI 分区（`ZX279131` 为 **201.5 MiB**，`G7615 / HX5-FM1Pro` 为 **193 MiB**，`ZX279133` `G7615AV5 / G7611V2` 为 **185 MiB**，`SG350H` 为 **167 MiB**，保留 `GN25L95_datas` PON 数据）。
   - 同时内置 **运行时 FIT-FDT 动态修补**：即使刷入按旧版分区表打包的固件，BootWeb 也会在加载进内存引导时自动修补设备树分区的长度与节点，并重算外层 FIT 哈希（CRC32 + SHA-1）。
4. **网页自升级与全部分区单独备份**：
   - 内置 **「更新 BootWeb」** 卡片：上传新版 `bootweb.uImage`（`G7615 / HX5-FM1Pro` 对应 `bootweb-g7615.uImage`，`G7615AV5 / G7611V2` 对应 `bootweb-133.uImage`）时自动执行 8 项安全校验（体积范围、Legacy `uImage` 魔数、头/数据 CRC32、加载/入口地址 `0x8f000000`、ARM64 Standalone 类型与镜像标识），仅刷写恢复引导块并保留状态分区，支持一键重启直接体验新版。
   - 内置全部分区单独流式打包下载（含引导/校准分区与原厂系统/插件分区：`ZX279131` 为 `mtd0`~`mtd12`，`G7615 / HX5-FM1Pro / G7615AV5 / G7611V2` 为 `mtd1`~`mtd11`），首次刷机及「重建 UBI」前可随时逐个下载保存本地备份。

---

## 目录结构

```text
BootWeb/
├── Makefile                    # 顶层一键构建与打包入口
├── docs/
│   ├── bootweb-ui.jpg          # BootWeb 网页恢复台实拍截图
│   └── windows-flasher-ui.png  # Windows 一键刷机工具界面截图
├── bootweb/                    # AArch64 裸机恢复控制台与控制工具源码
│   ├── start.S                 # 入口上下文保存、栈切换、BSS 清零、Cache/Timer 汇编原语
│   ├── bootweb.ld              # 链接脚本（加载/运行基址 0x8f000000）
│   ├── main.c                  # 引导控制、3 秒物理按键检测窗、FIT 加载跳转
│   ├── hw.h / hw.c             # SPIFC SPI-NAND + Denali 并口 NAND 驱动、GPIO/LED、UART0、CRC32/SHA-1、写保护白名单
│   ├── ubi_flash.c             # UBI 扫描/合成、重建 UBI、FIT-FDT 动态修补、BootWeb 自升级
│   ├── eth_httpd.c             # PP/NP/Switch/MDIO 裸机网卡驱动 + ARP/ICMP/DHCP/TCP/HTTP 服务
│   ├── eth_zx279132_hw.h       # ZX279132 (G7615 / HX5-FM1Pro) 交换机/MDIO/2.5G PHY 硬件初始化
│   ├── eth_zx279133_hw.h       # ZX279133 (G7615AV5 / G7611V2) NP/Chip_201/MDIO/GEPHY/2.5G PHY 硬件初始化
│   ├── webui.h                 # 恢复台单页 HTML/JS 界面
│   ├── mkimage_standalone.py   # 生成带 64 字节 Legacy uImage 头的 bootweb*.uImage
│   ├── install_from_telnet.py  # Linux 下通过原厂 Telnet 免拆安装与分区备份脚本
│   └── ctl/
│       ├── zx_bootweb_ctl.c    # 设备端管理与安装工具（支持 OEM 与 OpenWrt）
│       └── zx-boot             # OpenWrt 系统内快捷命令封装脚本
└── windows-flasher/            # Windows / Linux 免拆高速推送安装器源码
    ├── zx_recv.c               # 注入至设备内存的零依赖 AArch64 TCP 文件接收器
    ├── flasher_core.c / .h     # 核心安装流程（出站 TCP 推包，规避 Windows 防火墙入站拦截）
    ├── win_main.c              # Windows 原生 Win32 GUI 客户端源码
    ├── linux_cli.c             # Linux 命令行安装客户端源码
    ├── gen_embed.py            # 将 bootweb.uImage / bootweb-g7615.uImage / bootweb-133.uImage / zx_bootweb_ctl / zx_recv 打包内嵌为 C 头文件
    ├── flash-bootweb.ps1       # Windows 纯 PowerShell 备选安装脚本
    ├── 一键刷机.bat            # Windows 一键启动脚本批处理
    └── 使用说明.txt            # 打包随附的用户中文说明
```

---

## 使用方法

### 第一步：免拆刷入 BootWeb 引导（约 20~25 秒）

准备工作：
1. 网线连接电脑与设备任意 LAN 口（电脑网卡设为自动获取 IP，或手动配置 `192.168.1.100/24`）。
2. 开启设备原厂 Telnet（默认地址 `192.168.1.1:23`，默认账号 `root`，密码 `Zte521`）。

> **账号/密码为空**：部分机型（如 SG679Z）原厂 Telnet 账号与密码均为空（连接后直接进入 `# ` shell）。
> 图形工具把「密码」栏清空后直接刷入即可；`flash-bootweb.ps1` 在用户名/密码处输入 `-` 表示留空；
> Python 脚本传 `--user root --password ""`（若连用户名也为空则 `--user "" --password ""`），脚本也兼容不弹 `Login:` 直接进 shell 的情况。

> **SG350H 注意**：原厂 Telnet 为**两级登录**——输入登录账号密码后进入的是受限 shell，还要执行 `su` 并再输入一次密码才能拿到 root 提示符。使用本工具时请把第二级密码填进「su 密码」栏（脚本用 `--su-password` 传入），其他机型留空即可。

> 本工具仅将 BootWeb 写入空闲 `mtd6` 并设置保护性 U-Boot 启动项，不刷写大固件，保留底层启动保护。

#### 方式 A：Windows 一键刷机工具（推荐）

从源码编出的发布压缩包 `dist/BootWeb-Windows刷机工具.zip` 解压后：
- **图形界面**：双击 `BootWeb刷机工具.exe`，确认 IP/账号后点击 **「一键刷入 BootWeb 引导」**。
- **脚本备选**（若安全软件拦截未签名 `.exe`）：双击 **`一键刷机.bat`** 按提示回车执行。

安装完成后设备会自动重启，约 **20~25 秒**后进入 BootWeb 恢复台（`http://192.168.1.1/`）。

#### 方式 B：Linux 安装脚本

先编译生成产物（见下文编译章节），再运行 Telnet 安装脚本（默认会先备份 `mtd1`~`mtd6` 至 `bootweb/backups/`，再安装并重启进入网页恢复台）：

```bash
python3 bootweb/install_from_telnet.py --host 192.168.1.1
```

常用可选参数：`--port 23`、`--user root`、`--password Zte521`、`--su-password <su 二级密码>`、`--skip-backup`、`--ubi <factory-ubi.bin>`、`--no-reboot`。

> SG350H 需额外传 `--su-password`，例如：
> ```bash
> python3 bootweb/install_from_telnet.py --host 192.168.1.1 --user root --password '<登录密码>' --su-password '<su 密码>'
> ```

---

### 第二步：在 BootWeb 网页刷入系统固件

1. 在浏览器打开 **`http://192.168.1.1/`**（如首次安装完工具已自动弹出，可直接使用）。
2. **【首次刷机必做】** 如需留存原厂系统各分区，请先在页面下方 **「全部分区备份下载」** 逐个下载 `mtd0` ~ `mtd12`（尤其是即将被合并覆盖的 `mtd8` ~ `mtd12`），再点击页面「刷入 OpenWrt」区域内的 **「重建 UBI」** 按钮并确认，等待约 5~10 秒至提示「重建 UBI 完成」（此后日常升级固件**无需**重复点击重建）。
3. 点击文件选择框选取 OpenWrt 固件（支持 `*-squashfs-sysupgrade.bin` 或 `*-squashfs-factory-ubi.bin`），再点击 **「上传并刷入固件」**。
4. 等待进度条走完并提示写入校验完成后，点击 **「立即重启设备」**，等待约 **55~65 秒**即可进入新系统。

> **注意**：点击「重建 UBI」合并释放大空间后，`kernel2` 及之后的原厂后端应用分区将被格式化为单一 OpenWrt UBI 区（原厂主系统 `kernel1` 与底层引导仍只读保留）；如后续想回到原厂系统，可在恢复台下方 **「分区还原与原厂系统」** 展开上传还原 `kernel2` ~ 末尾原厂分区备份后切回或卸载恢复原厂引导（详见下文第五步）。

---

### 第三步：日常如何再次进入 BootWeb 恢复台

当系统正常运行时，随时可通过以下任意一种方式回到 `http://192.168.1.1/` 恢复页（约 **20~25 秒**就绪）：

- **物理按键方式 1（推荐，免卡针）**：
  先按住机身侧面的 **WiFi (WLAN) 键** 或 **LED 指示灯键** 再接通电源，等待约 **17 秒**看到红色故障灯（`LOS`/`FAULT`）高频快闪时松开手即可进入。
- **物理按键方式 2（Reset 复位键）**：
  原厂 U-Boot 在通电前几秒检测到 `Reset` 键会尝试 TFTP 拉取 `upgrade.bin` 而阻塞启动，因此使用 `Reset` 键时请**先通电等待 4~5 秒**（待电源绿灯亮起），再按住 `Reset` 键直至红灯快闪时松开。
- **命令行方式**：
  在 OpenWrt SSH / 串口中执行：
  ```sh
  zx-boot bootweb && reboot
  ```

---

### 第四步：升级 BootWeb 自身

- **网页端升级（推荐）**：进入 `http://192.168.1.1/`，在 **「更新 BootWeb」** 区域选择新版镜像（`ZX279131` 机型为 `bootweb.uImage`，`ZX279132` `G7615 / HX5-FM1Pro` 机型为 `bootweb-g7615.uImage`，`ZX279133` `G7615AV5 / G7611V2` 机型为 `bootweb-133.uImage`，体积均在 `4 KiB ~ 256 KiB` 之间），点击 **「上传并更新 BootWeb」**，提示校验写入成功后点击「立即重启设备」即可进入新版恢复台。
- **OpenWrt 命令行升级**：
  ```sh
  # ZX279131 (F7610 / F7610U / F4610U / F7610M0)
  zx_bootweb_ctl update-bootweb /tmp/bootweb.uImage
  # ZX279132 (G7615 / HX5-FM1Pro)
  zx_bootweb_ctl update-bootweb /tmp/bootweb-g7615.uImage
  # ZX279133 (G7615AV5 / G7611V2)
  zx_bootweb_ctl update-bootweb /tmp/bootweb-133.uImage
  ```

---

### 第五步：分区备份还原与原厂系统启动 / 卸载

`bootrom`、`u-boot`、配置校准分区及原厂主系统 `kernel1`（`ZX279131` 为 `mtd0 ~ mtd7`；`G7615 / HX5-FM1Pro / G7615AV5 / G7611V2` 为 `mtd0 ~ mtd6`）始终保持只读保护且未被改动，回原厂无需还原这些分区。

1. **未刷入 OpenWrt 时自动引导原厂系统**：
   - 若用户尚未点击「重建 UBI」或未刷入 OpenWrt（或已还原 `kernel2 ~ 末尾`），后续断电或正常重启设备时 BootWeb 会自动检测到原厂 `kernel1` 有效并直接引导进入原厂系统（通电时按住 WiFi / WPS / LED 键仍可随时回到 BootWeb 恢复台）。
2. **还原 `kernel2` ~ 末尾原厂分区（可展开/叠合批量上传）**：
   - 若此前执行过「重建 UBI」，请在 **「分区还原与原厂系统」** 区域点击展开 **`▶ 展开原厂分区还原列表`**。
   - 按行逐个选齐被「重建 UBI」覆盖的分区原厂备份文件（F7610 / F7610M0 为 `mtd8~mtd11`；F7610U / F4610U 为 `mtd8~mtd12`；G7615 / HX5-FM1Pro / G7615AV5 / G7611V2 网页恢复台对应为 `mtd7~mtd10`）后，点击底部唯一的 **「上传并还原」** 按钮（未选齐时按钮保持禁用），BootWeb 将按顺序直接擦写覆盖原有 UBI 头并逐页校验写回原厂格式（无需预先手动还原 UBI 格式）。
3. **引导进入原厂或彻底卸载 BootWeb**：
   - **「引导进入原厂系统（保留 BootWeb）」**：写入单次原厂启动标记并立即重启进入原厂 `kernel1`，同时保留 BootWeb 与按键进入能力。
   - **「卸载 BootWeb 并恢复原厂引导」**：校验原厂 `kernel1` 头完好后，自动恢复原厂 U-Boot 环境变量（移除 `.flags` 锁）并清空 BootWeb 所在分区（`middleware` / `middle`），重启后彻底卸载 BootWeb 并回到原厂系统。

---

## 从源码编译

### 编译依赖（Ubuntu / Debian 示例）

```bash
sudo apt update
sudo apt install -y build-essential python3 gcc-aarch64-linux-gnu gcc-mingw-w64-x86-64
```

### 一键编译与打包

在仓库根目录执行：

```bash
make dist
```

构建完成后将在 `dist/` 目录下生成以下文件：
- `dist/bootweb.uImage` —— `ZX279131`（F7610 / F7610U / F4610U / F7610M0）BootWeb 裸机镜像（可用于网页自升级或命令行更新）
- `dist/bootweb-g7615.uImage` —— `ZX279132`（G7615 / HX5-FM1Pro）专用 BootWeb 裸机镜像
- `dist/bootweb-133.uImage` —— `ZX279133`（G7615AV5 / G7611V2）专用 BootWeb 裸机镜像
- `dist/bootweb-sg350h.uImage` —— `ZX279133`（Star SG350H）专用 BootWeb 裸机镜像
- `dist/BootWeb-Windows刷机工具.zip` —— Windows 一键刷机工具完整发布包（已内嵌四平台镜像并自动识别机型）
- `dist/zx_bootweb_ctl` —— 设备端管理工具（静态链接，同时兼容原厂内核与 OpenWrt）
- `dist/zx_bootweb_ctl_ponwrt` —— OpenWrt 系统精简版管理工具

> 如需与 OpenWrt 工具链动态链接以进一步减小 `zx_bootweb_ctl_ponwrt` 体积，可在编译时指定 `LINUX_CC`：
> ```bash
> make -C bootweb clean all LINUX_CC=/path/to/aarch64-openwrt-linux-musl-gcc
> ```

---

## 技术原理与闪存写保护范围

### 1. `ZX279131`（F7610 / F7610U / F4610U / F7610M0，256 MiB SPI-NAND）

| 区域 / 分区 | 偏移范围 | 大小 | BootWeb 权限与用途 |
| --- | --- | --- | --- |
| `bootrom` | `0x00000000 .. 0x00020000` | 128 KiB | **严格只读**，硬件擦写函数拒绝访问（F7610U / F4610U 为 `mtd0`，F7610 / F7610M0 原厂为 `mtd13`） |
| `u-boot` 代码段 (`mtd1`) | `0x00020000 .. 0x000C0000` | 640 KiB | **严格只读**，保留原厂安全引导主体 |
| `u-boot` 环境变量 (`mtd1+0xA0000`) | `0x000C0000 .. 0x00100000` | 256 KiB | 配置 BootWeb 引导、`bootcmd_orig` 与 `.flags=bootcmd:sr` 护栏；支持一键恢复原厂 `bootcmd` |
| `others` / `parameter-tags`(`parameter_tags`) / `wlan` / `usercfg` | `0x00100000 .. 0x00580000` | 4.5 MiB | **严格只读**，仅支持网页备份下载（含 Wi-Fi 校准与 MAC/SN） |
| `middleware` / `middle` (`mtd6`) | `0x00580000 .. 0x00680000` | 1 MiB | 前 512 KiB 存 `bootweb.uImage`，后 512 KiB 存 `zxbw_state` 启动状态；卸载回原厂时自动清空 |
| `kernel1` (`mtd7`) | F7610U / F4610U: `0x00680000 .. 0x03680000`<br>F7610 / F7610M0: `0x00680000 .. 0x02980000` | 48 MiB / 35 MiB | **严格只读**，支持网页备份下载，保留不触碰 |
| 统一 OpenWrt UBI 区 | `0x03680000 .. 0x10000000` | 201.5 MiB | F7610U / F4610U（13 分区 `mtd0~mtd12`）与 F7610 / F7610M0（12 分区 `mtd0~mtd11`：`kernel2`/`osgi1`/`osgi2`/`plugin_data`）均支持重建 UBI 前逐个下载备份；点击「重建 UBI」后整段管理为单一连续 UBI（自动跳过硬件坏块） |

### 2. `ZX279132`（G7615 / HX5-FM1Pro，256 MiB SPI-NAND）

| 区域 / 分区 | 偏移范围 | 大小 | BootWeb 权限与用途 |
| --- | --- | --- | --- |
| `u-boot` 代码与补丁段 (`mtd1`) | `0x00000000 .. 0x00280000` | 2.5 MiB | **严格只读**，保留原厂安全引导主体与内核补丁模块 |
| `u-boot` 环境变量 (`mtd1+0x280000`) | `0x00280000 .. 0x00300000` | 512 KiB | 含坏块备块；配置 BootWeb 引导、`bootcmd_orig` 与 `.flags=bootcmd:sr` 护栏；支持一键恢复原厂 `bootcmd` |
| `others` / `parameter_tags` / `wlan` / `usercfg` (`mtd2~mtd5`) | `0x00300000 .. 0x01100000` | 14 MiB | **严格只读**，仅支持网页备份下载（含 Wi-Fi 校准与 MAC/SN） |
| `middle` (`mtd6`) | `0x01100000 .. 0x01700000` | 6 MiB | 存放 `bootweb-g7615.uImage` 与 `zxbw_state` 启动状态；卸载回原厂时自动清空 |
| `kernel1` (`mtd7`) | `0x01700000 .. 0x03F00000` | 40 MiB | **严格只读**，保留原厂主系统不触碰，支持网页备份下载 |
| 统一 OpenWrt UBI 区 (`mtd8~mtd11`) | `0x03F00000 .. 0x10000000` | 193 MiB | 重建 UBI 前支持逐个下载 `kernel2`/`osgi1`/`osgi2`/`plugin_data` 备份；点击「重建 UBI」后整段管理为单一连续 UBI（自动跳过硬件坏块） |

### 3. `ZX279133`（G7615AV5 / G7611V2，256 MiB SPI-NAND）

| 区域 / 分区 | 偏移范围 | 大小 | BootWeb 权限与用途 |
| --- | --- | --- | --- |
| `u-boot` 代码与补丁段 (`mtd1`) | `0x00000000 .. 0x00280000` | 2.5 MiB | **严格只读**，保留原厂安全引导主体与内核补丁模块 |
| `u-boot` 环境变量 (`mtd1+0x280000`) | `0x00280000 .. 0x00300000` | 512 KiB | 含坏块备块；配置 BootWeb 引导、`bootcmd_orig` 与 `.flags=bootcmd:sr` 护栏；支持一键恢复原厂 `bootcmd` |
| `others` / `parameter_tags` / `wlan` / `usercfg` (`mtd2~mtd5`) | `0x00300000 .. 0x01100000` | 14 MiB | **严格只读**，仅支持网页备份下载（含 Wi-Fi 校准与 MAC/SN） |
| `middle` (`mtd6`) | `0x01100000 .. 0x01700000` | 6 MiB | 存放 `bootweb-133.uImage` 与 `zxbw_state` 启动状态；卸载回原厂时自动清空 |
| `kernel1` (`mtd7`) | `0x01700000 .. 0x04700000` | 48 MiB | **严格只读**，保留原厂主系统不触碰，支持网页备份下载 |
| 统一 OpenWrt UBI 区 (`mtd8~mtd11`) | `0x04700000 .. 0x10000000` | 185 MiB | 重建 UBI 前支持逐个下载 `kernel2`/`osgi1`/`osgi2`/`plugin_data` 备份；点击「重建 UBI」后整段管理为单一连续 UBI（自动跳过硬件坏块） |

### 4. `ZX279133`（Star SG350H，256 MiB 并口 NAND）

> SG350H 与 G7615AV5 同为 ZX279133 芯片，以太网 / GPIO 驱动直接复用，但**闪存不是 SPI-NAND，而是挂在 Denali 并口 NAND 控制器（0x01000000）上的 Toshiba TC58BVG1S3HTA00 8-bit SLC NAND**（2 KiB 页 + 64 B OOB、128 KiB 块、512 B 步长 4-bit BCH，2 字节 OOB 留给坏块标记），因此 `SOC_SG350H` 使用独立的 Denali 驱动；同时**分区布局与 mtd 编号顺序不同**（遵循 U-Boot `mtdparts` 顺序，非物理地址顺序），且**无 Wi-Fi**。

| 区域 / 分区 | 偏移范围 | 大小 | BootWeb 权限与用途 |
| --- | --- | --- | --- |
| `boot` (`mtd1`) | `0x00000000 .. 0x00200000` | 2 MiB | **严格只读**，保留原厂安全引导主体 |
| `boot` 环境变量 (`mtd1+0x180000`) | `0x00180000 .. 0x00200000` | 256 KiB | 含坏块备块；配置 BootWeb 引导、`bootcmd_orig` 与 `.flags=bootcmd:sr` 护栏 |
| `parameter_tags` / `kernel0` / `middleware` / `usercfg` / `kernel1` | 分散 | — | **严格只读**，保留原厂 PON 校准、双内核与配置，支持网页备份下载 |
| `others` (`mtd7`) | `0x04200000 .. 0x04800000` | 6 MiB | 开头 `0x04200000` 的原厂 `ZYXIDModelInfo` tag 保留不动；`bootweb-sg350h.uImage` 写在分区内 `+0x100000`（`0x04300000`），`zxbw_state` 放在分区尾部；卸载回原厂时仅清 BootWeb 镜像与状态 |
| 统一 OpenWrt UBI 区 (`mtd8~mtd13`) | `0x05800000 .. 0x0ff00000` | 167 MiB | 涵盖 `wlan`/`phoneapp0`/`osgi0`/`plugin_data`/`osgi1`/`phoneapp1`；点击「重建 UBI」后整段管理为单一连续 UBI |
| `GN25L95_datas` (`mtd14`) | `0x0ff00000 .. 0x10000000` | 1 MiB | **严格保留**，PON 芯片数据，不纳入 UBI 重建 |

原厂引导命令为 `zxboot`（initramfs `rdinit=/sbin/init`），BootWeb 通过 `bootcmd_orig` 原样保留，可一键引导回原厂。

---

## 开源协议与免责声明

本项目基于 **GNU General Public License v2.0**（详见 [LICENSE](LICENSE)）开源发布。刷机存在一定风险，请在刷写任何固件或执行「重建 UBI」前务必先在网页恢复台下载保存全部分区备份；因个人操作不当造成的设备损坏需自行承担责任。


### 5. `ZX279133`（Star SG679Z，256 MiB Denali 并口 NAND，适配新增）

> SG679Z 与 SG350H 同为 ZX279133 + Denali 并口 NAND + 512 KiB 单副本 Env（`boot+0x180000`），
> 以太网/LED 驱动复用 `SOC_ZX279133` + `SOC_SG350H`，通过新增 `SOC_SG679Z` 切换独立分区布局与 GPIO。
> 编译产物 `dist/bootweb-sg679z.uImage`，BootWeb 镜像写入 `others`（`mtd6`，1 MiB）内 `+0x20000` = `0x01720000`，
> 保留分区开头与 `+0x80000` 两处原厂参数页；`zxbw_state` 放在分区尾部。
> **注意**：SG679Z 的 `parameter tags`（`mtd2` @ `0x0a700000`，3 MiB）夹在后半段中间，
> 因此「重建 UBI」仅覆盖连续区间 `mtd8 rootfs0` ~ `mtd11 framework1`（`0x01b00000..0x0a70000`，140 MiB），
> `wlan` / `parameter tags` / `apps` / `plugin` / `GN25L95_datas` 保持只读。
> 当前未配对 SG679Z 的 OpenWrt FIT/DTB，引导时**不改写固件设备树**；如需刷 OpenWrt，
> 请按目标固件 DTS 的 UBI 分区偏移同步调整 `UBI_PART_START_BLK` / `UBI_PART_NR_BLKS` 与 `patch_inner_dtb_large_ubi()`。

| 区域 / 分区 | 偏移范围 | 大小 | BootWeb 权限与用途 |
| --- | --- | --- | --- |
| `boot` (`mtd1`) | `0x00000000 .. 0x00200000` | 2 MiB | **严格只读**，保留原厂安全引导主体；Env @ `+0x180000` 512 KiB 单副本、CRC32 覆盖 `0x7fffc`、0x00 填充 |
| `parameter tags` (`mtd2`) | `0x0a700000 .. 0x0aa00000` | 3 MiB | **严格只读**，PON 校准数据 |
| `kernel0` / `kernel1` (`mtd3/mtd4`) | `0x00200000..0x00800000` / `0x00800000..0x00e00000` | 6 MiB × 2 | **严格只读**，原厂内核头 tag `ZXIC 133G_STC` @ `+0x90` |
| `usercfg` (`mtd5`) | `0x00e00000 .. 0x01700000` | 9 MiB | **严格只读** |
| `others` (`mtd6`) | `0x01700000 .. 0x01800000` | 1 MiB | 原厂参数页 `+0` / `+0x80000` 保留；`bootweb-sg679z.uImage` @ `+0x20000`，`zxbw_state` 在分区尾部 |
| `wlan` (`mtd7`) | `0x01800000 .. 0x01b00000` | 3 MiB | **严格只读**，Wi-Fi 校准 |
| UBI 区 (`mtd8..mtd11`) | `0x01b00000 .. 0x0a700000` | 140 MiB | `rootfs0` / `rootfs1` / `framework0` / `framework1`；可重建 UBI 与还原备份 |
| `apps` / `plugin` (`mtd12/mtd13`) | `0x0aa00000..0x0e800000` / `0x0e800000..0x0fe00000` | 62 MiB / 22 MiB | **严格只读**，不纳入 UBI 重建 |
| `GN25L95_datas` (`mtd14`) | `0x0fe00000 .. 0x10000000` | 2 MiB | **严格保留**，PON 芯片数据 |

原厂 `bootcmd` 为 `zxboot`，通过 `bootcmd_orig` 原样保留；进入恢复台为通电 3 秒内按住 Reset（GPIO0）、WPS（GPIO23）或无线 WLAN（GPIO22）任一键（低有效，按住 ≥50 ms 即可，与 G7615 系列一致）。
