\# FocusDock 軟體架構與程式設計文件



\## 1. 文件目的



本文件說明 FocusDock 韌體的程式架構、函式庫使用方式、主要變數、功能模組及程式執行流程。



內容以目前實際使用的 FocusDock.ino 為依據，說明感測訊號處理、計時管理、有限狀態機、LED 控制、OLED 顯示及 Serial 除錯等實作。



本文件亦記錄程式設計考量及 Arduino Uno R3 的記憶體限制，作為後續維護、除錯及功能擴充的技術參考。



\## 2. 開發環境與函式庫



\### 2.1 開發平台



| 項目 | 設定 |

|---|---|

| Microcontroller | Arduino Uno R3 |

| MCU | ATmega328P |

| Programming Language | C++ |

| Development Environment | Arduino IDE |

| Communication | GPIO、I2C、UART |



\### 2.2 使用的函式庫



| Library | 功能 |

|---|---|

| Wire | Arduino I2C 通訊 |

| Adafruit GFX | 通用文字及圖形繪製 |

| Adafruit SSD1306 | SSD1306 OLED 初始化、Framebuffer 管理及畫面傳輸 |



程式透過以下指令引入：



```cpp

\#include <Wire.h>

\#include <Adafruit\_GFX.h>

\#include <Adafruit\_SSD1306.h>

```



Wire 負責 I2C 通訊，Adafruit GFX 提供通用圖形繪製介面，Adafruit SSD1306 則負責 SSD1306 顯示控制及相關硬體操作。



\## 3. 程式整體架構



韌體採用功能模組化設計，將不同職責拆分為獨立函式。



主要模組如下：



| 模組 | 主要函式 | 功能 |

|---|---|---|

| Parameters | 常數定義 | 管理系統參數 |

| Sensor | updateSensor()、isPhonePresent() | 感測訊號及防彈跳 |

| Timer | updateTimer() | 累積專注時間 |

| FSM | updateState() | 管理系統狀態 |

| LED | updateLED() | 控制內建 LED |

| State Name | getStateName() | 取得狀態文字 |

| Serial | updateSerial() | 輸出除錯資訊 |

| OLED Initialization | initializeOLED() | 初始化 I2C 與 OLED |

| OLED Update | updateOLED() | 繪製及更新 OLED |

| Main | setup()、loop() | 系統初始化及主執行流程 |



各模組透過全域變數共享系統狀態及計時資料。



\## 4. 系統參數與全域變數



\### 4.1 系統參數



程式使用 const 定義固定參數，避免執行期間意外修改。



| 變數 | 型態 | 設定值 | 用途 |

|---|---|---:|---|

| SENSOR\_PIN | int | 2 | FC-51 感測輸入 |

| DEBOUNCE\_TIME | unsigned long | 200 ms | 感測防彈跳時間 |

| FOCUS\_GOAL | unsigned long | 25,000 ms | 專注時間目標 |

| SERIAL\_INTERVAL | unsigned long | 1,000 ms | Serial 更新間隔 |

| OLED\_INTERVAL | unsigned long | 200 ms | OLED 更新間隔 |

| SLOW\_BLINK\_INTERVAL | unsigned long | 1,000 ms | LED 慢速閃爍間隔 |

| FAST\_BLINK\_INTERVAL | unsigned long | 200 ms | LED 快速閃爍間隔 |

| SCREEN\_WIDTH | int | 128 | OLED 寬度 |

| SCREEN\_HEIGHT | int | 64 | OLED 高度 |

| OLED\_ADDRESS | uint8\_t | 0x3C | OLED I2C 位址 |



目前 FOCUS\_GOAL 設定為 25 秒，作為實體整合測試模式。



\### 4.2 感測器變數



| 變數 | 型態 | 用途 |

|---|---|---|

| lastRawState | int | 上一次讀取的原始訊號 |

| stableSensorState | int | 已確認穩定的感測訊號 |

