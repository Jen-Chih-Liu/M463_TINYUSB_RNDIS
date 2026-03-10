# 使用 lwIP 編譯 TinyUSB RNDIS

本指南說明如何編譯使用 lwIP TCP/IP 協定棧的版本。

## 目錄結構

```
M463_TINYUSB_RNDIS/
├── SampleCode/ExampleCode/TinyUSB_RNDIS/
│   ├── main_lwip.c          # 使用 lwIP 的主程序
│   ├── lwipopts.h           # lwIP 配置文件
│   ├── dhserver.c/h         # DHCP 伺服器
│   ├── dnserver.c/h         # DNS 伺服器
│   └── ...
├── ThirdParty/
│   ├── lwip/                # lwIP 源碼 (已下載)
│   └── tinyusb-master/      # TinyUSB 源碼
└── Library/                 # Nuvoton M460 驅動程式庫
```

## 需要添加的源碼文件

### lwIP 核心文件 (ThirdParty/lwip/src/)

**core/** 目錄：
- altcp.c
- altcp_alloc.c
- altcp_tcp.c
- def.c
- dns.c
- inet_chksum.c
- init.c
- ip.c
- mem.c
- memp.c
- netif.c
- pbuf.c
- raw.c
- stats.c
- sys.c
- tcp.c
- tcp_in.c
- tcp_out.c
- timeouts.c
- udp.c

**core/ipv4/** 目錄：
- autoip.c
- dhcp.c
- etharp.c
- icmp.c
- igmp.c
- ip4.c
- ip4_addr.c
- ip4_frag.c

**netif/** 目錄：
- ethernet.c

**apps/http/** 目錄（用於 Web 伺服器）：
- httpd.c

### 專案文件

**TinyUSB_RNDIS/** 目錄：
- main_lwip.c        # 主程序（新版本）
- dhserver.c         # DHCP 伺服器
- dnserver.c         # DNS 伺服器
- usb_descriptors.c  # USB 描述符
- fsdata.c           # Web 頁面資料

## Include 路徑

需要在編譯器中添加以下 Include 路徑：

```
ThirdParty/lwip/src/include
ThirdParty/lwip/src/include/ipv4
ThirdParty/lwip/src/include/lwip/apps
ThirdParty/tinyusb-master/src
ThirdParty/tinyusb-master/src/device
ThirdParty/tinyusb-master/hw
ThirdParty/tinyusb-master/lib/networking
SampleCode/ExampleCode/TinyUSB_RNDIS
Library/CMSIS/Include
Library/Device/Nuvoton/m460/Include
Library/StdDriver/inc
```

## 編譯器定義 (Defines)

```
NO_SYS=1
CFG_TUD_NET_MTU=1514
CFG_TUD_ECM_RNDIS=1
HTTPD_USE_CUSTOM_FSDATA=0
```

## KEIL MDK 設置

1. **打開專案**
   - 使用 KEIL/TinyUSB_RNDIS.uvprojx

2. **修改主程序**
   - 將 main.c 從專案中移除
   - 添加 main_lwip.c 到專案

3. **添加 lwIP 源碼組**
   
   創建新的 Group: `lwIP`
   
   添加以下文件：
   ```
   ThirdParty/lwip/src/core/*.c (所有文件)
   ThirdParty/lwip/src/core/ipv4/*.c (所有文件)
   ThirdParty/lwip/src/netif/ethernet.c
   ThirdParty/lwip/src/apps/http/httpd.c
   ```

4. **添加網路輔助組**
   
   創建新的 Group: `Network`
   
   添加文件：
   ```
   dhserver.c
   dnserver.c
   ```

5. **設置 Include 路徑**
   
   Options for Target → C/C++ → Include Paths:
   ```
   ..\..\..\ThirdParty\lwip\src\include
   ..\..\..\ThirdParty\lwip\src\include\ipv4
   ..\..\..\ThirdParty\lwip\src\include\lwip\apps
   (保留其他原有路徑)
   ```

6. **編譯並下載**

## GCC Makefile 方式

如果使用 GCC，可以創建 Makefile：

```makefile
# lwIP 源碼
LWIP_SRC = \
  ThirdParty/lwip/src/core/init.c \
  ThirdParty/lwip/src/core/def.c \
  ThirdParty/lwip/src/core/dns.c \
  ThirdParty/lwip/src/core/inet_chksum.c \
  ThirdParty/lwip/src/core/ip.c \
  ThirdParty/lwip/src/core/mem.c \
  ThirdParty/lwip/src/core/memp.c \
  ThirdParty/lwip/src/core/netif.c \
  ThirdParty/lwip/src/core/pbuf.c \
  ThirdParty/lwip/src/core/tcp.c \
  ThirdParty/lwip/src/core/tcp_in.c \
  ThirdParty/lwip/src/core/tcp_out.c \
  ThirdParty/lwip/src/core/timeouts.c \
  ThirdParty/lwip/src/core/udp.c \
  ThirdParty/lwip/src/core/ipv4/autoip.c \
  ThirdParty/lwip/src/core/ipv4/dhcp.c \
  ThirdParty/lwip/src/core/ipv4/etharp.c \
  ThirdParty/lwip/src/core/ipv4/icmp.c \
  ThirdParty/lwip/src/core/ipv4/ip4.c \
  ThirdParty/lwip/src/core/ipv4/ip4_addr.c \
  ThirdParty/lwip/src/core/ipv4/ip4_frag.c \
  ThirdParty/lwip/src/netif/ethernet.c \
  ThirdParty/lwip/src/apps/http/httpd.c

# 網路輔助
NET_SRC = \
  SampleCode/ExampleCode/TinyUSB_RNDIS/dhserver.c \
  SampleCode/ExampleCode/TinyUSB_RNDIS/dnserver.c

# 主程序
MAIN_SRC = SampleCode/ExampleCode/TinyUSB_RNDIS/main_lwip.c

# Include 路徑
INC_PATHS = \
  -IThirdParty/lwip/src/include \
  -IThirdParty/lwip/src/include/ipv4 \
  -IThirdParty/lwip/src/include/lwip/apps
```

## 測試步驟

1. **編譯並燒錄程式**

2. **連接 USB**
   - 將開發板的 USB 連接到電腦

3. **等待設備識別**
   - Windows: 會出現 "RNDIS/Ethernet Gadget" 網路介面
   - Linux/Mac: 會出現新的網路介面

4. **測試網路連接**
   ```bash
   # 測試 ping
   ping 192.168.7.1
   
   # 測試 Web 伺服器
   curl http://192.168.7.1
   # 或在瀏覽器打開: http://192.168.7.1
   
   # 測試 DNS (如果支援)
   ping m460.local
   curl http://m460.local
   ```

5. **查看串口輸出**
   - 波特率: 115200
   - 應該會看到詳細的啟動和連接日誌

## 功能特點

### lwIP 版本的優點

✅ **完整的 TCP/IP 協定棧**
- 標準 TCP/IP 實現
- 更好的協議相容性
- 可靠的封包處理

✅ **自動 DHCP 服務**
- 主機自動獲得 IP (192.168.7.2)
- 無需手動配置

✅ **DNS 伺服器**
- 支援本地域名解析
- m460.local → 192.168.7.1

✅ **完整的 HTTP 伺服器**
- 基於 lwIP httpd
- 支援多個同時連接
- 更穩定的 Web 服務

✅ **更好的擴展性**
- 容易添加新的網路服務
- 可以集成更多應用層協議

### 與簡單版本的比較

| 功能 | 簡單版本 | lwIP 版本 |
|------|----------|-----------|
| 代碼大小 | 小 (~10KB) | 較大 (~50KB) |
| RAM 使用 | 少 (~2KB) | 較多 (~8KB) |
| TCP 握手 | 手動實現 | 自動處理 |
| 封包重傳 | 不支援 | 完整支援 |
| 多連接 | 受限 | 完整支援 |
| DHCP | 需手動 | 自動提供 |
| DNS | 不支援 | 完整支援 |
| HTTP | 簡單實現 | 完整實現 |

## 常見問題

### Q1: 編譯時找不到 lwIP 頭文件
**A:** 確認已經正確下載 lwIP 並添加 Include 路徑

### Q2: 記憶體不足
**A:** 在 lwipopts.h 中調整記憶體設定：
```c
#define MEM_SIZE (8*1024)      // 減少到 4*1024
#define MEMP_NUM_TCP_PCB 10    // 減少到 5
#define PBUF_POOL_SIZE 8       // 減少到 4
```

### Q3: Web 伺服器無法訪問
**A:** 
1. 檢查串口輸出是否有錯誤
2. 確認 DHCP 是否正常分配 IP
3. 嘗試手動設置主機 IP 為 192.168.7.2

### Q4: 連接速度慢
**A:** 調整 TCP 設定：
```c
#define TCP_MSS 1460           // 增加 MSS
#define TCP_SND_BUF (4*TCP_MSS) // 增加發送緩衝
#define TCP_WND (4*TCP_MSS)     // 增加視窗大小
```

## 參考資源

- [lwIP 官方文檔](https://www.nongnu.org/lwip/)
- [TinyUSB 文檔](https://docs.tinyusb.org/)
- [RNDIS 規範](https://docs.microsoft.com/en-us/windows-hardware/drivers/network/remote-ndis--rndis-)

## 版本歷史

- V2.0 (2024): 整合 lwIP TCP/IP 協定棧
- V1.0 (2024): 初始版本（簡單實現）
