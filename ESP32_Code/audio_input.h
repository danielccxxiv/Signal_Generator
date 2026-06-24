/*
 * audio_input.h - I2S microphone sampling.
 *
 * Wraps the ESP32's I2S driver to fill a fixed-size buffer of audio
 * samples. Isolates the I2S driver calls so the rest of the firmware
 * just asks for "the next block of samples" without knowing about
 * DMA buffers or I2S configuration structs.
 */

#ifndef AUDIO_INPUT_H
#define AUDIO_INPUT_H

#include "config.h"
#include <Arduino.h>
#include <driver/i2s.h>

class AudioInput {
public:
	bool begin();

	// Fills sampleBuffer with `count` samples, scaled to floats in
	// roughly [-1.0, 1.0]. Returns true if a full block was read.
	// This call blocks briefly (I2S read with a timeout) rather than
	// being purely non-blocking - acceptable here since the main loop
	// has nothing else to do while waiting for audio anyway.
	bool readBlock(float *sampleBuffer, size_t count);

private:
	static constexpr i2s_port_t I2S_PORT = I2S_NUM_0;
	bool initialized = false;
};

#endif
