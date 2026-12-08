#pragma once
#include "Hardware.h"

/**
 * SnakeGame
 * Encapsulates a 16x16 Snake game with progressive speed scaling, chasing
 * green apple hazard at length 20, and EEPROM high-score persistence.
 */
class SnakeGame {
  private:
    static const int MAX_LENGTH = 256;
    static const int CHASER_SPAWN_LENGTH = 20;

    int8_t bodyX[MAX_LENGTH];
    int8_t bodyY[MAX_LENGTH];
    int length = 3;

    int8_t dirX = 1;
    int8_t dirY = 0;
    int8_t nextDirX = 1;
    int8_t nextDirY = 0;

    int8_t appleX = 11;
    int8_t appleY = 8;

    bool greenAppleActive = false;
    int8_t greenAppleX = 0;
    int8_t greenAppleY = 0;
    unsigned long lastGreenMoveTime = 0;
    unsigned long greenMoveInterval = 650;

    unsigned long score = 0;
    unsigned long highScore = 0;
    bool newHighScore = false;
    bool scoreSaved = false;
    bool gameOver = false;
    bool gameWon = false;

    unsigned long lastMoveTime = 0;
    unsigned long moveInterval = 175;

    uint16_t col_snake_head  = matrix.Color(90, 200, 255);
    uint16_t col_snake_body  = matrix.Color(25, 95, 255);
    uint16_t col_apple       = matrix.Color(255, 20, 20);
    uint16_t col_green_apple = matrix.Color(0, 255, 40);

    void saveEndScore() {
      if (scoreSaved) return;
      newHighScore = submitHighScore(GAME_SNAKE, score);
      highScore = loadHighScore(GAME_SNAKE);
      scoreSaved = true;
    }

    bool isSnakeAt(int x, int y) {
      for (int i = 0; i < length; i++) {
        if (bodyX[i] == x && bodyY[i] == y) return true;
      }
      return false;
    }

