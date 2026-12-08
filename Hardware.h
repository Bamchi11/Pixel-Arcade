#pragma once // Header guard: prevents the compiler from including this file more than once
#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>

// ============================================================================
// --- HARDWARE CONFIGURATION ---
// ============================================================================
const int PIN  = 6;   // Digital PWM pin connected to the NeoPixel data-in line
const int SIZE = 16;  // 16x16 LED grid dimensions (coordinates 0 through 15)

Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(
  SIZE, SIZE, PIN,
  NEO_MATRIX_BOTTOM + NEO_MATRIX_LEFT + NEO_MATRIX_ROWS + NEO_MATRIX_ZIGZAG,
  NEO_GRB + NEO_KHZ800
);

// Digital input pin assignments for the four directional buttons
const int BTN_LEFT  = 2;
const int BTN_DOWN  = 3;
const int BTN_RIGHT = 4;
const int BTN_UP    = 8;

// ============================================================================
// --- BUTTON POLLING & DEBOUNCE STATE ---
// ============================================================================
bool upHeld = false, downHeld = false, leftHeld = false, rightHeld = false;
bool upJustPressed = false, downJustPressed = false, leftJustPressed = false, rightJustPressed = false;
bool prevUp = false, prevDown = false, prevLeft = false, prevRight = false;

bool downPinEnabled = false;

void pollButtonsFor(unsigned long durationMs) {
  unsigned long start = millis();
  do {
    bool curUp    = (digitalRead(BTN_UP) == LOW);
    bool rawDown  = (digitalRead(BTN_DOWN) == LOW);
    bool curLeft  = (digitalRead(BTN_LEFT) == LOW);
    bool curRight = (digitalRead(BTN_RIGHT) == LOW);

    if (!rawDown) {
      downPinEnabled = true;
    }
    bool curDown = downPinEnabled ? rawDown : false;

    if (curUp && !prevUp)       upJustPressed = true;
    if (curDown && !prevDown)   downJustPressed = true;
    if (curLeft && !prevLeft)   leftJustPressed = true;
    if (curRight && !prevRight) rightJustPressed = true;

    prevUp    = curUp;
    prevDown  = curDown;
    prevLeft  = curLeft;
    prevRight = curRight;

    upHeld    = curUp;
    downHeld  = curDown;
    leftHeld  = curLeft;
    rightHeld = curRight;

    delay(1);
  } while (millis() - start < durationMs);
}

void clearLatchedPresses() {
  upJustPressed    = false;
  downJustPressed  = false;
  leftJustPressed  = false;
  rightJustPressed = false;
}

// ============================================================================
// --- EEPROM HIGH SCORE & FASTEST TIME STORAGE ---
// ============================================================================
enum GameId {
  GAME_GALAGA     = 0,
  GAME_DIDDY_KONG = 1,
  GAME_SNAKE      = 2,
  GAME_TETRIS     = 3,
  GAME_BREAKOUT   = 4,
  GAME_PONG       = 5
};

const int TOTAL_GAMES = 6;
const uint16_t EEPROM_MAGIC = 0xC33C; // Bumped signature: automatically resets all records on boot
bool eepromReady = false;

void commitEEPROM() {
#if !defined(__AVR__)
  EEPROM.commit();
#endif
}

// Wipes all 6 game records in EEPROM back to 0
void resetAllHighScores() {
#if !defined(__AVR__)
  EEPROM.begin(64);
#endif
  EEPROM.put(0, EEPROM_MAGIC);
  uint32_t zeroVal = 0;
  for (int i = 0; i < TOTAL_GAMES; i++) {
    EEPROM.put(2 + (i * sizeof(uint32_t)), zeroVal);
  }
  commitEEPROM();
  eepromReady = true;
}

// Verifies EEPROM signature at address 0; zeroes all 6 record slots when signature changes
void initEEPROM() {
  if (eepromReady) return;

#if !defined(__AVR__)
  EEPROM.begin(64);
#endif

  uint16_t magic = 0;
  EEPROM.get(0, magic);

  if (magic != EEPROM_MAGIC) {
    resetAllHighScores();
    return;
  }
  eepromReady = true;
}

