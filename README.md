# Pixel Arcade — Arduino Source Code

This project is a six-game arcade system built around an Arduino-compatible controller and a 16×16 NeoPixel LED matrix. The main sketch starts the arcade controller, while separate header files organize the hardware support, menu, and individual games.

## Files

- `SHANES_CODE_copy_20261119103358.ino` — Main Arduino sketch. Creates the `ArcadeSystem` object and calls its startup and update functions.
- `ArcadeSystem.h` — Main arcade controller. Manages the menu, switches between games, draws menu cards, and displays saved records.
- `Hardware.h` — Shared hardware setup and utilities: LED matrix configuration, button input polling, score storage using EEPROM, and small-font display helpers.
- `GalagaGame.h` — Galaga-style game logic.
- `DiddyKongGame.h` — Donkey Kong-inspired platform game logic.
- `SnakeGame.h` — Snake game logic.
- `TetrisGame.h` — Tetris game logic.
- `BreakoutGame.h` — Breakout game logic.
- `PongGame.h` — Pong game logic.

## How the program is organized

The `.ino` file is the entry point. Arduino runs `setup()` once at startup; it calls `arcade.begin()` to initialize the system. Arduino then repeatedly runs `loop()`, which calls `arcade.update()`. The `ArcadeSystem` class coordinates the menu and active game. Each game is kept in its own class/header file, while `Hardware.h` provides shared access to the display, buttons, and saved high scores.

## Inputs and outputs

The shared hardware file configures a 16×16 NeoPixel matrix on digital pin 6 and directional buttons on pins 2, 3, 4, and 8. The buttons provide player input, the LED matrix displays the menu and gameplay, and EEPROM stores game records between sessions.

## Comments and documentation

The source files include comments describing the main classes, hardware setup, key functions, data structures, and selected game mechanics. The comments are part of the original project source; the code itself has not been rewritten in this package.

## Libraries

The sketch includes the Adafruit GFX, Adafruit NeoMatrix, Adafruit NeoPixel, and EEPROM libraries. Install the appropriate libraries and select the compatible board in the Arduino IDE before compiling.
