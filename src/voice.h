#pragma once
#include <Arduino.h>

// Sterowanie glosem: nasluch mikrofonu -> nagranie komendy -> rozpoznanie mowy w internecie (Groq Whisper) ->
// dopasowanie do komend ustawionych w konfiguracji -> komenda do SUPLA.
void voiceBegin();                 // uruchamia zadanie nasluchu (po audioBegin())
String voiceStatus();              // stan do strony i /log
bool voiceNoticeTake(String &out); // komunikat dla ekranu (prawda, gdy jest nowy)
struct VoiceAlarm;
bool voiceAlarmTake(VoiceAlarm &out);   // budzik lub przypomnienie ustawione glosem (prawda, gdy jest nowe)
bool voiceHoldsMemory();          // prawda, gdy otwarte jest polaczenie z Groq (zajmuje pamiec)
