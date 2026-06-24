/*
 * config.h - Pins and tunable constants for the ESP32 spectrum analyzer.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ---- I2S microphone pins (INMP441 or similar I2S MEMS mic) ----
// INMP441 wiring: SCK->BCLK, WS->LRCL, SD->DOUT. L/R tied to GND so
// the mic transmits on the left channel (see audio_input.cpp).
#define I2S_WS_PIN 25  // word select / LRCLK
#define I2S_SCK_PIN 26 // bit clock / BCLK
#define I2S_SD_PIN 22  // serial data from mic

// ---- OLED ----
#define OLED_I2C_ADDR 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

// ---- Sampling / FFT ----
// 44.1 kHz matches the Python prototype's sample rate, so the same
// band edges and intuitions carry over directly.
#define SAMPLE_RATE_HZ 44100

// FFT size is a power of 2 (required by arduinoFFT's radix-2
// algorithm). 512 is a deliberate choice, not the Python prototype's
// default: it's a tradeoff between frequency resolution and how
// often a new spectrum can be computed.
//   - Frequency resolution = SAMPLE_RATE_HZ / FFT_SAMPLES = ~86 Hz/bin
//     at 512 samples, vs ~10.8 Hz/bin if we matched the Python
//     prototype's habit of long buffers. Coarser resolution, but the
//     buffer fills in ~11.6ms instead of ~93ms, which matters for a
//     "real-time" display that should feel responsive.
//   - 512-point FFT computation on an ESP32 typically completes in a
//     few milliseconds, comfortably within the ~11.6ms budget before
//     the next buffer is ready - this is the actual constraint that
//     sized this number; see README for measured timing.
#define FFT_SAMPLES 512

// ---- Display ----
// Number of bars drawn across the OLED. Several raw FFT bins are
// grouped per bar (see spectrum_display.cpp) since 128px isn't wide
// enough to show 256 individual bins legibly.
#define NUM_DISPLAY_BARS 32
#define DISPLAY_MIN_DB 20.0f // floor for the bar graph scale
#define DISPLAY_MAX_DB 90.0f // ceiling for the bar graph scale

#endif
