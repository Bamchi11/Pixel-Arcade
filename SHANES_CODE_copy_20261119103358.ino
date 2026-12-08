#include <Adafruit_GFX.h>
#include <Adafruit_NeoMatrix.h>
#include <Adafruit_NeoPixel.h>
#include "ArcadeSystem.h"

// Instantiate the master controller object globally.
// Unlike Java (which requires `ArcadeSystem arcade = new ArcadeSystem();`),
// C++ allocates this object directly in static memory on the Arduino.
ArcadeSystem arcade;

void setup() {
  // Runs once when the Arduino powers on or resets.
  // Initializes the LED matrix, button pins, and random number generator.
  arcade.begin();
}

void loop() {
  // Runs continuously thousands of times per second.
  // Delegates input checking, state transitions, and rendering to ArcadeSystem.
  arcade.update();
}