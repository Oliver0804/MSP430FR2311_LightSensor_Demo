/* MSP430FR2311 光感測器監控系統
 * 
 * 功能說明：
 * 1. 光感測器控制 LED2 亮度（主要功能）
 * 2. LED1 顯示光線等級狀態指示
 * 3. 可選的 UART 串口監控輸出（9600 波特率）
 * 
 * 腳位配置：
 * - P1.0: LED1（紅色 LED）- 光線等級指示燈
 * - P2.0: LED2（綠色 LED）- PWM 控制亮度
 * - P1.2-P1.4: 光感測器 Op-Amp 電路
 * - P1.6: UART RX（可選）
 * - P1.7: UART TX（可選）
 * 
 * 編譯選項：
 * - 取消註解 #define ENABLE_UART 啟用串口輸出（較高功耗）
 * - 保持註解狀態進入低功耗模式（推薦）
 ******************************************************************************/

#include "driverlib.h"

// 編譯時配置選項 - 取消註解以啟用 UART 功能
// #define ENABLE_UART

#ifdef ENABLE_UART
    // UART 啟用時的功能說明
    // - 可即時監控 ADC 數值和系統狀態
    // - 波特率：9600 bps（已驗證穩定）
    // - 功耗較高，不進入低功耗模式
#endif

// 函數聲明
void initPWM(void);                    // PWM 初始化
void initSleepTimer(uint16_t);         // 睡眠定時器初始化
void enable_SACOA(void);               // 啟用 SAC Op-Amp
void disable_SACOA(void);              // 禁用 SAC Op-Amp
void enable_ADC10(void);               // 啟用 ADC
void disable_ADC10(void);              // 禁用 ADC
void lightSample(void);                // 光感測器採樣
void initGPIO(void);                   // GPIO 初始化
#ifdef ENABLE_UART
void initUART(void);                   // 初始化串口
void sendString(const char* str);      // 發送字串
void sendNumber(uint16_t number);      // 發送數字
#endif

// 光線等級閾值定義
#define LIGHT_THRESHOLD_HIGH    100    // 高光線閾值
#define LIGHT_THRESHOLD_LOW     50     // 低光線閾值

/* FRAM 變數 - 斷電後資料保持 */
#pragma PERSISTENT(ADC_Conversion_Result)
int ADC_Conversion_Result = 0;            // ADC 轉換結果

// 運行時變數
uint16_t sampling_counter = 0;            // 採樣計數器（用於控制採樣頻率）

int main(void) {
    // 停止看門狗定時器
    WDT_A_hold(WDT_A_BASE);

    // 初始化周邊設備
    initGPIO();                           // 初始化 GPIO
    initPWM();                            // 初始化 PWM
    
#ifdef ENABLE_UART
    initUART();                           // 初始化串口（僅在啟用時）
#endif

    // 啟動指示 - LED1 和 LED2 同時閃爍 2 次表示系統啟動
    {
        uint8_t i;
        for(i = 0; i < 2; i++) {
        GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);
        Timer_B_setCompareValue(TIMER_B1_BASE, TIMER_B_CAPTURECOMPARE_REGISTER_1, 255);
        __delay_cycles(200000);           // LED 亮 200ms
        
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
        Timer_B_setCompareValue(TIMER_B1_BASE, TIMER_B_CAPTURECOMPARE_REGISTER_1, 0);
        
        if(i < 1) {
            __delay_cycles(200000);       // 間隔 200ms
        }
    }
    }  // 結束啟動指示區塊
    __delay_cycles(500000);               // 最後延遲 500ms
    
#ifdef ENABLE_UART
    // UART 啟動訊息
    __delay_cycles(500000);               // 等待 500ms 確保系統穩定
    
    sendString("MSP430FR2311 Light Sensor Demo Started\r\n");
    sendString("UART: 9600 bps\r\n");
    sendString("Light threshold: ");
    sendNumber(LIGHT_THRESHOLD_HIGH);
    sendString("\r\n");
