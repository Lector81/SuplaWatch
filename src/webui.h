#pragma once
#include <Arduino.h>

void webBegin(bool apMode);   // apMode: true = portal konfiguracyjny z przekierowaniem DNS
void webLoop();
void webSetPortal(bool on);   // wlacza/wylacza przechwytywanie DNS (portal konfiguracyjny)
void webSetScan(const String &optionsHtml); // lista sieci Wi-Fi do podpowiedzi
