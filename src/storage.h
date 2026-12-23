#pragma once
// Pamiec plikow w urzadzeniu (LittleFS na partycji "spiffs"): nagrania komunikatow i historia temperatury
void storageBegin();     // raz w setup(), przed uruchomieniem zadan
bool storageReady();
