
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==================================================
// 1. PARAMETERS
// ==================================================

const int SENSOR_PIN = 2;

const unsigned long DEBOUNCE_TIME = 200UL;

// Test mode: 25 seconds
const unsigned long FOCUS_GOAL = 25000UL;

const unsigned long SERIAL_INTERVAL = 1000UL;
const unsigned long OLED_INTERVAL = 200UL;

const unsigned long SLOW_BLINK_INTERVAL = 1000UL;
const unsigned long FAST_BLINK_INTERVAL = 200UL;


// ==================================================
// 2. OLED CONFIGURATION
// ==================================================

const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;

const uint8_t OLED_ADDRESS = 0x3C;

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    -1
);

bool oledReady = false;


// ==================================================
// 3. SENSOR VARIABLES
// ==================================================

int lastRawState = HIGH;
int stableSensorState = HIGH;

unsigned long lastDebounceTime = 0;


// ==================================================
// 4. FSM
// ==================================================

enum FocusState {
    WAITING,
    TIMING,
    PAUSED,
    COMPLETED
};

FocusState currentState = WAITING;


// ==================================================
// 5. TIMER VARIABLES
// ==================================================

unsigned long focusedTime = 0;
unsigned long lastUpdate = 0;

unsigned int interruptionCount = 0;


// ==================================================
// 6. LED VARIABLES
// ==================================================

unsigned long lastLEDTime = 0;

bool ledState = false;

FocusState previousLEDState = WAITING;


// ==================================================
// 7. SERIAL / OLED UPDATE VARIABLES
// ==================================================

unsigned long lastSerialTime = 0;
unsigned long lastOLEDTime = 0;


// ==================================================
// 8. SENSOR FUNCTIONS
// ==================================================

void updateSensor(unsigned long now) {

    int rawState = digitalRead(SENSOR_PIN);

    if (rawState != lastRawState) {

        lastDebounceTime = now;
        lastRawState = rawState;
    }

    if (now - lastDebounceTime >= DEBOUNCE_TIME) {

        stableSensorState = rawState;
    }
}


bool isPhonePresent() {

    return stableSensorState == LOW;
}


// ==================================================
// 9. TIMER FUNCTION
// ==================================================

void updateTimer(unsigned long now) {

    unsigned long deltaTime = now - lastUpdate;

    if (currentState == TIMING) {

        unsigned long remaining =
            FOCUS_GOAL - focusedTime;

        if (deltaTime >= remaining) {

            focusedTime = FOCUS_GOAL;

        } else {

            focusedTime += deltaTime;
        }
    }

    lastUpdate = now;
}


// ==================================================
// 10. FSM FUNCTION
// ==================================================

void updateState(bool phonePresent) {

    switch (currentState) {

        case WAITING:

            if (phonePresent) {

                currentState = TIMING;
            }

            break;


        case TIMING:

            if (focusedTime >= FOCUS_GOAL) {

                currentState = COMPLETED;

            } else if (!phonePresent) {

                currentState = PAUSED;

                interruptionCount++;
            }

            break;


        case PAUSED:

            if (phonePresent) {

                currentState = TIMING;
            }

            break;


        case COMPLETED:

            // Remain completed until RESET.

            break;
    }
}


// ==================================================
// 11. LED FUNCTION
// ==================================================

void updateLED(unsigned long now) {

    if (currentState != previousLEDState) {

        previousLEDState = currentState;

        lastLEDTime = now;

        ledState = (currentState != WAITING);
    }


    switch (currentState) {

        case WAITING:

            ledState = false;

            break;


        case TIMING:

            ledState = true;

            break;


        case PAUSED:

            if (now - lastLEDTime >= SLOW_BLINK_INTERVAL) {

                lastLEDTime = now;

                ledState = !ledState;
            }

            break;


        case COMPLETED:

            if (now - lastLEDTime >= FAST_BLINK_INTERVAL) {

                lastLEDTime = now;

                ledState = !ledState;
            }

            break;
    }


    digitalWrite(
        LED_BUILTIN,
        ledState ? HIGH : LOW
    );
}


// ==================================================
// 12. STATE NAME
// ==================================================

const __FlashStringHelper* getStateName() {

    switch (currentState) {

        case WAITING:
            return F("WAITING");

        case TIMING:
            return F("TIMING");

        case PAUSED:
            return F("PAUSED");

        case COMPLETED:
            return F("COMPLETED");

        default:
            return F("UNKNOWN");
    }
}


// ==================================================
// 13. SERIAL FUNCTION
// ==================================================

