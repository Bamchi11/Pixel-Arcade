#pragma once
#include "Hardware.h"

/**
 * BreakoutGame
 * Endless procedural brick-breaker where every stage generates a new
 * randomized fortress with escalating 1-HP, 2-HP silver, and 3-HP gold
 * bricks, continuously faster ball physics, shrinking paddle at high stages,
 * and balanced 4-digit scoring.
 */
class BreakoutGame {
  private:
    struct Ball {
      float x;
      float y;
      float vx;
      float vy;
      bool active;
      bool stuckToPaddle;
    };

    struct PowerUp {
      int x;
      int y;
      uint8_t type; // 0 = Wide Paddle, 1 = Multi-Ball, 2 = Laser Cannons
      bool active;
    };

    struct LaserBolt {
      int x;
      int y;
      bool active;
    };

    static const int BRICK_ROWS    = 5;
    static const int BRICK_COLS    = 8;
    static const int MAX_BALLS     = 3;
    static const int MAX_POWERUPS  = 2;
    static const int MAX_LASERS    = 6;

    uint8_t bricks[BRICK_ROWS][BRICK_COLS];
    Ball balls[MAX_BALLS];
    PowerUp powerUps[MAX_POWERUPS];
    LaserBolt lasers[MAX_LASERS];

    int basePaddleWidth = 4;
    int paddleX = 6;
    int paddleWidth = 4;
    int lives = 4;
    int stage = 1;
    unsigned long score = 0;
    unsigned long highScore = 0;
    bool newHighScore = false;
    bool scoreSaved = false;
    bool gameOver = false;

    bool wideActive = false;
    unsigned long wideEndTime = 0;
    bool laserActive = false;
    unsigned long laserEndTime = 0;

    unsigned long lastBallTick = 0;
    unsigned long ballTickInterval = 56;
    unsigned long lastPowerUpTick = 0;

    uint16_t col_white       = matrix.Color(255, 255, 255);
    uint16_t col_lives       = matrix.Color(255, 0, 0);
    uint16_t col_paddle      = matrix.Color(0, 170, 255);
    uint16_t col_paddle_wide = matrix.Color(0, 255, 210);
    uint16_t col_laser_tip   = matrix.Color(255, 40, 40);
    uint16_t col_laser_beam  = matrix.Color(255, 230, 0);
    uint16_t col_ball        = matrix.Color(255, 255, 255);

    // 2-HP Silver Armor
    uint16_t col_silver_a    = matrix.Color(215, 225, 255);
    uint16_t col_silver_b    = matrix.Color(145, 160, 195);

    // 3-HP Gold Heavy Armor
    uint16_t col_gold_a      = matrix.Color(255, 200, 40);
    uint16_t col_gold_b      = matrix.Color(200, 140, 10);

    uint16_t col_pu_wide     = matrix.Color(0, 220, 255);
    uint16_t col_pu_multi    = matrix.Color(255, 0, 255);
    uint16_t col_pu_laser    = matrix.Color(255, 50, 0);

    void addScore(unsigned long pts) {
      score += pts;
      if (score > 9999UL) score = 9999UL;
    }

    void saveEndScore() {
      if (scoreSaved) return;
      newHighScore = submitHighScore(GAME_BREAKOUT, score);
      highScore = loadHighScore(GAME_BREAKOUT);
      scoreSaved = true;
    }

    uint16_t getBrickColor(int r, int c, uint8_t hp) {
      bool even = (c % 2 == 0);
      if (hp >= 3) {
        return even ? col_gold_a : col_gold_b;
      }
      if (hp == 2) {
        return even ? col_silver_a : col_silver_b;
      }
      if (r == 0) return even ? matrix.Color(255, 30, 30)  : matrix.Color(190, 15, 15);
      if (r == 1) return even ? matrix.Color(255, 135, 0)  : matrix.Color(195, 90, 0);
      if (r == 2) return even ? matrix.Color(255, 230, 0)  : matrix.Color(190, 165, 0);
      if (r == 3) return even ? matrix.Color(0, 230, 60)   : matrix.Color(0, 165, 40);
      return             even ? matrix.Color(0, 200, 255)  : matrix.Color(0, 140, 195);
    }

