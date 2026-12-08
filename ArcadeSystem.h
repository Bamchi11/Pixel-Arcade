#pragma once
#include "Hardware.h"
#include "GalagaGame.h"
#include "DiddyKongGame.h"
#include "SnakeGame.h"
#include "TetrisGame.h"
#include "BreakoutGame.h"
#include "PongGame.h"

/**
 * ArcadeSystem
 * Top-level state machine and console shell. Owns instances of all 6 game
 * classes, renders full-screen 16x16 pixel art cards on the home screen,
 * toggles per-game EEPROM high-score views with DOWN, and listens for the
 * global exit combo (UP + LEFT + RIGHT).
 */
class ArcadeSystem {
  private:
    enum GameState {
      STATE_MENU,
      STATE_GALAGA,
      STATE_DIDDY_KONG,
      STATE_SNAKE,
      STATE_TETRIS,
      STATE_BREAKOUT,
      STATE_PONG
    };

    GameState currentState = STATE_MENU;
    int menuSelection = 0; // 0=Galaga, 1=Diddy Kong, 2=Snake, 3=Tetris, 4=Breakout, 5=Pong
    bool showingHighScore = false;
    bool waitForMenuButtonRelease = false;

    GalagaGame galaga;
    DiddyKongGame diddyKong;
    SnakeGame snake;
    TetrisGame tetris;
    BreakoutGame breakout;
    PongGame pong;

    // --- Shared & Art Palette Colors ---
    uint16_t col_white       = matrix.Color(255, 255, 255);
    uint16_t col_gold        = matrix.Color(255, 210, 0);
    uint16_t col_arrow_dim   = matrix.Color(70, 70, 90);
    uint16_t col_arrow_hi    = matrix.Color(180, 180, 220);

    // Galaga Art Colors
    uint16_t col_ship_blue   = matrix.Color(0, 128, 255);
    uint16_t col_ship_red    = matrix.Color(255, 0, 60);
    uint16_t col_laser       = matrix.Color(255, 255, 0);
    uint16_t col_boss_cyan   = matrix.Color(0, 255, 200);
    uint16_t col_bug_yellow  = matrix.Color(255, 220, 0);
    uint16_t col_star_dim    = matrix.Color(60, 70, 110);

    // Diddy Kong Art Colors
    uint16_t col_girder      = matrix.Color(0, 0, 255);
    uint16_t col_ladder      = matrix.Color(255, 255, 0);
    uint16_t col_barrel      = matrix.Color(139, 69, 19);
    uint16_t col_barrel_band = matrix.Color(255, 165, 0);
    uint16_t col_diddy_brown = matrix.Color(150, 75, 0);
    uint16_t col_diddy_red   = matrix.Color(255, 0, 0);
    uint16_t col_diddy_cap   = matrix.Color(210, 0, 0);
    uint16_t col_peach       = matrix.Color(255, 110, 140);
    uint16_t col_eye_dark    = matrix.Color(20, 10, 0);

    // Snake Art Colors
    uint16_t col_snake_body  = matrix.Color(25, 95, 255);
    uint16_t col_snake_head  = matrix.Color(90, 200, 255);
    uint16_t col_apple       = matrix.Color(255, 20, 20);
    uint16_t col_apple_shine = matrix.Color(255, 130, 130);
    uint16_t col_green_apple = matrix.Color(0, 255, 40);

    // Tetris, Breakout & Pong Art Colors
    uint16_t col_tet_wall    = matrix.Color(40, 55, 95);
    uint16_t col_tet_cyan    = matrix.Color(0, 240, 255);
    uint16_t col_tet_yellow  = matrix.Color(255, 220, 0);
    uint16_t col_tet_purple  = matrix.Color(180, 0, 255);
    uint16_t col_tet_green   = matrix.Color(0, 230, 50);
    uint16_t col_tet_red     = matrix.Color(255, 25, 25);
    uint16_t col_tet_orange  = matrix.Color(255, 130, 0);
    uint16_t col_brk_magenta = matrix.Color(255, 0, 255);
    uint16_t col_brk_trail   = matrix.Color(0, 80, 110);
    uint16_t col_pong_net    = matrix.Color(45, 55, 85);

