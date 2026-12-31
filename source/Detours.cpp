#include "Detours.h"

#ifdef XBOXINPUT_XENON_FORGE
// Emit the detour trampoline buffer in an executable (non-writable) .text
// subsection, matching MSVC's `#pragma section(".text", read, execute)`.
// This keeps .text strictly RX in the ELF/PE image for xex-link and places
// dynamically written trampolines in a section trusted by the hypervisor.
__asm__(
	".section .text.trampoline,\"ax\",@progbits\n"
	".balign 16\n"
	".globl _ZN6Detour16TrampolineBufferE\n"
	"_ZN6Detour16TrampolineBufferE:\n"
	".space 4000\n"
	".size _ZN6Detour16TrampolineBufferE, 4000\n"
);
#else
BYTE   Detour::TrampolineBuffer[200 * 20] = {};
#endif
SIZE_T Detour::TrampolineSize = 0;