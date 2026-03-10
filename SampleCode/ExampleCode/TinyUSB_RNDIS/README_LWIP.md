# TinyUSB RNDIS with lwIP - 完整說明

## 📋 專案概述

本專案展示如何在 Nuvoton M460 微控制器上實現 USB RNDIS (USB 網路介面)，並整合 lwIP TCP/IP 協定棧，提供完整的網路服務。

## 🎯 主要功能

- ✅ **USB RNDIS** - USB 虛擬網卡 (Windows/Linux/macOS 相容)
- ✅ **完整 TCP/IP 協定棧** - 使用 lwIP 實現
- ✅ **DHCP 伺服器** - 自動分配 IP 給主機
- ✅ **DNS 伺服器** - 支援本地域名解析
- ✅ **HTTP Web 伺服器** - 內建網頁介面
- ✅ **Ping 支援** - ICMP Echo 回應

## 📁 檔案說明

### 主要程式檔案

| 檔案 | 說明 |
|------|------|
| `main_lwip.c` | **新版主程序 (使用 lwIP)** |
| `main.c` | 舊版主程序 (簡單實現) |
| `lwipopts.h` | lwIP 配置檔案 |
| `dhserver.c/h` | DHCP 伺服器實現 |
| `dnserver.c/h` | DNS 伺服器實現 |
| `usb_descriptors.c` | USB 描述符 |
| `tusb_config.h` | TinyUSB 配置 |

### 文檔檔案

| 檔案 | 說明 |
|------|------|
| `BUILD_LWIP.md` | **lwIP 版本編譯完整指南** |
| `KEIL_LWIP_FILES.txt` | KEIL 專案檔案列表 |
| `BUILD_INSTRUCTIONS.md` | 原始編譯說明 |

## 🚀 快速開始

### 1. 準備工作

確認已下載以下組件：

```
M463_TINYUSB_RNDIS/
├── ThirdParty/
│   ├── lwip/           ✅ 已下載
│   └── tinyusb-master/ ✅ 已有
└── SampleCode/ExampleCode/TinyUSB_RNDIS/
    ├── main_lwip.c     ✅ 已創建
    ├── dhserver.c/h    ✅ 已複製
    └── dnserver.c/h    ✅ 已複製
```

### 2. 編譯步驟 (KEIL)

#### 步驟 A: 修改主程序

1. 打開 `KEIL/TinyUSB_RNDIS.uvprojx`
2. 在專案中移除 `main.c`
3. 添加 `main_lwip.c`

#### 步驟 B: 添加 lwIP 源碼

創建以下 Groups 並添加檔案（參考 `KEIL_LWIP_FILES.txt`）：

**Group: lwIP_Core** (20 個檔案)
- 添加 `ThirdParty/lwip/src/core/*.c` 所有檔案

**Group: lwIP_IPv4** (8 個檔案)
- 添加 `ThirdParty/lwip/src/core/ipv4/*.c` 所有檔案

**Group: lwIP_NetIF** (1 個檔案)
- 添加 `ThirdParty/lwip/src/netif/ethernet.c`

**Group: lwIP_Apps** (1 個檔案)
- 添加 `ThirdParty/lwip/src/apps/http/httpd.c`

**Group: Network_Services** (2 個檔案)
- 添加 `dhserver.c`
- 添加 `dnserver.c`

#### 步驟 C: 設定 Include 路徑

Options for Target → C/C++ → Include Paths 添加：

```
..\..\..\ThirdParty\lwip\src\include
..\..\..\ThirdParty\lwip\src\include\ipv4
..\..\..\ThirdParty\lwip\src\include\lwip\apps
```

#### 步驟 D: 設定編譯定義

Options for Target → C/C++ → Define 添加：

```
NO_SYS=1, CFG_TUD_ECM_RNDIS=1, CFG_TUD_NET_MTU=1514
```

#### 步驟 E: 編譯和燒錄

1. 點選 Build (F7)
2. 下載到開發板

### 3. 測試

#### 連接設備

1. 將 M460 開發板的 USB 線連接到電腦
2. 等待作業系統識別 RNDIS 網路介面
3. 檢查串口輸出 (115200 baud)

#### 預期串口輸出

```
========================================
  Nuvoton M460 TinyUSB RNDIS + lwIP
========================================
Device IP: 192.168.7.1
Host will get: 192.168.7.2
Using lwIP TCP/IP Stack

Initializing USB stack...
USB stack ready!
Initializing lwIP...
Network interface is UP!
Starting DHCP server...
DHCP server ready!
Starting DNS server...
DNS server ready!
Starting HTTP server...
HTTP server ready!

========================================
  System Ready!
  Waiting for host connection...
========================================
```

#### 網路測試

**測試 1: Ping**
```bash
ping 192.168.7.1
```
預期結果：回應正常

**測試 2: Web 瀏覽器**
```
http://192.168.7.1
```
預期結果：顯示網頁

**測試 3: DNS 解析** (如果有實現)
```bash
ping m460.local
```

**測試 4: 使用 curl**
```bash
curl http://192.168.7.1
```

## 🔧 配置選項

### lwIP 記憶體設定 (lwipopts.h)

```c
#define MEM_SIZE (8*1024)        // 總記憶體大小
#define MEMP_NUM_TCP_PCB 10      // 最大 TCP 連接數
#define PBUF_POOL_SIZE 8         // 封包緩衝池大小
#define TCP_MSS 1024             // TCP 最大段大小
```

