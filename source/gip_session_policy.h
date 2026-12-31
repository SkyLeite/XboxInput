#ifndef XBOXINPUT_GIP_SESSION_POLICY_H
#define XBOXINPUT_GIP_SESSION_POLICY_H

#include <stdint.h>
#include <string.h>

// XDK-neutral GIP session helpers:
//   - ACK payload construction for both chunked (IDENTIFY) and non-chunked
//     (Guide virtual key 0x07, status 0x03) internal packets.
//   - Mid-session ANNOUNCE re-initialization policy when a wired controller
//     resets its GIP state machine without a USB bus detach.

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

#endif
