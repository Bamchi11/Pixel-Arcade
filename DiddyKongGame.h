#pragma once
#include "Hardware.h"

/**
 * DiddyKongGame
 * Encapsulates the 4-stage arcade platformer with a speedrun timer that
 * measures how quickly the player clears all 4 levels and saves the
 * fastest completion time (in tenths of a second) to Arduino EEPROM.
 */
class DiddyKongGame {
  private:
    struct Barrel     { int p; int m; bool side; bool active; };
    struct CementTub  { int x; int y; int dir; bool active; };
    struct Elevator   { int x; int y; int dir; };
    struct Fireball   { int x; int y; int dir; bool active; };
    struct Rivet      { int x; int y; bool active; };

    static const int MAX_BARRELS = 5;
    static const int FLOAT_DURATION = 2;
    static const unsigned long POWERUP_DURATION = 7000;

    int currentLevel = 1;
    bool gameOver = false;
    bool gameWon = false;

    unsigned long runStartTime = 0;
    unsigned long finalTimeTenths = 0;
    unsigned long bestTimeTenths = 0;
    bool newBestTime = false;
    bool recordSaved = false;

    int playerX = 2;
    int playerY = 14;
    int vY = 0;
    bool isGrounded = true;
    bool isOnLadder = false;
    int lives = 4;
    int ceilingFloatFrames = 0;

    bool hasPowerUp = false;
    unsigned long powerUpEndTime = 0;
    int powerUpX = 12;
    int powerUpY = 9;
    bool powerUpOnBoard = true;

    unsigned long lastSpawnTime = 0;
    unsigned long currentSpawnInterval = 3000;
    bool barrelTick = false;

    Barrel barrels[MAX_BARRELS];
    CementTub cementTubs[4];
    Elevator elevators[2];
    Fireball fireballs[3];
    Rivet rivets[8];

    uint16_t col_girder   = matrix.Color(0, 0, 255);
    uint16_t col_barrel   = matrix.Color(139, 69, 19);
    uint16_t col_player   = matrix.Color(0, 255, 0);
    uint16_t col_powered  = matrix.Color(255, 0, 0);
    uint16_t col_powerup  = matrix.Color(255, 255, 255);
    uint16_t col_peach    = matrix.Color(255, 0, 128);
    uint16_t col_lives    = matrix.Color(255, 0, 0);
    uint16_t col_ladder   = matrix.Color(255, 255, 0);
    uint16_t col_conveyor = matrix.Color(0, 200, 255);
    uint16_t col_elevator = matrix.Color(255, 165, 0);
    uint16_t col_fireball = matrix.Color(255, 80, 0);
    uint16_t col_rivet    = matrix.Color(255, 255, 0);

    unsigned long getElapsedTenths() {
      unsigned long elapsed = (millis() - runStartTime) / 100UL;
      return (elapsed == 0) ? 1UL : elapsed;
    }

    void finalizeRun(bool completedAllLevels) {
      if (recordSaved) return;
      finalTimeTenths = getElapsedTenths();
      if (completedAllLevels) {
        newBestTime = submitBestTime(GAME_DIDDY_KONG, finalTimeTenths);
      } else {
        newBestTime = false;
      }
      bestTimeTenths = loadHighScore(GAME_DIDDY_KONG);
      recordSaved = true;
    }

