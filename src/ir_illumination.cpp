#include "ir_illumination.h"

#include <Arduino.h>
#include "board_pins.h"

namespace ir_illumination {

void begin() {
  pinMode(board::kIrLedPin, OUTPUT);
  digitalWrite(board::kIrLedPin, !board::kIrLedActiveLevel);
}

void setEnabled(bool enabled) {
  digitalWrite(board::kIrLedPin, enabled ? board::kIrLedActiveLevel : !board::kIrLedActiveLevel);
}

void shutdown() {
  setEnabled(false);
}

}  // namespace ir_illumination
