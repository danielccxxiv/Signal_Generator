#include "loop_timing.h"
#include "config.h"

// Buffer-fill budget, computed the same way config.h's comments
// derive it: FFT_SAMPLES / SAMPLE_RATE_HZ, in microseconds. Defined
// here (not in config.h) since it's specific to interpreting timing
// results, not a hardware/display setting.
static constexpr uint32_t BUFFER_FILL_BUDGET_US = (uint32_t) ((float)FFT_SAMPLES / (float)SAMPLE_RATE_HZ * 1e6f);

LoopTiming::LoopTiming(uint16_t reportEveryNIterations) : reportEvery(reportEveryNIterations) {}

void LoopTiming::startStage() { stageStartUs = micros(); }

void LoopTiming::endStage(uint8_t stageIndex) {
	// micros() wraps around after ~71 minutes - subtraction still
	// gives the correct elapsed time across a wraparound because
	// unsigned integer subtraction wraps consistently, but ONLY if we
	// never let this run long enough to wrap mid-stage. A single
	// I2S/FFT/display stage is milliseconds, nowhere near 71 minutes,
	// so this is safe in practice; documented here rather than left
	// as something that "just happens to work."
	uint32_t elapsed = micros() - stageStartUs;
	if (stageIndex < NUM_STAGES) {
		sumUs[stageIndex] += elapsed;
		iterationTotalUs += elapsed;
	}
}

bool LoopTiming::tick() {
	sumTotalUs += iterationTotalUs;
	if (iterationTotalUs > maxTotalUsThisWindow) {
		maxTotalUsThisWindow = iterationTotalUs;
	}
	iterationTotalUs = 0;
	iterationCount++;

	if (iterationCount < reportEvery) {
		return false;
	}

	printReport();
	resetAccumulators();
	return true;
}

void LoopTiming::printReport() {
	for (uint8_t i = 0; i < NUM_STAGES; i++) {
		lastReport.avgUs[i] = sumUs[i] / iterationCount;
	}
	lastReport.avgTotalUs = sumTotalUs / iterationCount;
	lastReport.maxTotalUs = maxTotalUsThisWindow;

	overBudget = lastReport.avgTotalUs > BUFFER_FILL_BUDGET_US;

	Serial.println(F("--- Loop timing report ---"));
	for (uint8_t i = 0; i < NUM_STAGES; i++) {
		Serial.print(F("  "));
		Serial.print(STAGE_NAMES[i]);
		Serial.print(F(": avg "));
		Serial.print(lastReport.avgUs[i]);
		Serial.println(F(" us"));
	}
	Serial.print(F("  Total avg: "));
	Serial.print(lastReport.avgTotalUs);
	Serial.print(F(" us  |  Total max: "));
	Serial.print(lastReport.maxTotalUs);
	Serial.println(F(" us"));
	Serial.print(F("  Buffer-fill budget: "));
	Serial.print(BUFFER_FILL_BUDGET_US);
	Serial.println(F(" us"));

	if (overBudget) {
		Serial.println(F("  WARNING: average processing time EXCEEDS the buffer-fill "
						 "budget. Samples are likely being dropped/overwritten - "
						 "see README timing section for mitigation options."));
	} else {
		uint32_t headroomUs = BUFFER_FILL_BUDGET_US - lastReport.avgTotalUs;
		uint32_t headroomPct = (headroomUs * 100) / BUFFER_FILL_BUDGET_US;
		Serial.print(F("  OK: "));
		Serial.print(headroomUs);
		Serial.print(F(" us headroom ("));
		Serial.print(headroomPct);
		Serial.println(F("% of budget unused)."));
	}
	Serial.println();
}

void LoopTiming::resetAccumulators() {
	for (uint8_t i = 0; i < NUM_STAGES; i++) {
		sumUs[i] = 0;
	}
	sumTotalUs = 0;
	maxTotalUsThisWindow = 0;
	iterationCount = 0;
}
