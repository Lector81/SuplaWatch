#pragma once
// Dotyk CST816D (I2C 0x15, wspolna magistrala z kodekiem dzwieku). Wywolac po audioBegin(), ktore uruchamia Wire.
void touchBegin();
bool touchRead(int &x, int &y);   // true = palec na ekranie
bool touchSeen();                 // uklad dotyku odpowiedzial co najmniej raz
