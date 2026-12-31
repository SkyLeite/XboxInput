#ifndef XBOXINPUT_GIP_SESSION_POLICY_H
#define XBOXINPUT_GIP_SESSION_POLICY_H

#include <stdint.h>
#include <string.h>

// XDK-neutral GIP session helpers:
//   - ACK payload construction for both chunked (IDENTIFY) and non-chunked
//     (Guide virtual key 0x07, status 0x03) internal packets.
//   - Mid-session ANNOUNCE re-initialization policy when a wired controller
//     resets its GIP state machine without a USB bus detach.
//   - Connect feedback formatting and gentle haptic confirmation pulse state.

enum XboxInputGipAckConstants {
	XBOXINPUT_GIP_OPT_ACK         = 0x10,
	XBOXINPUT_GIP_OPT_INTERNAL    = 0x20,
	XBOXINPUT_GIP_OPT_CHUNK_START = 0x40,
	XBOXINPUT_GIP_OPT_CHUNK       = 0x80,
	XBOXINPUT_GIP_OPT_CLIENT_MASK = 0x0F,
};

// Build the 9-byte GIP_CMD_ACKNOWLEDGE payload and update chunkTotal for
// chunked transfers. Non-chunked packets always acknowledge packetLength with
// remaining == 0 and never touch chunkTotal.
static inline void XboxInputBuildGipAckPayload(uint8_t command, uint8_t options,
	uint32_t packetLength, uint32_t chunkOffset, uint32_t* chunkTotal,
	uint8_t payload[9]) {
	uint32_t received = packetLength;
	uint32_t remaining = 0;

	if (options & XBOXINPUT_GIP_OPT_CHUNK) {
		uint32_t total = chunkTotal ? *chunkTotal : 0;
		if (options & XBOXINPUT_GIP_OPT_CHUNK_START) {
			total = chunkOffset;
			if (chunkTotal)
				*chunkTotal = total;
			received = packetLength;
		}
		else {
			received = chunkOffset + packetLength;
		}
		remaining = (total > received) ? (total - received) : 0;
	}

	const uint8_t client = (uint8_t)(options & XBOXINPUT_GIP_OPT_CLIENT_MASK);
	payload[0] = 0x00;
	payload[1] = command;
	payload[2] = (uint8_t)(XBOXINPUT_GIP_OPT_INTERNAL | client);
	payload[3] = (uint8_t)(received & 0xFF);
	payload[4] = (uint8_t)((received >> 8) & 0xFF);
	payload[5] = 0x00;
	payload[6] = 0x00;
	payload[7] = (uint8_t)(remaining & 0xFF);
	payload[8] = (uint8_t)((remaining >> 8) & 0xFF);
}

// Decide whether an incoming GIP_CMD_ANNOUNCE should trigger (re-)IDENTIFY.
// A wired controller only sends ANNOUNCE when it has reset/uninitialized and
// is waiting for host initialization. Allowing re-IDENTIFY after >= 1000ms
// recovers controllers that suffer a mid-session firmware reset or power dip
// without requiring a physical cable replug.
static inline bool XboxInputShouldSendIdentifyOnAnnounce(bool identifySent,
	bool identifyReplySeen, bool poweredOn, uint32_t lastIdentifyTick,
	uint32_t now, bool* isMidSessionReinit) {
	if (isMidSessionReinit)
		*isMidSessionReinit = false;
	if (!identifySent)
		return true;
	const bool cooledDown = (uint32_t)(now - lastIdentifyTick) >= 1000u;
	if (!cooledDown)
		return false;
	if (!identifyReplySeen)
		return true;
	if (poweredOn) {
		if (isMidSessionReinit)
			*isMidSessionReinit = true;
		return true;
	}
	return false;
}

