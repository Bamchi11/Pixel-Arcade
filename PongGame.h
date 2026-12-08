#pragma once
#include "Hardware.h"

/**
 * PongGame
 * Encapsulates a 16x16 Pong match against an adaptive AI opponent with
 * ball spin physics, first-to-7 scoring, and persistent EEPROM win-streak tracking.
 */
class PongGame {
  private:
    static const int PADDLE_WIDTH = 4;
    static const int WIN_SCORE    = 7;

    int playerX = 6;
    int prevPlayerX = 6;
    int aiX = 6;
    int prevAiX = 6;

    int playerScore = 0;
    int aiScore = 0;
    unsigned long winStreak = 0;
    unsigned long bestWinStreak = 0;
    bool newHighScore = false;
    bool scoreSaved = false;
    bool gameOver = false;
    bool gameWon = false;

    float ballX = 7.5f;
    float ballY = 13.0f;
    float prevBallX = 7.5f;
    float prevBallY = 13.0f;
    float ballVX = 0.0f;
    float ballVY = 0.0f;
    float ballSpin = 0.0f;

    bool waitingToServe = true;
    bool playerServesNext = true;
    unsigned long serveReadyTime = 0;

    unsigned long lastBallTick = 0;
    unsigned long ballTickInterval = 65;
    unsigned long lastAiTick = 0;
    int aiAimOffset = 0;

    uint16_t col_white      = matrix.Color(255, 255, 255);
    uint16_t col_spin_ball  = matrix.Color(255, 235, 90);
    uint16_t col_trail      = matrix.Color(70, 75, 110);
    uint16_t col_player     = matrix.Color(0, 190, 255);
    uint16_t col_ai         = matrix.Color(255, 45, 45);
    uint16_t col_net        = matrix.Color(30, 35, 55);
    uint16_t col_pip_player = matrix.Color(0, 95, 140);
    uint16_t col_pip_ai     = matrix.Color(140, 25, 25);
    uint16_t col_lives      = matrix.Color(255, 0, 0);
    uint16_t col_winText    = matrix.Color(0, 255, 255);
    uint16_t col_gold       = matrix.Color(255, 210, 0);

    void recordMatchResult(bool playerWonMatch) {
      if (scoreSaved) return;
      if (playerWonMatch) {
        winStreak++;
        newHighScore = submitHighScore(GAME_PONG, winStreak);
      } else {
        winStreak = 0;
        newHighScore = false;
      }
      bestWinStreak = loadHighScore(GAME_PONG);
      scoreSaved = true;
    }

    void prepareServe(bool playerServes) {
      waitingToServe = true;
      playerServesNext = playerServes;
      ballSpin = 0.0f;
      ballVX = 0.0f;
      ballVY = 0.0f;
      ballTickInterval = 65;
      serveReadyTime = millis() + 450;

      if (playerServes) {
        ballX = playerX + (PADDLE_WIDTH * 0.5f) - 0.5f;
        ballY = 14.0f;
      } else {
        ballX = aiX + (PADDLE_WIDTH * 0.5f) - 0.5f;
        ballY = 1.0f;
      }
      prevBallX = ballX;
      prevBallY = ballY;
    }

    void launchBall() {
      waitingToServe = false;
      float dirX = (random(0, 2) == 0) ? -0.55f : 0.55f;
      ballVX = dirX;
      ballVY = playerServesNext ? -0.95f : 0.95f;
      ballSpin = 0.0f;
      lastBallTick = millis();
    }

    void stepAI() {
      prevAiX = aiX;

      if (random(0, 100) < 18) {
        aiAimOffset = random(-1, 2);
      }

      int targetCenter = 8;
      if (waitingToServe && !playerServesNext) {
        targetCenter = random(3, 13);
      } else if (ballVY < 0.0f) {
        targetCenter = (int)(ballX + 0.5f) + aiAimOffset;
      } else {
        targetCenter = 8;
      }

      int desiredX = constrain(targetCenter - (PADDLE_WIDTH / 2), 0, SIZE - PADDLE_WIDTH);
      if (aiX < desiredX) aiX++;
      else if (aiX > desiredX) aiX--;
    }

