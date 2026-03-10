# 編譯說明 - TinyUSB RNDIS Web Server

## 需要的函式庫和檔案

### 1. lwIP 函式庫

您需要下載 lwIP (輕量級 TCP/IP 協議棧)：

**下載來源：**
- 官方網站: https://savannah.nongnu.org/projects/lwip/
- GitHub: https://github.com/lwip-tcpip/lwip

**建議版本：** lwIP 2.1.x 或更新版本

**需要的目錄結構：**
```
ThirdParty/
  lwip/
    src/
      core/          (核心功能)
      netif/         (網路介面)
      apps/
        httpd/       (HTTP 伺服器)
    include/
      lwip/
```

### 2. 在 Keil 專案中加入檔案

開啟 `KEIL/TinyUSB_RNDIS.uvprojx`，並確認包含以下檔案：

#### 專案原始碼
- ✅ `main.c` (已更新)
- ✅ `usb_descriptors.c`
- ✅ `fsdata.c` (新增 - Web 內容)

#### TinyUSB 核心
- `ThirdParty/tinyusb-master/src/tusb.c`
- `ThirdParty/tinyusb-master/src/common/tusb_fifo.c`
- `ThirdParty/tinyusb-master/src/device/usbd.c`
- `ThirdParty/tinyusb-master/src/device/usbd_control.c`

#### TinyUSB 網路類別
- `ThirdParty/tinyusb-master/src/class/net/ecm_rndis_device.c`
- `ThirdParty/tinyusb-master/src/class/net/ncm_device.c`

#### TinyUSB M460 移植
- `ThirdParty/tinyusb-master/src/portable/nuvoton/nuc505/dcd_nuc505.c`
  (或適用於 M460 的對應檔案)

#### 網路服務
- `ThirdParty/tinyusb-master/lib/networking/dhserver.c`
- `ThirdParty/tinyusb-master/lib/networking/dnserver.c`
- `ThirdParty/tinyusb-master/lib/networking/rndis_reports.c`

#### lwIP 核心檔案
```
lwip/src/core/
  init.c
  def.c
  dns.c
  inet_chksum.c
  ip.c
  mem.c
  memp.c
  netif.c
  pbuf.c
  stats.c
  sys.c
  tcp.c
  tcp_in.c
  tcp_out.c
  timeouts.c
  udp.c

lwip/src/core/ipv4/
  autoip.c
  dhcp.c
  etharp.c
  icmp.c
  igmp.c
  ip4.c
  ip4_addr.c
  ip4_frag.c

lwip/src/netif/
  ethernet.c
  
lwip/src/apps/httpd/
  fs.c
  httpd.c
```

### 3. Include 路徑設定

在 Keil 專案設定中，加入以下 Include Paths：

```
.\                                                           (專案目錄)
..\..\..\..\Library\CMSIS\Include                          (CMSIS)
..\..\..\..\Library\Device\Nuvoton\m460\Include           (M460 裝置)
..\..\..\..\Library\StdDriver\inc                         (標準驅動)
..\..\..\..\ThirdParty\tinyusb-master\src                 (TinyUSB)
..\..\..\..\ThirdParty\tinyusb-master\lib\networking      (網路服務)
..\..\..\..\ThirdParty\lwip\src\include                   (lwIP)
..\..\..\..\ThirdParty\lwip\src\include\ipv4              (lwIP IPv4)
```

### 4. 預處理器定義

在 Keil 的 C/C++ 設定中加入：

```
__NUVOTON__
M460
CFG_TUSB_MCU=OPT_MCU_M460
BOARD_TUD_RHPORT=0
CFG_TUD_MAX_SPEED=OPT_MODE_HIGH_SPEED
```

### 5. 編譯步驟

#### 使用 Keil MDK:

1. **安裝必要工具**
   - Keil MDK-ARM v5.x 或更新版本
   - Nuvoton M460 Series Device Family Pack

2. **設定 lwIP 路徑**
   - 下載 lwIP 到 `ThirdParty/lwip/`
   - 在專案中加入所需的 .c 檔案
   - 設定 Include 路徑

3. **加入網路服務檔案**
   - 確認 dhserver.c 和 dnserver.c 已加入
   - 確認 fsdata.c 已加入 (Web 內容)

4. **編譯專案**
   - 開啟 `KEIL/TinyUSB_RNDIS.uvprojx`
   - Build (F7)
   - 解決任何編譯錯誤

5. **下載到目標板**
   - 連接 Nu-Link 除錯器
   - Download (F8)

## 簡化方案 (不使用完整 lwIP)

如果不想整合完整的 lwIP，可以使用簡化版本：

### 修改 main.c

移除 lwIP 相關的 include：
```c
// 註解掉這些
// #include "lwip/init.h"
// #include "lwip/netif.h"
// ...等等
```

使用提供的 `webserver.c` / `webserver.h` (簡化版 HTTP 伺服器)：
```c
#include "webserver.h"

// 在 main() 中
webserver_init();

// 在主迴圈中
tud_task();
webserver_process();
```

這個簡化版本不需要 lwIP，但功能較少（只支援基本的 HTTP GET）。

## 常見編譯問題

### 問題 1: 找不到 NuMicro.h
**解決方案：** 確認 Device Include 路徑正確設定

### 問題 2: lwIP 相關錯誤
**解決方案：** 
- 確認 lwIP 已正確下載並放在 ThirdParty/lwip/
- 檢查 Include 路徑
- 確認 lwipopts.h 在專案目錄中

### 問題 3: 連結錯誤 (undefined reference)
**解決方案：**
- 確認所有必要的 .c 檔案都已加入專案
- 檢查 dhserver.c、dnserver.c 是否包含

### 問題 4: HTTP 伺服器無法啟動
**解決方案：**
- 確認 fsdata.c 已編譯進專案
- 檢查 HTTPD 相關的 lwIP 選項在 lwipopts.h 中是否啟用

## 測試步驟

編譯成功後：

1. **燒錄韌體**
   ```
   使用 Keil 的 Download 功能
   ```

2. **連接序列埠** (115200 bps)
   - 查看除錯訊息
   - 確認 USB、DHCP、DNS、HTTP 伺服器都已啟動

3. **連接 USB 到電腦**
   - Windows: 等待 RNDIS 驅動安裝
   - Linux/Mac: 自動識別網路介面

4. **測試網路連線**
   ```bash
   ping 192.168.7.1
   ```

5. **開啟網頁瀏覽器**
   ```
   http://192.168.7.1
   或
   http://tiny.usb
   ```

## 效能優化

如果遇到效能問題：

1. **增加 TCP 緩衝區** (在 lwipopts.h)
   ```c
   #define TCP_WND (8 * TCP_MSS)
   #define TCP_SND_BUF (8 * TCP_MSS)
   ```

2. **調整 PBUF 數量**
   ```c
   #define PBUF_POOL_SIZE 16
   ```

3. **調整記憶體大小**
   ```c
   #define MEM_SIZE (16*1024)
   ```

## 支援

如有問題，請檢查：
1. 序列埠輸出的除錯訊息
2. USB 裝置是否正確識別
3. 網路設定是否正確

---
更新日期: 2024
版本: V1.00
