#!/usr/bin/env bash
# Native macOS / Linux host test runner for XboxInput.
# Mirrors tests/run_native_tests.ps1, tests/run_parser_tests.ps1,
# tests/check_output_integration.ps1, and tests/check_title_worker_integration.ps1.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_DIR="$ROOT_DIR/source"
TEST_DIR="$ROOT_DIR/tests"
OUT_DIR="$TEST_DIR/out"
CXX="${CXX:-c++}"

mkdir -p "$OUT_DIR"

COMMON_FLAGS=(-std=c++11 -O2 -UNDEBUG -Wall -Wextra -Werror)

run_cpp_test() {
    local name="$1"
    shift
    local exe="$OUT_DIR/$name"
    "$CXX" "${COMMON_FLAGS[@]}" "$@" -o "$exe"
    "$exe"
    echo "PASS: native $name"
}

run_cpp_test title_worker_policy "$TEST_DIR/title_worker_policy_tests.cpp"
run_cpp_test read_resilience "$TEST_DIR/gip_read_resilience_tests.cpp"
run_cpp_test session_policy "$TEST_DIR/gip_session_policy_tests.cpp"
run_cpp_test output_queue "$TEST_DIR/gip_output_queue_tests.cpp"
run_cpp_test input_readiness "$TEST_DIR/gip_input_readiness_tests.cpp" "$SRC_DIR/gip_gamepad_parser.cpp"
run_cpp_test gamepad_parser "$TEST_DIR/gip_gamepad_parser_tests.cpp" "$SRC_DIR/gip_gamepad_parser.cpp" "$SRC_DIR/gamepad_mapping.cpp"

# Output transport variants (including deterministic wire-traffic fixture parity).
run_transport() {
    local name="$1"
    shift
    local exe="$OUT_DIR/$name"
    "$CXX" "${COMMON_FLAGS[@]}" "$@" "$TEST_DIR/gip_output_transport_tests.cpp" -o "$exe" &&
    "$exe"
}

actual_out="$(run_transport output_transport_enabled -DXBOXINPUT_USB_DPC_SUBMIT=0 -DXBOXINPUT_SUPPRESS_RUNTIME_RUMBLE=0 -DXBOXINPUT_FORCE_ZERO_WIRE_RUMBLE=0 -DXBOXINPUT_DETAILED_OUTPUT_TRACE=1)"
printf '%s\n' "$actual_out"
echo "PASS: native output_transport_enabled"

run_transport output_transport_suppressed -DXBOXINPUT_USB_DPC_SUBMIT=0 -DXBOXINPUT_SUPPRESS_RUNTIME_RUMBLE=1 -DXBOXINPUT_FORCE_ZERO_WIRE_RUMBLE=0 -DXBOXINPUT_DETAILED_OUTPUT_TRACE=1
echo "PASS: native output_transport_suppressed"

zero_out="$(run_transport output_transport_zero_wire -DXBOXINPUT_USB_DPC_SUBMIT=0 -DXBOXINPUT_FORCE_ZERO_WIRE_RUMBLE=1 -DXBOXINPUT_DETAILED_OUTPUT_TRACE=1)"
printf '%s\n' "$zero_out"
echo "PASS: native output_transport_zero_wire"

actual_fixture="$(printf '%s\n' "$actual_out" | grep '^traffic_fixture ')"
zero_fixture="$(printf '%s\n' "$zero_out" | grep '^traffic_fixture ')"

check_fixture_match() {
    local name="$1"
    local expected="$2"
    shift 2
    local out
    out="$(run_transport "$name" "$@")"
    printf '%s\n' "$out"
    local got
    got="$(printf '%s\n' "$out" | grep '^traffic_fixture ')"
    if [[ "$got" != "$expected" ]]; then
        echo "FAIL: $name fixture mismatch: expected '$expected', got '$got'" >&2
        exit 1
    fi
    local stripped_got stripped_zero
    stripped_got="$(printf '%s' "$got" | sed -E 's/hash=[0-9A-F]+ //')"
    stripped_zero="$(printf '%s' "$zero_fixture" | sed -E 's/hash=[0-9A-F]+ //')"
    if [[ "$stripped_got" != "$stripped_zero" ]]; then
        echo "FAIL: $name changed scheduling/completion counts vs baseline" >&2
        exit 1
    fi
    echo "PASS: native $name"
}

check_fixture_match output_transport_low_trace "$zero_fixture" -DXBOXINPUT_USB_DPC_SUBMIT=0 -DXBOXINPUT_FORCE_ZERO_WIRE_RUMBLE=1
check_fixture_match output_transport_test25_control "$zero_fixture" -DXBOXINPUT_FORCE_ZERO_WIRE_RUMBLE=1
check_fixture_match output_transport_usb_dpc "$actual_fixture"
check_fixture_match output_transport_usb_dpc_detailed "$actual_fixture" -DXBOXINPUT_DETAILED_OUTPUT_TRACE=1