    void initLevel(int level) {
      playerX = 2;
      playerY = 14;
      vY = 0;
      isGrounded = true;
      isOnLadder = false;
      hasPowerUp = false;
      powerUpOnBoard = true;
      ceilingFloatFrames = 0;

      for (int i = 0; i < MAX_BARRELS; i++) barrels[i].active = false;

      if (level == 1) {
        powerUpX = 12; powerUpY = 9;
        currentSpawnInterval = random(2000, 5000);
      }
      else if (level == 2) {
        powerUpX = 1; powerUpY = 5;
        cementTubs[0] = {0, 10, 1, true};
        cementTubs[1] = {8, 10, 1, true};
        cementTubs[2] = {15, 6, -1, true};
        cementTubs[3] = {7, 6, -1, true};
      }
      else if (level == 3) {
        powerUpX = 14; powerUpY = 9;
        elevators[0] = {4, 14, -1};
        elevators[1] = {11, 2, 1};
        fireballs[0] = {1, 10, 1, true};
        fireballs[1] = {14, 6, -1, true};
        fireballs[2] = {2, 2, 1, true};
      }
      else if (level == 4) {
        powerUpX = 8; powerUpY = 5;
        int rIdx = 0;
        int rRows[4] = {15, 11, 7, 3};
        for (int i = 0; i < 4; i++) {
          rivets[rIdx++] = {4, rRows[i], true};
          rivets[rIdx++] = {11, rRows[i], true};
        }
        fireballs[0] = {0, 10, 1, true};
        fireballs[1] = {15, 6, -1, true};
        fireballs[2] = {0, 2, 1, true};
      }
    }

    void handleLifeLoss() {
      lives--;
      matrix.fillScreen(matrix.Color(255, 0, 0));
      matrix.show();
      delay(200);

      if (lives <= 0) {
        gameOver = true;
        finalizeRun(false);
      } else {
        initLevel(currentLevel);
      }
    }

    void triggerVictory() {
      gameWon = true;
      finalizeRun(true);
    }

    void nextLevel() {
      currentLevel++;
      if (currentLevel > 4) {
        triggerVictory();
      } else {
        matrix.fillScreen(matrix.Color(0, 255, 0));
        matrix.show();
        delay(300);
        initLevel(currentLevel);
      }
    }

    bool isGirderAt(int x, int y) {
      if (currentLevel == 1) {
        if (y == 2 && x >= 0 && x < 8)   return true;
        if (y == 3 && x >= 6 && x < 14)  return true;
        if (y == 6 && x >= 9 && x <= 15) return true;
        if (y == 7 && x >= 2 && x <= 9)  return true;
        if (y == 10 && x >= 0 && x < 8)  return true;
        if (y == 11 && x >= 6 && x < 14) return true;
        if (y == 14 && x >= 9 && x <= 15) return true;
        if (y == 15 && x >= 2 && x <= 9)  return true;
        return false;
      }
      else if (currentLevel == 2 || currentLevel == 4) {
        return (y == 15 || y == 11 || y == 7 || y == 3) && (x >= 0 && x <= 15);
      }
      else if (currentLevel == 3) {
        bool isGap = (x >= 4 && x <= 5) || (x >= 10 && x <= 11);
        if (!isGap && (y == 15 || y == 11 || y == 7 || y == 3)) return true;
        return false;
      }
      return false;
    }

    bool isLadderAt(int x, int y) {
      if (currentLevel == 1) {
        if (x == 7 && y == 2)               return true;
        if (x == 13 && y >= 3 && y <= 5)    return true;
        if (x == 9 && y == 6)               return true;
        if (x == 2 && y >= 7 && y <= 9)     return true;
        if (x == 7 && y == 10)              return true;
        if (x == 13 && y >= 11 && y <= 13)  return true;
        if (x == 9 && y == 14)              return true;
        return false;
      }
      else if (currentLevel == 2) {
        if (x == 2  && y >= 11 && y <= 14) return true;
        if (x == 13 && y >= 11 && y <= 14) return true;
        if (x == 7  && y >= 7  && y <= 10) return true;
        if (x == 13 && y >= 3  && y <= 6)  return true;
        if (x == 3  && y >= 0  && y <= 2)  return true;
        return false;
      }
      else if (currentLevel == 3) {
        if (x == 2  && y >= 11 && y <= 14) return true;
        if (x == 13 && y >= 7  && y <= 10) return true;
        if (x == 2  && y >= 3  && y <= 6)  return true;
        if (x == 3  && y >= 0  && y <= 2)  return true;
        return false;
      }
      else if (currentLevel == 4) {
        if (x == 4  && y >= 11 && y <= 14) return true;
        if (x == 11 && y >= 11 && y <= 14) return true;
        if (x == 1  && y >= 7  && y <= 10) return true;
        if (x == 14 && y >= 7  && y <= 10) return true;
        if (x == 4  && y >= 3  && y <= 6)  return true;
        if (x == 11 && y >= 3  && y <= 6)  return true;
        if (x == 3  && y >= 0  && y <= 2)  return true;
        return false;
      }
      return false;
    }