    // Returns each game's signature color for the bottom indicator bar on its high-score screen
    uint16_t getGameAccentColor(int selection) {
      switch (selection) {
        case GAME_GALAGA:     return col_ship_blue;
        case GAME_DIDDY_KONG: return col_diddy_red;
        case GAME_SNAKE:      return col_green_apple;
        case GAME_TETRIS:     return col_tet_purple;
        case GAME_BREAKOUT:   return col_tet_orange;
        case GAME_PONG:       return col_tet_cyan;
        default:              return col_gold;
      }
    }

    // Renders the saved EEPROM high score (or best speedrun time) for the active game tab
    void drawHighScoreCard() {
      unsigned long savedBest = loadHighScore((uint8_t)menuSelection);

      // Top header ("BEST") at Y = 1..5 (leaves Y = 6..8 clear for < and > arrows)
      drawWord3x5(0, 1, "BEST", col_gold);

      // Center value at Y = 9..13
      if (menuSelection == GAME_DIDDY_KONG) {
        drawTimeTenths3x5(9, savedBest, col_white);
      } else {
        drawCenteredScore3x5(9, savedBest, col_white);
      }

      // Game-colored accent bar along the bottom edge (Y = 15)
      matrix.drawFastHLine(6, 15, 4, getGameAccentColor(menuSelection));
    }

    // Full-Screen Card 0: Galaga Space Battle (16x16)
    void drawGalagaCard(bool animPhase) {
      matrix.drawPixel(2, 1, animPhase ? col_white : col_star_dim);
      matrix.drawPixel(13, 2, animPhase ? col_star_dim : col_white);
      matrix.drawPixel(3, 9, col_star_dim);
      matrix.drawPixel(12, 9, col_star_dim);

      matrix.drawPixel(6, 1, col_laser);
      matrix.drawPixel(9, 1, col_laser);
      matrix.drawPixel(5, 2, col_boss_cyan);
      matrix.drawPixel(6, 2, col_ship_blue);
      matrix.drawPixel(7, 2, col_laser);
      matrix.drawPixel(8, 2, col_laser);
      matrix.drawPixel(9, 2, col_ship_blue);
      matrix.drawPixel(10, 2, col_boss_cyan);
      matrix.drawPixel(5, 3, col_boss_cyan);
      matrix.drawPixel(6, 3, col_ship_red);
      matrix.drawPixel(7, 3, col_ship_blue);
      matrix.drawPixel(8, 3, col_ship_blue);
      matrix.drawPixel(9, 3, col_ship_red);
      matrix.drawPixel(10, 3, col_boss_cyan);
      matrix.drawPixel(6, 4, col_ship_blue);
      matrix.drawPixel(7, 4, col_boss_cyan);
      matrix.drawPixel(8, 4, col_boss_cyan);
      matrix.drawPixel(9, 4, col_ship_blue);

      matrix.drawPixel(2, 4, col_ship_red);
      matrix.drawPixel(3, 4, col_bug_yellow);
      matrix.drawPixel(2, 5, col_bug_yellow);
      matrix.drawPixel(3, 5, col_boss_cyan);

      matrix.drawPixel(12, 4, col_bug_yellow);
      matrix.drawPixel(13, 4, col_ship_red);
      matrix.drawPixel(12, 5, col_boss_cyan);
      matrix.drawPixel(13, 5, col_bug_yellow);

      int laserOffset = animPhase ? 0 : 1;
      matrix.drawPixel(6, 7 - laserOffset, col_laser);
      matrix.drawPixel(9, 8 - laserOffset, col_laser);

      matrix.drawPixel(7, 10, col_white);
      matrix.drawPixel(8, 10, col_white);
      matrix.drawPixel(7, 11, col_white);
      matrix.drawPixel(8, 11, col_white);

      matrix.drawPixel(6, 12, col_white);
      matrix.drawPixel(7, 12, col_ship_red);
      matrix.drawPixel(8, 12, col_ship_red);
      matrix.drawPixel(9, 12, col_white);

      matrix.drawPixel(4, 13, col_ship_red);
      matrix.drawPixel(6, 13, col_ship_blue);
      matrix.drawPixel(7, 13, col_white);
      matrix.drawPixel(8, 13, col_white);
      matrix.drawPixel(9, 13, col_ship_blue);
      matrix.drawPixel(11, 13, col_ship_red);

      matrix.drawPixel(4, 14, col_white);
      matrix.drawPixel(5, 14, col_ship_blue);
      matrix.drawPixel(6, 14, col_ship_blue);
      matrix.drawPixel(7, 14, col_white);
      matrix.drawPixel(8, 14, col_white);
      matrix.drawPixel(9, 14, col_ship_blue);
      matrix.drawPixel(10, 14, col_ship_blue);
      matrix.drawPixel(11, 14, col_white);

      matrix.drawPixel(4, 15, col_ship_blue);
      matrix.drawPixel(5, 15, col_ship_red);
      matrix.drawPixel(7, 15, col_ship_blue);
      matrix.drawPixel(8, 15, col_ship_blue);
      matrix.drawPixel(10, 15, col_ship_red);
      matrix.drawPixel(11, 15, col_ship_blue);
    }

