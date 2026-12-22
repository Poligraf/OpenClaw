// Cabinet keys -> the game's own keys. Pure functions, no SDL: unit-tested in tests/keys_test.cpp.
// The numbers are SDL scancodes (USB HID usage ids).
#ifndef PANDORY_KEYS_H
#define PANDORY_KEYS_H

namespace pdx {

enum {
    SC_A = 4, SC_B = 5, SC_C = 6, SC_D = 7, SC_E = 8, SC_F = 9,
    SC_I = 12, SC_K = 14, SC_P = 19, SC_1 = 30, SC_2 = 31, SC_5 = 34, SC_6 = 35, SC_9 = 38,
    SC_ESCAPE = 41, SC_SPACE = 44, SC_HOME = 74, SC_PAGEUP = 75, SC_END = 77, SC_PAGEDOWN = 78,
    SC_LCTRL = 224, SC_LSHIFT = 225, SC_LALT = 226,
};

struct KeyState {
    unsigned startHeld = 0;  // bit 0: Start 1, bit 1: Start 2
};

enum { KEY_UNCHANGED = -1, KEY_IGNORE = 0 };

// Returns the scancode the game should see, KEY_UNCHANGED for a key the cabinet does not have
// (a PC keyboard keeps working), or KEY_IGNORE. *quit is set for "hold Start, press button 4".
inline int MapScancode(KeyState& state, int scancode, bool down, bool* quit)
{
    if (scancode == SC_1 || scancode == SC_2) {
        unsigned bit = scancode == SC_1 ? 1u : 2u;
        if (down) state.startHeld |= bit;
        else state.startHeld &= ~bit;
        return SC_ESCAPE;  // Start: the game's menu key (opens, and goes back)
    }
    switch (scancode) {
        case SC_A: return SC_SPACE;    // jump; the game's menus select with Space
        case SC_B: return SC_LCTRL;    // sword
        case SC_C: return SC_LALT;     // pistol / magic / dynamite
        case SC_D:
            if (down && state.startHeld && quit) *quit = true;
            return SC_LSHIFT;          // change ammunition
        case SC_I: case SC_9: case SC_5: case SC_6: return SC_ESCAPE;  // Select
        default: break;
    }
    // Buttons 5 and 6 and all of player 2's keys do nothing. Letters must never reach the game:
    // its menus have letter shortcuts (S, A, B, C ...).
    if (scancode == SC_E || scancode == SC_F || (scancode >= SC_K && scancode <= SC_P) ||
        (scancode >= SC_HOME && scancode <= SC_PAGEUP) || scancode == SC_END || scancode == SC_PAGEDOWN)
        return KEY_IGNORE;
    return KEY_UNCHANGED;
}

}  // namespace pdx
#endif