#endif

    while(1) {
        // 進行光感測器採樣和 LED 控制
        lightSample();
        
        // 控制採樣頻率（避免過於頻繁採樣）
        sampling_counter++;
        if(sampling_counter >= 20) {         // 約 1 秒採樣一次
            sampling_counter = 0;
        }
        
#ifdef ENABLE_UART
        // UART 啟用時使用簡單延遲（不進入低功耗模式）
        __delay_cycles(50000);               // 50ms 延遲
#else
        // UART 關閉時進入低功耗模式節省功耗
        initSleepTimer(1638);                // 設定睡眠定時器 50ms (32768/20)
        __bis_SR_register(LPM3_bits + GIE); // 進入 LPM3 低功耗模式
#endif
    }
}



void lightSample(void) {
    enable_SACOA();                       // 啟用 SAC Op-Amp 電路
    enable_ADC10();                       // 啟用 ADC

    __delay_cycles(15);                   // 等待電路穩定

    // 啟動 ADC 單通道轉換
    ADC_startConversion(ADC_BASE, ADC_SINGLECHANNEL);

    // 等待轉換完成（進入 LPM3 低功耗模式）
    __bis_SR_register(LPM3_bits + GIE);

    // 將光感測器數值應用到 LED2 的 PWM 控制
#ifdef ENABLE_UART
    uint16_t pwm_value;  // 僅在 UART 啟用時需要此變數用於輸出
#endif
    if(ADC_Conversion_Result >= 256) {
        // 強光時 LED2 最亮（PWM = 255）
#ifdef ENABLE_UART
        pwm_value = 255;
#endif
        Timer_B_setCompareValue(TIMER_B1_BASE, TIMER_B_CAPTURECOMPARE_REGISTER_1, 255);
    } else if (ADC_Conversion_Result <= 5) {
        // 極弱光時 LED2 熄滅（PWM = 0）
#ifdef ENABLE_UART
        pwm_value = 0;
#endif
        Timer_B_setCompareValue(TIMER_B1_BASE, TIMER_B_CAPTURECOMPARE_REGISTER_1, 0);
    } else {
        // 一般情況下 LED2 亮度與光強度成正比
#ifdef ENABLE_UART
        pwm_value = ADC_Conversion_Result;
#endif
        Timer_B_setCompareValue(TIMER_B1_BASE, TIMER_B_CAPTURECOMPARE_REGISTER_1, ADC_Conversion_Result);
    }
    
    // LED1 指示光線等級狀態
    if(ADC_Conversion_Result > LIGHT_THRESHOLD_HIGH) {
        GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);    // 強光時 LED1 亮起
    } else {
        GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);     // 弱光時 LED1 熄滅
    }
    
#ifdef ENABLE_UART
    // 僅在 UART 啟用時輸出數值（避免不必要的計算）
    if(sampling_counter == 0) {           // 控制輸出頻率
        sendString("ADC: ");
        sendNumber(ADC_Conversion_Result);
        sendString(", PWM: ");
        sendNumber(pwm_value);
        sendString("\r\n");
    }
#endif

    disable_ADC10();                      // 關閉 ADC 節省功耗
    disable_SACOA();                      // 關閉 SAC Op-Amp 節省功耗
}

void initGPIO(void) {
    // 初始化 Port 1 和 Port 2 的輸出狀態
    P1OUT = 0x00;                         // Port 1 所有腳位輸出低電平
    P2OUT = 0x00;                         // Port 2 所有腳位輸出低電平
    
    // 設定大部分腳位為輸出，但保留 P1.1 為輸入
    P1DIR = 0xFF & ~GPIO_PIN1;            // Port 1 除了 P1.1 外都設為輸出
    P2DIR = 0xFF;                         // Port 2 所有腳位設為輸出

    // 配置 P2.0 為 PWM 輸出（LED2 控制）
    GPIO_setAsPeripheralModuleFunctionOutputPin(
        GPIO_PORT_P2,
        GPIO_PIN0,
        GPIO_PRIMARY_MODULE_FUNCTION      // 使用主要周邊功能（Timer B1 PWM）
    );
    
    // 配置 P1.0 為 GPIO 輸出（LED1 控制）
    GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0);
    