    // Full-Screen Card 1: Diddy Kong Platformer Scene (16x16)
    void drawDiddyKongCard(bool animPhase) {
      matrix.drawFastHLine(2, 4, 12, col_girder);
      matrix.drawFastHLine(0, 15, 16, col_girder);

      for (int y = 5; y <= 14; y++) {
        matrix.drawPixel(12, y, col_ladder);
      }

      matrix.drawFastHLine(4, 1, 3, col_barrel);
      matrix.drawPixel(4, 2, col_barrel);
      matrix.drawPixel(5, 2, animPhase ? col_barrel_band : col_barrel);
      matrix.drawPixel(6, 2, col_barrel);
      matrix.drawFastHLine(4, 3, 3, col_barrel);

      matrix.drawPixel(11, 2, col_ladder);
      matrix.drawPixel(10, 3, col_ladder);
      matrix.drawPixel(11, 3, col_ladder);

      matrix.drawFastHLine(5, 6, 3, col_diddy_cap);
      matrix.drawFastHLine(4, 7, 4, col_diddy_cap);
      matrix.drawPixel(8, 7, col_white);
      matrix.drawPixel(9, 7, col_diddy_red);

      matrix.drawPixel(4, 8, col_diddy_brown);
      matrix.drawPixel(5, 8, col_diddy_brown);
      matrix.drawPixel(6, 8, col_peach);
      matrix.drawPixel(7, 8, col_eye_dark);
      matrix.drawPixel(8, 8, col_peach);

      matrix.drawPixel(5, 9, col_diddy_brown);
      matrix.drawFastHLine(6, 9, 4, col_peach);

      matrix.drawPixel(6, 10, col_diddy_brown);
      matrix.drawPixel(7, 10, col_peach);
      matrix.drawPixel(8, 10, col_peach);

      matrix.drawPixel(3, 11, col_diddy_brown);
      matrix.drawPixel(5, 11, col_diddy_red);
      matrix.drawPixel(6, 11, col_ladder);
      matrix.drawPixel(7, 11, col_diddy_red);
      matrix.drawPixel(8, 11, col_diddy_brown);

      matrix.drawPixel(3, 12, col_diddy_brown);
      matrix.drawPixel(4, 12, col_diddy_brown);
      matrix.drawFastHLine(5, 12, 3, col_diddy_red);
      matrix.drawPixel(8, 12, col_peach);

      matrix.drawPixel(5, 13, col_diddy_brown);
      matrix.drawPixel(7, 13, col_diddy_brown);
      matrix.drawFastHLine(4, 14, 2, col_diddy_brown);
      matrix.drawFastHLine(7, 14, 2, col_diddy_brown);
    }

    // Full-Screen Card 2: Coiled Snake & Apples (16x16)
    void drawSnakeCard(bool animPhase) {
      matrix.drawFastHLine(3, 13, 6, col_snake_body);
      matrix.drawFastHLine(4, 12, 6, col_snake_body);

      matrix.drawFastHLine(8, 11, 2, col_snake_body);
      matrix.drawFastHLine(8, 10, 2, col_snake_body);
      matrix.drawFastHLine(7, 9, 3, col_snake_body);

      matrix.drawFastHLine(3, 8, 6, col_snake_body);
      matrix.drawFastHLine(3, 9, 4, col_snake_body);

      matrix.drawFastHLine(3, 7, 2, col_snake_body);
      matrix.drawFastHLine(3, 6, 2, col_snake_body);
      matrix.drawFastHLine(3, 5, 2, col_snake_body);
      matrix.drawFastHLine(4, 4, 2, col_snake_body);

      matrix.drawFastHLine(5, 5, 3, col_snake_body);
      matrix.drawFastHLine(6, 4, 2, col_snake_body);

      matrix.drawFastHLine(8, 3, 2, col_snake_head);
      matrix.drawPixel(8, 4, col_white);
      matrix.drawPixel(9, 4, col_snake_head);
      matrix.drawFastHLine(8, 5, 2, col_snake_head);

      matrix.drawPixel(10, 4, col_apple);
      if (animPhase) {
        matrix.drawPixel(11, 3, col_apple);
        matrix.drawPixel(11, 5, col_apple);
      }

      matrix.drawPixel(12, 7, col_green_apple);
      matrix.drawFastHLine(11, 8, 3, col_apple);
      matrix.drawPixel(11, 8, col_apple_shine);
      matrix.drawFastHLine(11, 9, 3, col_apple);
      matrix.drawFastHLine(11, 10, 3, col_apple);

      matrix.drawRect(12, 13, 2, 2, col_green_apple);
    }