// Format a compact wide-character toast message for controller connection.
// Avoids CRT swprintf/locale dependencies and guarantees null termination.
template <typename WCharT>
static inline bool XboxInputFormatConnectedMessage(const char* controllerName,
	uint8_t playerIndex, WCharT* out, unsigned int capacity) {
	if (!out || capacity < 24 || playerIndex >= 4)
		return false;

	const char* fallbackPrefix = "Controller ";
	const char* fallbackSuffix = " connected";
	const char* suffixPrefix = " connected (P";
	const char* suffixEnd = ")";
	const char playerDigit = (char)('1' + playerIndex);

	unsigned int pos = 0;
	unsigned int nameLen = 0;
	if (controllerName && controllerName[0]) {
		while (controllerName[nameLen] && nameLen < 64)
			++nameLen;
	}

	// Keep the toast concise and readable inside the Xbox 360 notification pill.
	const unsigned int suffixLen = 15; // " connected (P1)"
	if (nameLen > 0 && nameLen <= 32 && nameLen + suffixLen + 1 <= capacity) {
		for (unsigned int i = 0; i < nameLen; ++i)
			out[pos++] = (WCharT)(unsigned char)controllerName[i];
		for (unsigned int i = 0; suffixPrefix[i]; ++i)
			out[pos++] = (WCharT)(unsigned char)suffixPrefix[i];
		out[pos++] = (WCharT)(unsigned char)playerDigit;
		for (unsigned int i = 0; suffixEnd[i]; ++i)
			out[pos++] = (WCharT)(unsigned char)suffixEnd[i];
		out[pos] = 0;
		return true;
	}

	for (unsigned int i = 0; fallbackPrefix[i] && pos + 1 < capacity; ++i)
		out[pos++] = (WCharT)(unsigned char)fallbackPrefix[i];
	if (pos + 1 < capacity)
		out[pos++] = (WCharT)(unsigned char)playerDigit;
	for (unsigned int i = 0; fallbackSuffix[i] && pos + 1 < capacity; ++i)
		out[pos++] = (WCharT)(unsigned char)fallbackSuffix[i];
	out[pos] = 0;
	return true;
}

// Gentle haptic confirmation pulse on controller connect.
// Managed inside GipOutputWorker so it uses the serialized output queue and
// yields immediately if a title sends its own XamInputSetState rumble request.
struct XboxInputConnectPulse {
	enum {
		DURATION_MS = 180,
		DEFAULT_RIGHT_MOTOR = 35,
	};

	uint8_t state; // 0 = idle, 1 = pending start, 2 = vibrating
	uint8_t rightMotor;
	uint32_t startedTick;

	void Reset() {
		state = 0;
		rightMotor = 0;
		startedTick = 0;
	}

	void Trigger(uint8_t rumblePercent) {
		if (rumblePercent == 0) {
			Reset();
			return;
		}
		if (rumblePercent > 100)
			rumblePercent = 100;
		uint32_t scaled = ((uint32_t)DEFAULT_RIGHT_MOTOR * rumblePercent + 50u) / 100u;
		if (scaled == 0)
			scaled = 1;
		if (scaled > 100)
			scaled = 100;
		rightMotor = (uint8_t)scaled;
		state = 1;
		startedTick = 0;
	}

	void Cancel() {
		state = 0;
		rightMotor = 0;
	}

	bool Poll(uint32_t now, uint8_t* outLeft, uint8_t* outRight) {
		if (state == 1) {
			state = 2;
			startedTick = now;
			if (outLeft) *outLeft = 0;
			if (outRight) *outRight = rightMotor;
			return true;
		}
		if (state == 2 && (uint32_t)(now - startedTick) >= DURATION_MS) {
			state = 0;
			rightMotor = 0;
			if (outLeft) *outLeft = 0;
			if (outRight) *outRight = 0;
			return true;
		}
		return false;
	}
};

static inline char XboxInputAsciiLower(char c) {
	return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

static inline bool XboxInputStartsWithCI(const char* s, const char* prefix) {
	if (!s || !prefix)
		return false;
	while (*prefix) {
		if (!*s || XboxInputAsciiLower(*s) != XboxInputAsciiLower(*prefix))
			return false;
		++s;
		++prefix;
	}
	return true;
}

// Returns true if a module or config path points to USB mass storage (e.g.
// "\Device\Mass0\..." or "Usb0:\..."). Used to avoid tearing down the USB bus
// at boot when the plugin itself was loaded from a USB stick (BadAvatar/USB).
static inline bool XboxInputIsUsbStoragePath(const char* path) {
	if (!path || !path[0])
		return false;
	return XboxInputStartsWithCI(path, "usb") ||
		XboxInputStartsWithCI(path, "\\device\\mass");
}

#endif
