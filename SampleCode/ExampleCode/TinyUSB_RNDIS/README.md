# TinyUSB RNDIS Simple Web Server

這個專案為 Nuvoton M460 微控制器實作了一個 USB RNDIS 網路介面，並內建簡易 Web 伺服器功能。

## ⚠️ 重要說明

**目前版本為簡化實作（不需要 lwIP）**
- ✅ USB RNDIS 網路介面可正常使用
- ✅ 簡易 HTTP Web 伺服器
- ⚠️ 需要手動設定主機 IP（不含 DHCP）
- ⚠️ 不含 DNS 伺服器

> 如需完整功能（DHCP/DNS），請參考 BUILD_INSTRUCTIONS.md 整合 lwIP 函式庫

## 功能特色

- ✅ **USB RNDIS 網路介面** - 將裝置模擬為 USB 網路卡
- ✅ **HTTP Web 伺服器** - 簡易實作，顯示裝置資訊
- ✅ **跨平台支援** - 支援 Windows、Linux、macOS
- ✅ **無需額外函式庫** - 不依賴 lwIP，直接編譯即可

## 網路設定

- **裝置 IP**: 192.168.7.1
- **主機 IP**: 192.168.7.2 ⚠️ **需手動設定**
- **子網路遮罩**: 255.255.255.0
- **HTTP 埠**: 80

## 編譯說明

### 使用 Keil MDK 編譯

1. 開啟 `KEIL/TinyUSB_RNDIS.uvprojx`
2. 確認已安裝 Nuvoton M460 Device Family Pack
3. **確認專案包含以下檔案：**
   - `main.c` (主程式)
   - `webserver.c` (簡易 HTTP 伺服器) ⚠️ **必須加入專案**
   - `usb_descriptors.c` (USB 描述符)
   - TinyUSB 相關檔案
4. 點選 "Build" 或按 F7 編譯

### 必要檔案清單

確認 Keil 專案包含：

**專案原始檔：**
- ✅ `main.c` - 主程式
- ✅ `webserver.c` - 簡易 HTTP 伺服器（**必須加入**）
- ✅ `usb_descriptors.c` - USB 描述符

**TinyUSB 核心檔案：**
- `ThirdParty/tinyusb-master/src/tusb.c`
- `ThirdParty/tinyusb-master/src/common/tusb_fifo.c`
- `ThirdParty/tinyusb-master/src/device/usbd.c`
- `ThirdParty/tinyusb-master/src/device/usbd_control.c`
- `ThirdParty/tinyusb-master/src/class/net/ecm_rndis_device.c`
- `ThirdParty/tinyusb-master/src/portable/nuvoton/` (M460 驅動)

**網路服務檔案：**
- `ThirdParty/tinyusb-master/lib/networking/rndis_reports.c`

**配置檔案：**
- `tusb_config.h` - TinyUSB 配置
- `webserver.h` - Web 伺服器標頭檔

> **注意**：此版本不需要 lwIP、DHCP、DNS 相關檔案

## 使用方式

### 1. 燒錄程式到 M460 開發板

使用 Nu-Link 或其他燒錄工具將編譯後的程式燒錄到 M460。

### 2. 連接 USB

將 M460 的 USB 連接埠連接到電腦。

### 3. 等待網路介面初始化

在 Windows 上，裝置會顯示為 "Remote NDIS Compatible Device"
在 Linux/macOS 上，會自動建立新的網路介面

### 4. 檢查連線

電腦應該會自動取得 IP 位址 192.168.7.2

```bash
### 3. 手動設定網路（重要！）

**因為沒有 DHCP 伺服器，需要手動設定主機 IP：**

#### Windows:
1. 開啟「網路和共用中心」或「網路設定」
2. 找到「Remote NDIS Compatible Device」網路介面
3. 設定 IP 位址：
   - IP: `192.168.7.2`
   - 子網路遮罩: `255.255.255.0`
   - 閘道: (留空)

```

> ⚠️ 簡化版不支援 DNS，無法使用 tiny.usb 等域名

### 6. 開啟 Web 介面

在瀏覽器中開啟：
- **http://192.168.7.1**
# 找出網路介面
ifconfig

