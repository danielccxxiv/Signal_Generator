
// loop_timing.h - Measures real wall-clock time per pipeline stage,
// to validate (or invalidate) the ~11.6ms buffer-fill budget that
// config.h's FFT_SAMPLES=512 choice assumes.

#ifndef LOOP_TIMING_H
#define LOOP_TIMING_H

#include <Arduino.h>

class LoopTiming {
public:
	explicit LoopTiming(uint16_t reportEveryNIterations = 100);

	// Call immediately before/after each stage you want timed.
	void startStage();
	void endStage(uint8_t stageIndex); // 0=I2S read, 1=FFT, 2=display

	// Call once per full loop iteration, after all stages are timed.
	// Returns true if a report was just printed (so the caller can
	// also push the same numbers to the OLED on that iteration only).
	bool tick();

	// Budget check: returns true if the most recently completed
	// report's average total time exceeds the buffer-fill budget.
	bool isOverBudget() const { return overBudget; }

	// Accessors for the last completed report - used to draw a summary
	// on the OLED without re-deriving anything.
	uint32_t lastAvgI2sUs() const { return lastReport.avgUs[0]; }
	uint32_t lastAvgFftUs() const { return lastReport.avgUs[1]; }
	uint32_t lastAvgDisplayUs() const { return lastReport.avgUs[2]; }
	uint32_t lastAvgTotalUs() const { return lastReport.avgTotalUs; }
	uint32_t lastMaxTotalUs() const { return lastReport.maxTotalUs; }

private:
	static constexpr uint8_t NUM_STAGES = 3;
	static constexpr const char *STAGE_NAMES[NUM_STAGES] = {"I2S read", "FFT compute",
															"Display draw"};

	struct Report {
		uint32_t avgUs[NUM_STAGES] = {0, 0, 0};
		uint32_t avgTotalUs = 0;
		uint32_t maxTotalUs = 0;
	};

	uint16_t reportEvery;
	uint16_t iterationCount = 0;

	uint32_t stageStartUs = 0;
	uint32_t sumUs[NUM_STAGES] = {0, 0, 0};
	uint32_t iterationTotalUs = 0;
	uint32_t sumTotalUs = 0;
	uint32_t maxTotalUsThisWindow = 0;

	Report lastReport;
	bool overBudget = false;

	void resetAccumulators();
	void printReport();
};

#endif