    void resetPaddleAndBall() {
      basePaddleWidth = (stage >= 8) ? 3 : 4;
      paddleWidth = basePaddleWidth;
      paddleX = (SIZE - paddleWidth) / 2;
      wideActive = false;
      laserActive = false;

      for (int i = 0; i < MAX_BALLS; i++) balls[i].active = false;
      for (int i = 0; i < MAX_POWERUPS; i++) powerUps[i].active = false;
      for (int i = 0; i < MAX_LASERS; i++) lasers[i].active = false;

      balls[0].x = paddleX + (paddleWidth * 0.5f);
      balls[0].y = 14.0f;
      balls[0].vx = 0.0f;
      balls[0].vy = 0.0f;
      balls[0].active = true;
      balls[0].stuckToPaddle = true;
    }

    // Procedurally generates a fresh, non-repeating fortress scaled to stageNum
    void initStage(int stageNum) {
      int activeRows = (stageNum == 1) ? 4 : 5;

      // Scaling probabilities with stage
      int fillChance = 62 + (stageNum * 3);
      if (fillChance > 94) fillChance = 94;

      int silverChance = (stageNum == 1) ? 0 : ((stageNum - 1) * 7);
      if (silverChance > 60) silverChance = 60;

      int goldChance = (stageNum < 3) ? 0 : ((stageNum - 2) * 5);
      if (goldChance > 45) goldChance = 45;

      // Random layout style per stage for strong visual variety
      int style = random(0, 5);
      int totalBricks = 0;

      for (int r = 0; r < BRICK_ROWS; r++) {
        if (r >= activeRows) {
          for (int c = 0; c < BRICK_COLS; c++) bricks[r][c] = 0;
          continue;
        }

        for (int halfC = 0; halfC < 4; halfC++) {
          int mirrorC = (BRICK_COLS - 1) - halfC;
          bool place = false;

          if (style == 0) {
            // Classic randomized fortress with stage-scaled density
            place = (random(0, 100) < fillChance);
          } else if (style == 1) {
            // Chevron / V-wedge with random armor pockets
            place = (halfC >= r - 1) && (random(0, 100) < (fillChance + 10));
          } else if (style == 2) {
            // Twin pillars with random horizontal bridges
            place = (halfC == 0 || halfC == 3 || r == 0 || random(0, 100) < (fillChance - 15));
          } else if (style == 3) {
            // Diamond core
            int dist = abs(r - 2) + abs(halfC - 3);
            place = (dist <= 3) || (random(0, 100) < (fillChance - 25));
          } else {
            // Staggered weave with random mutations
            bool weave = ((r + halfC) % 2 == 0);
            place = weave ? (random(0, 100) < 90) : (random(0, 100) < (fillChance - 30));
          }

          uint8_t hp = 0;
          if (place) {
            hp = 1;
            // Higher rows are more likely to carry heavy armor
            int rowBonus = (BRICK_ROWS - r) * 3;
            int roll = random(0, 100);
            if (roll < (goldChance + rowBonus / 2)) {
              hp = 3;
            } else if (roll < (goldChance + silverChance + rowBonus)) {
              hp = 2;
            }
            totalBricks += 2;
          }

          bricks[r][halfC] = hp;
          bricks[r][mirrorC] = hp;
        }
      }

      // On stage 4+, occasionally inject a few asymmetric wildcards so no two stages feel identical
      if (stageNum >= 4) {
        int mutations = random(1, 4);
        for (int m = 0; m < mutations; m++) {
          int mr = random(0, activeRows);
          int mc = random(0, BRICK_COLS);
          if (bricks[mr][mc] == 0) {
            bricks[mr][mc] = (stageNum >= 6 && random(0, 2) == 0) ? 2 : 1;
            totalBricks++;
          }
        }
      }

      // Guarantee a playable minimum brick count
      while (totalBricks < 12) {
        int rr = random(0, activeRows);
        int hc = random(0, 4);
        if (bricks[rr][hc] == 0) {
          bricks[rr][hc] = 1;
          bricks[rr][(BRICK_COLS - 1) - hc] = 1;
          totalBricks += 2;
        }
      }

      // Continuously scale ball speed down every single stage
      int speed = 56 - (stageNum - 1) * 2;
      ballTickInterval = (speed < 18) ? 18 : speed;

      resetPaddleAndBall();
    }