| lastDebounceTime | unsigned long | 上一次原始訊號變化時間 |



這些變數共同完成感測訊號的穩定化處理。



\### 4.3 FSM 變數



```cpp

enum FocusState {

&#x20;   WAITING,

&#x20;   TIMING,

&#x20;   PAUSED,

&#x20;   COMPLETED

};



FocusState currentState = WAITING;

```



使用 enum 定義有限狀態機，讓系統狀態具有明確名稱，並透過 switch-case 管理狀態轉換。



\### 4.4 Timer 變數



| 變數 | 型態 | 用途 |

|---|---|---|

| focusedTime | unsigned long | 累積專注時間，單位為 ms |

| lastUpdate | unsigned long | 上一次計時更新時間 |

| interruptionCount | unsigned int | 手機取下的中斷次數 |



\### 4.5 LED 變數



| 變數 | 型態 | 用途 |

|---|---|---|

| lastLEDTime | unsigned long | 上次 LED 狀態切換時間 |

| ledState | bool | 目前 LED 輸出狀態 |

| previousLEDState | FocusState | 上一次 LED 所對應的 FSM 狀態 |



\### 4.6 Serial 與 OLED 變數



| 變數 | 型態 | 用途 |

|---|---|---|

| lastSerialTime | unsigned long | 上次 Serial 更新時間 |

| lastOLEDTime | unsigned long | 上次 OLED 更新時間 |

| oledReady | bool | OLED 是否成功初始化 |

| display | Adafruit\_SSD1306 | OLED 顯示物件 |



\## 5. 感測訊號處理（Sensor Processing）



\### 5.1 感測器輸入



FC-51 使用 Active Low 邏輯：



\- LOW：偵測到物體。

\- HIGH：未偵測到物體。



Arduino 使用：



```cpp

pinMode(SENSOR\_PIN, INPUT\_PULLUP);

```



將 D2 設定為輸入模式並啟用內部上拉電阻。



\### 5.2 Debouncing 實作



主要函式：



```cpp

void updateSensor(unsigned long now)

```



處理流程：



1\. 使用 digitalRead() 取得感測器原始訊號。

2\. 比較目前訊號與 lastRawState。

3\. 如果訊號發生變化，更新 lastDebounceTime。

4\. 記錄最新原始訊號。

5\. 當訊號持續穩定達到 DEBOUNCE\_TIME，更新 stableSensorState。



核心判斷：



```cpp

if (rawState != lastRawState) {

&#x20;   lastDebounceTime = now;

&#x20;   lastRawState = rawState;

}



if (now - lastDebounceTime >= DEBOUNCE\_TIME) {

&#x20;   stableSensorState = rawState;

}

```



本專案使用 200 ms 作為訊號穩定確認時間。



\### 5.3 手機放置狀態判斷



```cpp

bool isPhonePresent() {

&#x20;   return stableSensorState == LOW;

}

```



此函式將原始 HIGH／LOW 訊號轉換為布林值。



| 回傳值 | 意義 |

|---|---|

| true | 手機已放置 |

| false | 手機已取下 |



FSM 不直接讀取感測器原始訊號，而是使用經過 Debouncing 處理的穩定狀態。



\## 6. 專注計時管理（Timer Management）



\### 6.1 使用 millis()



本專案使用 Arduino millis() 取得系統啟動後經過的毫秒數。



不使用 delay() 作為主要計時方式，避免阻塞主迴圈。



\### 6.2 時間差計算



主要函式：



```cpp

void updateTimer(unsigned long now)

```



首先計算距離上一次更新經過的時間：



```cpp

unsigned long deltaTime = now - lastUpdate;

```



其中：



\- now：目前系統時間。

\- lastUpdate：上次更新時間。

\- deltaTime：兩次更新之間經過的時間。



只有在 TIMING 狀態下才會累積：



