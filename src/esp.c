// WS2812 output for ESP32 boards using the Arduino ESP32 core's RMT API
// Requires Arduino ESP32 board support V3 or later
// (the legacy ESP-IDF driver/rmt.h used previously was removed in ESP-IDF 6, i.e. board support V4)
// Implements the RMT peripheral on Espressif SoCs
// Copyright (c) 2020 Lucian Copeland for Adafruit Industries

/* Uses code from Espressif RGB LED Strip demo and drivers
   Copyright 2015-2020 Espressif Systems (Shanghai) PTE LTD

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
*/

#if defined(ESP8266)
  // esp8266 ws2812 not supported

#elif defined(ESP32)

#include <Arduino.h>

// RMT tick is 100ns
#define WS2812_RMT_FREQ_HZ (10000000)

// pulse lengths in 100ns ticks
#define WS2812_T0H_TICKS (4)
#define WS2812_T0L_TICKS (8)
#define WS2812_T1H_TICKS (8)
#define WS2812_T1L_TICKS (4)

#define WS2811_T0H_TICKS (5)
#define WS2811_T0L_TICKS (20)
#define WS2811_T1H_TICKS (12)
#define WS2811_T1L_TICKS (13)

/**
   Send pixel data to the WS2812/WS2811 led(s). Blocks until all the data has been sent.
   The RMT channel stays allocated to the pin between calls. rmtInit() with unchanged settings reuses it.
   Called from ESP32_WS2812Flasher::show(), which handles the latch time between calls.

   @param pin -- the GPIO connected to the led data in
   @param pixels -- the bytes to send, in the order the led expects (GRB), each sent MSB first
   @param numBytes -- number of bytes in pixels, 3 per led. The RMT symbols are built on the stack,
                      32 bytes of stack per pixel byte, so this is only suitable for a few leds
   @param is800KHz -- non-zero for 800KHz WS2812 timing, 0 for 400KHz WS2811 timing
   @return nothing. If the RMT channel cannot be allocated, logs an error and the led is not updated
*/
void espShow(uint16_t pin, uint8_t *pixels, uint32_t numBytes, uint8_t is800KHz) {
  if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, WS2812_RMT_FREQ_HZ)) {
    log_e("WS2812 RMT init failed for GPIO%u", pin);
    return;
  }

  rmt_data_t bit0 = { .level0 = 1, .level1 = 0 }; // Logical 0
  rmt_data_t bit1 = { .level0 = 1, .level1 = 0 }; // Logical 1
  if (is800KHz) {
    bit0.duration0 = WS2812_T0H_TICKS;
    bit0.duration1 = WS2812_T0L_TICKS;
    bit1.duration0 = WS2812_T1H_TICKS;
    bit1.duration1 = WS2812_T1L_TICKS;
  } else {
    bit0.duration0 = WS2811_T0H_TICKS;
    bit0.duration1 = WS2811_T0L_TICKS;
    bit1.duration0 = WS2811_T1H_TICKS;
    bit1.duration1 = WS2811_T1L_TICKS;
  }

  rmt_data_t symbols[numBytes * 8];
  size_t num = 0;
  for (uint32_t n = 0; n < numBytes; n++) {
    for (int i = 7; i >= 0; i--) { // MSB first
      symbols[num++] = (pixels[n] & (1 << i)) ? bit1 : bit0;
    }
  }
  rmtWrite(pin, symbols, num, RMT_WAIT_FOR_EVER);
}

#else
#error "Only ESP8266 and ESP32 and ESP32 C3/S2/S3 etc boards supported"
#endif
