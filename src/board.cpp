#include "board.h"

void boardStatusLedBegin() {
  if (!kStatusLedIsRgb) pinMode(kStatusLedPin, OUTPUT);
}

void boardStatusLed(bool on) {
  if (kStatusLedIsRgb) {
    // WS2812 RGB LED: a dim green when on, off otherwise.
    rgbLedWrite(kStatusLedPin, 0, on ? 32 : 0, 0);
  } else {
    digitalWrite(kStatusLedPin, on ? HIGH : LOW);
  }
}
