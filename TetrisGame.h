#pragma once
#include "Hardware.h"

/**
 * TetrisGame
 * Encapsulates a 10x16 Tetris implementation with 7-bag randomization,
 * always-visible ghost landing preview, wall-kick rotation, and balanced
 * 4-digit EEPROM high-score saving.
 */
class TetrisGame {
  private:
    static const int BOARD_W = 10;
    static const int BOARD_H = 16;

    uint8_t board[BOARD_H][BOARD_W];

    uint8_t bag[7];
    int bagIndex = 7;

    uint8_t curType = 0;
    uint8_t nextType = 0;
    int curRot = 0;
    int curX = 3;
    int curY = 0;

    unsigned long score = 0;
    unsigned long highScore = 0;
    bool newHighScore = false;
    bool scoreSaved = false;
    int linesCleared = 0;
    int level = 1;
    int softDropSteps = 0;
    bool gameOver = false;

    unsigned long lastDropTime = 0;
    unsigned long gravityInterval = 520;
    unsigned long lastHorizMoveTime = 0;
    unsigned long horizRepeatDelay = 170;

    uint16_t pieceColors[8] = {
      0,
      matrix.Color(0, 240, 255),   // Cyan (I)
      matrix.Color(255, 220, 0),   // Yellow (O)
      matrix.Color(180, 0, 255),   // Purple (T)
      matrix.Color(0, 230, 50),    // Green (S)
      matrix.Color(255, 25, 25),   // Red (Z)
      matrix.Color(30, 90, 255),   // Blue (J)
      matrix.Color(255, 130, 0)    // Orange (L)
    };

    uint16_t ghostColors[8] = {
      0,
      matrix.Color(0, 90, 100),    // Soft Cyan (I)
      matrix.Color(95, 80, 0),     // Soft Yellow (O)
      matrix.Color(75, 0, 105),    // Soft Purple (T)
      matrix.Color(0, 95, 25),     // Soft Green (S)
      matrix.Color(105, 15, 15),   // Soft Red (Z)
      matrix.Color(20, 45, 110),   // Soft Blue (J)
      matrix.Color(105, 50, 0)     // Soft Orange (L)
    };

    uint16_t col_wall  = matrix.Color(35, 45, 75);
    uint16_t col_white = matrix.Color(255, 255, 255);
    uint16_t col_meter = matrix.Color(0, 255, 140);

    void addScore(unsigned long pts) {
      score += pts;
      if (score > 9999UL) score = 9999UL;
    }

    void saveEndScore() {
      if (scoreSaved) return;
      newHighScore = submitHighScore(GAME_TETRIS, score);
      highScore = loadHighScore(GAME_TETRIS);
      scoreSaved = true;
    }

    uint16_t getShapeMask(uint8_t type, int rot) {
      static const uint16_t shapes[7][4] = {
        { 0x0F00, 0x2222, 0x00F0, 0x4444 },
        { 0x0660, 0x0660, 0x0660, 0x0660 },
        { 0x4E00, 0x4640, 0x0E40, 0x4C40 },
        { 0x6C00, 0x4620, 0x06C0, 0x8C40 },
        { 0xC600, 0x2640, 0x0C60, 0x4C80 },
        { 0x8E00, 0x6440, 0x0E20, 0x44C0 },
        { 0x2E00, 0x4460, 0x0E80, 0xC440 }
      };
      return shapes[type][rot & 3];
    }

    void refillBag() {
      for (int i = 0; i < 7; i++) bag[i] = i;
      for (int i = 6; i > 0; i--) {
        int j = random(0, i + 1);
        uint8_t tmp = bag[i];
        bag[i] = bag[j];
        bag[j] = tmp;
      }
      bagIndex = 0;
    }

    uint8_t drawFromBag() {
      if (bagIndex >= 7) refillBag();
      return bag[bagIndex++];
    }