    bool isStandingOnElevator(int x, int y) {
      if (currentLevel != 3) return false;
      for (int i = 0; i < 2; i++) {
        if (x == elevators[i].x && y == elevators[i].y - 1) return true;
      }
      return false;
    }

    void spawnBarrel() {
      for (int i = 0; i < MAX_BARRELS; i++) {
        if (!barrels[i].active) {
          barrels[i].p = 0; barrels[i].m = 1;
          barrels[i].side = false; barrels[i].active = true;
          break;
        }
      }
    }

    void updateLevelEntities() {
      if (currentLevel == 1) {
        for (int i = 0; i < MAX_BARRELS; i++) {
          if (!barrels[i].active) continue;
          if (barrelTick) {
            if (barrels[i].p >= 15) barrels[i].side = true;
            else if (barrels[i].p <= 0) barrels[i].side = false;

            if (barrels[i].side) barrels[i].p--;
            else barrels[i].p++;

            if (!isGirderAt(barrels[i].p, barrels[i].m + 1) && barrels[i].m < 15) {
              barrels[i].m++;
            }
          }
          matrix.drawPixel(barrels[i].p, barrels[i].m, col_barrel);
          if (barrels[i].m >= 15 && barrels[i].p <= 1) {
            barrels[i].active = false;
          }
        }
      }
      else if (currentLevel == 2) {
        for (int i = 0; i < 4; i++) {
          if (!cementTubs[i].active) continue;
          if (barrelTick) {
            cementTubs[i].x += cementTubs[i].dir;
            if (cementTubs[i].x > 15) cementTubs[i].x = 0;
            if (cementTubs[i].x < 0) cementTubs[i].x = 15;
          }
          matrix.drawPixel(cementTubs[i].x, cementTubs[i].y, col_barrel);
        }
      }
      else if (currentLevel == 3) {
        if (barrelTick) {
          for (int i = 0; i < 2; i++) {
            elevators[i].y += elevators[i].dir;
            if (elevators[i].y > 14) elevators[i].y = 2;
            if (elevators[i].y < 2) elevators[i].y = 14;
          }
        }
        matrix.drawPixel(elevators[0].x, elevators[0].y, col_elevator);
        matrix.drawPixel(elevators[1].x, elevators[1].y, col_elevator);

        for (int i = 0; i < 3; i++) {
          if (!fireballs[i].active) continue;
          if (barrelTick) {
            fireballs[i].x += fireballs[i].dir;
            if (fireballs[i].x >= 15 || fireballs[i].x <= 0) fireballs[i].dir *= -1;
          }
          matrix.drawPixel(fireballs[i].x, fireballs[i].y, col_fireball);
        }
      }
      else if (currentLevel == 4) {
        for (int i = 0; i < 3; i++) {
          if (!fireballs[i].active) continue;
          if (barrelTick) {
            fireballs[i].x += fireballs[i].dir;
            if (fireballs[i].x >= 15 || fireballs[i].x <= 0) fireballs[i].dir *= -1;
          }
          matrix.drawPixel(fireballs[i].x, fireballs[i].y, col_fireball);
        }
      }
    }