void updateSerial(unsigned long now) {

    if (now - lastSerialTime >= SERIAL_INTERVAL) {

        lastSerialTime = now;

        Serial.print(F("State: "));
        Serial.print(getStateName());

        Serial.print(F(" | Phone: "));

        Serial.print(
            isPhonePresent()
            ? F("PRESENT")
            : F("ABSENT")
        );

        Serial.print(F(" | Time: "));

        Serial.print(
            focusedTime / 1000.0,
            1
        );

        Serial.print(F(" s"));

        Serial.print(F(" | Interruptions: "));

        Serial.println(interruptionCount);
    }
}


// ==================================================
// 14. OLED INITIALIZATION
// ==================================================

void initializeOLED() {

    Wire.begin();

    // Check I2C device address.

    Wire.beginTransmission(OLED_ADDRESS);

    uint8_t result = Wire.endTransmission();

    if (result != 0) {

        Serial.print(F("OLED I2C Error: "));
        Serial.println(result);

        return;
    }


    // Initialize SSD1306.

    oledReady = display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS
    );


    if (!oledReady) {

        Serial.println(F("OLED initialization failed"));

        return;
    }


    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);

    display.setTextWrap(false);

    Serial.println(F("OLED initialized"));
}


// ==================================================
// 15. OLED UPDATE FUNCTION
// ==================================================

void updateOLED(unsigned long now) {

    if (!oledReady) {

        return;
    }


    // Control OLED refresh interval.

    if (now - lastOLEDTime < OLED_INTERVAL) {

        return;
    }

    lastOLEDTime = now;


    // Convert milliseconds into MM:SS.

    unsigned long totalSeconds =
        focusedTime / 1000UL;

    unsigned int minutes =
        totalSeconds / 60UL;

    unsigned int seconds =
        totalSeconds % 60UL;


    // Calculate progress.

    unsigned int progressPercent =
        focusedTime * 100UL / FOCUS_GOAL;

    unsigned int barWidth =
        focusedTime * 124UL / FOCUS_GOAL;


    // Clear framebuffer.

    display.clearDisplay();


    // ---------- HEADER ----------

    display.setTextSize(1);

    display.setCursor(0, 0);

    display.print(F("FocusDock"));


    if (currentState == COMPLETED) {

        display.setCursor(104, 0); //128-4*6

        display.print(F("DONE"));

    } else if (currentState == WAITING) {

        display.setCursor(86, 0);//128-7*6

        display.print(F("WAITING"));

    } else {

        display.setCursor(92, 0);//128-6*6

        display.print(getStateName());
    }


    display.drawFastHLine(
        0, 10, 128,
        SSD1306_WHITE
    );


    // ---------- FOCUS TIME ----------

    display.setTextSize(3);

    display.setCursor(19, 15);


    if (minutes < 10) {

        display.print('0');
    }

    display.print(minutes);

    display.print(':');


    if (seconds < 10) {

        display.print('0');
    }

    display.print(seconds);


    // ---------- INTERRUPTION COUNT ----------

    display.setTextSize(1);

    display.setCursor(0, 43);

    display.print(F("Breaks: "));

    display.print(interruptionCount);


    // ---------- PROGRESS PERCENTAGE ----------

    display.setCursor(104, 43);

    display.print(progressPercent);

    display.print('%');


    // ---------- PROGRESS BAR ----------

    display.drawRect(
        0, 53, 128, 11,
        SSD1306_WHITE
    );

    display.fillRect(
        2, 55, barWidth, 7,
        SSD1306_WHITE
    );


    // ---------- SEND FRAMEBUFFER ----------

    display.display();
}


// ==================================================
// 16. SETUP
// ==================================================

void setup() {

    pinMode(SENSOR_PIN, INPUT_PULLUP);

    pinMode(LED_BUILTIN, OUTPUT);

    digitalWrite(LED_BUILTIN, LOW);


    Serial.begin(115200);

    Serial.println();

    Serial.println(F("FocusDock v1.0"));

    Serial.println(F("Initializing system..."));


    // Initialize OLED.

    initializeOLED();


    // Initialize sensor debounce.

    unsigned long now = millis();

    lastRawState = digitalRead(SENSOR_PIN);

    stableSensorState = HIGH;

    lastDebounceTime = now;

    lastUpdate = now;

    lastSerialTime = now;

    lastLEDTime = now;

    lastOLEDTime = now;


    Serial.println(F("System ready"));
}


// ==================================================
// 17. MAIN LOOP
// ==================================================

void loop() {

    unsigned long now = millis();


    // 1. Read sensor.

    updateSensor(now);


    // 2. Get stable sensor state.

    bool phonePresent = isPhonePresent();


    // 3. Update focus timer.

    updateTimer(now);


    // 4. Update FSM.

    updateState(phonePresent);


    // 5. Update LED.

    updateLED(now);


    // 6. Update Serial Monitor.

    updateSerial(now);


    // 7. Update OLED.

    updateOLED(now);
}
