#include <FastLED.h>

// --- Pin Configuration ---
#define TOP_SHELF_SWITCH    2  
#define MID_SHELF_SWITCH    3  
#define MODE_BUTTON_PIN     4  

#define UPPER_PIN           5
#define MIDDLE_PIN          6
#define PLATE_PIN           7
#define WWPGD_PIN           8
#define UNDERGLOW_PIN       9
#define HEARTBEAT_LED       25 

// --- LED Counts ---
#define NUM_UPPER       40
#define NUM_MIDDLE      40
#define NUM_PLATE       57
#define NUM_WWPGD       103
#define NUM_UNDERGLOW   141

CRGB upperLeds[NUM_UPPER];
CRGB middleLeds[NUM_MIDDLE];
CRGB plateLeds[NUM_PLATE];
CRGB wwpgdLeds[NUM_WWPGD];
CRGB underglowLeds[NUM_UNDERGLOW];

// --- Animation State Variables ---
// Modes: 0:Black, 1:Sync, 2:Red, 3:Blue, 4:Rainbow
int currentMode = 0;       
int targetMode = 0;
uint8_t modeBrightness = 0; // Start at 0 for Fade-In on first button press
bool isTransitioning = false;
uint8_t masterHue = 0;

// --- Shelf Brightness Tracking ---
uint8_t upperBright = 0;
uint8_t middleBright = 0;
#define FADE_SPEED 4 // Half the previous speed for slower shelf transitions

void setup() {
  Serial.begin(115200);

  pinMode(TOP_SHELF_SWITCH, INPUT_PULLUP);
  pinMode(MID_SHELF_SWITCH, INPUT_PULLUP);
  pinMode(MODE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(HEARTBEAT_LED, OUTPUT);

  FastLED.addLeds<WS2812B, UPPER_PIN, GRB>(upperLeds, NUM_UPPER);
  FastLED.addLeds<WS2812B, MIDDLE_PIN, GRB>(middleLeds, NUM_MIDDLE);
  FastLED.addLeds<WS2812B, PLATE_PIN, GRB>(plateLeds, NUM_PLATE);
  FastLED.addLeds<WS2812B, WWPGD_PIN, GRB>(wwpgdLeds, NUM_WWPGD);
  FastLED.addLeds<WS2812B, UNDERGLOW_PIN, GRB>(underglowLeds, NUM_UNDERGLOW);

  FastLED.setMaxPowerInVoltsAndMilliamps(5, 20000); 
  FastLED.clear();
  FastLED.show();
}

void loop() {
  handleInputs();
  updateWWPGD();       
  updateShelves();     
  updateModeState();   
  runHeartbeat();
  
  FastLED.show();
}

void handleInputs() {
  static unsigned long lastBtnTime = 0;
  static bool lastBtnState = HIGH;

  bool btnState = digitalRead(MODE_BUTTON_PIN);
  if (btnState == LOW && lastBtnState == HIGH && (millis() - lastBtnTime > 250)) {
    if (!isTransitioning) {
      isTransitioning = true;
      targetMode = (currentMode + 1) % 5; // Now cycles through 5 modes
      Serial.print("Transitioning to Mode: "); Serial.println(targetMode);
    }
    lastBtnTime = millis();
  }
  lastBtnState = btnState;
}

void updateWWPGD() {
  uint8_t fadeVal = beatsin8(6, 0, 255); 
  fill_solid(wwpgdLeds, NUM_WWPGD, blend(CRGB::Blue, CRGB::Purple, fadeVal));
}

void updateShelves() {
  uint8_t targetUpper = (digitalRead(TOP_SHELF_SWITCH) == LOW) ? 255 : 0;
  uint8_t targetMiddle = (digitalRead(MID_SHELF_SWITCH) == LOW) ? 255 : 0;

  // Slower increment/decrement for shelf fade
  upperBright = (upperBright < targetUpper) ? qadd8(upperBright, FADE_SPEED) : qsub8(upperBright, FADE_SPEED);
  middleBright = (middleBright < targetMiddle) ? qadd8(middleBright, FADE_SPEED) : qsub8(middleBright, FADE_SPEED);

  fill_solid(upperLeds, NUM_UPPER, CRGB::White);
  nscale8(upperLeds, NUM_UPPER, upperBright);

  fill_solid(middleLeds, NUM_MIDDLE, CRGB::White);
  nscale8(middleLeds, NUM_MIDDLE, middleBright);
}

void updateModeState() {
  EVERY_N_MILLISECONDS(20) { masterHue++; }

  // Transition Logic: modeBrightness changes by 4 instead of 10 for slower fade
  if (isTransitioning) {
    if (modeBrightness > 0) {
      modeBrightness = qsub8(modeBrightness, 4); 
    } else {
      currentMode = targetMode;
      isTransitioning = false; 
    }
  } else {
    if (modeBrightness < 255) {
      modeBrightness = qadd8(modeBrightness, 4); 
    }
  }

  // Clear strings initially for each frame
  fadeToBlackBy(plateLeds, NUM_PLATE, 255);
  fadeToBlackBy(underglowLeds, NUM_UNDERGLOW, 255);

  // Render based on currentMode
  switch (currentMode) {
    case 0: // Black Mode
      // Strings remain black
      break;
    case 1: // Sync with WWPGD
      {
        uint8_t fadeVal = beatsin8(6, 0, 255);
        CRGB syncColor = blend(CRGB::Blue, CRGB::Purple, fadeVal);
        fill_solid(plateLeds, NUM_PLATE, syncColor);
        fill_solid(underglowLeds, NUM_UNDERGLOW, syncColor);
      }
      break;
    case 2: // Red
      fill_solid(plateLeds, NUM_PLATE, CRGB::Red);
      fill_solid(underglowLeds, NUM_UNDERGLOW, CRGB::Red);
      break;
    case 3: // Blue
      fill_solid(plateLeds, NUM_PLATE, CRGB::Blue);
      fill_solid(underglowLeds, NUM_UNDERGLOW, CRGB::Blue);
      break;
    case 4: // Rainbow
      fill_rainbow(plateLeds, NUM_PLATE, masterHue, 7);
      fill_rainbow(underglowLeds, NUM_UNDERGLOW, masterHue, 7);
      break;
  }

  // Apply transition brightness
  nscale8(plateLeds, NUM_PLATE, modeBrightness);
  nscale8(underglowLeds, NUM_UNDERGLOW, modeBrightness);
  
  // Underglow 50% Limit applied LAST
  nscale8(underglowLeds, NUM_UNDERGLOW, 128); 
}

void runHeartbeat() {
  uint32_t ms = millis() % 1000;
  digitalWrite(HEARTBEAT_LED, (ms < 100) ? HIGH : LOW);
}