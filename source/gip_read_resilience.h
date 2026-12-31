#ifndef XBOXINPUT_GIP_READ_RESILIENCE_H
#define XBOXINPUT_GIP_READ_RESILIENCE_H

#include <stdint.h>

// XDK-neutral interrupt-IN resilience policy.
//
// Preserves the disconnect-freeze guard (never spin-rearm at raised IRQL when
// transfers fail or return empty back-to-back) while allowing:
//   1. Spaced-out zero-length/empty completions (status == 0, elapsed >= 2ms)
//      while a wired controller is idle, without permanently killing reads.
//   2. Bounded passive-level backoff recovery (100/200/400/800ms) via USB DPC
//      for transient bus glitches, with clean permanent stop if the device is
//      truly gone.
enum XboxInputReadDecision {
	XBOXINPUT_READ_REARM_NOW = 0,
	XBOXINPUT_READ_PAUSE_FOR_RECOVERY,
	XBOXINPUT_READ_STOP_PERMANENTLY,
};

struct XboxInputReadResilience {
	enum {
		RAPID_THRESHOLD_MS = 2,
		MAX_RAPID_UNPRODUCTIVE = 4,
		MAX_SPACED_HARD_ERRORS = 8,
		MAX_RECOVERY_ATTEMPTS = 4,
		INITIAL_BACKOFF_MS = 100,
	};

	uint32_t lastSubmitTick;
	uint32_t consecutiveRapidUnproductive;
	uint32_t consecutiveHardErrors;
	uint32_t recoveryAttempts;
	uint32_t recoveryDueTick;
	bool recoveryPending;
	bool permanentlyStopped;

	void Reset(uint32_t now) {
		lastSubmitTick = now;
		consecutiveRapidUnproductive = 0;
		consecutiveHardErrors = 0;
		recoveryAttempts = 0;
		recoveryDueTick = 0;
		recoveryPending = false;
		permanentlyStopped = false;
	}

	void NoteSubmit(uint32_t now) {
		lastSubmitTick = now;
	}

	XboxInputReadDecision OnCompletion(int32_t status, bool hasPayload, uint32_t now) {
		if (permanentlyStopped)
			return XBOXINPUT_READ_STOP_PERMANENTLY;

		if (status == 0 && hasPayload) {
			consecutiveRapidUnproductive = 0;
			consecutiveHardErrors = 0;
			recoveryAttempts = 0;
			recoveryPending = false;
			return XBOXINPUT_READ_REARM_NOW;
		}

		const uint32_t elapsed = (uint32_t)(now - lastSubmitTick);
		if (elapsed < RAPID_THRESHOLD_MS)
			++consecutiveRapidUnproductive;
		else
			consecutiveRapidUnproductive = 0;

		if (status != 0)
			++consecutiveHardErrors;
		else
			consecutiveHardErrors = 0;

		if (consecutiveRapidUnproductive >= MAX_RAPID_UNPRODUCTIVE ||
			consecutiveHardErrors >= MAX_SPACED_HARD_ERRORS) {
			consecutiveRapidUnproductive = 0;
			consecutiveHardErrors = 0;
			if (recoveryAttempts >= MAX_RECOVERY_ATTEMPTS) {
				recoveryPending = false;
				permanentlyStopped = true;
				return XBOXINPUT_READ_STOP_PERMANENTLY;
			}
			const uint32_t delayMs = (uint32_t)INITIAL_BACKOFF_MS << recoveryAttempts;
			++recoveryAttempts;
			recoveryDueTick = now + delayMs;
			recoveryPending = true;
			return XBOXINPUT_READ_PAUSE_FOR_RECOVERY;
		}

		return XBOXINPUT_READ_REARM_NOW;
	}

	bool IsRecoveryDue(uint32_t now) const {
		return recoveryPending && !permanentlyStopped &&
			(int32_t)(now - recoveryDueTick) >= 0;
	}

	void BeginRecoverySubmit(uint32_t now) {
		recoveryPending = false;
		lastSubmitTick = now;
	}

	void Cancel() {
		recoveryPending = false;
		permanentlyStopped = true;
	}
};

#endif