// Reads the saved persistent value (points, streak, or tenths of a second) for a game
unsigned long loadHighScore(uint8_t gameId) {
  initEEPROM();
  if (gameId >= TOTAL_GAMES) return 0;

  uint32_t saved = 0;
  int addr = 2 + (gameId * sizeof(uint32_t));
  EEPROM.get(addr, saved);
  return (unsigned long)saved;
}

// Updates EEPROM when higher is better (Galaga, Snake, Tetris, Breakout, Pong), capped at 9999
bool submitHighScore(uint8_t gameId, unsigned long newScore) {
  initEEPROM();
  if (gameId >= TOTAL_GAMES) return false;
  if (newScore > 9999UL) newScore = 9999UL;

  int addr = 2 + (gameId * sizeof(uint32_t));
  uint32_t currentBest = 0;
  EEPROM.get(addr, currentBest);

  if ((uint32_t)newScore > currentBest) {
    uint32_t val = (uint32_t)newScore;
    EEPROM.put(addr, val);
    commitEEPROM();
    return true;
  }
  return false;
}

// Updates EEPROM strictly when lower is better (Diddy Kong speedrun time in tenths of a second).
// A stored value of 0 means no completion time has been recorded yet.
bool submitBestTime(uint8_t gameId, unsigned long timeTenths) {
  initEEPROM();
  if (gameId >= TOTAL_GAMES || timeTenths == 0) return false;

  int addr = 2 + (gameId * sizeof(uint32_t));
  uint32_t currentBest = 0;
  EEPROM.get(addr, currentBest);

  if (currentBest == 0 || (uint32_t)timeTenths < currentBest) {
    uint32_t val = (uint32_t)timeTenths;
    EEPROM.put(addr, val);
    commitEEPROM();
    return true;
  }
  return false;
}

// ============================================================================
// --- 3x5 CUSTOM MICRO-FONT RENDERER ---
// ============================================================================
const uint16_t digits3x5[10] = {
  0x7B6F, // 0
  0x2C97, // 1
  0x73E7, // 2
  0x73CF, // 3
  0x5BC9, // 4
  0x79CF, // 5
  0x79EF, // 6
  0x7249, // 7
  0x7BEF, // 8
  0x7BCF  // 9
};

uint16_t getLetterGlyph3x5(char ch) {
  switch (ch) {
    case 'O': return 0x7B6F;
    case 'V': return 0x5B6A;
    case 'E': return 0x79E7;
    case 'R': return 0x7BF5;
    case 'W': return 0x5B7D;
    case 'I': return 0x7497;
    case 'N': return 0x5FED;
    case 'B': return 0x6BAE;
    case 'S': return 0x388E;
    case 'T': return 0x7492;
    case '!': return 0x2482;
    default:  return 0x0000;
  }
}

void drawGlyph3x5(int x, int y, uint16_t glyph, uint16_t color) {
  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 3; c++) {
      int bitIndex = 14 - (r * 3 + c);
      if ((glyph >> bitIndex) & 1) {
        int px = x + c;
        int py = y + r;
        if (px >= 0 && px < SIZE && py >= 0 && py < SIZE) {
          matrix.drawPixel(px, py, color);
        }
      }
    }
  }
}

void drawWord3x5(int x, int y, const char* word, uint16_t color) {
  for (int i = 0; word[i] != '\0'; i++) {
    drawGlyph3x5(x + i * 4, y, getLetterGlyph3x5(word[i]), color);
  }
}

void drawScore3x5(int x, int y, unsigned long score, uint16_t color) {
  if (score > 9999UL) score = 9999UL;
  char str[8];
  ultoa(score, str, 10);
  int len = strlen(str);
  for (int i = 0; i < len; i++) {
    int d = str[i] - '0';
    if (d >= 0 && d <= 9) {
      drawGlyph3x5(x + i * 4, y, digits3x5[d], color);
    }
  }
}