    void stepBall() {
      prevBallX = ballX;
      prevBallY = ballY;

      ballVX += ballSpin * 0.04f;
      ballVX = constrain(ballVX, -1.25f, 1.25f);

      for (int step = 0; step < 2; step++) {
        float nextX = ballX + ballVX * 0.5f;
        float nextY = ballY + ballVY * 0.5f;

        if (nextX < 0.0f) {
          nextX = -nextX;
          ballVX = fabs(ballVX) + (ballSpin * 0.15f);
          ballVX = constrain(ballVX, 0.25f, 1.25f);
          ballSpin *= 0.75f;
        } else if (nextX > 15.0f) {
          nextX = 30.0f - nextX;
          ballVX = -fabs(ballVX) + (ballSpin * 0.15f);
          ballVX = constrain(ballVX, -1.25f, -0.25f);
          ballSpin *= 0.75f;
        }

        int px = constrain((int)(nextX + 0.5f), 0, 15);
        int py = (int)(nextY + 0.5f);

        if (py >= 15 && ballVY > 0.0f) {
          if (px >= playerX && px < playerX + PADDLE_WIDTH) {
            float paddleCenter = playerX + (PADDLE_WIDTH - 1) * 0.5f;
            float norm = (nextX - paddleCenter) / (PADDLE_WIDTH * 0.5f);
            norm = constrain(norm, -1.0f, 1.0f);

            int swing = playerX - prevPlayerX;
            ballSpin = constrain((ballSpin * 0.4f) + (swing * 0.45f) + (norm * 0.25f), -1.0f, 1.0f);

            ballVX = constrain(norm * 0.95f + (swing * 0.20f), -1.15f, 1.15f);
            if (fabs(ballVX) < 0.22f) {
              ballVX = (ballVX >= 0.0f) ? 0.22f : -0.22f;
            }
            ballVY = -sqrt(max(0.50f, 1.30f - ballVX * ballVX));
            nextY = 14.3f;

            if (ballTickInterval > 36) ballTickInterval -= 2;
          } else if (nextY > 15.6f) {
            aiScore++;
            if (aiScore >= WIN_SCORE) {
              gameOver = true;
              recordMatchResult(false);
            } else {
              prepareServe(true);
            }
            return;
          }
        }

        if (py <= 0 && ballVY < 0.0f) {
          if (px >= aiX && px < aiX + PADDLE_WIDTH) {
            float aiCenter = aiX + (PADDLE_WIDTH - 1) * 0.5f;
            float norm = (nextX - aiCenter) / (PADDLE_WIDTH * 0.5f);
            norm = constrain(norm, -1.0f, 1.0f);

            int aiSwing = aiX - prevAiX;
            ballSpin = constrain((ballSpin * 0.4f) + (aiSwing * 0.40f) + (norm * 0.20f), -1.0f, 1.0f);

            ballVX = constrain(norm * 0.90f + (aiSwing * 0.15f), -1.15f, 1.15f);
            if (fabs(ballVX) < 0.22f) {
              ballVX = (ballVX >= 0.0f) ? 0.22f : -0.22f;
            }
            ballVY = sqrt(max(0.50f, 1.30f - ballVX * ballVX));
            nextY = 0.7f;

            if (ballTickInterval > 36) ballTickInterval -= 2;
          } else if (nextY < -0.6f) {
            playerScore++;
            if (playerScore >= WIN_SCORE) {
              gameWon = true;
              recordMatchResult(true);
            } else {
              prepareServe(false);
            }
            return;
          }
        }

        ballX = nextX;
        ballY = nextY;
      }
    }

