#include "../source/gip_session_policy.h"
#ifdef NDEBUG
#error Session policy tests require assertions enabled
#endif
#include <assert.h>
#include <stdio.h>
#include <wchar.h>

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

static void TestConnectedMessageFormatting() {
	wchar_t buf[64];
	assert(XboxInputFormatConnectedMessage("Xbox Series X|S", 0, buf, 64));
	assert(wcscmp(buf, L"Xbox Series X|S connected (P1)") == 0);
	assert(XboxInputFormatConnectedMessage("Xbox One S", 3, buf, 64));
	assert(wcscmp(buf, L"Xbox One S connected (P4)") == 0);
	// Long name or null falls back cleanly to "Controller N connected".
	assert(XboxInputFormatConnectedMessage(0, 1, buf, 64));
	assert(wcscmp(buf, L"Controller 2 connected") == 0);
	assert(XboxInputFormatConnectedMessage("PowerA Xbox One Wired (1414134-01)", 0, buf, 64));
	assert(wcscmp(buf, L"Controller 1 connected") == 0);
	// Out-of-range player index rejected.
	assert(!XboxInputFormatConnectedMessage("Xbox Series X|S", 4, buf, 64));
}

static void TestConnectRumblePulse() {
	XboxInputConnectPulse pulse;
	pulse.Reset();
	uint8_t left = 99, right = 99;
	assert(!pulse.Poll(0, &left, &right));

	// Zero rumblePercent produces no pulse.
	pulse.Trigger(0);
	assert(!pulse.Poll(100, &left, &right));

	// Normal pulse at 100% -> right motor 35 for 180ms, then stop (0, 0).
	pulse.Trigger(100);
	assert(pulse.Poll(1000, &left, &right));
	assert(left == 0 && right == 35);
	assert(!pulse.Poll(1179, &left, &right));
	assert(pulse.Poll(1180, &left, &right));
	assert(left == 0 && right == 0);
	assert(!pulse.Poll(2000, &left, &right));

	// Title rumble overrides/cancels pulse immediately so stop doesn't stomp game rumble.
	pulse.Trigger(50);
	assert(pulse.Poll(3000, &left, &right));
	assert(left == 0 && right == 18);
	pulse.Cancel();
	assert(!pulse.Poll(3500, &left, &right));
}

static void TestUsbStoragePathDetection() {
	assert(XboxInputIsUsbStoragePath("Usb:\\XboxInput.ini"));
	assert(XboxInputIsUsbStoragePath("usb0:\\"));
	assert(XboxInputIsUsbStoragePath("UsbMu:\\XboxInput.ini"));
	assert(XboxInputIsUsbStoragePath("\\Device\\Mass0\\XboxInput\\"));
	assert(XboxInputIsUsbStoragePath("\\device\\mass1\\"));
	assert(!XboxInputIsUsbStoragePath("HDD:\\XboxInput.ini"));
	assert(!XboxInputIsUsbStoragePath("\\Device\\Harddisk0\\Partition1\\"));
	assert(!XboxInputIsUsbStoragePath("IntMu:\\"));
	assert(!XboxInputIsUsbStoragePath("XboxInputCfg:\\XboxInput.ini"));
	assert(!XboxInputIsUsbStoragePath(""));
	assert(!XboxInputIsUsbStoragePath(0));
}

int main() {
	TestChunkedAndNonChunkedAck();
	TestMidSessionReannouncePolicy();
	TestConnectedMessageFormatting();
	TestConnectRumblePulse();
	TestUsbStoragePathDetection();
	puts("PASS: GIP chunked/guide ACKs, mid-session ANNOUNCE reinit, USB path guard, connect toast, and rumble pulse");
	return 0;
}
