#pragma once
#include <Arduino.h>
#include <WiFi.h>

// Polaczenie TLS 1.2 oparte na BearSSL (zamiast mbedTLS z WiFiClientSecure): ok. 20 KB zamiast ok. 41 KB pamieci.
// UWAGA: certyfikat serwera NIE jest weryfikowany (tak samo jak wczesniej setInsecure()); szyfrowanie dziala, ale nie chroni
// przed podstawionym serwerem w sieci lokalnej.
struct GroqTlsCtx;

class GroqTls {
 public:
  ~GroqTls() { stop(); }
  bool connect(const char *host, uint16_t port);   // TCP + uzgodnienie TLS (blokuje)
  bool connectPlain(const char *host, uint16_t port);   // zwykle TCP/HTTP, bez TLS (serwer w sieci lokalnej)
  bool write(const uint8_t *data, size_t n);
  bool print(const String &s) { return write((const uint8_t *)s.c_str(), s.length()); }
  bool flush();                                    // wypycha dane do serwera
  int read(uint8_t *buf, size_t n);                // >0 liczba bajtow, <=0 koniec/blad
  bool alive();                                    // TCP otwarte i serwer nic nie przysylal (np. zamkniecie)
  void stop();
  int lastError() const { return err_; }
 private:
  WiFiClient *tcp_ = nullptr;
  GroqTlsCtx *c_ = nullptr;
  uint8_t *iobuf_ = nullptr;
  int err_ = 0;
  bool plain_ = false;
};
