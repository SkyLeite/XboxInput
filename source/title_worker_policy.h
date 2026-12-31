#ifndef XBOXINPUT_TITLE_WORKER_POLICY_H
#define XBOXINPUT_TITLE_WORKER_POLICY_H

static bool XboxInputTitleUiModuleAllowed(bool metadataAvailable,
    bool emulatorName, unsigned int executableTitle,
    bool allowZeroTitleDashboard = false) {
    return !emulatorName &&
        (allowZeroTitleDashboard ||
         (metadataAvailable && executableTitle != 0 &&
          executableTitle != 0xFFFE07D2u));
}

static unsigned int XboxInputModuleLower(unsigned int ch) {
    return ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch;
}

template <typename CharT>
static bool XboxInputLeafStartsWithCI(const CharT* leaf, unsigned int length,
    const char* prefix) {
    unsigned int i = 0;
    for (; prefix[i]; ++i) {
        if (i >= length)
            return false;
        if (XboxInputModuleLower((unsigned int)leaf[i]) !=
            XboxInputModuleLower((unsigned int)(unsigned char)prefix[i]))
            return false;
    }
    return true;
}

template <typename CharT>
static bool XboxInputLeafEndsWithXexCI(const CharT* leaf, unsigned int length) {
    return length >= 4 &&
        leaf[length - 4] == '.' &&
        XboxInputModuleLower((unsigned int)leaf[length - 3]) == 'x' &&
        XboxInputModuleLower((unsigned int)leaf[length - 2]) == 'e' &&
        XboxInputModuleLower((unsigned int)leaf[length - 1]) == 'x';
}

// Known native Xbox 360 homebrew dashboards whose XEX execution header carries
// TitleID == 0x00000000 or omits XEX_HEADER_EXECUTION_ID (verified on hardware:
// Aurora.xex reports executableTitle=00000000 and xamTitle=00000000). Strictly
// allowlisted by leaf filename so transitional/unknown/emulator contexts stay
// excluded.
template <typename CharT>
static bool XboxInputIsKnownZeroTitleDashboardName(const CharT* name,
    unsigned int count) {
    if (!name || count == 0 || count > 256) return false;
    while (count > 0 && name[count - 1] == 0)
        --count;
    if (count == 0) return false;
    unsigned int start = 0;
    for (unsigned int i = 0; i < count; ++i)
        if (name[i] == '/' || name[i] == '\\') start = i + 1;
    const unsigned int length = count - start;
    const CharT* leaf = name + start;
    if (!XboxInputLeafEndsWithXexCI(leaf, length))
        return false;
    return XboxInputLeafStartsWithCI(leaf, length, "aurora") ||
        XboxInputLeafStartsWithCI(leaf, length, "freestyle") ||
        XboxInputLeafStartsWithCI(leaf, length, "fsd") ||
        XboxInputLeafStartsWithCI(leaf, length, "xexmenu");
}

// Counted Unicode name, no terminator required and no allocation or loader call.
template <typename CharT>
static bool XboxInputIsEmulatorModuleName(const CharT* name, unsigned int count) {
    if (!name || count == 0 || count > 256) return false;
    unsigned int start = 0;
    for (unsigned int i = 0; i < count; ++i)
        if (name[i] == '/' || name[i] == '\\') start = i + 1;
    const unsigned int length = count - start;
    if (length < 8) return false;
    const CharT* leaf = name + start;
    if (leaf[length - 4] != '.' ||
        XboxInputModuleLower(leaf[length - 3]) != 'x' ||
        XboxInputModuleLower(leaf[length - 2]) != 'e' ||
        XboxInputModuleLower(leaf[length - 1]) != 'x') return false;
    const bool xbox = length == 8 &&
        XboxInputModuleLower(leaf[0]) == 'x' &&
        XboxInputModuleLower(leaf[1]) == 'b' &&
        XboxInputModuleLower(leaf[2]) == 'o' &&
        XboxInputModuleLower(leaf[3]) == 'x';
    const bool xefu = XboxInputModuleLower(leaf[0]) == 'x' &&
        XboxInputModuleLower(leaf[1]) == 'e' &&
        XboxInputModuleLower(leaf[2]) == 'f' &&
        XboxInputModuleLower(leaf[3]) == 'u';
    return xbox || xefu;
}

template <typename CharT>
static bool XboxInputTitleUiNativeModuleNameAllowed(const CharT* name,
    unsigned int count) {
    return name && count != 0 && count <= 256 &&
        !XboxInputIsEmulatorModuleName(name, count);
}

// Exit cleanup checks the module between sleeps; never sleep through the whole
// title handover before attempting to restore notification options.
static unsigned int XboxInputTitleUiCleanupDelay(unsigned int elapsed) {
    if (elapsed >= 9000) return 0;
    const unsigned int remaining = 9000 - elapsed;
    return remaining < 50 ? remaining : 50;
}

// XAM classifies OG game IDs; also exclude the backward-compatibility launcher
// and an unknown/transitional title. No title-owned thread may start there.
// If the classifier is unavailable, disable only this optional UI facility.
static bool XboxInputTitleUiWorkerAllowed(unsigned int title,
    bool classifierAvailable, bool xbox1Title,
    bool allowZeroTitleDashboard = false) {
    return classifierAvailable &&
        (title != 0 || allowZeroTitleDashboard) &&
        title != 0xFFFE07D2u &&
        !xbox1Title;
}

// Original Xbox titles always carry a non-zero 2-character ASCII publisher code
// in the upper 16 bits (e.g. 0x4D53xxxx = 'MS'). Homebrew dashboards such as
// Aurora (0x00000000 / 0x00000166) and Freestyle (0x00000167) use a zero upper
// 16-bit prefix whose low 16 bits fall below 0x07D0, which retail
// XamIsXbox1TitleId can otherwise misclassify as Xbox 1 even though emulator
// module names (xbox.xex / xefu*.xex) have already been rejected before this check.
static bool XboxInputShouldConsultXbox1Classifier(unsigned int title) {
    return (title >> 16) != 0;
}

// Track active worker ownership by both loaded module handle and title ID.
// Prevents duplicate worker threads when multiple title threads (such as in
// Aurora) call XamInputGetState concurrently, and enables a lock-free fast path
// once the worker for the current loaded executable module is already running.
struct XboxInputTitleUiWorkerState {
    unsigned int activeModule;
    unsigned int activeTitle;
    bool running;

    bool IsAlreadyRunningForModule(unsigned int moduleAddress) const {
        return running && moduleAddress != 0 && activeModule == moduleAddress;
    }

    bool TryBeginLaunch(unsigned int moduleAddress, unsigned int title,
        bool allowZeroTitle = false) {
        if (moduleAddress == 0 || (title == 0 && !allowZeroTitle))
            return false;
        if (running && activeModule == moduleAddress && activeTitle == title)
            return false;
        activeModule = moduleAddress;
        activeTitle = title;
        running = true;
        return true;
    }

    void EndLaunchFailure(unsigned int moduleAddress, unsigned int title) {
        if (activeModule == moduleAddress && activeTitle == title)
            running = false;
    }

    void OnWorkerExit(unsigned int moduleAddress, unsigned int title) {
        if (activeModule == moduleAddress && activeTitle == title)
            running = false;
    }
};

#endif
