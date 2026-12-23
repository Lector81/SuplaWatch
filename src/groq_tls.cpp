#include "groq_tls.h"
#include <WiFi.h>
#include <esp_random.h>
extern "C" {
#include "bearssl.h"
}

// ---- Prosty "weryfikator" X.509: przyjmuje dowolny certyfikat i wyciaga z niego klucz publiczny serwera ----
struct InsecureX509 {
  const br_x509_class *vtable;
  br_x509_decoder_context dec;
  int certIndex;
  bool ok;
};

static void xStartChain(const br_x509_class **ctx, const char *) {
  InsecureX509 *x = (InsecureX509 *)ctx;
  x->certIndex = 0;
  x->ok = false;
}
static void xStartCert(const br_x509_class **ctx, uint32_t) {
  InsecureX509 *x = (InsecureX509 *)ctx;
  if (x->certIndex == 0) br_x509_decoder_init(&x->dec, nullptr, nullptr);
}
static void xAppend(const br_x509_class **ctx, const unsigned char *buf, size_t len) {
  InsecureX509 *x = (InsecureX509 *)ctx;
  if (x->certIndex == 0) br_x509_decoder_push(&x->dec, buf, len);
}
static void xEndCert(const br_x509_class **ctx) {
  InsecureX509 *x = (InsecureX509 *)ctx;
  if (x->certIndex == 0) x->ok = br_x509_decoder_last_error(&x->dec) == 0 && br_x509_decoder_get_pkey(&x->dec) != nullptr;
  x->certIndex++;
}
static unsigned xEndChain(const br_x509_class **ctx) {
  InsecureX509 *x = (InsecureX509 *)ctx;
  return x->ok ? 0 : BR_ERR_X509_NOT_TRUSTED;
}
static const br_x509_pkey *xGetPkey(const br_x509_class *const *ctx, unsigned *usages) {
  InsecureX509 *x = (InsecureX509 *)ctx;
  if (usages) *usages = BR_KEYTYPE_KEYX | BR_KEYTYPE_SIGN;
  return br_x509_decoder_get_pkey(&x->dec);
}
static const br_x509_class kInsecureVtable = {sizeof(InsecureX509), xStartChain, xStartCert, xAppend, xEndCert, xEndChain, xGetPkey};

struct GroqTlsCtx {
  br_ssl_client_context sc;
  InsecureX509 x509;
  br_sslio_context io;
};

// Profil: tylko TLS 1.2, ECDHE + AES-GCM / ChaCha20 (to oferuja serwery Cloudflare), domyslne implementacje algorytmow
static void initProfile(br_ssl_client_context *cc, InsecureX509 *x) {
  static const uint16_t suites[] = {
      BR_TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256, BR_TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256,
      BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,       BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,
      BR_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384,       BR_TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384};
  br_ssl_client_zero(cc);
  br_ssl_engine_set_versions(&cc->eng, BR_TLS12, BR_TLS12);
  br_ssl_engine_set_suites(&cc->eng, suites, sizeof(suites) / sizeof(suites[0]));
  br_ssl_client_set_default_rsapub(cc);
  br_ssl_engine_set_default_rsavrfy(&cc->eng);
  br_ssl_engine_set_default_ecdsa(&cc->eng);
  br_ssl_engine_set_hash(&cc->eng, br_sha256_ID, &br_sha256_vtable);
  br_ssl_engine_set_hash(&cc->eng, br_sha384_ID, &br_sha384_vtable);
  br_ssl_engine_set_hash(&cc->eng, br_sha512_ID, &br_sha512_vtable);
  br_ssl_engine_set_hash(&cc->eng, br_sha224_ID, &br_sha224_vtable);
  br_ssl_engine_set_hash(&cc->eng, br_sha1_ID, &br_sha1_vtable);   // sygnatury ServerKeyExchange moga uzywac SHA-1 tylko w starszych serwerach
  br_ssl_engine_set_prf_sha256(&cc->eng, &br_tls12_sha256_prf);
  br_ssl_engine_set_prf_sha384(&cc->eng, &br_tls12_sha384_prf);
  br_ssl_engine_set_default_aes_gcm(&cc->eng);
  br_ssl_engine_set_default_chapol(&cc->eng);
  x->vtable = &kInsecureVtable;
  br_ssl_engine_set_x509(&cc->eng, &x->vtable);
}

// ---- wejscie/wyjscie: blokujace, z limitem czasu ----
static const uint32_t IO_TIMEOUT_MS = 30000;   // lokalny Whisper na procesorze potrafi myslec kilka sekund