    void checkCollisions() {
      if (powerUpOnBoard && playerX == powerUpX && playerY == powerUpY) {
        hasPowerUp = true;
        powerUpOnBoard = false;
        powerUpEndTime = millis() + POWERUP_DURATION;
      }

      if (currentLevel == 1) {
        for (int i = 0; i < MAX_BARRELS; i++) {
          if (barrels[i].active && playerX == barrels[i].p && playerY == barrels[i].m) {
            if (hasPowerUp) barrels[i].active = false;
            else { handleLifeLoss(); return; }
          }
        }
      }
      else if (currentLevel == 2) {
        for (int i = 0; i < 4; i++) {
          if (cementTubs[i].active && playerX == cementTubs[i].x && playerY == cementTubs[i].y) {
            if (hasPowerUp) cementTubs[i].active = false;
            else { handleLifeLoss(); return; }
          }
        }
      }
      else if (currentLevel == 3 || currentLevel == 4) {
        for (int i = 0; i < 3; i++) {
          if (fireballs[i].active && playerX == fireballs[i].x && playerY == fireballs[i].y) {
            if (hasPowerUp) fireballs[i].active = false;
            else { handleLifeLoss(); return; }
          }
        }
      }

      if (currentLevel == 4) {
        int activeCount = 0;
        for (int i = 0; i < 8; i++) {
          if (rivets[i].active) {
            if (playerX == rivets[i].x && (playerY == rivets[i].y || playerY == rivets[i].y - 1)) {
              rivets[i].active = false;
            } else {
              activeCount++;
            }
          }
        }
        if (activeCount == 0) {
          triggerVictory();
          return;
        }
      }

      if (playerX == 3 && (playerY == 0 || playerY == 1)) {
        if (currentLevel == 4) triggerVictory();
        else nextLevel();
      }
    }

    void handlePlayerMovementAndJump() {
      if (gameOver || gameWon) {
        clearLatchedPresses();
        return;
      }

      int nextX = playerX;
      int nextY = playerY;

      if (hasPowerUp && millis() >= powerUpEndTime) {
        hasPowerUp = false;
      }

      if (leftHeld || leftJustPressed) nextX--;
      else if (rightHeld || rightJustPressed) nextX++;

      if (upHeld || upJustPressed) {
        if (isLadderAt(playerX, playerY) || isLadderAt(playerX, playerY - 1)) {
          nextY--;
          isOnLadder = true;
          isGrounded = false;
          vY = 0;
          ceilingFloatFrames = 0;
        }
        else if (isGrounded && upJustPressed) {
          if (!hasPowerUp) {
            vY = -3;
            isGrounded = false;
            ceilingFloatFrames = 0;
          }
        }
      }
      else if (downHeld) {
        if (isLadderAt(playerX, playerY + 1) || isLadderAt(playerX, playerY)) {
          nextY++;
          isOnLadder = true;
          isGrounded = false;
          vY = 0;
          ceilingFloatFrames = 0;
        }
      }

      clearLatchedPresses();

      if (isOnLadder) {
        playerY = nextY;
        if (isGirderAt(playerX, playerY + 1)) {
          isOnLadder = false;
          isGrounded = true;
        }
        return;
      }

      if (nextX >= 0 && nextX < 16) {
        if (!isGirderAt(nextX, playerY)) {
          playerX = nextX;
        }
      }

      if (currentLevel == 2 && isGrounded && barrelTick) {
        if (playerY == 10) playerX++;
        else if (playerY == 6) playerX--;
        playerX = constrain(playerX, 0, 15);
      }

      if (currentLevel == 3) {
        for (int i = 0; i < 2; i++) {
          if (playerX == elevators[i].x && playerY == elevators[i].y - 1) {
            isGrounded = true;
            vY = 0;
            if (barrelTick) playerY = elevators[i].y - 1;
          }
        }
      }

      if (!isGrounded) {
        if (ceilingFloatFrames > 0) {
          ceilingFloatFrames--;
          if (ceilingFloatFrames == 0) vY = 1;
        }
        else if (vY < 0) {
          if (isGirderAt(playerX, playerY - 1)) {
            vY = 0;
            ceilingFloatFrames = FLOAT_DURATION;
          } else {
            playerY--;
            vY++;
          }
        }
        else {
          if (isGirderAt(playerX, playerY + 1) || isStandingOnElevator(playerX, playerY)) {
            isGrounded = true;
            vY = 0;
          } else if (playerY >= 15) {
            handleLifeLoss();
            return;
          } else {
            playerY++;
          }
        }
      }
      else {
        if (!isGirderAt(playerX, playerY + 1) && !isStandingOnElevator(playerX, playerY) && playerY < 15) {
          isGrounded = false;
          vY = 1;
        }
      }
    }