# JSON vector tests and static transport/UI integration invariants.
python3 - "$ROOT_DIR" <<'PY'
import json, pathlib, re, sys

root = pathlib.Path(sys.argv[1])
src = root / 'source'
vectors = json.loads((root / 'tests' / 'fixtures' / 'gip_gamepad_vectors.json').read_text())

def read_le16(b, off):
    return b[off] | (b[off + 1] << 8)

def read_s16(b, off):
    v = read_le16(b, off)
    return v - 0x10000 if v >= 0x8000 else v

def parse_gip(payload):
    if len(payload) < 14:
        return {'valid': False}
    low, high = payload[0], payload[1]
    buttons = 0
    for mask, bit in ((0x10, 0x1000), (0x20, 0x2000), (0x40, 0x4000), (0x80, 0x8000), (0x04, 0x0010), (0x08, 0x0020)):
        if low & mask:
            buttons |= bit
    for mask, bit in ((0x01, 0x0001), (0x02, 0x0002), (0x04, 0x0004), (0x08, 0x0008), (0x10, 0x0100), (0x20, 0x0200), (0x40, 0x0040), (0x80, 0x0080)):
        if high & mask:
            buttons |= bit
    return {
        'valid': True,
        'buttons': buttons,
        'leftTrigger': read_le16(payload, 2) >> 2,
        'rightTrigger': read_le16(payload, 4) >> 2,
        'leftX': read_s16(payload, 6),
        'leftY': read_s16(payload, 8),
        'rightX': read_s16(payload, 10),
        'rightY': read_s16(payload, 12),
    }

for v in vectors:
    actual = parse_gip(bytes.fromhex(v['payload']))
    for k in ('valid', 'buttons', 'leftTrigger', 'rightTrigger', 'leftX', 'leftY', 'rightX', 'rightY'):
        if k in v and v[k] is not None:
            assert actual[k] == v[k], f"{v['name']}: {k} expected {v[k]}, got {actual[k]}"
print(f"PASS: {len(vectors)} JSON GIP gamepad vectors")

main = (src / 'main.cpp').read_text()
transport = (src / 'gip_output_transport.inl').read_text()
policy = (src / 'gip_output_policy.h').read_text()

assert '#define XBOXINPUT_SUPPRESS_RUNTIME_RUMBLE 0' in policy
assert '#define XBOXINPUT_FORCE_ZERO_WIRE_RUMBLE 0' in policy
assert 'Prepare(now, XboxInputAllowRuntimeRumble(XboxInputRuntimeIsReady(&session->runtime)))' in transport
assert not re.search(r'UsbdQueueAsyncTransfer\([^;]*[Oo]utTrb', main)
assert not re.search(r'SendInterruptRequest\([^;]*[Oo]utTrb', main)
assert not re.search(r'(g_gipOutTrb|session->outTrb)\.(buffer|length|callback|flags)\s*=', main)
assert len(re.findall(r'UsbdQueueAsyncTransfer\(', transport)) == 1

cb = transport[transport.index('static int32_t GipOutputComplete('):transport.index('static void GipSubmitOutputOnUsbDpc(')]
assert not re.search(r'Sleep\(|UsbdQueueAsyncTransfer\(|GipOutputLog\(|GipEnqueue|KfAcquireSpinLock\(|KfReleaseSpinLock\(|fopen|fprintf|fflush|fclose|DbgPrint|malloc|new ', cb)
assert cb.index('const DWORD transfer = session->outputTraceTransfer') < cb.index('InterlockedCompareExchange(&session->outputCompletionPending, 1, 0)')

qcall = transport.index('UsbdQueueAsyncTransfer(handle, &session->outTrb)')
assert transport.rindex('KfReleaseSpinLock(&session->outputLock, irql)', 0, qcall) > transport.rindex('KfAcquireSpinLock(&session->outputLock)', 0, qcall)

set_state = main[main.index('DWORD XamInputSetStateHook('):main.index('DWORD XamInputGetCapabilitiesExHook(')]
assert set_state.index('GipControllerFromUser(') < set_state.index('GetOriginal<decltype(&XamInputSetStateHook)>()')

ensure = main[main.index('static void XboxInputEnsureTitleUiWorker()'):main.index('HRESULT XamInputGetStateHook(')]
assert ensure.index('if (!XboxInputReadTitleUiModuleName(&module, &namePrefix))') < ensure.index('if (!XboxInputTitleUiModuleAllowed(')
assert ensure.index('if (!XboxInputTitleUiModuleAllowed(') < ensure.index('DWORD title = ((xam_get_current_title_id_t)XamGetCurrentTitleIdPtr)();')
assert ensure.index('if (!XboxInputTitleUiWorkerAllowed(') < ensure.index('CreateThread(')
print("PASS: output transport and title UI worker integration invariants")
PY
