// Shared packet format between the fly board and the dashboard board.
// Put an identical copy of this file in BOTH sketch folders.
// Clade code Opus 5.5 Assisted

#pragma once
#include <stdint.h>

#define FLY_MAGIC    0xF1  // first byte of every packet, so stray ESP-NOW traffic gets ignored
#define WIFI_CHANNEL 1     // both boards must sit on the same Wi-Fi channel for ESP-NOW

typedef struct __attribute__((packed)) {
  uint8_t  magic;       // always FLY_MAGIC
  uint8_t  anxiety;     // 0 to 100, computed on the fly board (same number that drives the wings)
  uint16_t distanceCm;  // latest ultrasonic reading, 0 = no echo / nobody in range
  uint32_t seq;         // counts up every packet, handy for spotting dropped packets
} FlyMessage;