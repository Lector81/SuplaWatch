#pragma once
#include <stddef.h>
#include <stdint.h>
// Komunikaty glosowe wkompilowane w firmware (pamiec flash, nie karta SD)
struct Clip { const char *name; const uint8_t *data; size_t size; };
extern const Clip kClips[];
extern const int kClipCount;
