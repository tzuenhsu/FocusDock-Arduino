\# FocusDock FSM 狀態機設計文件



\## 1. 設計目的



本文件說明 FocusDock 使用有限狀態機（Finite State Machine, FSM）管理專注計時流程的設計方式。



系統透過 FC-51 紅外線感測器判斷手機是否放置於指定位置，並依據感測狀態及累積專注時間，決定系統目前所處的狀態。



FSM 的主要目的在於明確定義系統行為及狀態轉換條件，避免感測、計時與顯示邏輯彼此混雜。



\## 2. 狀態定義（State Definitions）



系統包含四種狀態。



| State | 名稱 | 說明 |

|---|---|---|

| WAITING | 等待 | 尚未開始專注計時，等待手機放置 |

| TIMING | 計時 | 手機已放置，持續累積專注時間 |

| PAUSED | 暫停 | 手機被取下，停止累積專注時間 |

| COMPLETED | 完成 | 累積專注時間達到設定目標，鎖定完成狀態 |



\### 2.1 WAITING



系統初始狀態。



當尚未偵測到手機時，保持 WAITING，累積時間為零。



當感測器確認手機已放置，轉換至 TIMING。



\### 2.2 TIMING



手機放置後，系統進入 TIMING，開始累積專注時間。



此狀態下：

\- 持續更新累積專注時間。

\- 手機持續放置時維持 TIMING。

\- 手機被取下時轉換至 PAUSED。

\- 累積時間達到目標時轉換至 COMPLETED。



\### 2.3 PAUSED



當系統處於 TIMING，而手機被取下時，進入 PAUSED。



此狀態下：

\- 停止累積專注時間。

\- 保留之前已累積的時間。

\- 中斷次數增加一次。

\- 手機重新放置後回到 TIMING。



PAUSED 期間不會持續增加中斷次數，只有從 TIMING 轉換至 PAUSED 時才增加一次。



\### 2.4 COMPLETED



當累積專注時間達到設定目標，系統進入 COMPLETED。



此狀態下：

\- 累積時間鎖定於設定目標。

\- 不再增加中斷次數。

\- 不再接受手機放置或取下事件所造成的狀態轉換。

\- 維持完成狀態，直到 MCU 重新初始化。



目前系統使用 Arduino 硬體 RESET 重新初始化。



\## 3. 狀態轉換條件（State Transitions）



\### 3.1 狀態轉換表



| 目前狀態 | 條件 | 下一個狀態 | 其他動作 |

|---|---|---|---|

| WAITING | 偵測到手機 | TIMING | 開始累積時間 |

| WAITING | 未偵測到手機 | WAITING | 維持等待 |

| TIMING | 手機持續放置且未達目標 | TIMING | 累積時間 |

| TIMING | 手機取下且未達目標 | PAUSED | 中斷次數 +1 |

| TIMING | 累積時間達到目標 | COMPLETED | 鎖定完成時間 |

| PAUSED | 偵測到手機 | TIMING | 繼續累積 |

| PAUSED | 未偵測到手機 | PAUSED | 維持暫停 |

| COMPLETED | 任意手機感測狀態 | COMPLETED | 維持完成狀態 |



\### 3.2 狀態轉換圖



```mermaid

stateDiagram-v2

&#x20;   \[\*] --> WAITING



&#x20;   WAITING --> TIMING: 手機放置



&#x20;   TIMING --> PAUSED: 手機取下

&#x20;   PAUSED --> TIMING: 手機放回



&#x20;   TIMING --> COMPLETED: 達成時間目標



&#x20;   COMPLETED --> \[\*]: MCU RESET

```



說明：



1\. 系統啟動後進入 WAITING。

2\. 偵測到手機後進入 TIMING。

3\. 手機取下時進入 PAUSED。

4\. 手機重新放置後恢復 TIMING。

5\. 累積時間達到目標後進入 COMPLETED。

6\. COMPLETED 不會因手機重新放置或取下而離開，必須重新初始化 MCU。