    void render() {
      for (int x = 1; x < SIZE; x += 2) {
        matrix.drawPixel(x, 7, col_net);
        matrix.drawPixel(x + 1 < SIZE ? x + 1 : x, 8, col_net);
      }

      for (int i = 0; i < aiScore && i < 6; i++) {
        matrix.drawPixel(0, 1 + i, col_pip_ai);
      }
      for (int i = 0; i < playerScore && i < 6; i++) {
        matrix.drawPixel(0, 14 - i, col_pip_player);
      }

      if (!waitingToServe) {
        int tx = constrain((int)(prevBallX + 0.5f), 0, 15);
        int ty = constrain((int)(prevBallY + 0.5f), 0, 15);
        matrix.drawPixel(tx, ty, col_trail);
      }

      for (int i = 0; i < PADDLE_WIDTH; i++) {
        matrix.drawPixel(aiX + i, 0, col_ai);
        matrix.drawPixel(playerX + i, 15, col_player);
      }

      int bx = constrain((int)(ballX + 0.5f), 0, 15);
      int by = constrain((int)(ballY + 0.5f), 0, 15);
      uint16_t activeBallCol = (fabs(ballSpin) > 0.30f) ? col_spin_ball : col_white;
      matrix.drawPixel(bx, by, activeBallCol);
    }

  public:
    void reset() {
      playerScore = 0;
      aiScore = 0;
      bestWinStreak = loadHighScore(GAME_PONG);
      newHighScore = false;
      scoreSaved = false;
      gameOver = false;
      gameWon = false;

      playerX = 6;
      prevPlayerX = 6;
      aiX = 6;
      prevAiX = 6;

      prepareServe(true);
      lastAiTick = millis();
    }

    void update() {
      if (gameOver || gameWon) {
        recordMatchResult(gameWon);
        bool showBestPage = ((millis() / 1600) % 2 == 1);

        if (!showBestPage) {
          drawWord3x5(0, 1, gameWon ? "WIN!" : "OVER", gameWon ? col_winText : col_lives);
          drawScore3x5(2, 9, playerScore, col_player);
          matrix.drawFastHLine(7, 11, 2, col_white);
          drawScore3x5(11, 9, aiScore, col_ai);
        } else {
          if (newHighScore) {
            bool flash = ((millis() / 180) % 2 == 0);
            drawWord3x5(0, 1, "NEW!", flash ? col_gold : col_winText);
          } else {
            drawWord3x5(0, 1, "BEST", col_gold);
          }
          drawCenteredScore3x5(9, bestWinStreak, col_gold);
        }

        clearLatchedPresses();
        matrix.show();
        pollButtonsFor(100);
        return;
      }

      prevPlayerX = playerX;

      if ((leftHeld || leftJustPressed) && playerX > 0) {
        playerX--;
      }
      if ((rightHeld || rightJustPressed) && playerX < SIZE - PADDLE_WIDTH) {
        playerX++;
      }

      unsigned long now = millis();

      if (waitingToServe) {
        if (playerServesNext) {
          ballX = playerX + (PADDLE_WIDTH * 0.5f) - 0.5f;
          ballY = 14.0f;
          if (upJustPressed && now >= serveReadyTime) {
            launchBall();
          }
        } else {
          ballX = aiX + (PADDLE_WIDTH * 0.5f) - 0.5f;
          ballY = 1.0f;
          if (now >= serveReadyTime + 350) {
            launchBall();
          }
        }
      }

      clearLatchedPresses();

      unsigned long aiInterval = (playerScore > aiScore) ? 85 : 105;
      if (now - lastAiTick >= aiInterval) {
        lastAiTick = now;
        stepAI();
      }

      if (!waitingToServe && (now - lastBallTick >= ballTickInterval)) {
        lastBallTick = now;
        stepBall();
      }

      if (!gameOver && !gameWon) {
        render();
      }

      matrix.show();
      pollButtonsFor(25);
    }
};