### 網路參數 (main_lwip.c)

```c
// 設備 IP 設定
static const ip4_addr_t ipaddr = INIT_IP4(192, 168, 7, 1);
static const ip4_addr_t netmask = INIT_IP4(255, 255, 255, 0);

// DHCP 分配的 IP 範圍
INIT_IP4(192, 168, 7, 2)  // 第一個可分配 IP
INIT_IP4(192, 168, 7, 3)  // 第二個可分配 IP
INIT_IP4(192, 168, 7, 4)  // 第三個可分配 IP
```

## 📊 版本比較

### 簡單版本 (main.c)

**優點：**
- 代碼簡單，容易理解
- 記憶體需求小 (~2KB RAM)
- 程式大小小 (~10KB Flash)

**缺點：**
- 需要手動實現 TCP 狀態機
- TCP 握手可能不穩定
- 不支援封包重傳
- 同時只能處理一個連接
- 需要手動配置主機 IP

### lwIP 版本 (main_lwip.c) ⭐ 推薦

**優點：**
- 完整的 TCP/IP 協定棧實現
- 穩定可靠的 TCP 連接
- 支援多個同時連接
- 自動 DHCP 分配 IP
- 內建 DNS 伺服器
- 完整的 HTTP 伺服器
- 容易擴展新功能

**缺點：**
- 記憶體需求較大 (~8KB RAM)
- 程式大小較大 (~50KB Flash)
- 編譯設定較複雜

## 🐛 問題排除

### 問題 1: 編譯錯誤 - 找不到 lwip/*.h

**原因：** Include 路徑未正確設定

**解決：**
```
確認已添加:
- ThirdParty/lwip/src/include
- ThirdParty/lwip/src/include/ipv4
```

### 問題 2: 無法 ping 通設備

**檢查項目：**
1. ✅ USB 線連接正常
2. ✅ 作業系統識別出 RNDIS 設備
3. ✅ 串口輸出顯示 "System Ready"
4. ✅ 主機網路介面狀態為 "已連接"
5. ✅ 主機 IP 設定正確 (應為 192.168.7.2 或自動獲得)

**Windows 診斷：**
```cmd
ipconfig /all
# 檢查 RNDIS 介面的 IP
```

**Linux 診斷：**
```bash
ifconfig
# 或
ip addr show
```

### 問題 3: 可以 ping 但無法打開網頁

**可能原因：**
1. HTTP 伺服器未正確初始化
2. 瀏覽器緩存問題
3. 防火牆阻擋

**解決步驟：**
1. 檢查串口輸出是否有 "HTTP server ready"
2. 使用 curl 測試：`curl -v http://192.168.7.1`
3. 清除瀏覽器緩存後重試
4. 暫時關閉防火牆測試

### 問題 4: 記憶體不足錯誤

**解決：** 在 lwipopts.h 中減少記憶體設定

```c
#define MEM_SIZE (4*1024)        // 從 8KB 減少到 4KB
#define MEMP_NUM_TCP_PCB 5       // 從 10 減少到 5
#define PBUF_POOL_SIZE 4         // 從 8 減少到 4
```

### 問題 5: DHCP 不工作，主機無法獲得 IP

**手動設定主機 IP：**

**Windows:**
1. 控制台 → 網路和網際網路 → 網路連線
2. 找到 RNDIS 設備，右鍵 → 內容
3. IPv4 → 手動設定
4. IP: 192.168.7.2
5. 子網路遮罩: 255.255.255.0

**Linux:**
```bash
sudo ifconfig usb0 192.168.7.2 netmask 255.255.255.0
```

## 📚 參考文檔

- [BUILD_LWIP.md](BUILD_LWIP.md) - 詳細編譯指南
- [lwIP 官方文檔](https://www.nongnu.org/lwip/)
- [TinyUSB 文檔](https://docs.tinyusb.org/)
- [Nuvoton M460 技術文檔](https://www.nuvoton.com/)

## 🎓 學習資源

### 了解 RNDIS
- RNDIS 是微軟開發的 USB 網路協議
- 讓 USB 設備模擬網路介面卡
- 主要用於 Windows，但 Linux/macOS 也支援

### 了解 lwIP
- 輕量級 TCP/IP 協定棧
- 專為嵌入式系統設計
- 支援多種作業系統模式

### 網路基礎
- ARP: 地址解析協議
- ICMP: 網際網路控制訊息協議 (Ping)
- DHCP: 動態主機配置協議
- DNS: 域名系統
- HTTP: 超文字傳輸協議

## 🤝 貢獻

歡迎提出問題和改進建議！

## 📝 版本記錄

### V2.0 (2024-03-10)
- ✅ 整合 lwIP TCP/IP 協定棧
- ✅ 新增 DHCP 伺服器
- ✅ 新增 DNS 伺服器
- ✅ 改進 HTTP 伺服器
- ✅ 支援多個同時連接
- ✅ 完整的 TCP 狀態機
- ✅ 創建詳細文檔

### V1.0 (2024-03)
- 初始版本 (簡單實現)
- 基本 TCP/IP 功能
- 簡單 HTTP 伺服器

---

**祝您使用愉快！如有問題，請查看詳細文檔或提出 Issue。**