void drawCenteredScore3x5(int y, unsigned long score, uint16_t color) {
  if (score > 9999UL) score = 9999UL;
  char str[8];
  ultoa(score, str, 10);
  int len = strlen(str);
  int totalWidth = (len - 1) * 4 + 3;
  int startX = (SIZE - totalWidth) / 2;
  if (startX < 0) startX = 0;
  drawScore3x5(startX, y, score, color);
}

// Renders a speedrun duration stored in tenths of a second (e.g., 307 -> "30.7").
// Displays "NONE" if timeTenths == 0 (no completion recorded yet).
void drawTimeTenths3x5(int y, unsigned long timeTenths, uint16_t color) {
  if (timeTenths == 0) {
    drawWord3x5(0, y, "NONE", color);
    return;
  }

  unsigned long wholeSec = timeTenths / 10;
  int tenthsDigit = timeTenths % 10;

  if (wholeSec < 10) {
    drawGlyph3x5(3, y, digits3x5[wholeSec], color);
    matrix.drawPixel(7, y + 4, color);
    drawGlyph3x5(9, y, digits3x5[tenthsDigit], color);
  }
  else if (wholeSec < 100) {
    int tens = wholeSec / 10;
    int ones = wholeSec % 10;
    drawGlyph3x5(1, y, digits3x5[tens], color);
    drawGlyph3x5(5, y, digits3x5[ones], color);
    matrix.drawPixel(9, y + 4, color);
    drawGlyph3x5(11, y, digits3x5[tenthsDigit], color);
  }
  else {
    if (wholeSec > 999) wholeSec = 999;
    drawScore3x5(0, y, wholeSec, color);
    drawGlyph3x5(12, y, getLetterGlyph3x5('S'), color);
  }
}

// End screen for points-based games (alternates every 1.6s between run score & EEPROM best)
void renderEndScreen(bool won, unsigned long score, unsigned long bestScore, bool isNewRecord) {
  uint16_t col_white = matrix.Color(255, 255, 255);
  uint16_t col_over  = matrix.Color(255, 0, 0);
  uint16_t col_win   = matrix.Color(0, 255, 255);
  uint16_t col_gold  = matrix.Color(255, 210, 0);

  bool showBestPage = ((millis() / 1600) % 2 == 1);

  if (!showBestPage) {
    drawWord3x5(0, 1, won ? "WIN!" : "OVER", won ? col_win : col_over);
    drawCenteredScore3x5(9, score, col_white);
  } else {
    if (isNewRecord) {
      bool flash = ((millis() / 180) % 2 == 0);
      drawWord3x5(0, 1, "NEW!", flash ? col_gold : col_win);
    } else {
      drawWord3x5(0, 1, "BEST", col_gold);
    }
    drawCenteredScore3x5(9, bestScore, col_gold);
  }
}

// End screen for speedrun games (alternates between run time & fastest EEPROM completion)
void renderTimeEndScreen(bool won, unsigned long runTimeTenths, unsigned long bestTimeTenths, bool isNewRecord) {
  uint16_t col_white = matrix.Color(255, 255, 255);
  uint16_t col_over  = matrix.Color(255, 0, 0);
  uint16_t col_win   = matrix.Color(0, 255, 255);
  uint16_t col_gold  = matrix.Color(255, 210, 0);

  bool showBestPage = ((millis() / 1600) % 2 == 1);

  if (!showBestPage) {
    drawWord3x5(0, 1, won ? "WIN!" : "OVER", won ? col_win : col_over);
    drawTimeTenths3x5(9, runTimeTenths, col_white);
  } else {
    if (isNewRecord) {
      bool flash = ((millis() / 180) % 2 == 0);
      drawWord3x5(0, 1, "NEW!", flash ? col_gold : col_win);
    } else {
      drawWord3x5(0, 1, "BEST", col_gold);
    }
    drawTimeTenths3x5(9, bestTimeTenths, col_gold);
  }
}