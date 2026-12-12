// patch.h -- the few writes into the game's code this plugin makes. Nothing here knows the game.
// Beside other ASI mods: a call site another mod already pointed elsewhere is chained (its hook still runs, ours around it).
#pragma once
#include <stdint.h>

namespace patch {
// Point the `call rel32` at `at` to `to`; returns where it led before (the original or another mod's hook), 0 if `at` is no call.
uintptr_t Call(uintptr_t at, const void *to);
// The main module's entry point, less its image base (which exe build this is).
uint32_t EntryRva(void);
}

// the log beside the plugin (<plugin>.log), truncated at start
void Log(const char *fmt, ...);
// <plugin>.ini beside the plugin: a [section] key's text, or `def`
void IniString(const char *section, const char *key, const char *def, char *out, int size);