```cpp

if (currentState == TIMING) {

&#x20;   unsigned long remaining =

&#x20;       FOCUS\_GOAL - focusedTime;



&#x20;   if (deltaTime >= remaining) {

&#x20;       focusedTime = FOCUS\_GOAL;

&#x20;   } else {

&#x20;       focusedTime += deltaTime;

&#x20;   }

}

```



此處使用 remaining 限制累積時間，避免超過設定目標。



最後更新時間基準：



```cpp

lastUpdate = now;

```



\### 6.3 暫停計時的原理



當 FSM 進入 PAUSED 時，updateTimer() 不再增加 focusedTime，但仍持續更新 lastUpdate。



因此暫停期間經過的時間不會被累積到專注時間中。



當手機重新放置並回到 TIMING，系統會從原本的累積時間繼續計算，而不是重新從零開始。



\### 6.4 達標鎖定



當 focusedTime 達到 FOCUS\_GOAL 時，程式將其限制為目標值。



之後 FSM 會轉換至 COMPLETED，不再繼續累積時間。



\## 7. 有限狀態機實作（FSM Implementation）



\### 7.1 狀態定義



系統使用四種狀態：



| State | 說明 |

|---|---|

| WAITING | 等待手機放置 |

| TIMING | 累積專注時間 |

| PAUSED | 手機取下，暫停計時 |

| COMPLETED | 達成專注時間目標 |



\### 7.2 狀態轉換實作



主要函式：



```cpp

void updateState(bool phonePresent)

```



使用 switch-case 根據 currentState 執行對應邏輯。



主要轉換條件：



| 目前狀態 | 判斷條件 | 下一個狀態 |

|---|---|---|

| WAITING | phonePresent = true | TIMING |

| TIMING | focusedTime >= FOCUS\_GOAL | COMPLETED |

| TIMING | phonePresent = false | PAUSED |

| PAUSED | phonePresent = true | TIMING |

| COMPLETED | 任意感測狀態 | COMPLETED |



TIMING 狀態下優先判斷是否達成時間目標，再判斷手機是否取下。



\### 7.3 中斷次數統計



當系統從 TIMING 轉換至 PAUSED 時：



```cpp

interruptionCount++;

```



因此只有一次有效的計時中斷事件才會增加一次。



PAUSED 期間不會重複增加中斷次數。



\## 8. LED 控制（LED Control）



主要函式：



```cpp

void updateLED(unsigned long now)

```



使用 millis() 控制 LED 閃爍，不使用 delay()。



\### 8.1 狀態切換初始化



```cpp

if (currentState != previousLEDState) {



&#x20;   previousLEDState = currentState;



&#x20;   lastLEDTime = now;



&#x20;   ledState = (currentState != WAITING);

}

```



當 FSM 狀態改變時：



1\. 更新 previousLEDState。

2\. 重新設定閃爍時間基準。

3\. 根據新狀態初始化 LED 輸出。



\### 8.2 四種 LED 行為



| FSM State | LED 行為 | 控制方式 |

|---|---|---|

| WAITING | 熄滅 | ledState = false |

| TIMING | 持續亮起 | ledState = true |

| PAUSED | 慢速閃爍 | 每 1,000 ms 反轉 |

| COMPLETED | 快速閃爍 | 每 200 ms 反轉 |



最後透過 digitalWrite() 輸出至 Arduino 內建 LED。



\## 9. 狀態名稱轉換（State Name）



主要函式：



```cpp

const \_\_FlashStringHelper\* getStateName()

```



此函式根據 currentState 回傳對應的 Flash 字串：



\- WAITING

\- TIMING

\- PAUSED

\- COMPLETED



使用 Arduino 的 F() 巨集儲存固定字串，以減少 SRAM 使用。



此回傳型態可配合 Serial 與 Adafruit GFX 的 Print 介面輸出文字。



\## 10. Serial 除錯功能（Serial Debugging）



主要函式：



```cpp

void updateSerial(unsigned long now)

```