# 手動設定 IP
sudo ifconfig <interface> 192.168.7.2 netmask 255.255.255.0
```

### 4. 檢查連線

確認網路設定：# Linux/macOS
ifconfig
```

### 5. 測試連線

```bash
# Ping 測試
ping 192.168.7.1

# DNS 測試
ping tiny.usb
ping device.local
```

### 6. 開啟 Web 介面

在瀏覽器中開啟：
- http://192.168.7.1
- http://tiny.usb
- http://device.local

## 除錯訊息

程式會透過 UART0 (115200 bps) 輸出除錯訊息：
- PB12: UART0 RXD
- PB13: UART0 TXD

使用序列埠終端機軟體 (如 Tera Term、PuTTY) 連接以查看執行狀態。

## 故障排除

### Windows 無法識別裝置

1. 檢查裝置管理員中的 "Network adapters"
2. 如果裝置顯示黃色驚嘆號，嘗試更新驅動程式
3. Windows 10/11 通常會自動安裝 RNDIS 驅動

### 無法 Ping 通裝置

1. 檢查序列埠輸出，確認 USB 已初始化
2. 檢查網路介面是否取得正確的 IP (192.168.7.2)
3. 檢查防火牆設定
4. 在 Windows 上，確認網路設定為 "私人網路"
⚠️ **確認已手動設定主機 IP 為 192.168.7.2**
2. 檢查序列埠輸出，確認 USB 已初始化
3. 檢查防火牆設定
4. 在 Windows 上，確認網路設定為 "私人網路"
5. 嘗試停用/啟用網路介面
2. 檢查序列埠輸出，確認 HTTP 伺服器已啟動
3. 嘗試直接使用 IP: http://192.168.7.1
4. 檢查瀏覽器是否使用代理伺服器

### Linux/macOS 無法連線

1. 檢查網路介面是否已啟用
   ```bash
   ip link show  # Linux
   ifconfig      # macOS
   ```
2. 手動設定 IP (如果 DHCP 失敗)
   ```bash
   sudo ifconfig <interface> 192.168.7.2 netmask 255.255.255.0
   ⚠️ **必須手動設定 IP**
   ```bash
   # Linux
   sudo ip addr add 192.168.7.2/24 dev <interface>
   sudo ip link set <interface> up
   
   # macOS
   sudo ifconfig <interface> 192.168.7.2 netmask 255.255.255.0
   ```

### 編譯錯誤

#### 錯誤：找不到 webserver.c
**解決方案**：在 Keil 專案中加入 `webserver.c` 檔案
1. 右鍵點選專案中的 Source Group
2. Add Existing Files to Group
3. 選擇 `webserver.c`

#### 警告：CFG_TUD_NET_ENDPOINT_SIZE macro redefined
**解決方案**：這個警告已修正，TinyUSB 會自動定義此巨集

## 自訂 Web 內容

Web 頁面內容儲存在 `webserver.c` 的 `http_index_html[]` 字串中。

要修改內容：
1. 編輯 `webserver.c` 中的 `http_index_html[]`
2. 修改 HTML 內容（注意保留字串格式）
3. 重新編譯

## 升級到完整版（含 DHCP/DNS）

如需完整功能，請參考 `BUILD_INSTRUCTIONS.md` 了解如何：
1. 下載並整合 lwIP 函式庫
2. 修改程式碼使用 lwIP 實作
3. 啟用 DHCP 和 DNS 伺服器
- TinyUSB: MIT License
- lwIP: BSD License
- Nuvoton BSP: Apache-2.0
- 範例程式碼: Apache-2.0

## 參考資料

- [TinyUSB 官方文件](https://docs.tinyusb.org/)
- [lwIP 官方網站](https://savannah.nongnu.org/projects/lwip/)
- [Nuvoton M460 系列](https://www.nuvoton.com/products/microcontrollers/arm-cortex-m4-mcus/m460-ethernet-crypto-series/)
- [RNDIS 規格](https://docs.microsoft.com/en-us/windows-hardware/drivers/network/remote-ndis--rndis-2)

## 版本資訊

- V1.00 - 初始版本，支援 RNDIS + Web Server