    void renderEnvironment() {
      if (currentLevel == 1) {
        for (int i = 0; i < 8; i++)    matrix.drawPixel(i, 2, col_girder);
        for (int k = 6; k < 14; k++)   matrix.drawPixel(k, 3, col_girder);
        for (int l = 15; l > 8; l--)   matrix.drawPixel(l, 6, col_girder);
        for (int g = 9; g > 1; g--)    matrix.drawPixel(g, 7, col_girder);
        for (int h = 0; h < 8; h++)    matrix.drawPixel(h, 10, col_girder);
        for (int o = 6; o < 14; o++)   matrix.drawPixel(o, 11, col_girder);
        for (int bn = 15; bn > 8; bn--) matrix.drawPixel(bn, 14, col_girder);
        for (int bs = 9; bs > 1; bs--)  matrix.drawPixel(bs, 15, col_girder);
      }
      else if (currentLevel == 2) {
        for (int x = 0; x < 16; x++) {
          matrix.drawPixel(x, 15, col_girder);
          matrix.drawPixel(x, 11, col_conveyor);
          matrix.drawPixel(x, 7, col_conveyor);
          matrix.drawPixel(x, 3, col_girder);
        }
        matrix.drawPixel(7, 9, col_girder);
        matrix.drawPixel(8, 9, col_girder);
        matrix.drawPixel(7, 10, col_girder);
        matrix.drawPixel(8, 10, col_girder);
        matrix.drawPixel(7, 8, col_fireball);
      }
      else if (currentLevel == 3 || currentLevel == 4) {
        for (int x = 0; x < 16; x++) {
          for (int y = 3; y <= 15; y += 4) {
            if (isGirderAt(x, y)) matrix.drawPixel(x, y, col_girder);
          }
        }
      }

      for (int x = 0; x < 16; x++) {
        for (int y = 0; y < 16; y++) {
          if (isLadderAt(x, y)) matrix.drawPixel(x, y, col_ladder);
        }
      }

      if (currentLevel == 4) {
        for (int i = 0; i < 8; i++) {
          if (rivets[i].active) matrix.drawPixel(rivets[i].x, rivets[i].y, col_rivet);
        }
      }

      matrix.drawPixel(3, 0, col_peach);
      matrix.drawPixel(3, 1, col_peach);
    }

    void drawLivesUI() {
      for (int i = 0; i < lives; i++) {
        matrix.drawPixel(15 - i, 0, col_lives);
      }
    }

  public:
    void reset() {
      currentLevel = 1;
      lives = 4;
      runStartTime = millis();
      finalTimeTenths = 0;
      bestTimeTenths = loadHighScore(GAME_DIDDY_KONG);
      newBestTime = false;
      recordSaved = false;
      gameOver = false;
      gameWon = false;
      initLevel(currentLevel);
    }

    void update() {
      if (gameOver || gameWon) {
        finalizeRun(gameWon);
        renderTimeEndScreen(gameWon, finalTimeTenths, bestTimeTenths, newBestTime);
        clearLatchedPresses();
        matrix.show();
        pollButtonsFor(100);
        return;
      }

      if (currentLevel == 1) {
        unsigned long currentMillis = millis();
        if (currentMillis - lastSpawnTime >= currentSpawnInterval) {
          lastSpawnTime = currentMillis;
          spawnBarrel();
          currentSpawnInterval = random(2000, 5000);
        }
      }

      renderEnvironment();

      if (powerUpOnBoard) {
        matrix.drawPixel(powerUpX, powerUpY, col_powerup);
      }

      barrelTick = !barrelTick;

      handlePlayerMovementAndJump();
      checkCollisions();

      if (!gameOver && !gameWon) {
        uint16_t playerColor = hasPowerUp ? col_powered : col_player;
        matrix.drawPixel(playerX, playerY, playerColor);
        drawLivesUI();
        updateLevelEntities();
      }

      matrix.show();
      pollButtonsFor(100);
    }
};