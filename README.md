# MSP430FR2311 光感測器監控系統

基於 MSP430FR2311 LaunchPad 開發板的光感測器 ADC 監控系統，可即時監控環境光線並控制 LED 亮度，支援可選的 UART 數據輸出功能。

## 功能特色

- 🌟 **光感測器監控**：使用內建 SAC Op-Amp 配置進行光感測器信號放大
- 📊 **ADC 採樣**：10-bit ADC 精確採樣光感測器數值  
- 💡 **PWM LED 控制**：根據光線強度自動調整 LED2 亮度
- 🔌 **可選 UART 輸出**：編譯時可選的串口監控功能（9600 波特率）
- ⚡ **低功耗設計**：關閉 UART 時進入低功耗模式

## 硬體需求

### 基本需求
- MSP430FR2311 LaunchPad 開發板
- 光感測器電路（電阻分壓或光敏電阻）

### UART 監控（可選）
- USB 轉串口模組（CP2102、CH340 等）
- 杜邦線 3 條

## 接線說明

### 光感測器電路
```
VCC (3.3V) ─── 光敏電阻 ─── P1.2 ─── 10kΩ ─── GND
                                │
                                └── Op-Amp 正輸入
```

### UART 接線（啟用時）
| MSP430FR2311 | USB轉串口模組 |
|-------------|-------------|
| P1.7 (TX)   | RXD         |
| P1.6 (RX)   | TXD         |
| GND         | GND         |

## 編譯和配置

### 基本版本（低功耗）
預設配置，關閉 UART 功能：
```c
// main.c 檔案頂部
// #define ENABLE_UART  // 註解此行關閉 UART
```

### UART 監控版本
啟用 UART 數據輸出：
```c
// main.c 檔案頂部
#define ENABLE_UART     // 取消註解啟用 UART
```

## 使用說明

### 1. 程式燒錄
1. 使用 Code Composer Studio 開啟專案
2. 根據需求配置 `ENABLE_UART` 宏定義
3. 編譯並燒錄到 MSP430FR2311

### 2. 基本運作
- **LED2**：根據環境光線自動調整亮度
  - 光線暗 → LED 亮
  - 光線亮 → LED 暗
- 用手遮擋光感測器觀察 LED2 亮度變化

### 3. UART 監控（啟用時）
**串口參數**：9600, 8, N, 1

**輸出格式**：
```
MSP430FR2311 Light Sensor Demo Started
ADC: 45, PWM: 45
ADC: 123, PWM: 123
ADC: 256, PWM: 255
```

**推薦串口軟體**：
- PuTTY
- TeraTerm  
- Arduino IDE Serial Monitor

## 技術規格

### 微控制器
- **型號**：MSP430FR2311
- **時脈**：DCO ~1.1MHz
- **記憶體**：4KB FRAM, 1KB SRAM

### ADC 參數
- **解析度**：10-bit (0-1023)
- **參考電壓**：VCC (3.3V)
- **採樣頻率**：約每秒數次

### PWM 輸出
- **頻率**：約 1kHz
- **解析度**：8-bit (0-255)
- **控制腳位**：P1.4 (LED2)

## 檔案結構

```
MSP430FR2311_LightSensor_Demo/
├── README.md              # 專案說明文檔
├── main.c                 # 主程式碼
├── .project               # CCS 專案配置
├── .cproject              # CCS 編譯配置
└── targetConfigs/         # 目標配置檔案夾
```

## 開發環境

- **IDE**：Code Composer Studio (CCS)
- **SDK**：MSP430 DriverLib
- **目標**：MSP430FR2311

## 功耗特性

### 基本版本（UART 關閉）
- **運行電流**：< 1mA
- **待機電流**：< 100µA（LPM3）

### UART 版本（UART 開啟）
- **運行電流**：約 2-3mA
- **無待機模式**：持續運行以維持串口通訊

## 故障排除

### LED2 無反應
1. 檢查光感測器電路接線
2. 確認 P1.2 連接正確
3. 測試不同光線條件

### UART 無輸出
1. 確認已啟用 `ENABLE_UART` 宏定義
2. 檢查串口接線（TX/RX 交叉連接）
3. 確認波特率設定為 9600
4. 檢查 USB 轉串口驅動程式

### 編譯錯誤
1. 確認使用 CCS 開發環境
2. 檢查 MSP430 DriverLib 路徑設定
3. 確認目標選擇 MSP430FR2311

## 授權聲明

本專案使用 MIT 授權條款，請參閱 [LICENSE](LICENSE) 檔案。

## 貢獻

歡迎提交 Issue 和 Pull Request 來改善此專案。

---

**開發平台**：MSP430FR2311 LaunchPad  
**開發工具**：Code Composer Studio  
**最後更新**：2025-08-20