static int sockRead(void *ctx, unsigned char *buf, size_t len) {
  WiFiClient *c = (WiFiClient *)ctx;
  uint32_t t0 = millis();
  for (;;) {
    int a = c->available();
    if (a > 0) {
      int n = c->read(buf, (size_t)a < len ? (size_t)a : len);
      if (n > 0) return n;
    } else if (!c->connected()) {
      return -1;
    }
    if (millis() - t0 > IO_TIMEOUT_MS) return -1;
    delay(1);
  }
}

static int sockWrite(void *ctx, const unsigned char *buf, size_t len) {
  WiFiClient *c = (WiFiClient *)ctx;
  uint32_t t0 = millis();
  for (;;) {
    size_t n = c->write(buf, len);
    if (n > 0) return (int)n;
    if (!c->connected() || millis() - t0 > IO_TIMEOUT_MS) return -1;
    delay(2);
  }
}

bool GroqTls::connect(const char *host, uint16_t port) {
  stop();
  err_ = 0;
  tcp_ = new WiFiClient();
  c_ = new GroqTlsCtx();
  iobuf_ = (uint8_t *)malloc(BR_SSL_BUFSIZE_MONO);
  if (!tcp_ || !c_ || !iobuf_) { err_ = -100; stop(); return false; }
  IPAddress ip;
  if (WiFi.hostByName(host, ip) != 1) { err_ = -104; stop(); return false; }      // DNS
  if (!tcp_->connect(ip, port, 10000)) { err_ = -101; stop(); return false; }
  tcp_->setNoDelay(true);

  initProfile(&c_->sc, &c_->x509);
  br_ssl_engine_set_buffer(&c_->sc.eng, iobuf_, BR_SSL_BUFSIZE_MONO, 0);   // jeden bufor (pol-dupleks): najpierw wysylamy, potem czytamy
  uint8_t seed[32];
  esp_fill_random(seed, sizeof(seed));
  br_ssl_engine_inject_entropy(&c_->sc.eng, seed, sizeof(seed));
  if (!br_ssl_client_reset(&c_->sc, host, 0)) { err_ = br_ssl_engine_last_error(&c_->sc.eng); stop(); return false; }
  br_sslio_init(&c_->io, &c_->sc.eng, sockRead, tcp_, sockWrite, tcp_);
  if (br_sslio_flush(&c_->io) < 0) {   // przeprowadza uzgodnienie TLS
    err_ = br_ssl_engine_last_error(&c_->sc.eng);
    if (err_ == 0) err_ = -102;
    stop();
    return false;
  }
  return true;
}

bool GroqTls::connectPlain(const char *host, uint16_t port) {
  stop();
  err_ = 0;
  plain_ = true;
  tcp_ = new WiFiClient();
  if (!tcp_ || !tcp_->connect(host, port, 5000)) { err_ = -101; stop(); return false; }
  tcp_->setNoDelay(true);
  return true;
}

bool GroqTls::write(const uint8_t *data, size_t n) {
  if (plain_) {
    if (!tcp_) return false;
    size_t off = 0;
    while (off < n) {
      int r = sockWrite(tcp_, data + off, n - off);
      if (r < 0) { err_ = -103; return false; }
      off += (size_t)r;
    }
    return true;
  }
  if (!c_) return false;
  if (br_sslio_write_all(&c_->io, data, n) < 0) { err_ = br_ssl_engine_last_error(&c_->sc.eng); return false; }
  return true;
}

bool GroqTls::flush() {
  if (plain_) return tcp_ != nullptr;
  if (!c_) return false;
  if (br_sslio_flush(&c_->io) < 0) { err_ = br_ssl_engine_last_error(&c_->sc.eng); return false; }
  return true;
}

int GroqTls::read(uint8_t *buf, size_t n) {
  if (plain_) return tcp_ ? sockRead(tcp_, buf, n) : -1;
  if (!c_) return -1;
  return br_sslio_read(&c_->io, buf, n);
}

bool GroqTls::alive() {
  if (plain_) return tcp_ && tcp_->connected() && tcp_->available() == 0;
  if (!tcp_ || !c_) return false;
  if (br_ssl_engine_current_state(&c_->sc.eng) == BR_SSL_CLOSED) return false;
  return tcp_->connected() && tcp_->available() == 0;
}

void GroqTls::stop() {
  plain_ = false;
  if (tcp_) { tcp_->stop(); delete tcp_; tcp_ = nullptr; }
  delete c_; c_ = nullptr;
  free(iobuf_); iobuf_ = nullptr;
}
