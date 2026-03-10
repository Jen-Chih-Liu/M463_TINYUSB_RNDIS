# Keil 編譯步驟 - 快速指南

## ✅ 已修正的編譯錯誤

1. ✅ **lwIP 找不到錯誤** - 已改用簡化版實作（不需要 lwIP）
2. ✅ **CFG_TUD_NET_ENDPOINT_SIZE 重複定義警告** - 已修正

## 🔧 必須做的事情

### 步驟 1: 在 Keil 專案中加入 webserver.c

**非常重要！** 必須將 `webserver.c` 加入 Keil 專案：

1. 開啟 `KEIL/TinyUSB_RNDIS.uvprojx`
2. 在左側 Project 視窗中
3. 右鍵點選 `Source Group` 或適當的群組
4. 選擇 **"Add Existing Files to Group..."**
5. 瀏覽到專案目錄，選擇 `webserver.c`
6. 點選「Add」然後「Close」

### 步驟 2: 編譯專案

1. 點選 **Build** 按鈕（或按 **F7**）
2. 應該會成功編譯，沒有錯誤

### 步驟 3: 下載到開發板

1. 連接 Nu-Link 除錯器
2. 點選 **Download** 按鈕（或按 **F8**）

## 📋 專案檔案清單

確認專案包含這些檔案：

### 必須包含的專案檔案
- ✅ `main.c` - 主程式（已更新）
- ✅ `webserver.c` - **必須手動加入**
- ✅ `usb_descriptors.c` - USB 描述符

### 標頭檔
- ✅ `tusb_config.h` - TinyUSB 配置（已更新）
- ✅ `webserver.h` - Web 伺服器標頭檔

### TinyUSB 檔案（應該已在專案中）
- `ThirdParty/tinyusb-master/src/tusb.c`
- `ThirdParty/tinyusb-master/src/common/tusb_fifo.c`
- `ThirdParty/tinyusb-master/src/device/usbd.c`
- `ThirdParty/tinyusb-master/src/device/usbd_control.c`
- `ThirdParty/tinyusb-master/src/class/net/ecm_rndis_device.c`

### 網路服務檔案（應該已在專案中）
- `ThirdParty/tinyusb-master/lib/networking/rndis_reports.c`

### M460 驅動檔案
- `ThirdParty/tinyusb-master/src/portable/nuvoton/m460/dcd_m460.c`
- `Library/StdDriver/src/*.c` (CLK, GPIO, UART, USBD 等)

## ⚠️ 注意事項

### 不需要的檔案（簡化版）
以下檔案在簡化版中**不需要**：
- ❌ `fsdata.c` - 不需要（lwIP httpd 使用）
- ❌ `dhserver.c` - 不需要（DHCP 伺服器）
- ❌ `dnserver.c` - 不需要（DNS 伺服器）
- ❌ lwIP 相關的任何檔案

### 預期的編譯結果
- **0 Errors** ✅
- 可能會有一些 warnings（警告），這是正常的：
  - `passing 'const tu_fifo_t *' to parameter...` - 這是 TinyUSB 的已知 warning
  - 可以忽略這些警告

## 🚀 測試步驟

編譯並下載後：

### 1. 查看序列埠輸出（115200 bps）
連接 UART0 (PB12/PB13)，你應該會看到：
```
+--------------------------------------------------------+
|   TinyUSB RNDIS Simple Web Server Sample Code          |
+--------------------------------------------------------+
Device will appear as USB Ethernet/RNDIS adapter.
Device IP: 192.168.7.1

IMPORTANT: Manual network setup required:
1. Set host IP to: 192.168.7.2
2. Subnet mask: 255.255.255.0
...
```

### 2. 連接 USB 到電腦
等待 Windows 識別 RNDIS 裝置

### 3. 手動設定網路
**重要！** 在電腦上手動設定：
- IP: 192.168.7.2
- 子網路遮罩: 255.255.255.0

### 4. 測試 Ping
```bash
ping 192.168.7.1
```

### 5. 開啟瀏覽器
訪問 **http://192.168.7.1**

## 🐛 常見問題

### Q: 編譯時還是找不到 lwIP
**A:** 確認 `main.c` 已經更新，頂部不應該有 `#include "lwip/init.h"` 等 lwIP 的 include

### Q: webserver.c 編譯錯誤
**A:** 確認 `webserver.h` 和 `webserver.c` 都在專案目錄中

### Q: 鏈結錯誤（undefined reference）
**A:** 確認 `webserver.c` 已經加入 Keil 專案並且被編譯

### Q: 網頁無法開啟
**A:** 
1. 確認已手動設定主機 IP 為 192.168.7.2
2. 確認可以 ping 通 192.168.7.1
3. 檢查序列埠輸出是否有錯誤訊息
4. 注意：簡化版的 HTTP 伺服器功能有限，可能不支援所有瀏覽器特性

## 📞 需要協助？

如果編譯還有問題：
1. 檢查 `main.c` 是否已更新（沒有 lwIP 的 include）
2. 檢查 `tusb_config.h` 是否已更新（沒有 CFG_TUD_NET_ENDPOINT_SIZE 定義）
3. 確認 `webserver.c` 已加入專案
4. 查看完整的編譯錯誤訊息

---
更新日期: 2026-03-09
版本: 簡化版 V1.0
