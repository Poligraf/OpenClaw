// Unit test of the cabinet key map: g++ -std=c++11 keys_test.cpp && ./a.out
#include "../pandory_keys.h"
#include <cstdio>
using namespace pdx;
static int failed = 0;
static void Check(bool ok, const char* what) { if (!ok) { printf("FAIL: %s\n", what); ++failed; } }

int main()
{
    KeyState s;
    bool quit = false;
    Check(MapScancode(s, SC_A, true, &quit) == SC_SPACE, "A -> Space");
    Check(MapScancode(s, SC_B, true, &quit) == SC_LCTRL, "B -> LCtrl");
    Check(MapScancode(s, SC_C, true, &quit) == SC_LALT, "C -> LAlt");
    Check(MapScancode(s, SC_D, true, &quit) == SC_LSHIFT && !quit, "D -> LShift, no quit without Start");
    const int menu[] = { SC_1, SC_2, SC_I, SC_9, SC_5, SC_6 };
    for (int k : menu) {
        Check(MapScancode(s, k, true, &quit) == SC_ESCAPE, "Start/Select -> Escape");
        Check(MapScancode(s, k, false, &quit) == SC_ESCAPE, "Start/Select up -> Escape");
    }
    for (int k = 79; k <= 82; ++k) Check(MapScancode(s, k, true, &quit) == KEY_UNCHANGED, "arrows unchanged");
    const int dead[] = { SC_E, SC_F, 14, 15, 16, 17, 18, 19, 74, 75, 77, 78 };
    for (int k : dead) Check(MapScancode(s, k, true, &quit) == KEY_IGNORE, "unused cabinet key is dropped");
    // every letter the menus use as a shortcut is either mapped away or dropped
    for (int k = SC_A; k <= SC_F; ++k) Check(MapScancode(s, k, true, &quit) != KEY_UNCHANGED, "no cabinet letter passes");
    quit = false;
    MapScancode(s, SC_1, true, &quit);
    MapScancode(s, SC_D, true, &quit);
    Check(quit, "Start held + D quits");
    quit = false;
    MapScancode(s, SC_1, false, &quit);
    MapScancode(s, SC_D, true, &quit);
    Check(!quit, "after Start is released D does not quit");
    MapScancode(s, SC_2, true, &quit);
    MapScancode(s, SC_D, false, &quit);
    Check(!quit, "releasing D never quits");
    printf(failed ? "keys_test: %d FAILED\n" : "keys_test: all passed\n", failed);
    return failed != 0;
}
