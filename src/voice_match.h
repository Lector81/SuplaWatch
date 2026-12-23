#pragma once
#include <Arduino.h>
#include "channels.h"

// Dopasowanie rozpoznanego tekstu do komend ustawionych przy kanalach (cfg.ch[].phraseA / phraseB, cfg.bothPhrase)
enum VoiceResult : uint8_t { VM_NONE = 0, VM_OK, VM_AMBIGUOUS };
struct VoiceMatch {
  VoiceResult result;
  bool wake;      // uslyszano slowo wywolawcze (albo nie jest wymagane)
  ChanOp op;      // OP_A / OP_B / OP_BOTH
  int used;       // indeks w cfg.ch
};
VoiceMatch voiceMatch(const String &text);
String voiceNormalize(const String &in);   // male litery bez polskich znakow, reszta -> spacja
String voicePrompt(int maxBytes);          // podpowiedz slownictwa dla Whispera (cale frazy, bez ucinania)