#ifdef ENABLE_UART
    // 配置 UART 腳位（僅在 UART 啟用時）
    GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P1, GPIO_PIN7, GPIO_PRIMARY_MODULE_FUNCTION);  // TXD
    GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P1, GPIO_PIN6, GPIO_PRIMARY_MODULE_FUNCTION);   // RXD
#else
    // UART 關閉時將 P1.6 和 P1.7 設為一般輸出（節省功耗）
    GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN6 | GPIO_PIN7);
#endif

    // 禁用高阻抗模式，啟用之前配置的腳位設定
    PMM_unlockLPM5();
}

void initPWM(void) {
    // 配置 Timer B1 為 PWM 模式
    Timer_B_initCompareLatchLoadEvent(TIMER_B1_BASE, 
                                      TIMER_B_CAPTURECOMPARE_REGISTER_1, 
                                      TIMER_B_LATCH_WHEN_COUNTER_COUNTS_TO_CURRENT_COMPARE_LATCH_VALUE);

    // 初始化 Timer B1 上數模式參數
    Timer_B_initUpModeParam param = {0};
    param.clockSource = TIMER_B_CLOCKSOURCE_ACLK;          // 時鐘源：ACLK (32.768kHz)
    param.clockSourceDivider = TIMER_B_CLOCKSOURCE_DIVIDER_1;  // 時鐘分頻：1
    param.timerPeriod = 256;                               // 定時器週期：256 (8位PWM解析度)
    param.timerInterruptEnable_TBIE = TIMER_B_TBIE_INTERRUPT_DISABLE;      // 禁用定時器中斷
    param.captureCompareInterruptEnable_CCR0_CCIE = TIMER_B_CCIE_CCR0_INTERRUPT_DISABLE; // 禁用比較中斷
    param.startTimer = true;                               // 立即啟動定時器
    Timer_B_initUpMode(TIMER_B1_BASE, &param);

    // 初始化比較模式參數（PWM輸出）
    Timer_B_initCompareModeParam param1 = {0};
    param1.compareRegister = TIMER_B_CAPTURECOMPARE_REGISTER_1;  // 使用 CCR1
    param1.compareInterruptEnable = TIMER_B_CAPTURECOMPARE_INTERRUPT_DISABLE; // 禁用比較中斷
    param1.compareOutputMode = TIMER_B_OUTPUTMODE_RESET_SET;     // PWM模式：重置/設置
    param1.compareValue = 0;                               // 初始佔空比：0%
    Timer_B_initCompareMode(TIMER_B1_BASE, &param1);
}

void initSleepTimer(uint16_t period) {
    Timer_B_clearTimerInterrupt(TIMER_B0_BASE);  // 清除定時器中斷標誌

    // 初始化 Timer B0 睡眠定時器參數
    Timer_B_initUpModeParam param = {0};
    param.clockSource = TIMER_B_CLOCKSOURCE_ACLK;          // 時鐘源：ACLK (32.768kHz)
    param.clockSourceDivider = TIMER_B_CLOCKSOURCE_DIVIDER_1;  // 時鐘分頻：1
    param.timerPeriod = period;                            // 定時器週期（由參數指定）
    param.timerInterruptEnable_TBIE = TIMER_B_TBIE_INTERRUPT_DISABLE;       // 禁用定時器溢出中斷
    param.captureCompareInterruptEnable_CCR0_CCIE = TIMER_B_CAPTURECOMPARE_INTERRUPT_ENABLE; // 啟用 CCR0 比較中斷
    param.timerClear = TIMER_B_DO_CLEAR;                   // 清除定時器計數值
    param.startTimer = true;                               // 立即啟動定時器
    Timer_B_initUpMode(TIMER_B0_BASE, &param);
}

