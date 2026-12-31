#include "../source/gip_session_policy.h"
#ifdef NDEBUG
#error Session policy tests require assertions enabled
#endif
#include <assert.h>
#include <stdio.h>

static void TestChunkedAndNonChunkedAck() {
	uint32_t chunkTotal = 0;
	uint8_t payload[9];

	// Chunk 1 of IDENTIFY: total = 235 (0xEB), packetLength = 58 (0x3A), remaining = 177 (0xB1).
	XboxInputBuildGipAckPayload(0x04, 0xF0, 58, 235, &chunkTotal, payload);
	assert(chunkTotal == 235);
	const uint8_t expectedChunk1[9] = { 0x00, 0x04, 0x20, 0x3A, 0x00, 0x00, 0x00, 0xB1, 0x00 };
	assert(memcmp(payload, expectedChunk1, sizeof(payload)) == 0);

	// Chunk 2 of IDENTIFY: offset = 58, packetLength = 58 -> received = 116 (0x74), remaining = 119 (0x77).
	XboxInputBuildGipAckPayload(0x04, 0xB0, 58, 58, &chunkTotal, payload);
	const uint8_t expectedChunk2[9] = { 0x00, 0x04, 0x20, 0x74, 0x00, 0x00, 0x00, 0x77, 0x00 };
	assert(memcmp(payload, expectedChunk2, sizeof(payload)) == 0);

	// Non-chunked Guide virtual key (0x07, opts = 0x30, len = 2) must ACK len=2, remaining=0
	// and MUST NOT use leftover chunkTotal (235)! Matches Linux xpadone_ack_mode_report.
	XboxInputBuildGipAckPayload(0x07, 0x30, 2, 0, &chunkTotal, payload);
	const uint8_t expectedGuide[9] = { 0x00, 0x07, 0x20, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00 };
	assert(memcmp(payload, expectedGuide, sizeof(payload)) == 0);
	assert(chunkTotal == 235); // Left untouched by non-chunked ACK.
}

static void TestMidSessionReannouncePolicy() {
	bool reinit = false;
	// Initial ANNOUNCE always triggers IDENTIFY.
	assert(XboxInputShouldSendIdentifyOnAnnounce(false, false, false, 0, 100, &reinit));
	assert(!reinit);
	// Duplicate ANNOUNCE within 1000ms while waiting for reply is rate-limited.
	assert(!XboxInputShouldSendIdentifyOnAnnounce(true, false, false, 100, 999, &reinit));
	// Retry after 1000ms if no reply yet.
	assert(XboxInputShouldSendIdentifyOnAnnounce(true, false, false, 100, 1100, &reinit));
	assert(!reinit);
	// Mid-session ANNOUNCE within 1000ms of startup is ignored.
	assert(!XboxInputShouldSendIdentifyOnAnnounce(true, true, true, 1100, 2000, &reinit));
	// Mid-session ANNOUNCE after >=1000ms triggers seamless re-initialization!
	assert(XboxInputShouldSendIdentifyOnAnnounce(true, true, true, 1100, 2100, &reinit));
	assert(reinit);
	// Tick rollover check.
	assert(XboxInputShouldSendIdentifyOnAnnounce(true, true, true, 0xFFFFFE00u, 0x200u, &reinit));
	assert(reinit);
}

int main() {
	TestChunkedAndNonChunkedAck();
	TestMidSessionReannouncePolicy();
	puts("PASS: GIP chunked/guide ACKs and mid-session ANNOUNCE reinit");
	return 0;
}
