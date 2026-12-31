#include "../source/gip_read_resilience.h"
#ifdef NDEBUG
#error Read resilience tests require assertions enabled
#endif
#include <assert.h>
#include <stdio.h>

static void TestSpacedIdleZlpsNeverKillController() {
	XboxInputReadResilience r;
	r.Reset(1000);
	uint32_t tick = 1000;
	// 1000 consecutive idle ZLPs (status == 0, empty payload) spaced >= 4ms apart
	// must never trigger recovery pause or permanent stop.
	for (unsigned i = 0; i < 1000; ++i) {
		r.NoteSubmit(tick);
		tick += 4;
		assert(r.OnCompletion(0, false, tick) == XBOXINPUT_READ_REARM_NOW);
		assert(!r.recoveryPending && !r.permanentlyStopped);
	}
}

static void TestRapidDisconnectStormStopsDpcImmediatelyAndRecovers() {
	XboxInputReadResilience r;
	r.Reset(5000);
	// 4 rapid failures within the same millisecond must pause DPC re-arming
	// immediately (preserving disconnect-freeze protection).
	r.NoteSubmit(5000);
	assert(r.OnCompletion(-1, false, 5000) == XBOXINPUT_READ_REARM_NOW);
	r.NoteSubmit(5000);
	assert(r.OnCompletion(-1, false, 5000) == XBOXINPUT_READ_REARM_NOW);
	r.NoteSubmit(5000);
	assert(r.OnCompletion(-1, false, 5001) == XBOXINPUT_READ_REARM_NOW);
	r.NoteSubmit(5001);
	assert(r.OnCompletion(-1, false, 5001) == XBOXINPUT_READ_PAUSE_FOR_RECOVERY);
	assert(r.recoveryPending && !r.permanentlyStopped);
	assert(r.recoveryAttempts == 1);
	assert(!r.IsRecoveryDue(5100));
	assert(r.IsRecoveryDue(5101));

	// Transient glitch clears: passive worker re-arms and receives valid data.
	r.BeginRecoverySubmit(5101);
	assert(!r.recoveryPending);
	assert(r.OnCompletion(0, true, 5105) == XBOXINPUT_READ_REARM_NOW);
	assert(r.recoveryAttempts == 0 && !r.permanentlyStopped);
}

static void TestRapidEmptyStormAlsoBounded() {
	XboxInputReadResilience r;
	r.Reset(100);
	// Even with status == 0, rapid empty completions (<2ms) must pause DPC
	// re-arming after 4 iterations so raised IRQL can never spin.
	for (unsigned i = 0; i < 3; ++i) {
		r.NoteSubmit(100);
		assert(r.OnCompletion(0, false, 100) == XBOXINPUT_READ_REARM_NOW);
	}
	r.NoteSubmit(100);
	assert(r.OnCompletion(0, false, 100) == XBOXINPUT_READ_PAUSE_FOR_RECOVERY);
}

static void TestEscalatingBackoffAndPermanentStop() {
	XboxInputReadResilience r;
	uint32_t tick = 0xFFFFFF80u; // Also verifies 32-bit tick rollover safety.
	r.Reset(tick);
	const uint32_t expectedDelays[4] = { 100, 200, 400, 800 };
	for (unsigned attempt = 0; attempt < 4; ++attempt) {
		for (unsigned i = 0; i < 3; ++i) {
			r.NoteSubmit(tick);
			assert(r.OnCompletion(-1, false, tick) == XBOXINPUT_READ_REARM_NOW);
		}
		r.NoteSubmit(tick);
		assert(r.OnCompletion(-1, false, tick) == XBOXINPUT_READ_PAUSE_FOR_RECOVERY);
		assert(r.recoveryAttempts == attempt + 1);
		assert(!r.IsRecoveryDue(tick + expectedDelays[attempt] - 1));
		assert(r.IsRecoveryDue(tick + expectedDelays[attempt]));
		tick += expectedDelays[attempt];
		r.BeginRecoverySubmit(tick);
	}
	// After 4 failed recovery attempts, the next burst stops permanently.
	for (unsigned i = 0; i < 3; ++i) {
		r.NoteSubmit(tick);
		assert(r.OnCompletion(-1, false, tick) == XBOXINPUT_READ_REARM_NOW);
	}
	r.NoteSubmit(tick);
	assert(r.OnCompletion(-1, false, tick) == XBOXINPUT_READ_STOP_PERMANENTLY);
	assert(r.permanentlyStopped && !r.recoveryPending);
	assert(r.OnCompletion(0, true, tick + 10) == XBOXINPUT_READ_STOP_PERMANENTLY);
}

static void TestSpacedHardErrorsTriggerRecovery() {
	XboxInputReadResilience r;
	uint32_t tick = 1000;
	r.Reset(tick);
	for (unsigned i = 0; i < 7; ++i) {
		r.NoteSubmit(tick);
		tick += 10;
		assert(r.OnCompletion(-5, false, tick) == XBOXINPUT_READ_REARM_NOW);
	}
	r.NoteSubmit(tick);
	tick += 10;
	assert(r.OnCompletion(-5, false, tick) == XBOXINPUT_READ_PAUSE_FOR_RECOVERY);
	r.Cancel();
	assert(r.permanentlyStopped && !r.recoveryPending);
	assert(!r.IsRecoveryDue(tick + 10000));
}

int main() {
	TestSpacedIdleZlpsNeverKillController();
	TestRapidDisconnectStormStopsDpcImmediatelyAndRecovers();
	TestRapidEmptyStormAlsoBounded();
	TestEscalatingBackoffAndPermanentStop();
	TestSpacedHardErrorsTriggerRecovery();
	puts("PASS: read resilience handles idle ZLPs, rapid disconnect storms, backoff recovery, rollover, and permanent retirement");
	return 0;
}