使用 Serial.begin(115200) 初始化序列通訊。



透過時間差判斷，每隔 1,000 ms 輸出一次系統資訊。



輸出項目：



| 欄位 | 內容 |

|---|---|

| State | 目前 FSM 狀態 |

| Phone | 手機是否放置 |

| Time | 累積專注時間，單位為秒 |

| Interruptions | 中斷次數 |



時間輸出使用：



```cpp

Serial.print(

&#x20;   focusedTime / 1000.0,

&#x20;   1

);

```



將毫秒轉換成秒，並以一位小數顯示。



此功能主要用於觀察系統執行狀態及除錯。



\## 11. OLED 初始化（OLED Initialization）



\### 11.1 OLED 物件



使用 Adafruit\_SSD1306 建立顯示物件：



```cpp

Adafruit\_SSD1306 display(

&#x20;   SCREEN\_WIDTH,

&#x20;   SCREEN\_HEIGHT,

&#x20;   \&Wire,

&#x20;   -1

);

```



參數：



\- SCREEN\_WIDTH：128。

\- SCREEN\_HEIGHT：64。

\- \&Wire：使用 Arduino Wire I2C 物件。

\- -1：不使用獨立 Reset GPIO。



\### 11.2 初始化流程



主要函式：



```cpp

void initializeOLED()

```



主要步驟：



1\. 使用 Wire.begin() 初始化 I2C。

2\. 對 OLED 位址 0x3C 執行位址確認。

3\. 使用 Wire.endTransmission() 檢查傳輸結果。

4\. 使用 display.begin() 初始化 SSD1306。

5\. 確認 oledReady。

6\. 清除 Framebuffer。

7\. 設定文字顏色及換行模式。



初始化成功後，oledReady 設為 true。



若位址檢查或 OLED 初始化失敗，函式會輸出錯誤訊息並離開，不繼續執行 OLED 顯示設定。



\### 11.3 OLED 初始化失敗處理



OLED 更新函式會先檢查 oledReady。



如果初始化失敗，updateOLED() 會直接 return，避免繼續操作未成功初始化的顯示模組。



核心感測、計時、FSM、LED 及 Serial 功能仍可繼續執行。



\## 12. OLED 顯示實作（OLED Display）



\### 12.1 OLED 更新頻率



主要函式：



```cpp

void updateOLED(unsigned long now)

```



使用 OLED\_INTERVAL = 200 ms 控制更新頻率。



```cpp

if (now - lastOLEDTime < OLED\_INTERVAL) {

&#x20;   return;

}



lastOLEDTime = now;

```



如此可避免每次 loop() 都進行完整 OLED 畫面傳輸。



\### 12.2 時間格式轉換



原始 focusedTime 使用毫秒表示。



程式將其轉換為分鐘及秒數：



```cpp

unsigned long totalSeconds =

&#x20;   focusedTime / 1000UL;



unsigned int minutes =

&#x20;   totalSeconds / 60UL;



unsigned int seconds =

&#x20;   totalSeconds % 60UL;

```



OLED 使用 MM:SS 格式顯示。



若分鐘或秒數不足兩位，會在前方補零。



例如：



| 累積時間 | OLED 顯示 |

|---|---|

| 5 秒 | 00:05 |

| 65 秒 | 01:05 |

| 932 秒 | 15:32 |



\### 12.3 完成百分比計算



```cpp

unsigned int progressPercent =

&#x20;   focusedTime \* 100UL / FOCUS\_GOAL;

```



以目前累積時間除以目標時間，計算完成百分比。



\### 12.4 進度條寬度



```cpp

unsigned int barWidth =

&#x20;   focusedTime \* 124UL / FOCUS\_GOAL;

```



由於進度條外框寬度為 128 Pixels，左右各保留 2 Pixels，因此內部最大寬度為 124 Pixels。



\### 12.5 畫面繪製流程