    bool isValidPosition(int px, int py, int rot) {
      uint16_t mask = getShapeMask(curType, rot);
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          int bitIndex = 15 - (r * 4 + c);
          if ((mask >> bitIndex) & 1) {
            int bx = px + c;
            int by = py + r;
            if (bx < 0 || bx >= BOARD_W) return false;
            if (by >= BOARD_H) return false;
            if (by >= 0 && board[by][bx] != 0) return false;
          }
        }
      }
      return true;
    }

    void spawnPiece() {
      curType = nextType;
      nextType = drawFromBag();
      curRot = 0;
      curX = 3;
      curY = (curType == 0 || curType == 1) ? -1 : 0;

      if (!isValidPosition(curX, curY, curRot)) {
        gameOver = true;
        saveEndScore();
      }
    }

    void tryRotate() {
      int nextRot = (curRot + 1) & 3;
      const int kicks[5] = { 0, -1, 1, -2, 2 };
      for (int i = 0; i < 5; i++) {
        if (isValidPosition(curX + kicks[i], curY, nextRot)) {
          curX += kicks[i];
          curRot = nextRot;
          return;
        }
      }
    }

    void lockPiece() {
      uint16_t mask = getShapeMask(curType, curRot);
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          int bitIndex = 15 - (r * 4 + c);
          if ((mask >> bitIndex) & 1) {
            int bx = curX + c;
            int by = curY + r;
            if (by < 0) {
              gameOver = true;
              saveEndScore();
            } else if (bx >= 0 && bx < BOARD_W && by < BOARD_H) {
              board[by][bx] = curType + 1;
            }
          }
        }
      }
    }

    void clearLines() {
      bool rowFull[BOARD_H];
      int clearedThisTurn = 0;

      for (int y = 0; y < BOARD_H; y++) {
        rowFull[y] = true;
        for (int x = 0; x < BOARD_W; x++) {
          if (board[y][x] == 0) {
            rowFull[y] = false;
            break;
          }
        }
        if (rowFull[y]) clearedThisTurn++;
      }

      if (clearedThisTurn == 0) return;

      for (int y = 0; y < BOARD_H; y++) {
        if (rowFull[y]) {
          for (int x = 0; x < BOARD_W; x++) {
            matrix.drawPixel(x + 1, y, col_white);
          }
        }
      }
      matrix.show();
      pollButtonsFor(90);

      int writeRow = BOARD_H - 1;
      for (int readRow = BOARD_H - 1; readRow >= 0; readRow--) {
        if (!rowFull[readRow]) {
          if (writeRow != readRow) {
            for (int x = 0; x < BOARD_W; x++) {
              board[writeRow][x] = board[readRow][x];
            }
          }
          writeRow--;
        }
      }
      while (writeRow >= 0) {
        for (int x = 0; x < BOARD_W; x++) {
          board[writeRow][x] = 0;
        }
        writeRow--;
      }

      // Scaled 10x down so high-level Tetris runs stay comfortably within 4 digits
      const unsigned long lineScores[5] = { 0, 10, 30, 50, 80 };
      addScore(lineScores[clearedThisTurn] * (unsigned long)level);
      linesCleared += clearedThisTurn;
      level = 1 + (linesCleared / 5);

      int newInterval = 520 - (level - 1) * 45;
      gravityInterval = (newInterval < 110) ? 110 : newInterval;
    }

    void handleInput() {
      unsigned long now = millis();

      if (upJustPressed) {
        tryRotate();
      }

      if (leftJustPressed) {
        if (isValidPosition(curX - 1, curY, curRot)) curX--;
        lastHorizMoveTime = now;
        horizRepeatDelay = 170;
      } else if (leftHeld && !rightHeld && (now - lastHorizMoveTime >= horizRepeatDelay)) {
        if (isValidPosition(curX - 1, curY, curRot)) curX--;
        lastHorizMoveTime = now;
        horizRepeatDelay = 65;
      }

      if (rightJustPressed) {
        if (isValidPosition(curX + 1, curY, curRot)) curX++;
        lastHorizMoveTime = now;
        horizRepeatDelay = 170;
      } else if (rightHeld && !leftHeld && (now - lastHorizMoveTime >= horizRepeatDelay)) {
        if (isValidPosition(curX + 1, curY, curRot)) curX++;
        lastHorizMoveTime = now;
        horizRepeatDelay = 65;
      }

      clearLatchedPresses();
    }

    void render() {
      matrix.drawFastVLine(0, 0, BOARD_H, col_wall);
      matrix.drawFastVLine(11, 0, BOARD_H, col_wall);

      for (int y = 0; y < BOARD_H; y++) {
        for (int x = 0; x < BOARD_W; x++) {
          uint8_t cell = board[y][x];
          if (cell != 0) {
            matrix.drawPixel(x + 1, y, pieceColors[cell]);
          }
        }
      }

      int ghostY = curY;
      while (isValidPosition(curX, ghostY + 1, curRot)) {
        ghostY++;
      }
      uint16_t mask = getShapeMask(curType, curRot);
      uint16_t gColor = ghostColors[curType + 1];
      if (ghostY > curY) {
        for (int r = 0; r < 4; r++) {
          for (int c = 0; c < 4; c++) {
            int bitIndex = 15 - (r * 4 + c);
            if ((mask >> bitIndex) & 1) {
              int bx = curX + c;
              int by = ghostY + r;
              if (by >= 0 && by < BOARD_H) {
                matrix.drawPixel(bx + 1, by, gColor);
              }
            }
          }
        }
      }

      uint16_t pColor = pieceColors[curType + 1];
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          int bitIndex = 15 - (r * 4 + c);
          if ((mask >> bitIndex) & 1) {
            int bx = curX + c;
            int by = curY + r;
            if (by >= 0 && by < BOARD_H) {
              matrix.drawPixel(bx + 1, by, pColor);
            }
          }
        }
      }

      uint16_t nextMask = getShapeMask(nextType, 0);
      uint16_t nextColor = pieceColors[nextType + 1];
      for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
          int bitIndex = 15 - (r * 4 + c);
          if ((nextMask >> bitIndex) & 1) {
            matrix.drawPixel(12 + c, 1 + r, nextColor);
          }
        }
      }

      matrix.drawFastHLine(12, 6, 4, col_wall);

      int levelProgress = (linesCleared % 5) + 1;
      for (int i = 0; i < levelProgress; i++) {
        matrix.drawFastHLine(13, 14 - i, 2, col_meter);
      }
    }

  public:
    void reset() {
      for (int y = 0; y < BOARD_H; y++) {
        for (int x = 0; x < BOARD_W; x++) {
          board[y][x] = 0;
        }
      }

      score = 0;
      highScore = loadHighScore(GAME_TETRIS);
      newHighScore = false;
      scoreSaved = false;
      linesCleared = 0;
      level = 1;
      softDropSteps = 0;
      gameOver = false;
      gravityInterval = 520;
      bagIndex = 7;

      nextType = drawFromBag();
      spawnPiece();
      lastDropTime = millis();
    }

    void update() {
      if (gameOver) {
        saveEndScore();
        renderEndScreen(false, score, highScore, newHighScore);
        clearLatchedPresses();
        matrix.show();
        pollButtonsFor(100);
        return;
      }

      handleInput();

      unsigned long now = millis();
      unsigned long activeDropInterval = downHeld ? 55 : gravityInterval;

      if (now - lastDropTime >= activeDropInterval) {
        lastDropTime = now;
        if (isValidPosition(curX, curY + 1, curRot)) {
          curY++;
          if (downHeld) {
            softDropSteps++;
            if (softDropSteps >= 4) {
              softDropSteps = 0;
              addScore(1UL);
            }
          }
        } else {
          lockPiece();
          if (!gameOver) {
            clearLines();
            spawnPiece();
          }
        }
      }

      if (!gameOver) {
        render();
      }

      matrix.show();
      pollButtonsFor(25);
    }
};