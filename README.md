# MacMonitor — MAC 层数据收发与网络分析工具

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-5.12%20MinGW64-41CD52.svg)](https://www.qt.io/)
[![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D6.svg)](#)

**MacMonitor** 是一款轻量级、Wireshark 风格的二层以太网抓包与多协议帧构造工具，基于 **C++ / Qt 5 + Npcap** 开发，实现在 **MAC 层直接进行数据捕获与发送（无需协议层）**，同时支持常见协议（UDP / 组播 / TCP / ARP）的快速封装与 Wireshark 级分层解析。

---

[![Download MacMonitor.exe](https://img.shields.io/badge/⬇%20直接下载-MacMonitor.exe%20(Windows%20单文件)-0078D6?style=for-the-badge)](https://github.com/mhlicq/MacMonitor/releases/latest/download/MacMonitor.exe)

## ✨ 核心特性

- **Wireshark 级抓包与分层解析**
  - 自动区分 **纯 MAC 二层帧**（如自定义实验协议 `0x88B5 / 0x88B6`）与 **高层协议帧**（IPv4 / ICMP Ping / UDP / UDP 组播 / TCP / ARP / IPv6 / PTP）。
  - 列表直接展示协议着色行与可读摘要（如 `Echo (ping) request / reply`、`SrcIP:Port → DstIP:Port`、`Who has ...?`）。
  - 协议树按 `Frame → Ethernet II → IPv4 → ICMP/UDP/TCP → Data` 逐层展开，点击任意字段与下方 **Hex / ASCII 视图** 双向高亮联动。
- **Wireshark 表达式过滤 + 多条件组合**
  - 默认支持 Wireshark 风格表达式（如 `icmp || udp.port == 5000`、`ip.addr == 192.168.1.1 && !arp`、`frame.len > 64`、`raw`、`multicast`）。
  - 同步提供下拉过滤模版（源/目的 MAC、源/目的 IP、协议类型、载荷 Hex/ASCII、广播预设等），最多支持 4 组条件叠加。
- **灵活的二层与多协议发包引擎**
  - 支持 **原始 MAC 帧（无需协议层）**、**UDP / IPv4**、**组播 UDP（自动按 RFC 1112 映射 `01:00:5E:xx:xx:xx` 组播 MAC）**、**TCP / IPv4（自定义标志位与校验和）**、**ARP（Request/Reply）**。
  - 支持 **HEX / ASCII 实时双向转换**、递增序号/随机载荷生成、外部 `.dat / .bin` 大文件自动分片发送、毫秒级定时循环发送与最小帧长自动补齐。
- **4 套 Wireshark 风格主题 & 双语 & 双布局**
  - 内置 4 套主题一键切换：**经典 Wireshark 亮白 / Wireshark 4 暗黑工程 / 工业清爽蓝灰 / 深蓝顶栏高密度版**。
  - 支持 **标签模式 / 分栏模式** 一键切换，支持 **简体中文 / English** 实时切换。
- **数据导出与流式存盘**
  - 一键导出标准 `.pcap` 文件（Wireshark 100% 兼容）与 `.csv` 表格，支持实时流式写盘（`.dat`）。

---
网络数据捕获
<img width="1280" height="764" alt="image" src="https://github.com/user-attachments/assets/e9350bb0-6e96-4659-aaa6-b594184827ad" />


网络数据发送
<img width="1280" height="764" alt="image" src="https://github.com/user-attachments/assets/4d0d779a-f475-4428-a389-5b0d688d463e" />


分栏模式
<img width="1280" height="764" alt="image" src="https://github.com/user-attachments/assets/39c6764b-2c56-4926-ab61-69266d3a4287" />


中英文切换
<img width="1280" height="764" alt="image" src="https://github.com/user-attachments/assets/d7f47474-f991-4f80-b956-8c7b4fcde13a" />




## 🚀 快速开始

### 1. 安装底层驱动（必需）
本工具基于 Windows Npcap 抓包驱动运行，首次使用请先安装：
- 下载地址：[https://npcap.com/#download](https://npcap.com/#download)
- 安装建议：勾选 **`Install Npcap in WinPcap API-compatible Mode`**。

### 2. 直接运行
- 在 GitHub **Releases** 页面下载静态编译的单文件 `MacMonitor.exe`（绿色免安装，直接双击运行）。
- *说明：本项目为个人免费开源软件（GPL-3.0），未购买商业代码签名证书。若首次运行出现 Windows SmartScreen 提示，点击「更多信息 → 仍要运行」即可，也可按下方步骤自行从源码编译。*

### 3. 从源码编译（Qt 5.12 MinGW 64-bit）
1. 安装 Qt 5.12（含 MinGW 64-bit 构建套件）。
2. 修改 `build.bat` 中的 `QT_DIR` 和 `MINGW_DIR` 为本机路径，双击运行 `build.bat` 即可生成 `release\MacMonitor.exe`。
3. 或直接用 **Qt Creator** 打开 `MacMonitor.pro` 点击构建。

---

## 🔍 常用过滤表达式速查

| 目的 | 表达式示例 |
| :--- | :--- |
| 只看 Ping 报文 | `icmp` 或 `ping` |
| 只看纯 MAC 二层帧 | `raw` 或 `mac` |
| 按 IP 地址过滤 | `ip.addr == 192.168.1.1` / `ip.src == 192.168.1.100` |
| 按端口过滤 | `udp.port == 5000` / `tcp.dstport == 80` |
| 只看组播 / 广播 | `multicast` / `broadcast` |
| 按帧长过滤 | `frame.len > 64` / `frame.len == 60` |
| 按关键字 / 载荷过滤 | `info contains reply` / `data contains 55aa` |
| 逻辑组合 | `icmp \|\| (udp.port == 5000 && !arp)` |

---

## 📜 开源协议与版权

本项目基于 **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)** 开源，详见 [LICENSE](LICENSE) 与 [NOTICE](NOTICE)。

- Copyright (C) 2026 **mhlicq** (`mhlicq@163.com`)
- 二次修改或再分发请务必保留原始版权声明并遵循 GPL-3.0 协议开源。