OLED 更新依序執行：



1\. display.clearDisplay()：清除 Framebuffer。

2\. setTextSize()：設定文字大小。

3\. setCursor()：設定文字繪製位置。

4\. print()：繪製系統名稱及 FSM 狀態。

5\. drawFastHLine()：繪製標題分隔線。

6\. print()：繪製累積時間。

7\. print()：繪製中斷次數。

8\. print()：繪製完成百分比。

9\. drawRect()：繪製進度條外框。

10\. fillRect()：繪製進度條內容。

11\. display.display()：將完整 Framebuffer 傳送至 OLED。



\### 12.6 Framebuffer 與 I2C



OLED 解析度為 128 × 64，使用單色顯示。



因此完整 Framebuffer 需要：



128 × 64 ÷ 8 = 1,024 Bytes。



文字及圖形操作先修改 Arduino SRAM 中的 Framebuffer，最後才透過 I2C 傳送至 OLED。



display.display() 本身會進行同步資料傳輸，因此 OLED 更新雖然使用 millis() 控制頻率，並不代表整個顯示操作完全非阻塞。



\## 13. setup() 初始化流程



setup() 只在 MCU 啟動或 RESET 後執行一次。



主要工作：



1\. 將 D2 設定為 INPUT\_PULLUP。

2\. 將內建 LED 設定為 OUTPUT。

3\. 初始化 LED 為熄滅。

4\. 使用 Serial.begin(115200) 初始化 Serial。

5\. 呼叫 initializeOLED() 初始化顯示模組。

6\. 初始化感測器原始狀態及穩定狀態。

7\. 初始化 Debouncing 時間基準。

8\. 初始化 Timer、LED、Serial 及 OLED 更新時間基準。

9\. 輸出 System ready 訊息。



感測器初始化時，lastRawState 會讀取目前實際訊號，而 stableSensorState 初始設定為 HIGH。



若啟動時手機已經放置，後續會透過正常的 Debouncing 流程確認 LOW 狀態。



\## 14. loop() 主執行流程



主迴圈負責持續執行各個功能模組。



目前程式順序：



```cpp

void loop() {



&#x20;   unsigned long now = millis();



&#x20;   updateSensor(now);



&#x20;   bool phonePresent = isPhonePresent();



&#x20;   updateTimer(now);



&#x20;   updateState(phonePresent);



&#x20;   updateLED(now);



&#x20;   updateSerial(now);



&#x20;   updateOLED(now);

}

```



\### 14.1 執行順序說明



| 順序 | 函式 | 工作內容 |

|---:|---|---|

| 1 | updateSensor() | 更新原始及穩定感測訊號 |

| 2 | isPhonePresent() | 取得手機放置狀態 |

| 3 | updateTimer() | 計算經過時間並更新專注時間 |

| 4 | updateState() | 執行 FSM 狀態轉換 |

| 5 | updateLED() | 更新 LED |

| 6 | updateSerial() | 定期輸出 Serial 資訊 |

| 7 | updateOLED() | 定期更新 OLED |



\### 14.2 計時與 FSM 的執行順序



updateTimer() 在 updateState() 之前執行。



因此，當 TIMING 狀態下手機被取下時，程式會先結算上一個時間基準至目前的時間差，再由 FSM 轉換至 PAUSED。



同樣地，當累積時間達到 FOCUS\_GOAL 時，updateTimer() 會先將時間限制在目標值，接著 updateState() 才轉換至 COMPLETED。



此順序可確保時間結算與狀態轉換一致。



\## 15. 記憶體管理（Memory Management）



\### 15.1 Arduino Uno R3 記憶體限制



| 記憶體 | 容量 |

|---|---:|

| Flash | 32 KB |

| SRAM | 2 KB |

| EEPROM | 1 KB |



\### 15.2 實際編譯結果



Arduino IDE 實測：



| 項目 | 使用量 |

|---|---:|