    // Full-Screen Card 3: Tetris Falling Blocks Scene (16x16)
    void drawTetrisCard(bool animPhase) {
      matrix.drawFastVLine(3, 1, 15, col_tet_wall);
      matrix.drawFastVLine(12, 1, 15, col_tet_wall);
      matrix.drawFastHLine(3, 15, 10, col_tet_wall);

      matrix.drawFastHLine(4, 14, 4, col_tet_cyan);
      matrix.drawFastHLine(8, 14, 3, col_tet_orange);
      matrix.drawPixel(10, 13, col_tet_orange);
      matrix.drawRect(4, 12, 2, 2, col_tet_yellow);
      matrix.drawFastHLine(6, 13, 2, col_tet_green);
      matrix.drawFastHLine(7, 12, 2, col_tet_green);
      matrix.drawFastHLine(9, 12, 2, col_tet_red);
      matrix.drawFastHLine(10, 11, 2, col_tet_red);

      int dropY = animPhase ? 5 : 4;
      matrix.drawPixel(7, dropY, col_tet_purple);
      matrix.drawFastHLine(6, dropY + 1, 3, col_tet_purple);
    }

    // Full-Screen Card 4: Breakout Brick Wall, Paddle & Power-Up (16x16)
    void drawBreakoutCard(bool animPhase) {
      matrix.drawFastHLine(2, 1, 12, col_tet_red);
      matrix.drawFastHLine(2, 2, 12, col_tet_orange);

      matrix.drawFastHLine(2, 3, 5, col_tet_yellow);
      matrix.drawFastHLine(9, 3, 5, col_tet_yellow);

      matrix.drawFastHLine(2, 4, 4, col_tet_green);
      matrix.drawFastHLine(10, 4, 4, col_tet_green);

      int ballOffset = animPhase ? 0 : 1;
      matrix.drawPixel(6, 10 + ballOffset, col_brk_trail);
      matrix.drawPixel(7, 9 + ballOffset, col_brk_trail);
      matrix.drawPixel(8, 8 + ballOffset, col_white);

      matrix.drawPixel(11, animPhase ? 7 : 8, animPhase ? col_brk_magenta : col_white);

      matrix.drawFastHLine(5, 14, 6, col_tet_cyan);
      matrix.drawPixel(5, 14, col_tet_red);
      matrix.drawPixel(10, 14, col_tet_red);
    }

    // Full-Screen Card 5: Pong Duel with Spinning Ball Arc (16x16)
    void drawPongCard(bool animPhase) {
      for (int x = 3; x <= 12; x += 2) {
        matrix.drawPixel(x, 7, col_pong_net);
        matrix.drawPixel(x + 1, 8, col_pong_net);
      }

      int aiShift = animPhase ? 0 : 1;
      matrix.drawFastHLine(3 + aiShift, 1, 5, col_tet_red);

      int playerShift = animPhase ? 1 : 0;
      matrix.drawFastHLine(7 + playerShift, 14, 5, col_tet_cyan);

      if (animPhase) {
        matrix.drawPixel(9, 11, col_brk_trail);
        matrix.drawPixel(7, 9, col_brk_trail);
        matrix.drawPixel(6, 7, col_tet_yellow);
        matrix.drawPixel(7, 5, col_white);
      } else {
        matrix.drawPixel(8, 12, col_brk_trail);
        matrix.drawPixel(9, 10, col_brk_trail);
        matrix.drawPixel(7, 8, col_tet_yellow);
        matrix.drawPixel(6, 6, col_white);
      }
    }

