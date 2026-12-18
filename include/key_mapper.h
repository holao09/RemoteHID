#pragma once

#include <Arduino.h>
#include <vector>

namespace KeyMapper {

/**
 * Maps a human-readable key token (e.g., "CTRL", "ENTER", "F5", "a", "C")
 * to an Arduino USBHIDKeyboard keycode.
 * Single ASCII letters A-Z are normalized to lowercase so ["CTRL", "C"]
 * sends Ctrl+c rather than Ctrl+Shift+C.
 * Returns true if recognized, false otherwise.
 */
bool mapKeyName(const String& rawName, uint8_t& outKeycode);

/**
 * Resolves a list of key names into keycodes.
 * Returns false and populates invalidKey if any token is unrecognized.
 */
bool resolveKeyList(const std::vector<String>& names,
                    std::vector<uint8_t>& outKeycodes,
                    String& invalidKey);

} // namespace KeyMapper