void enable_ADC10(void) {
    // 初始化 ADC
    ADC_init(ADC_BASE,
             ADC_SAMPLEHOLDSOURCE_SC,     // 取樣保持源：軟體控制
             ADC_CLOCKSOURCE_ADCOSC,      // 時鐘源：ADC 內部振盪器
             ADC_CLOCKDIVIDER_1);         // 時鐘分頻：1

    ADC_enable(ADC_BASE);                 // 啟用 ADC

    // 配置取樣定時器
    ADC_setupSamplingTimer(ADC_BASE,
                           ADC_CYCLEHOLD_16_CYCLES,        // 取樣保持 16 個時鐘週期
                           ADC_MULTIPLESAMPLESDISABLE);    // 禁用多重採樣

    // 配置 ADC 記憶體緩衝區
    ADC_configureMemory(ADC_BASE,
                        ADC_INPUT_A3,        // 輸入通道：A3 (來自 Op-Amp 輸出)
                        ADC_VREFPOS_AVCC,    // 正參考電壓：VCC
                        ADC_VREFNEG_AVSS);   // 負參考電壓：VSS (GND)

    ADC_clearInterrupt(ADC_BASE, ADC_COMPLETED_INTERRUPT);   // 清除轉換完成中斷標誌
    ADC_enableInterrupt(ADC_BASE, ADC_COMPLETED_INTERRUPT);  // 啟用轉換完成中斷
}

void disable_ADC10(void) {
    ADC_disableConversions(ADC_BASE, 0);  // 禁用 ADC 轉換
    ADC_disable(ADC_BASE);                // 關閉 ADC（節省功耗）
}

void enable_SACOA(void) {
    // 配置 Op-Amp 腳位為周邊功能（恢復使用 P1.2, P1.3, P1.4）
    GPIO_setAsPeripheralModuleFunctionInputPin(GPIO_PORT_P1,
                                               GPIO_PIN2 | GPIO_PIN3 | GPIO_PIN4,  // P1.2, P1.3, P1.4
                                               GPIO_TERNARY_MODULE_FUNCTION);      // 第三級周邊功能

    // 初始化 SAC Op-Amp
    SAC_OA_init(SAC0_BASE, SAC_OA_POSITIVE_INPUT_SOURCE_EXTERNAL,    // 正輸入：外部信號 (P1.4)
                SAC_OA_NEGATIVE_INPUT_SOURCE_EXTERNAL);              // 負輸入：外部信號 (P1.2)

    SAC_OA_selectPowerMode(SAC0_BASE, SAC_OA_POWER_MODE_LOW_SPEED_LOW_POWER);  // 低速低功耗模式
    SAC_OA_enable(SAC0_BASE);             // 啟用 Op-Amp
    SAC_enable(SAC0_BASE);                // 啟用 SAC 模組
}

void disable_SACOA(void) {
    SAC_OA_disable(SAC0_BASE);            // 禁用 Op-Amp
    SAC_disable(SAC0_BASE);               // 禁用 SAC 模組

    // 將 Op-Amp 腳位配置為一般輸出（節省功耗）
    GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN2 | GPIO_PIN3 | GPIO_PIN4);
}

// ADC 中斷服務程式
#if defined(__TI_COMPILER_VERSION__) || defined(__IAR_SYSTEMS_ICC__)
#pragma vector=ADC_VECTOR
__interrupt void ADC_ISR(void)
#elif defined(__GNUC__)
void __attribute__ ((interrupt(ADC_VECTOR))) ADC_ISR (void)
#else
#error Compiler not supported!
#endif
{
    // 獲取當前寫保護設定
    uint8_t state = HWREG8(SYS_BASE + OFS_SYSCFG0_L);
#ifdef DFWP
    uint8_t wp = DFWP | PFWP;
#else
    uint8_t wp = PFWP;
#endif

    // 暫時禁用 FRAM 寫保護以允許數據寫入
#ifdef FRWPPW
    HWREG16(SYS_BASE + OFS_SYSCFG0) = FWPW | (state & ~wp);
#else
    HWREG8(SYS_BASE + OFS_SYSCFG0_L) &= ~wp;
#endif

    // 讀取 ADC 轉換結果並縮放（除以 2 用於低光度情況）
    ADC_Conversion_Result = (ADCMEM0 >> 1);

    // 恢復之前的寫保護設定
#ifdef FRWPPW
    HWREG16(SYS_BASE + OFS_SYSCFG0) = FWPW | state;
#else
    HWREG8(SYS_BASE + OFS_SYSCFG0_L) = state;
#endif

    // 退出低功耗模式，喚醒主程式
    __bic_SR_register_on_exit(LPM3_bits);
}