    void spawnApple() {
      int emptyCells = MAX_LENGTH - length;
      if (emptyCells <= 0) {
        gameWon = true;
        saveEndScore();
        return;
      }

      int target = random(0, emptyCells);
      int count = 0;
      for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
          if (!isSnakeAt(x, y)) {
            if (count == target) {
              appleX = x;
              appleY = y;
              return;
            }
            count++;
          }
        }
      }
    }

    void spawnGreenApple() {
      int safeCells = 0;

      for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
          int dist = abs(x - bodyX[0]) + abs(y - bodyY[0]);
          if (!isSnakeAt(x, y) && !(x == appleX && y == appleY) && dist >= 6) {
            safeCells++;
          }
        }
      }

      if (safeCells > 0) {
        int target = random(0, safeCells);
        int count = 0;
        for (int y = 0; y < SIZE; y++) {
          for (int x = 0; x < SIZE; x++) {
            int dist = abs(x - bodyX[0]) + abs(y - bodyY[0]);
            if (!isSnakeAt(x, y) && !(x == appleX && y == appleY) && dist >= 6) {
              if (count == target) {
                greenAppleX = x;
                greenAppleY = y;
                greenAppleActive = true;
                greenMoveInterval = 650;
                lastGreenMoveTime = millis();
                return;
              }
              count++;
            }
          }
        }
      } else {
        int emptyCells = MAX_LENGTH - length;
        if (emptyCells <= 0) return;
        int target = random(0, emptyCells);
        int count = 0;
        for (int y = 0; y < SIZE; y++) {
          for (int x = 0; x < SIZE; x++) {
            if (!isSnakeAt(x, y)) {
              if (count == target) {
                greenAppleX = x;
                greenAppleY = y;
                greenAppleActive = true;
                greenMoveInterval = 650;
                lastGreenMoveTime = millis();
                return;
              }
              count++;
            }
          }
        }
      }
    }

    void handleInput() {
      if (downPinEnabled) {
        if (upJustPressed && dirY != 1) {
          nextDirX = 0;
          nextDirY = -1;
        }
        else if (downJustPressed && dirY != -1) {
          nextDirX = 0;
          nextDirY = 1;
        }
        else if (leftJustPressed && dirX != 1) {
          nextDirX = -1;
          nextDirY = 0;
        }
        else if (rightJustPressed && dirX != -1) {
          nextDirX = 1;
          nextDirY = 0;
        }
      } else {
        if (leftJustPressed) {
          nextDirX = dirY;
          nextDirY = -dirX;
        }
        else if (rightJustPressed) {
          nextDirX = -dirY;
          nextDirY = dirX;
        }
      }

      clearLatchedPresses();
    }

    void stepGreenApple() {
      int dx = bodyX[0] - greenAppleX;
      int dy = bodyY[0] - greenAppleY;

      if (abs(dx) > abs(dy) || (abs(dx) == abs(dy) && random(0, 2) == 0)) {
        if (dx != 0) greenAppleX += (dx > 0) ? 1 : -1;
      } else if (dy != 0) {
        greenAppleY += (dy > 0) ? 1 : -1;
      }

      if (isSnakeAt(greenAppleX, greenAppleY)) {
        gameOver = true;
        saveEndScore();
        return;
      }

      if (greenMoveInterval > 165) {
        greenMoveInterval -= 6;
      }
    }

    void stepSnake() {
      dirX = nextDirX;
      dirY = nextDirY;

      int newHeadX = bodyX[0] + dirX;
      int newHeadY = bodyY[0] + dirY;

      if (newHeadX < 0 || newHeadX >= SIZE || newHeadY < 0 || newHeadY >= SIZE) {
        gameOver = true;
        saveEndScore();
        return;
      }

      bool ateApple = (newHeadX == appleX && newHeadY == appleY);

      int checkLimit = ateApple ? length : (length - 1);
      for (int i = 0; i < checkLimit; i++) {
        if (bodyX[i] == newHeadX && bodyY[i] == newHeadY) {
          gameOver = true;
          saveEndScore();
          return;
        }
      }

      if (ateApple && length < MAX_LENGTH) {
        length++;
      }
      for (int i = length - 1; i > 0; i--) {
        bodyX[i] = bodyX[i - 1];
        bodyY[i] = bodyY[i - 1];
      }
      bodyX[0] = newHeadX;
      bodyY[0] = newHeadY;

      if (greenAppleActive && isSnakeAt(greenAppleX, greenAppleY)) {
        gameOver = true;
        saveEndScore();
        return;
      }

      if (ateApple) {
        score += 10;
        if (moveInterval > 85) {
          moveInterval -= 4;
        }
        spawnApple();

        if (!greenAppleActive && length >= CHASER_SPAWN_LENGTH) {
          spawnGreenApple();
        }
      }
    }

    void renderBoard() {
      matrix.drawPixel(appleX, appleY, col_apple);

      if (greenAppleActive) {
        matrix.drawPixel(greenAppleX, greenAppleY, col_green_apple);
      }

      for (int i = length - 1; i >= 1; i--) {
        matrix.drawPixel(bodyX[i], bodyY[i], col_snake_body);
      }
      matrix.drawPixel(bodyX[0], bodyY[0], col_snake_head);
    }

  public:
    void reset() {
      length = 3;
      bodyX[0] = 5; bodyY[0] = 8;
      bodyX[1] = 4; bodyY[1] = 8;
      bodyX[2] = 3; bodyY[2] = 8;

      dirX = 1; dirY = 0;
      nextDirX = 1; nextDirY = 0;

      greenAppleActive = false;
      greenMoveInterval = 650;

      score = 0;
      highScore = loadHighScore(GAME_SNAKE);
      newHighScore = false;
      scoreSaved = false;
      gameOver = false;
      gameWon = false;
      moveInterval = 175;
      lastMoveTime = millis();

      spawnApple();
    }

    void update() {
      if (gameOver || gameWon) {
        saveEndScore();
        renderEndScreen(gameWon, score, highScore, newHighScore);
        clearLatchedPresses();
        matrix.show();
        pollButtonsFor(100);
        return;
      }

      handleInput();

      unsigned long now = millis();

      if (now - lastMoveTime >= moveInterval) {
        lastMoveTime = now;
        stepSnake();
      }

      if (!gameOver && !gameWon && greenAppleActive && (now - lastGreenMoveTime >= greenMoveInterval)) {
        lastGreenMoveTime = now;
        stepGreenApple();
      }

      if (!gameOver && !gameWon) {
        renderBoard();
      }

      matrix.show();
      pollButtonsFor(25);
    }
};