#pragma once
#include "Hardware.h"

/**
 * GalagaGame
 * Endless space shooter with randomized wave formations, multi-HP armored
 * bosses, escalating multi-ship dive attacks, multiple enemy bullets, and
 * balanced 4-digit scoring.
 */
class GalagaGame {
  private:
    struct Bullet {
      int x;
      int y;
      bool active;
    };

    struct EnemyBullet {
      int x;
      int y;
      bool active;
    };

    struct PowerUp {
      int x;
      int y;
      bool active;
    };

    struct Enemy {
      int gridX;
      int gridY;
      int x;
      int y;
      uint8_t hp;
      bool active;
      bool isDiving;
      int diveDirX;
    };

    static const int MAX_BULLETS       = 16;
    static const int MAX_ENEMY_BULLETS = 4;
    static const int MAX_ENEMIES       = 16;
    static const int MAX_SHOT_COUNT    = 4;

    int playerX = 7;
    int lives = 5;
    int shotCount = 1;
    unsigned long score = 0;
    unsigned long highScore = 0;
    bool newHighScore = false;
    bool scoreSaved = false;
    bool gameOver = false;
    int wave = 1;

    Bullet bullets[MAX_BULLETS];
    EnemyBullet enemyBullets[MAX_ENEMY_BULLETS];
    PowerUp powerUp = {0, 0, false};
    Enemy enemies[MAX_ENEMIES];

    int formationOffsetX = 0;
    int formationDir = 1;
    int maxFormationSwing = 2;
    bool powerUpFallTick = false;

    unsigned long lastTick = 0;
    unsigned long tickInterval = 120;
    unsigned long lastEnemyFireTime = 0;
    unsigned long enemyFireInterval = 1400;
    unsigned long lastDiveTime = 0;
    unsigned long diveInterval = 2200;

    uint16_t col_white      = matrix.Color(255, 255, 255);
    uint16_t col_lives      = matrix.Color(255, 0, 0);
    uint16_t col_ship_blue  = matrix.Color(0, 128, 255);
    uint16_t col_ship_red   = matrix.Color(255, 0, 60);
    uint16_t col_laser      = matrix.Color(255, 255, 0);
    uint16_t col_bug_yellow = matrix.Color(255, 220, 0);
    uint16_t col_bug_red    = matrix.Color(255, 50, 50);
    uint16_t col_boss_blue  = matrix.Color(0, 255, 200);
    uint16_t col_powerup    = matrix.Color(255, 0, 255);

    void addScore(unsigned long pts) {
      score += pts;
      if (score > 9999UL) score = 9999UL;
    }

    void saveEndScore() {
      if (scoreSaved) return;
      newHighScore = submitHighScore(GAME_GALAGA, score);
      highScore = loadHighScore(GAME_GALAGA);
      scoreSaved = true;
    }

    uint16_t getEnemyColor(uint8_t hp) {
      if (hp >= 3) return col_boss_blue;
      if (hp == 2) return col_bug_red;
      return col_bug_yellow;
    }

