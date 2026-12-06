\# FocusDock



\*\*Arduino-based Smart Focus Timer\*\*



\## 1. 專案簡介（Project Overview）



FocusDock 是一套以 Arduino Uno R3 為核心的實體專注計時系統。



系統透過 FC-51 紅外線感測模組偵測手機是否放置於指定位置，並依據手機的放置與取下狀態，自動控制專注時間的累積、暫停及恢復。



同時整合 SSD1306 OLED 顯示模組與 Arduino 內建 LED，提供即時的時間、系統狀態及專注進度回饋。



本專案著重於嵌入式系統的基本設計與實作，包括 GPIO、I2C、UART、Debouncing、Finite State Machine（FSM）、非阻塞式計時及硬體整合。



\## 2. 核心功能（Key Features）



\- \*\*自動感測：\*\* 使用 FC-51 紅外線感測模組偵測手機放置狀態。

\- \*\*防彈跳處理：\*\* 使用 Debouncing 機制，降低感測訊號不穩定造成的誤判。

\- \*\*狀態管理：\*\* 使用 FSM 管理等待、計時、暫停及完成四種狀態。

\- \*\*累積計時：\*\* 手機取下時暫停計時，重新放置後繼續累積。

\- \*\*中斷統計：\*\* 記錄專注期間手機被取下的次數。

\- \*\*OLED 顯示：\*\* 顯示專注時間、系統狀態、中斷次數及完成百分比。

\- \*\*LED 狀態回饋：\*\* 透過不同閃爍模式表示目前系統狀態。

\- \*\*RESET：\*\* 重新初始化系統及計時資料。



\## 3. 硬體設備（Hardware Components）



| 元件 | 型號／規格 | 用途 |

|---|---|---|

| Microcontroller | Arduino Uno R3 | 主控制器 |

| Infrared Sensor | FC-51 | 手機放置狀態感測 |

| OLED Display | SSD1306, 0.96 inch, 128 × 64 | 顯示系統資訊 |

| Breadboard | Standard Breadboard | 電路連接 |

| Jumper Wires | Male-to-Male / Male-to-Female | 硬體接線 |

| USB Cable | USB Data Cable | 供電及程式燒錄 |



\## 4. 系統架構（System Architecture）



系統以 Arduino Uno R3 作為中央控制器，整合感測輸入、計時與狀態管理，以及顯示輸出。



主要功能模組：



\- Sensor Module：讀取 FC-51 感測訊號。

\- Debouncing Module：確認感測狀態的穩定性。

\- Timer Module：管理累積專注時間。

\- FSM Module：控制系統狀態轉換。

\- LED Module：提供狀態燈號回饋。

\- OLED Module：顯示專注時間及系統資訊。

\- Serial Module：輸出系統狀態與除錯資訊。



\## 5. 軟體技術（Software Technologies）



| 技術 | 應用 |

|---|---|

| C/C++ | Arduino 韌體開發 |

| GPIO | FC-51 感測及 LED 控制 |

| I2C | Arduino 與 SSD1306 OLED 通訊 |

| UART | Serial Monitor 除錯 |

| Debouncing | 感測訊號穩定化 |

| FSM | 系統狀態管理 |

| millis() | 非阻塞式時間管理 |

| Framebuffer | OLED 畫面緩衝與繪圖 |



使用的主要函式庫：



\- Wire

\- Adafruit GFX Library

\- Adafruit SSD1306



\## 6. 系統狀態（Finite State Machine）



系統包含四種主要狀態：



| State | 說明 | LED 表現 |

|---|---|---|

| WAITING | 等待手機放置 | 熄滅 |

| TIMING | 正在累積專注時間 | 持續亮起 |

| PAUSED | 手機取下，暫停計時 | 慢速閃爍 |

| COMPLETED | 達成專注目標 | 快速閃爍 |



系統透過手機感測結果與累積時間決定狀態轉換。達成目標後進入 COMPLETED，並維持完成狀態直到 RESET。



\## 7. 測試與驗證（Testing \& Validation）



本專案已完成實體硬體整合與基本功能測試。



\### Functional Testing



\- FC-51 感測及訊號切換。

\- 手機放置、取下與重新放置。

\- 專注時間累積、暫停與恢復。

\- 中斷次數統計。

\- 25 秒測試目標及完成鎖定。

\- LED 四種狀態回饋。

\- OLED 顯示與 Serial Monitor 資訊一致性。

\- RESET 重新初始化。



\### Integration \& Stability Testing



| 測試項目 | 結果 |

|---|---|

| Arduino 程式編譯與燒錄 | 通過 |

| OLED 顯示整合 | 通過 |

| FSM 完整流程 | 通過 |

| 手機反覆放置、取下 10 次 | 通過 |

| OLED 持續更新 2 分鐘 | 通過 |

| RESET 重新初始化 | 通過 |

| 持續運作 5 分鐘 | 通過 |



\### Test Configuration



目前實際驗證的專注目標為 25 秒，正式 25 分鐘版本尚未完成長時間驗證。



\## 8. 記憶體使用量（Memory Usage）



Arduino Uno R3 實測編譯資訊：



| 資源 | 使用量 |

|---|---:|

| Flash | 18,476 Bytes |

| Flash 使用率 | 57% |

| Global Variables | 589 Bytes |

| SRAM 總容量 | 2,048 Bytes |

| OLED Framebuffer | 1,024 Bytes |



OLED Framebuffer 使用動態記憶體配置，因此 Arduino IDE 顯示的 Global Variables 不包含這 1,024 Bytes。



目前尚未實際量測執行期間的 Stack 與 Heap 餘裕。



\## 9. 已知限制（Limitations）



\- 目前使用 FC-51 紅外線感測，尚未支援多種物體辨識。

\- 感測距離與穩定性會受到物體表面及環境影響。

\- OLED 模組的長期 5V 供電及 I2C 邏輯電壓相容性尚未取得完整規格證明。

\- Arduino Uno R3 的 SRAM 容量有限，需要注意 OLED Framebuffer 及其他執行期記憶體使用量。

\- 目前已驗證 25 秒測試模式，尚未完成正式 25 分鐘長時間測試。



\## 10. 未來改善方向（Future Improvements）



\- 完成正式 25 分鐘專注計時測試。

\- 優化 SRAM 使用量及 OLED 更新效率。

\- 改善感測器穩定性及感測距離。

\- 完善系統操作介面及顯示資訊。

\- 評估增加資料儲存與歷史紀錄功能。



\## 11. 專案狀態（Project Status）



\*\*Hardware Integration:\*\* Completed



\*\*Core Firmware:\*\* Completed



\*\*OLED Integration:\*\* Completed



\*\*Functional Testing:\*\* Passed



\*\*Stability Testing:\*\* Passed



\*\*Documentation:\*\* In Progress



\---



\*FocusDock — An embedded system project for physical focus-time tracking.\*


## 實體作品展示

### 完整硬體
![FocusDock 完整系統](images/hardware_overview.jpg)

### 硬體接線
![FocusDock 硬體接線](images/hardware_wiring.jpg)

### 感測操作示意
以下照片以手掌代替手機，展示物體靠近 FC-51 感測器時的操作情境。
![FC-51 感測操作示意](images/actual_usage_hand_demo.jpg)

### OLED 四種狀態
| WAITING | TIMING |
|---|---|
| ![WAITING](images/oled_waiting.jpg) | ![TIMING](images/oled_timing.jpg) |

| PAUSED | COMPLETED |
|---|---|
| ![PAUSED](images/oled_paused.jpg) | ![COMPLETED](images/oled_completed.jpg) |