    void trySpawnPowerUp(int x, int y) {
      // Power-ups become slightly rarer as stages escalate
      int dropChance = 28 - (stage - 1) * 2;
      if (dropChance < 10) dropChance = 10;
      if (random(0, 100) >= dropChance) return;

      for (int i = 0; i < MAX_POWERUPS; i++) {
        if (!powerUps[i].active) {
          powerUps[i].x = constrain(x, 0, SIZE - 1);
          powerUps[i].y = y;
          powerUps[i].type = random(0, 3);
          powerUps[i].active = true;
          return;
        }
      }
    }

    void spawnLaser(int x, int y) {
      if (x < 0 || x >= SIZE) return;
      for (int i = 0; i < MAX_LASERS; i++) {
        if (!lasers[i].active) {
          lasers[i].x = x;
          lasers[i].y = y;
          lasers[i].active = true;
          return;
        }
      }
    }

    void activateMultiBall() {
      int sourceIdx = -1;
      for (int i = 0; i < MAX_BALLS; i++) {
        if (balls[i].active && !balls[i].stuckToPaddle) {
          sourceIdx = i;
          break;
        }
      }
      if (sourceIdx == -1) {
        for (int i = 0; i < MAX_BALLS; i++) {
          if (balls[i].active) {
            balls[i].stuckToPaddle = false;
            balls[i].vx = 0.45f;
            balls[i].vy = -0.95f;
            sourceIdx = i;
            break;
          }
        }
      }
      if (sourceIdx == -1) return;

      const float splitVX[2] = { -0.85f, 0.85f };
      int spawned = 0;
      for (int i = 0; i < MAX_BALLS && spawned < 2; i++) {
        if (!balls[i].active) {
          balls[i].x = balls[sourceIdx].x;
          balls[i].y = balls[sourceIdx].y;
          balls[i].vx = splitVX[spawned];
          balls[i].vy = -0.90f;
          balls[i].active = true;
          balls[i].stuckToPaddle = false;
          spawned++;
        }
      }
    }

    void applyPowerUp(uint8_t type) {
      addScore(10);

      unsigned long wideDur = 12000UL;
      unsigned long widePenalty = (unsigned long)(stage - 1) * 450UL;
      wideDur = (widePenalty >= 7000UL) ? 5000UL : (wideDur - widePenalty);

      unsigned long laserDur = 10000UL;
      unsigned long laserPenalty = (unsigned long)(stage - 1) * 400UL;
      laserDur = (laserPenalty >= 5500UL) ? 4500UL : (laserDur - laserPenalty);

      if (type == 0) {
        wideActive = true;
        wideEndTime = millis() + wideDur;
        paddleWidth = basePaddleWidth + 2;
        if (paddleX > SIZE - paddleWidth) {
          paddleX = SIZE - paddleWidth;
        }
      }
      else if (type == 1) {
        activateMultiBall();
      }
      else if (type == 2) {
        laserActive = true;
        laserEndTime = millis() + laserDur;
      }
    }

    void hitBrick(int r, int c, int dropX, int dropY) {
      if (r < 0 || r >= BRICK_ROWS || c < 0 || c >= BRICK_COLS) return;
      if (bricks[r][c] == 0) return;

      uint8_t prevHp = bricks[r][c];
      bricks[r][c]--;

      // Balanced 4-digit scoring: 2-4 pts per hit (+1 extra for armored hits)
      unsigned long pts = (r <= 1) ? 4UL : ((r <= 3) ? 3UL : 2UL);
      if (prevHp >= 2) pts += 1UL;
      addScore(pts);

      if (bricks[r][c] == 0) {
        trySpawnPowerUp(dropX, dropY);
      }
    }