\## 4. 感測訊號與 Debouncing



FC-51 使用 Active Low 邏輯。



| 感測訊號 | 意義 |

|---|---|

| LOW | 偵測到物體 |

| HIGH | 未偵測到物體 |



為降低感測訊號短暫變化造成的誤判，系統使用 Debouncing 機制。



目前設定：



```cpp

const unsigned long DEBOUNCE\_TIME = 200UL;

```



主要處理流程：



1\. 讀取感測器原始訊號。

2\. 偵測原始訊號是否發生變化。

3\. 若訊號改變，記錄變化時間。

4\. 確認訊號持續穩定達 200 ms。

5\. 更新穩定感測狀態。



系統後續的 FSM 判斷使用穩定感測狀態，而不是直接使用未經處理的原始訊號。



\## 5. 專注計時設計（Timer Management）



\### 5.1 時間管理方式



系統使用 Arduino 的 millis() 取得 MCU 啟動後經過的毫秒數。



主要變數：



| 變數 | 型態 | 用途 |

|---|---|---|

| focusedTime | unsigned long | 累積專注時間 |

| lastUpdate | unsigned long | 上一次更新時間 |

| FOCUS\_GOAL | unsigned long | 專注時間目標 |



目前測試目標：



```cpp

const unsigned long FOCUS\_GOAL = 25000UL;

```



即 25 秒。



\### 5.2 累積時間計算



```cpp

unsigned long deltaTime = now - lastUpdate;



if (currentState == TIMING) {

&#x20;   focusedTime += deltaTime;

}



lastUpdate = now;

```



只有在 TIMING 狀態下才會增加專注時間。



當系統處於 WAITING、PAUSED 或 COMPLETED 時，不累積專注時間。



實際程式另有剩餘時間檢查，避免累積時間超過 FOCUS\_GOAL。



\### 5.3 非阻塞式計時



系統使用 millis() 與時間差計算管理專注時間，不使用長時間 delay() 作為計時方式。



因此主迴圈仍能持續處理感測、FSM、LED、OLED 及 Serial 等功能。



\## 6. 中斷次數統計（Interruption Counting）



系統使用：



```cpp

unsigned int interruptionCount = 0;

```



記錄專注期間手機被取下的次數。



只有在 TIMING 狀態下偵測到手機取下，並轉換至 PAUSED 時，才執行：



```cpp

interruptionCount++;

```



因此：



\- WAITING → TIMING：不增加。

\- TIMING → PAUSED：增加一次。

\- PAUSED → TIMING：不增加。

\- PAUSED → PAUSED：不增加。

\- COMPLETED：不再增加。



此設計可避免手機持續處於取下狀態時，因主迴圈反覆執行而重複計算中斷次數。



\## 7. FSM 與 LED 狀態回饋



LED 使用 Arduino Uno R3 內建 LED，依照 FSM 狀態提供視覺回饋。



| FSM State | LED 行為 | 閃爍設定 |

|---|---|---|

| WAITING | 熄滅 | OFF |

| TIMING | 持續亮起 | ON |

| PAUSED | 慢速閃爍 | 1000 ms |

| COMPLETED | 快速閃爍 | 200 ms |



LED 使用 millis() 控制閃爍間隔，不透過 delay() 阻塞主迴圈。



\## 8. FSM 與 OLED 顯示



OLED 會依照目前 FSM 狀態及計時資料顯示對應資訊。



| FSM State | OLED 顯示 |

|---|---|

| WAITING | WAITING、00:00、0% |

| TIMING | TIMING、累積時間、完成百分比 |

| PAUSED | PAUSED、保留時間、中斷次數 |

| COMPLETED | DONE、完成時間、100% |



畫面更新使用 Adafruit SSD1306 函式庫，透過 I2C 傳送資料。



目前 OLED 更新間隔為 200 ms。



\## 9. FSM 程式實作



系統使用 C++ enum 定義狀態：