| Flash | 18,476 Bytes |

| Flash 使用率 | 57% |

| Global Variables | 589 Bytes |

| Global Variables 使用率 | 28% |

| IDE 顯示剩餘動態記憶體 | 1,459 Bytes |



\### 15.3 OLED Framebuffer



SSD1306 的 128 × 64 單色畫面需要 1,024 Bytes Framebuffer。



Adafruit SSD1306 函式庫在 display.begin() 執行時動態配置 Framebuffer。



因此，IDE 顯示的 589 Bytes Global Variables 不包含這 1,024 Bytes。



將兩者合併估算：



589 + 1,024 = 1,613 Bytes。



在 2,048 Bytes SRAM 中，初步剩餘：



2,048 - 1,613 = 435 Bytes。



這個數值尚未扣除 Heap 管理資訊、Stack 及其他執行期開銷，不能直接視為實際可用 SRAM。



\### 15.4 F() 巨集



固定字串使用 F() 巨集，例如：



```cpp

Serial.println(F("System ready"));

```



以及：



```cpp

display.print(F("FocusDock"));

```



目的是讓相容的 Arduino Print 介面直接讀取 Flash 中的固定字串，減少 SRAM 的使用。



\## 16. 系統設計考量



\### 16.1 模組化



將感測、計時、FSM、LED、OLED 及 Serial 分成獨立函式，使各功能較容易維護及測試。



\### 16.2 非阻塞式時間管理



使用 millis() 控制計時、LED 閃爍及 OLED 更新，避免使用長時間 delay() 阻塞主迴圈。



\### 16.3 顯示更新頻率控制



OLED 與 Serial 各自使用時間間隔控制，避免每次 loop() 都執行完整輸出。



\### 16.4 OLED 容錯



透過 oledReady 判斷 OLED 是否成功初始化，避免顯示模組初始化失敗時持續執行顯示操作。



\### 16.5 記憶體使用



使用 F() 巨集減少固定字串的 SRAM 使用量，但由於 Uno R3 的 SRAM 容量有限，仍需要注意動態記憶體配置及執行期間的 Stack 使用量。



\## 17. 實測驗證結果



本韌體已完成以下實體測試：



| 測試項目 | 結果 |

|---|---|

| Arduino 編譯與燒錄 | 通過 |

| FC-51 感測 | 通過 |

| Debouncing | 通過 |

| FSM 四種狀態 | 通過 |

| 專注時間累積 | 通過 |

| 暫停與恢復 | 通過 |

| 中斷次數統計 | 通過 |

| 25 秒達標及鎖定 | 通過 |

| LED 四態控制 | 通過 |

| OLED 顯示及進度條 | 通過 |

| Serial 資訊輸出 | 通過 |

| OLED 與感測整合 | 通過 |

| RESET 重新初始化 | 通過 |

| 持續運作 5 分鐘 | 通過 |



目前實際測試目標為 25 秒，正式 25 分鐘模式尚未完成長時間驗證。



\## 18. 已知限制與後續改善



1\. Arduino Uno R3 SRAM 容量有限，需要進一步確認執行期間的 Heap 與 Stack 餘裕。

2\. OLED 顯示使用同步 I2C 傳輸，更新期間仍會占用 MCU 執行時間。

3\. 目前 OLED 百分比文字使用固定起始座標，尚未實作依字串寬度動態靠右對齊。

4\. 尚未完成正式 25 分鐘計時目標的長時間測試。

5\. 尚未加入斷電後資料保存及專注歷史紀錄。



後續可依實際需求進行記憶體最佳化、顯示更新效率改善及資料保存功能擴充。



\## 19. 文件狀態



本文件以目前實際使用的 FocusDock.ino 為依據，記錄已實作的函式、變數、執行流程及技術設定。



文件中所列測試結果均以已完成的實體測試紀錄為基礎。尚未完成的功能及驗證項目不視為已實作或通過。