    bool isStageCleared() {
      for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
          if (bricks[r][c] > 0) return false;
        }
      }
      return true;
    }

    void handleInput() {
      if ((leftHeld || leftJustPressed) && paddleX > 0) {
        paddleX--;
      }
      if ((rightHeld || rightJustPressed) && paddleX < SIZE - paddleWidth) {
        paddleX++;
      }

      for (int i = 0; i < MAX_BALLS; i++) {
        if (balls[i].active && balls[i].stuckToPaddle) {
          balls[i].x = paddleX + (paddleWidth * 0.5f) - 0.5f;
          balls[i].y = 14.0f;
        }
      }

      if (upJustPressed) {
        bool launched = false;
        for (int i = 0; i < MAX_BALLS; i++) {
          if (balls[i].active && balls[i].stuckToPaddle) {
            balls[i].stuckToPaddle = false;
            balls[i].vx = (random(0, 2) == 0) ? 0.55f : -0.55f;
            balls[i].vy = -0.95f;
            launched = true;
          }
        }

        if (!launched && laserActive) {
          spawnLaser(paddleX, 14);
          spawnLaser(paddleX + paddleWidth - 1, 14);
        }
      }

      clearLatchedPresses();
    }

    void stepBalls() {
      for (int i = 0; i < MAX_BALLS; i++) {
        if (!balls[i].active || balls[i].stuckToPaddle) continue;

        for (int step = 0; step < 2; step++) {
          float prevX = balls[i].x;
          float prevY = balls[i].y;
          float nextX = prevX + balls[i].vx * 0.5f;
          float nextY = prevY + balls[i].vy * 0.5f;

          if (nextX < 0.0f) {
            nextX = -nextX;
            balls[i].vx = fabs(balls[i].vx);
          } else if (nextX > 15.0f) {
            nextX = 30.0f - nextX;
            balls[i].vx = -fabs(balls[i].vx);
          }

          if (nextY < 1.0f) {
            nextY = 2.0f - nextY;
            balls[i].vy = fabs(balls[i].vy);
          }

          int px = constrain((int)(nextX + 0.5f), 0, 15);
          int py = (int)(nextY + 0.5f);

          if (py >= 2 && py < 2 + BRICK_ROWS) {
            int r = py - 2;
            int c = px / 2;
            if (c >= 0 && c < BRICK_COLS && bricks[r][c] > 0) {
              int prevPx = constrain((int)(prevX + 0.5f), 0, 15);
              int prevPy = (int)(prevY + 0.5f);
              int prevR = prevPy - 2;
              int prevC = prevPx / 2;

              if (prevR != r) {
                balls[i].vy = -balls[i].vy;
              } else if (prevC != c) {
                balls[i].vx = -balls[i].vx;
              } else {
                balls[i].vy = -balls[i].vy;
              }

              hitBrick(r, c, px, py);
              nextX = prevX;
              nextY = prevY;
            }
          }

          if (py >= 15 && balls[i].vy > 0.0f) {
            if (px >= paddleX && px < paddleX + paddleWidth) {
              float paddleCenter = paddleX + (paddleWidth - 1) * 0.5f;
              float norm = (nextX - paddleCenter) / (paddleWidth * 0.5f);
              norm = constrain(norm, -1.0f, 1.0f);

              balls[i].vx = norm * 1.05f;
              if (fabs(balls[i].vx) < 0.25f) {
                balls[i].vx = (balls[i].vx >= 0.0f) ? 0.25f : -0.25f;
              }
              balls[i].vy = -sqrt(max(0.45f, 1.35f - balls[i].vx * balls[i].vx));
              nextY = 14.4f;
            } else if (nextY > 15.6f) {
              balls[i].active = false;
              break;
            }
          }

          balls[i].x = nextX;
          balls[i].y = nextY;
        }
      }

      int activeBalls = 0;
      for (int i = 0; i < MAX_BALLS; i++) {
        if (balls[i].active) activeBalls++;
      }

      if (activeBalls == 0) {
        lives--;
        matrix.fillScreen(matrix.Color(255, 0, 0));
        matrix.show();
        delay(200);

        if (lives <= 0) {
          gameOver = true;
          saveEndScore();
        } else {
          resetPaddleAndBall();
        }
      }
    }

    void stepLasers() {
      for (int i = 0; i < MAX_LASERS; i++) {
        if (!lasers[i].active) continue;
        lasers[i].y--;
        if (lasers[i].y < 1) {
          lasers[i].active = false;
          continue;
        }

        if (lasers[i].y >= 2 && lasers[i].y < 2 + BRICK_ROWS) {
          int r = lasers[i].y - 2;
          int c = lasers[i].x / 2;
          if (c >= 0 && c < BRICK_COLS && bricks[r][c] > 0) {
            hitBrick(r, c, lasers[i].x, lasers[i].y);
            lasers[i].active = false;
          }
        }
      }
    }

    void stepPowerUps() {
      for (int i = 0; i < MAX_POWERUPS; i++) {
        if (!powerUps[i].active) continue;
        powerUps[i].y++;

        if (powerUps[i].y == 15 && powerUps[i].x >= paddleX && powerUps[i].x < paddleX + paddleWidth) {
          applyPowerUp(powerUps[i].type);
          powerUps[i].active = false;
        } else if (powerUps[i].y > 15) {
          powerUps[i].active = false;
        }
      }
    }

    void render() {
      for (int i = 0; i < lives; i++) {
        matrix.drawPixel(i, 0, col_lives);
      }
      if (wideActive) {
        matrix.drawPixel(14, 0, col_pu_wide);
      }
      if (laserActive) {
        matrix.drawPixel(15, 0, col_pu_laser);
      }

      for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
          uint8_t hp = bricks[r][c];
          if (hp > 0) {
            uint16_t bCol = getBrickColor(r, c, hp);
            matrix.drawPixel(c * 2, r + 2, bCol);
            matrix.drawPixel(c * 2 + 1, r + 2, bCol);
          }
        }
      }

      bool flash = ((millis() / 90) % 2 == 0);
      for (int i = 0; i < MAX_POWERUPS; i++) {
        if (!powerUps[i].active) continue;
        uint16_t baseCol = col_pu_wide;
        if (powerUps[i].type == 1) baseCol = col_pu_multi;
        else if (powerUps[i].type == 2) baseCol = col_pu_laser;

        matrix.drawPixel(powerUps[i].x, powerUps[i].y, flash ? col_white : baseCol);
      }

      for (int i = 0; i < MAX_LASERS; i++) {
        if (lasers[i].active) {
          matrix.drawPixel(lasers[i].x, lasers[i].y, col_laser_beam);
        }
      }

      uint16_t pCol = wideActive ? col_paddle_wide : col_paddle;
      for (int x = 0; x < paddleWidth; x++) {
        matrix.drawPixel(paddleX + x, 15, pCol);
      }
      if (laserActive) {
        matrix.drawPixel(paddleX, 15, col_laser_tip);
        matrix.drawPixel(paddleX + paddleWidth - 1, 15, col_laser_tip);
      }

      for (int i = 0; i < MAX_BALLS; i++) {
        if (balls[i].active) {
          int bx = constrain((int)(balls[i].x + 0.5f), 0, 15);
          int by = constrain((int)(balls[i].y + 0.5f), 0, 15);
          matrix.drawPixel(bx, by, col_ball);
        }
      }
    }

  public:
    void reset() {
      score = 0;
      highScore = loadHighScore(GAME_BREAKOUT);
      newHighScore = false;
      scoreSaved = false;
      lives = 4;
      stage = 1;
      gameOver = false;
      initStage(stage);
      lastBallTick = millis();
      lastPowerUpTick = millis();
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

      unsigned long now = millis();

      if (wideActive && now >= wideEndTime) {
        wideActive = false;
        paddleWidth = basePaddleWidth;
      }
      if (laserActive && now >= laserEndTime) {
        laserActive = false;
      }

      handleInput();

      if (now - lastBallTick >= ballTickInterval) {
        lastBallTick = now;
        stepLasers();
        stepBalls();

        if (!gameOver && isStageCleared()) {
          addScore(20UL + (unsigned long)stage * 5UL);
          stage++;
          matrix.fillScreen(matrix.Color(0, 255, 0));
          matrix.show();
          delay(250);
          initStage(stage);
        }
      }

      if (!gameOver && (now - lastPowerUpTick >= 180)) {
        lastPowerUpTick = now;
        stepPowerUps();
      }

      if (!gameOver) {
        render();
      }

      matrix.show();
      pollButtonsFor(25);
    }
};