    void spawnBullet(int x, int y) {
      if (x < 0 || x >= SIZE) return;
      for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
          bullets[i].x = x;
          bullets[i].y = y;
          bullets[i].active = true;
          return;
        }
      }
    }

    void spawnEnemyBullet(int x, int y) {
      if (x < 0 || x >= SIZE || y >= SIZE) return;

      // Cap simultaneous enemy bullets based on current wave
      int maxAllowed = 1 + (wave / 2);
      if (maxAllowed > MAX_ENEMY_BULLETS) maxAllowed = MAX_ENEMY_BULLETS;

      int activeCount = 0;
      for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (enemyBullets[i].active) activeCount++;
      }
      if (activeCount >= maxAllowed) return;

      for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (!enemyBullets[i].active) {
          enemyBullets[i].x = x;
          enemyBullets[i].y = y;
          enemyBullets[i].active = true;
          return;
        }
      }
    }

    void firePlayerVolley() {
      if (shotCount == 1) {
        spawnBullet(playerX, 13);
      }
      else if (shotCount == 2) {
        spawnBullet(playerX - 1, 13);
        spawnBullet(playerX + 1, 13);
      }
      else if (shotCount == 3) {
        spawnBullet(playerX - 1, 13);
        spawnBullet(playerX, 13);
        spawnBullet(playerX + 1, 13);
      }
      else {
        spawnBullet(playerX - 2, 13);
        spawnBullet(playerX - 1, 13);
        spawnBullet(playerX + 1, 13);
        spawnBullet(playerX + 2, 13);
      }
    }

    void addEnemySlot(int& idx, int gx, int gy, uint8_t hp) {
      if (idx >= MAX_ENEMIES) return;
      enemies[idx].gridX = constrain(gx, 2, 13);
      enemies[idx].gridY = constrain(gy, 4, 10);
      enemies[idx].x = enemies[idx].gridX;
      enemies[idx].y = enemies[idx].gridY;
      enemies[idx].hp = hp;
      enemies[idx].active = true;
      enemies[idx].isDiving = false;
      enemies[idx].diveDirX = (random(0, 2) == 0) ? -1 : 1;
      idx++;
    }

    // Builds a fresh randomized wave formation with wave-scaled enemy HP and speed
    void initWave() {
      playerX = 7;

      for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
      for (int i = 0; i < MAX_ENEMY_BULLETS; i++) enemyBullets[i].active = false;
      for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].active = false;

      // Armor probabilities scale continuously with wave
      int hp2Chance = (wave == 1) ? 20 : (20 + (wave - 1) * 8);
      if (hp2Chance > 85) hp2Chance = 85;

      int hp3Chance = (wave < 2) ? 10 : (10 + (wave - 1) * 7);
      if (hp3Chance > 65) hp3Chance = 65;

      int formationStyle = (wave == 1) ? 0 : random(0, 5);
      int idx = 0;

      if (formationStyle == 0) {
        // Phalanx grid with randomized row count (3-4) and random gaps on higher waves
        int rows = (wave >= 3 && random(0, 2) == 0) ? 4 : 3;
        int startY = (rows == 4) ? 4 : 5;
        for (int r = 0; r < rows; r++) {
          for (int c = 0; c < 4; c++) {
            if (wave >= 3 && rows == 4 && random(0, 100) < 18) continue;
            uint8_t hp = 1;
            int roll = random(0, 100);
            if (r == 0 && roll < hp3Chance + 25) hp = 3;
            else if (roll < hp2Chance) hp = 2;
            addEnemySlot(idx, 2 + c * 3, startY + r * 2, hp);
          }
        }
      }
      else if (formationStyle == 1) {
        // V-Wing / Arrowhead pointing down toward the player
        const int vx[11] = { 7, 5, 9, 4, 10, 3, 11, 2, 12, 6, 8 };
        const int vy[11] = { 9, 8, 8, 7,  7, 6,  6, 5,  5, 6, 6 };
        for (int i = 0; i < 11; i++) {
          uint8_t hp = (i == 0 || i >= 9) ? ((random(0, 100) < hp3Chance + 20) ? 3 : 2)
                                          : ((random(0, 100) < hp2Chance) ? 2 : 1);
          addEnemySlot(idx, vx[i], vy[i], hp);
        }
      }
      else if (formationStyle == 2) {
        // Armored Diamond Core
        const int dx[12] = { 7, 8, 5, 10, 3, 12, 5, 10, 7, 8, 6, 9 };
        const int dy[12] = { 4, 4, 5,  5, 7,  7, 8,  8, 9, 9, 6, 6 };
        for (int i = 0; i < 12; i++) {
          uint8_t hp = 1;
          if (i >= 10) hp = 3;
          else if (random(0, 100) < hp2Chance) hp = 2;
          addEnemySlot(idx, dx[i], dy[i], hp);
        }
      }
      else if (formationStyle == 3) {
        // Twin Flanking Wings + Center Snipers
        for (int r = 0; r < 3; r++) {
          uint8_t flankHp = (random(0, 100) < hp2Chance) ? 2 : 1;
          addEnemySlot(idx, 2, 5 + r * 2, flankHp);
          addEnemySlot(idx, 4, 5 + r * 2, flankHp);
          addEnemySlot(idx, 11, 5 + r * 2, flankHp);
          addEnemySlot(idx, 13, 5 + r * 2, flankHp);
        }
        uint8_t bossHp = (random(0, 100) < hp3Chance + 20) ? 3 : 2;
        addEnemySlot(idx, 7, 4, bossHp);
        addEnemySlot(idx, 8, 4, bossHp);
      }
      else {
        // Randomized Symmetrical Swarm
        for (int r = 0; r < 3; r++) {
          for (int halfC = 0; halfC < 2; halfC++) {
            int gxLeft = 2 + halfC * 3 + random(0, 2);
            int gxRight = 15 - gxLeft;
            int gy = 5 + r * 2;
            uint8_t hp = 1;
            int roll = random(0, 100);
            if (roll < hp3Chance) hp = 3;
            else if (roll < hp3Chance + hp2Chance) hp = 2;

            addEnemySlot(idx, gxLeft, gy, hp);
            addEnemySlot(idx, gxRight, gy, hp);
          }
        }
      }

      // Safety fallback if random gaps left fewer than 6 enemies
      while (idx < 6) {
        addEnemySlot(idx, 3 + idx * 2, 6, 1);
      }

      formationOffsetX = 0;
      formationDir = (random(0, 2) == 0) ? 1 : -1;
      maxFormationSwing = (wave >= 4) ? 2 : 1;

      // Continuously scale formation speed, dive frequency, and fire frequency every wave
      int nextTick = 120 - (wave - 1) * 5;
      tickInterval = (nextTick < 42) ? 42 : nextTick;

      long nextDive = 2200L - (long)(wave - 1) * 110L;
      diveInterval = (nextDive < 550L) ? 550UL : (unsigned long)nextDive;

      long nextFire = 1400L - (long)(wave - 1) * 75L;
      enemyFireInterval = (nextFire < 400L) ? 400UL : (unsigned long)nextFire;
    }

  public:
    void reset() {
      score = 0;
      highScore = loadHighScore(GAME_GALAGA);
      newHighScore = false;
      scoreSaved = false;
      lives = 5;
      shotCount = 1;
      wave = 1;
      gameOver = false;
      powerUp.active = false;
      initWave();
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

      if ((leftHeld || leftJustPressed) && playerX > 1) playerX--;
      if ((rightHeld || rightJustPressed) && playerX < 14) playerX++;

      if (upJustPressed) {
        firePlayerVolley();
      }

      clearLatchedPresses();
      unsigned long now = millis();

      if (now - lastTick >= tickInterval) {
        lastTick = now;

        formationOffsetX += formationDir;
        if (formationOffsetX >= maxFormationSwing || formationOffsetX <= -maxFormationSwing) {
          formationDir *= -1;
        }

        int activeCount = 0;
        int divingCount = 0;

        for (int i = 0; i < MAX_ENEMIES; i++) {
          if (!enemies[i].active) continue;
          activeCount++;

          if (enemies[i].isDiving) {
            divingCount++;
            enemies[i].y++;

            // Higher-wave divers track player X more aggressively
            if (wave >= 3 || (enemies[i].y % 2 == 0)) {
              if (enemies[i].x < playerX) enemies[i].x++;
              else if (enemies[i].x > playerX) enemies[i].x--;
            }
            enemies[i].x = constrain(enemies[i].x, 0, 15);

            // Diving enemies can fire mid-dive on higher waves
            if (wave >= 2 && enemies[i].y == 9 && random(0, 100) < (25 + wave * 4)) {
              spawnEnemyBullet(enemies[i].x, enemies[i].y + 1);
            }

            if (enemies[i].y > 15) {
              enemies[i].isDiving = false;
              enemies[i].x = constrain(enemies[i].gridX + formationOffsetX, 0, 15);
              enemies[i].y = enemies[i].gridY;
            }
          } else {
            enemies[i].x = constrain(enemies[i].gridX + formationOffsetX, 0, 15);
            enemies[i].y = enemies[i].gridY;
          }
        }

        if (activeCount == 0) {
          addScore(15UL + (unsigned long)wave * 2UL);
          wave++;
          initWave();
        }

        // Launch multiple simultaneous divers as waves progress
        int maxDivers = 1 + (wave / 3);
        if (maxDivers > 4) maxDivers = 4;

        if (divingCount < maxDivers && (now - lastDiveTime > diveInterval)) {
          lastDiveTime = now;
          int startIdx = random(0, MAX_ENEMIES);
          for (int k = 0; k < MAX_ENEMIES; k++) {
            int cand = (startIdx + k) % MAX_ENEMIES;
            if (enemies[cand].active && !enemies[cand].isDiving) {
              enemies[cand].isDiving = true;
              break;
            }
          }
        }

        if (now - lastEnemyFireTime > enemyFireInterval) {
          lastEnemyFireTime = now;
          int startIdx = random(0, MAX_ENEMIES);
          for (int k = 0; k < MAX_ENEMIES; k++) {
            int shooter = (startIdx + k) % MAX_ENEMIES;
            if (enemies[shooter].active) {
              spawnEnemyBullet(enemies[shooter].x, enemies[shooter].y + 1);
              break;
            }
          }
        }

        for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
          if (enemyBullets[i].active) {
            enemyBullets[i].y++;
            if (enemyBullets[i].y > 15) enemyBullets[i].active = false;
          }
        }

        if (powerUp.active) {
          powerUpFallTick = !powerUpFallTick;
          if (powerUpFallTick) {
            powerUp.y++;
            if (powerUp.y > 15) powerUp.active = false;
          }
        }

        for (int i = 0; i < MAX_BULLETS; i++) {
          if (bullets[i].active) {
            bullets[i].y--;
            if (bullets[i].y < 0) bullets[i].active = false;
          }
        }
      }

      // Check player bullet collisions against multi-HP enemies
      for (int b = 0; b < MAX_BULLETS; b++) {
        if (!bullets[b].active) continue;
        for (int e = 0; e < MAX_ENEMIES; e++) {
          if (enemies[e].active) {
            int hitRadius = (shotCount == 1) ? 1 : 0;
            if (abs(bullets[b].x - enemies[e].x) <= hitRadius && bullets[b].y == enemies[e].y) {
              bullets[b].active = false;
              if (enemies[e].hp > 1) {
                enemies[e].hp--;
                addScore(3UL);
              } else {
                enemies[e].active = false;
                addScore(enemies[e].isDiving ? 10UL : 5UL);

                int puChance = 32 - (wave - 1) * 2;
                if (puChance < 12) puChance = 12;

                if (!powerUp.active && shotCount < MAX_SHOT_COUNT && random(0, 100) < puChance) {
                  powerUp.x = enemies[e].x;
                  powerUp.y = enemies[e].y;
                  powerUp.active = true;
                  powerUpFallTick = false;
                }
              }
              break;
            }
          }
        }
      }

      if (powerUp.active && powerUp.y >= 14 && abs(powerUp.x - playerX) <= 1) {
        powerUp.active = false;
        addScore(15UL);
        if (shotCount < MAX_SHOT_COUNT) {
          shotCount++;
        }
      }

      bool hit = false;
      for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (enemyBullets[i].active && abs(enemyBullets[i].x - playerX) <= 1 && enemyBullets[i].y >= 14) {
          hit = true;
          enemyBullets[i].active = false;
        }
      }
      for (int e = 0; e < MAX_ENEMIES; e++) {
        if (enemies[e].active && enemies[e].y >= 14 && abs(enemies[e].x - playerX) <= 1) {
          hit = true;
          enemies[e].active = false;
        }
      }

      if (hit) {
        lives--;
        matrix.fillScreen(matrix.Color(255, 0, 0));
        matrix.show();
        delay(200);
        if (lives <= 0) {
          gameOver = true;
          saveEndScore();
        }
      }

      if (!gameOver) {
        matrix.drawPixel(playerX, 14, col_white);
        matrix.drawPixel(playerX - 1, 15, col_ship_blue);
        matrix.drawPixel(playerX, 15, col_ship_red);
        matrix.drawPixel(playerX + 1, 15, col_ship_blue);

        for (int i = 0; i < MAX_BULLETS; i++) {
          if (bullets[i].active) {
            matrix.drawPixel(bullets[i].x, bullets[i].y, col_laser);
          }
        }

        for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
          if (enemyBullets[i].active) {
            matrix.drawPixel(enemyBullets[i].x, enemyBullets[i].y, col_bug_red);
          }
        }

        if (powerUp.active) {
          uint16_t flashColor = ((millis() / 90) % 2 == 0) ? col_powerup : col_white;
          matrix.drawPixel(powerUp.x, powerUp.y, flashColor);
        }

        for (int i = 0; i < MAX_ENEMIES; i++) {
          if (enemies[i].active) {
            matrix.drawPixel(enemies[i].x, enemies[i].y, getEnemyColor(enemies[i].hp));
          }
        }

        drawScore3x5(0, 0, score, col_white);
        for (int i = 0; i < lives; i++) {
          matrix.drawPixel(15 - i, 0, col_lives);
        }
      }

      matrix.show();
      pollButtonsFor(50);
    }
};