```cpp

enum FocusState {

&#x20;   WAITING,

&#x20;   TIMING,

&#x20;   PAUSED,

&#x20;   COMPLETED

};



FocusState currentState = WAITING;

```



透過 switch-case 管理狀態轉換：



```cpp

void updateState(bool phonePresent) {



&#x20;   switch (currentState) {



&#x20;       case WAITING:



&#x20;           if (phonePresent) {

&#x20;               currentState = TIMING;

&#x20;           }



&#x20;           break;



&#x20;       case TIMING:



&#x20;           if (focusedTime >= FOCUS\_GOAL) {

&#x20;               currentState = COMPLETED;



&#x20;           } else if (!phonePresent) {

&#x20;               currentState = PAUSED;

&#x20;               interruptionCount++;

&#x20;           }



&#x20;           break;



&#x20;       case PAUSED:



&#x20;           if (phonePresent) {

&#x20;               currentState = TIMING;

&#x20;           }



&#x20;           break;



&#x20;       case COMPLETED:



&#x20;           // Remain completed until RESET.



&#x20;           break;

&#x20;   }

}

```



上述程式呈現目前實作的核心狀態轉換邏輯。



\## 10. 主迴圈執行順序



系統在 loop() 中依序執行：



1\. updateSensor()：讀取及更新感測狀態。

2\. isPhonePresent()：取得穩定感測結果。

3\. updateTimer()：更新專注累積時間。

4\. updateState()：執行 FSM 狀態轉換。

5\. updateLED()：更新 LED。

6\. updateSerial()：輸出除錯資訊。

7\. updateOLED()：更新 OLED 畫面。



其中計時更新先於 FSM 狀態轉換，讓當次迴圈能先結算上一段 TIMING 期間的時間，再判斷是否進入 PAUSED 或 COMPLETED。



\## 11. 測試與驗證結果



本 FSM 已完成實體整合測試。



\### 11.1 功能測試



| 測試項目 | 實測結果 |

|---|---|

| WAITING 狀態 | 通過 |

| TIMING 開始累積 | 通過 |

| PAUSED 停止累積 | 通過 |

| 手機放回後恢復計時 | 通過 |

| 中斷次數統計 | 通過 |

| 25 秒達標 | 通過 |

| COMPLETED 時間鎖定 | 通過 |

| COMPLETED 中斷次數鎖定 | 通過 |



\### 11.2 完整流程測試



測試過程包含兩次手機取下事件。



| 測試階段 | 預期及實測結果 |

|---|---|

| 開始等待 | WAITING |

| 第一次放置 | TIMING |

| 第一次取下 | PAUSED，Breaks = 1 |

| 第一次放回 | TIMING |

| 第二次取下 | PAUSED，Breaks = 2 |

| 第二次放回 | TIMING |

| 累積達 25 秒 | COMPLETED |



最終實測結果：



\- 累積專注時間：25.0 秒

\- 中斷次數：2

\- 最終狀態：COMPLETED

\- 異常：無



\### 11.3 穩定性測試



\- 手機反覆放置及取下 10 次，狀態切換正常。

\- OLED 與 Serial 顯示資訊一致。

\- RESET 後能重新初始化。

\- 持續運作 5 分鐘，未發現當機、異常發熱、斷線或重新啟動。



\## 12. 設計限制與後續改善



目前 FSM 已完成 25 秒測試模式的功能驗證，但仍有以下限制：



1\. 尚未完成正式 25 分鐘目標的長時間驗證。

2\. 感測結果依賴 FC-51 紅外線感測模組，可能受到物體表面及環境影響。

3\. 目前 RESET 需要透過 Arduino 硬體重新初始化。

4\. 系統尚未加入斷電後的專注進度保存功能。



後續可評估增加資料持久化、計時紀錄及更完善的操作介面。



\## 13. 文件狀態



本文件依據目前 FocusDock 的實際韌體、FSM 程式邏輯及實體測試紀錄撰寫。



目前 25 秒測試模式已通過功能與整合測試，正式 25 分鐘模式仍待驗證。