    void drawNavigationArrows(bool animPhase) {
      uint16_t arrowColor = animPhase ? col_arrow_hi : col_arrow_dim;

      matrix.drawPixel(0, 7, arrowColor);
      matrix.drawPixel(1, 6, arrowColor);
      matrix.drawPixel(1, 8, arrowColor);

      matrix.drawPixel(15, 7, arrowColor);
      matrix.drawPixel(14, 6, arrowColor);
      matrix.drawPixel(14, 8, arrowColor);
    }

    void renderMenu() {
      if (waitForMenuButtonRelease) {
        if (!upHeld && !downHeld && !leftHeld && !rightHeld) {
          waitForMenuButtonRelease = false;
        }
        clearLatchedPresses();
      } else {
        // LEFT / RIGHT switches game tabs and returns to the game's art card
        if (leftJustPressed) {
          menuSelection--;
          if (menuSelection < 0) menuSelection = 5;
          showingHighScore = false;
        }
        else if (rightJustPressed) {
          menuSelection++;
          if (menuSelection > 5) menuSelection = 0;
          showingHighScore = false;
        }

        // DOWN toggles the saved EEPROM high score view for the current tab
        if (downJustPressed) {
          showingHighScore = !showingHighScore;
        }

        // UP launches the selected game immediately
        if (upJustPressed) {
          showingHighScore = false;
          clearLatchedPresses();
          if (menuSelection == 0) {
            galaga.reset();
            currentState = STATE_GALAGA;
          } else if (menuSelection == 1) {
            diddyKong.reset();
            currentState = STATE_DIDDY_KONG;
          } else if (menuSelection == 2) {
            snake.reset();
            currentState = STATE_SNAKE;
          } else if (menuSelection == 3) {
            tetris.reset();
            currentState = STATE_TETRIS;
          } else if (menuSelection == 4) {
            breakout.reset();
            currentState = STATE_BREAKOUT;
          } else {
            pong.reset();
            currentState = STATE_PONG;
          }
          return;
        }
      }

      bool animPhase = ((millis() / 350) % 2 == 0);

      if (showingHighScore) {
        drawHighScoreCard();
      } else {
        if (menuSelection == 0) {
          drawGalagaCard(animPhase);
        } else if (menuSelection == 1) {
          drawDiddyKongCard(animPhase);
        } else if (menuSelection == 2) {
          drawSnakeCard(animPhase);
        } else if (menuSelection == 3) {
          drawTetrisCard(animPhase);
        } else if (menuSelection == 4) {
          drawBreakoutCard(animPhase);
        } else {
          drawPongCard(animPhase);
        }
      }

      drawNavigationArrows(animPhase);

      clearLatchedPresses();
      matrix.show();
      pollButtonsFor(50);
    }

  public:
    void begin() {
      matrix.begin();
      matrix.setBrightness(40);
      matrix.setTextWrap(false);

      pinMode(BTN_LEFT,  INPUT_PULLUP);
      pinMode(BTN_DOWN,  INPUT_PULLUP);
      pinMode(BTN_RIGHT, INPUT_PULLUP);
      pinMode(BTN_UP,    INPUT_PULLUP);

      if (digitalRead(BTN_DOWN) == HIGH) {
        downPinEnabled = true;
      }

      randomSeed(analogRead(0));
      currentState = STATE_MENU;
      showingHighScore = false;
    }

    void update() {
      pollButtonsFor(1);

      if (currentState != STATE_MENU && upHeld && leftHeld && rightHeld &&
          (upJustPressed || leftJustPressed || rightJustPressed)) {
        currentState = STATE_MENU;
        showingHighScore = false;
        waitForMenuButtonRelease = true;
        clearLatchedPresses();
        return;
      }

      matrix.fillScreen(0);

      if (currentState == STATE_MENU) {
        renderMenu();
      }
      else if (currentState == STATE_GALAGA) {
        galaga.update();
      }
      else if (currentState == STATE_DIDDY_KONG) {
        diddyKong.update();
      }
      else if (currentState == STATE_SNAKE) {
        snake.update();
      }
      else if (currentState == STATE_TETRIS) {
        tetris.update();
      }
      else if (currentState == STATE_BREAKOUT) {
        breakout.update();
      }
      else if (currentState == STATE_PONG) {
        pong.update();
      }
    }
};