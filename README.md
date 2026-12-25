English | [简体中文](README_CN.md)

# MacMonitor — MAC Layer Network Analyzer & Frame Generator

[![Download MacMonitor.exe](https://img.shields.io/badge/⬇%20Download-MacMonitor.exe%20(Windows%20Standalone)-0078D6?style=for-the-badge)](https://github.com/mhlicq/MacMonitor/releases/latest/download/MacMonitor.exe)

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-5.12%20MinGW64-41CD52.svg)](https://www.qt.io/)
[![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D6.svg)](#)

**MacMonitor** is a lightweight, Wireshark-style Layer 2 (MAC) Ethernet packet analyzer and multi-protocol frame generator built with **C++ / Qt 5 + Npcap**. It enables direct **MAC-layer packet capture and transmission (protocol-free L2)** while also supporting fast encapsulation and layered dissection for common protocols (**UDP, Multicast UDP, TCP, ARP, ICMP**).

---

## ✨ Key Features

- **Wireshark-Style Capture & Layered Dissection**
  - Automatically distinguishes **Raw MAC (L2) frames** (e.g. `0x88B5 / 0x88B6`) from higher-layer protocol frames (**IPv4, ICMP Ping, UDP, Multicast UDP, TCP, ARP, IPv6, PTP**).
  - Protocol-colorized packet rows with readable **Info** summaries (`Echo (ping) request / reply`, `SrcIP:Port → DstIP:Port`, `Who has ...?`).
  - Expandable protocol tree (`Frame → Ethernet II → IPv4 → ICMP/UDP/TCP → Data`) with bidirectional byte highlighting linked to the **Hex / ASCII Viewer**.
- **Wireshark Display Filter Expressions + Multi-Row Filters**
  - Built-in Wireshark-style filter engine supporting expressions such as `icmp || udp.port == 5000`, `ip.addr == 192.168.1.1 && !arp`, `frame.len > 64`, `raw`, `multicast`, and `broadcast`.
  - Also provides dropdown filter templates (Source/Destination MAC, IP, Protocol, Payload Hex/ASCII) with up to 4 stacked AND conditions.
- **Flexible L2 & Multi-Protocol Frame Generator**
  - Supports **Raw MAC (L2)**, **UDP / IPv4**, **Multicast UDP** (automatic RFC 1112 `01:00:5E:xx:xx:xx` MAC mapping), **TCP / IPv4** (custom flags & checksum), and **ARP (Request / Reply)**.
  - Real-time bidirectional **HEX ↔ ASCII** payload conversion, counter/random payload generators, `.dat / .bin` file fragmentation, millisecond loop transmission, and automatic 60-byte minimum frame padding.
- **4 Wireshark Themes · Dual Layouts · Bilingual UI**
  - 4 switchable themes: **Classic Wireshark Light / Wireshark 4 Dark / Azure Industrial / Compact Navy**.
  - Instant switch between **Tabbed Mode** and **Split Mode**, plus live **English / Chinese** UI switching.
- **Export & Live Streaming**
  - Export captures to standard **`.pcap`** (100% Wireshark-compatible), **`.csv`**, or stream raw payloads directly to disk (`.dat`).

---

## 🚀 Quick Start

### 1. Install Npcap Driver (Required on Windows)
MacMonitor uses Npcap to access raw Layer 2 Ethernet frames:
- Official Download: [https://npcap.com/#download](https://npcap.com/#download)
- Recommended option during setup: check **`Install Npcap in WinPcap API-compatible Mode`**.
- *(If Wireshark or Nmap is already installed on your PC, Npcap is already present.)*

### 2. Run Directly
- Click the **Download MacMonitor.exe** button above (or visit [Releases](https://github.com/mhlicq/MacMonitor/releases)) to download the standalone single-file executable.
- *Note: As a free open-source project without a commercial code-signing certificate, Windows SmartScreen may show a warning on first launch — click **"More info → Run anyway"**, or build from source below.*

### 3. Build from Source (Qt 5.12 MinGW 64-bit)
1. Install Qt 5.12 with the MinGW 64-bit kit.
2. Update `QT_DIR` and `MINGW_DIR` in `build.bat` to match your environment, then run `build.bat`.
3. Or open `MacMonitor.pro` directly in **Qt Creator** and build.

---

## 🔍 Display Filter Cheat Sheet

| Goal | Filter Expression |
| :--- | :--- |
| Show Ping packets only | `icmp` or `ping` |
| Show pure L2 MAC frames only | `raw` or `mac` |
| Filter by IP address | `ip.addr == 192.168.1.1` / `ip.src == 192.168.1.100` |
| Filter by port | `udp.port == 5000` / `tcp.dstport == 80` |
| Show Multicast / Broadcast | `multicast` / `broadcast` |
| Filter by frame length | `frame.len > 64` / `frame.len == 60` |
| Filter by Info / Payload | `info contains reply` / `data contains 55aa` |
| Logical combination | `icmp \|\| (udp.port == 5000 && !arp)` |

---

## 📜 License & Copyright

Licensed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**. See [LICENSE](LICENSE) and [NOTICE](NOTICE) for details.

- Copyright (C) 2026 **mhlicq** (`mhlicq@163.com`)
