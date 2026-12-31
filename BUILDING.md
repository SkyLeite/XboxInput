# Building

## macOS and Linux (Xenon Forge — no Wine or Microsoft XDK required)

XboxInput uses [`landaire/xenon-forge`](https://github.com/landaire/xenon-forge)
(Buck2 + prebuilt PowerPC64 ILP32 LLVM + `xex-link`) to build a retail
DashLaunch-compatible `XboxInput.xex` natively on macOS (Apple Silicon and
Intel), Linux (x86_64), and Windows.

### Prerequisites

- **macOS**: Xcode Command Line Tools (`xcode-select --install`), `git`, and Python 3.11+.
- **Linux**: `c++` (`g++` or `clang++`), `git`, and Python 3.11+.
- Internet access on the first build so `./bin/buck2` can download the pinned
  Buck2 release, `xenon-forge`, and prebuilt LLVM toolchain.

### Build `XboxInput.xex`

```sh
make xex
```

Or invoke Buck2 directly:

```sh
./bin/buck2 build '//:XboxInput?release+ppc64-ilp32' --show-output
```

The retail compressed system module is written to `build/XboxInput.xex` (loaded
at `0x81F00000`, matching `source/xex.xml`).

### Run Host Regression Tests

```sh
make test
```

This compiles and runs all native C++ regression tests (including all output
transport variants), JSON GIP gamepad vectors, and static integration checks.

---

## Windows (Visual Studio 2010 + Official Xbox 360 XDK)

Requirements:

- Official Xbox 360 XDK with the Xbox 360 Visual C++ toolset.
- Visual Studio 2010 SP1.
- XexTool for retail conversion.

Open `source/XboxInput.vcxproj` and build **Release Retail | Xbox 360**. The
project produces `source/Release Retail/XboxInput.xex`.

Alternatively you can use MSBuild to build it from the command line rather than
opening Visual Studio.

Convert it for retail DashLaunch use:

```text
XexTool.exe -r a -m r "Release Retail\XboxInput.xex"
```

Deploy the resulting XEX using the install instructions in `README.md`.
