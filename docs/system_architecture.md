\# FocusDock 系統架構設計文件



\## 1. 文件目的



本文件說明 FocusDock 的硬體架構、軟體模組分工、資料流及系統執行流程，作為專案開發、維護及後續功能擴充的技術參考。



\## 2. 系統概述



FocusDock 是一套以 Arduino Uno R3 為核心的嵌入式專注計時系統。



系統透過 FC-51 紅外線感測模組偵測手機是否放置於指定位置，並依據感測結果控制專注時間的開始、暫停及恢復。



同時使用 Arduino 內建 LED 提供狀態回饋，並透過 SSD1306 OLED 顯示目前狀態、累積時間、中斷次數及完成進度。



系統採用模組化程式設計，將感測、計時、狀態管理、顯示及除錯功能分開處理。



\## 3. 硬體架構（Hardware Architecture）



\### 3.1 硬體組成



| 元件 | 型號 | 功能 |

|---|---|---|

| 主控制器 | Arduino Uno R3 | 執行系統邏輯及控制周邊 |

| 紅外線感測器 | FC-51 | 偵測手機放置狀態 |

| 顯示模組 | SSD1306 OLED | 顯示計時與系統資訊 |

| 電源與連接 | USB、麵包板及杜邦線 | 供電及模組連接 |



\### 3.2 腳位配置



| Arduino 腳位 | 連接對象 | 功能 |

|---|---|---|

| D2 | FC-51 OUT | 感測訊號輸入 |

| A4 | OLED SDA | I2C 資料線 |

| A5 | OLED SCL | I2C 時脈線 |

| 5V | 模組電源 | 提供電源 |

| GND | 模組接地 | 共地 |

| LED\_BUILTIN | Arduino 內建 LED | 狀態回饋 |



OLED 的 I2C 位址為 0x3C。



\### 3.3 感測器特性



FC-51 使用 Active Low 訊號邏輯：



\- LOW：偵測到物體。

\- HIGH：未偵測到物體。



目前實測的手機穩定感測距離約為 3～5 cm。



由於紅外線感測結果可能受到物體表面反射特性及環境影響，因此系統透過 Debouncing 機制確認訊號穩定性。



\## 4. 軟體架構（Software Architecture）



系統主要分為以下功能模組。



\### 4.1 Sensor Module



主要函式：



\- updateSensor()

\- isPhonePresent()



負責讀取 FC-51 的數位訊號，並透過 Debouncing 確認感測狀態。



目前 Debouncing 時間設定為 200 ms。



\### 4.2 Timer Module



主要函式：



\- updateTimer()



使用 millis() 計算系統經過時間，並根據目前 FSM 狀態決定是否累積專注時間。



採用非阻塞式計時，不使用 delay() 作為主要計時機制。



\### 4.3 FSM Module



主要函式：



\- updateState()



管理四種系統狀態：



1\. WAITING

2\. TIMING

3\. PAUSED

4\. COMPLETED



依據手機感測結果及專注時間進行狀態轉換。



\### 4.4 LED Module



主要函式：



\- updateLED()



使用 Arduino 內建 LED 表示目前系統狀態：



| 狀態 | LED 行為 |

|---|---|

| WAITING | 熄滅 |

| TIMING | 持續亮起 |

| PAUSED | 慢速閃爍 |

| COMPLETED | 快速閃爍 |



\### 4.5 OLED Module



主要函式：



\- initializeOLED()

\- updateOLED()



使用 Adafruit SSD1306 與 Adafruit GFX 函式庫控制 OLED。



顯示資訊包含：



\- 系統名稱

\- FSM 狀態

\- 累積專注時間

\- 中斷次數

\- 完成百分比

\- 專注進度條



OLED 使用 I2C 通訊，位址為 0x3C，畫面更新間隔設定為 200 ms。



\### 4.6 Serial Module



主要函式：



\- updateSerial()



透過 USB Serial 輸出目前系統狀態、手機感測結果、累積時間及中斷次數，供開發與除錯使用。



Serial Baud Rate 設定為 115200。



\## 5. 系統資料流（Data Flow）



系統的主要資料流如下：



FC-51 感測訊號

→ Sensor Module

→ Debouncing

→ 手機放置狀態

→ FSM Module

→ Timer Module

→ LED Module / OLED Module / Serial Module



其中：



1\. Sensor Module 負責提供穩定的手機感測狀態。

2\. FSM Module 根據感測結果及累積時間決定系統狀態。

3\. Timer Module 根據目前狀態更新專注時間。

4\. LED Module 依照 FSM 狀態控制內建 LED。

5\. OLED Module 將系統資訊轉換為顯示畫面。

6\. Serial Module 輸出系統資訊供除錯使用。



\## 6. 主程式執行流程



系統啟動時，setup() 負責初始化 GPIO、Serial、I2C 及 OLED，並設定感測與計時相關變數。



之後由 loop() 持續執行：



1\. updateSensor()：讀取並確認感測狀態。

2\. isPhonePresent()：取得目前手機放置狀態。

3\. updateTimer()：更新專注累積時間。

4\. updateState()：執行 FSM 狀態管理。

5\. updateLED()：更新 LED 狀態。

6\. updateSerial()：輸出除錯資訊。

7\. updateOLED()：依照更新間隔刷新 OLED。



OLED 與 Serial 採用各自的更新間隔控制，避免每次 loop() 都進行完整輸出。



\## 7. 通訊介面



| 通訊方式 | 連接對象 | 用途 |

|---|---|---|

| GPIO | Arduino 與 FC-51 | 感測訊號 |

| I2C | Arduino 與 OLED | 顯示資料傳輸 |

| UART | Arduino 與電腦 | Serial Monitor 除錯 |



\## 8. 設計考量



\### 8.1 模組化設計



將感測、計時、狀態管理及顯示功能分離，降低模組之間的相互依賴，方便後續維護及擴充。



\### 8.2 非阻塞式執行



使用 millis() 管理計