// Timer B0 中斷服務程式（睡眠定時器）
#if defined(__TI_COMPILER_VERSION__) || defined(__IAR_SYSTEMS_ICC__)
#pragma vector=TIMER0_B0_VECTOR
__interrupt void TIMER0_B0_ISR(void)
#elif defined(__GNUC__)
__attribute__((interrupt(TIMER0_B0_VECTOR))) void TIMER0_B0_ISR(void)
#endif
{
    // 退出低功耗模式，喚醒主程式繼續執行
    __bic_SR_register_on_exit(LPM3_bits);
}

#ifdef ENABLE_UART
// UART 初始化函數 - 使用基本暫存器配置
void initUART(void) {
    // 禁用 eUSCI_A0 以進行配置
    UCA0CTLW0 = UCSWRST;                    // 將 eUSCI 置於重置狀態
    
    // 配置 UART 參數 - 115200 波特率，使用預設 DCO (~1.1MHz)
    UCA0CTLW0 |= UCSSEL__SMCLK;             // 時鐘源：SMCLK (來自內部 DCO)
    
    // 使用穩定的 9600 波特率（已驗證可用且穩定）
    UCA0BR0 = 114;                          // 1.1MHz / 9600 ≈ 114.6
    UCA0BR1 = 0;           
    UCA0MCTLW = 0x0060;
    
    /* 波特率測試結果紀錄：
    ✅ 2400  - 可用（有資料但不清晰）
    ✅ 9600  - 可用且穩定（清晰文字 + ADC 資料）
    ❌ 38400 - 失敗（00）
    ❌ 115200- 失敗（00）
    
    結論：此 MSP430FR2311 最適合的波特率為 9600
    對於 ADC 資料輸出來說完全足夠使用
    */
    
    /* 2400 波特率 (已確認有效)  
    UCA0BR0 = 458 & 0xFF;                   // 1.1MHz / 2400 ≈ 458
    UCA0BR1 = (458 >> 8) & 0xFF;           
    UCA0MCTLW = 0x0050;
    */
    
    // 啟用 eUSCI_A0
    UCA0CTLW0 &= ~UCSWRST;                  // 清除重置位，啟用 UART
    
    // 短暫延遲確保初始化完成
    __delay_cycles(10000);
}
#endif  // ENABLE_UART

#ifdef ENABLE_UART
// 發送字串函數 - 簡化版本
void sendString(const char* str) {
    while(*str) {
        // 等待 UART 發送緩衝區空閒
        while(!(UCA0IFG & UCTXIFG));
        
        // 發送字符到 UART 緩衝區
        UCA0TXBUF = *str++;
        
        // 短暫延遲確保發送
        __delay_cycles(1000);
    }
}

// 發送數字函數
void sendNumber(uint16_t number) {
    char buffer[6];  // 最大 5 位數字 + null terminator
    uint8_t i = 0;
    
    // 處理 0 的特殊情況
    if(number == 0) {
        sendString("0");
        return;
    }
    
    // 將數字轉換為字串（反向）
    while(number > 0) {
        buffer[i++] = (number % 10) + '0';
        number /= 10;
    }
    
    // 反向發送字串
    while(i > 0) {
        i--;
        while(!(UCA0IFG & UCTXIFG));  // 等待發送緩衝區空閒
        UCA0TXBUF = buffer[i];
    }
}
#endif  // ENABLE_UART
