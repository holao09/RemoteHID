#include "key_mapper.h"
#include <USBHIDKeyboard.h>

#ifndef KEY_PRINT_SCREEN
// USBHIDKeyboard::press() maps keycodes >= 136 (0x88) to raw HID usage (code - 136).
// HID_KEY_PRINT_SCREEN is 0x46 -> 0x46 + 0x88 = 0xCE.
#define KEY_PRINT_SCREEN 0xCE
#endif

namespace KeyMapper {

struct KeyAlias {
    const char* name;
    uint8_t     code;
};

static const KeyAlias kAliases[] = {
    // Modifiers
    {"CTRL",        KEY_LEFT_CTRL},
    {"LCTRL",       KEY_LEFT_CTRL},
    {"CONTROL",     KEY_LEFT_CTRL},
    {"RCTRL",       KEY_RIGHT_CTRL},
    {"SHIFT",       KEY_LEFT_SHIFT},
    {"LSHIFT",      KEY_LEFT_SHIFT},
    {"RSHIFT",      KEY_RIGHT_SHIFT},
    {"ALT",         KEY_LEFT_ALT},
    {"LALT",        KEY_LEFT_ALT},
    {"RALT",        KEY_RIGHT_ALT},
    {"ALTGR",       KEY_RIGHT_ALT},
    {"WIN",         KEY_LEFT_GUI},
    {"LWIN",        KEY_LEFT_GUI},
    {"GUI",         KEY_LEFT_GUI},
    {"LGUI",        KEY_LEFT_GUI},
    {"CMD",         KEY_LEFT_GUI},
    {"META",        KEY_LEFT_GUI},
    {"SUPER",       KEY_LEFT_GUI},
    {"RWIN",        KEY_RIGHT_GUI},
    {"RGUI",        KEY_RIGHT_GUI},

    // Navigation & Editing
    {"ENTER",       KEY_RETURN},
    {"RETURN",      KEY_RETURN},
    {"ESC",         KEY_ESC},
    {"ESCAPE",      KEY_ESC},
    {"BACKSPACE",   KEY_BACKSPACE},
    {"BS",          KEY_BACKSPACE},
    {"TAB",         KEY_TAB},
    {"SPACE",       ' '},
    {"SPACEBAR",    ' '},
    {"CAPSLOCK",    KEY_CAPS_LOCK},
    {"CAPS",        KEY_CAPS_LOCK},
    {"INSERT",      KEY_INSERT},
    {"INS",         KEY_INSERT},
    {"DELETE",      KEY_DELETE},
    {"DEL",         KEY_DELETE},
    {"HOME",        KEY_HOME},
    {"END",         KEY_END},
    {"PAGEUP",      KEY_PAGE_UP},
    {"PGUP",        KEY_PAGE_UP},
    {"PAGEDOWN",    KEY_PAGE_DOWN},
    {"PGDN",        KEY_PAGE_DOWN},
    {"UP",          KEY_UP_ARROW},
    {"DOWN",        KEY_DOWN_ARROW},
    {"LEFT",        KEY_LEFT_ARROW},
    {"RIGHT",       KEY_RIGHT_ARROW},
    {"PRINTSCREEN", KEY_PRINT_SCREEN},
    {"PRTSC",       KEY_PRINT_SCREEN},

    // Function Keys
    {"F1",          KEY_F1},
    {"F2",          KEY_F2},
    {"F3",          KEY_F3},
    {"F4",          KEY_F4},
    {"F5",          KEY_F5},
    {"F6",          KEY_F6},
    {"F7",          KEY_F7},
    {"F8",          KEY_F8},
    {"F9",          KEY_F9},
    {"F10",         KEY_F10},
    {"F11",         KEY_F11},
    {"F12",         KEY_F12},
};

bool mapKeyName(const String& rawName, uint8_t& outKeycode) {
    String token = rawName;
    token.trim();
    if (token.isEmpty()) {
        return false;
    }

    // Single printable ASCII character
    if (token.length() == 1) {
        char c = token.charAt(0);
        if (c >= 'A' && c <= 'Z') {
            // Normalize uppercase letters to lowercase so ["CTRL", "C"] does not inject SHIFT
            outKeycode = static_cast<uint8_t>(c - 'A' + 'a');
            return true;
        }
        if (c >= 0x20 && c <= 0x7E) {
            outKeycode = static_cast<uint8_t>(c);
            return true;
        }
        return false;
    }

    token.toUpperCase();
    for (const auto& alias : kAliases) {
        if (token.equals(alias.name)) {
            outKeycode = alias.code;
            return true;
        }
    }
    return false;
}

bool resolveKeyList(const std::vector<String>& names,
                    std::vector<uint8_t>& outKeycodes,
                    String& invalidKey) {
    outKeycodes.clear();
    outKeycodes.reserve(names.size());
    for (const auto& name : names) {
        uint8_t code = 0;
        if (!mapKeyName(name, code)) {
            invalidKey = name;
            return false;
        }
        outKeycodes.push_back(code);
    }
    return !outKeycodes.empty();
}

} // namespace KeyMapper
