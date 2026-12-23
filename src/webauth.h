#pragma once
// Logowanie do strony bez przesylania hasla (zasada jak w SCRAM-SHA-256, RFC 5802):
//   K = PBKDF2(haslo, sol, WEBAUTH_ITER)   C = HMAC(K, "Client Key")   S = SHA256(C)
// Panel zapisuje tylko sol i S. Przy logowaniu przegladarka odsyla C xor HMAC(S, jednorazowe wyzwanie).
// Podsluchanego logowania nie da sie powtorzyc, a z samego S (np. odczytanego z pamieci) nie da sie zalogowac.
// Te same obliczenia w przegladarce wykonuje AUTH_JS ponizej. Test: tests/test_auth.py
#include <stdint.h>
#include <stdio.h>
#include <string.h>
extern "C" {
#include "bearssl.h"
}

static const int WEBAUTH_ITER = 10000;
static const int WEBKEY_LEN = 96;            // 32 znaki soli + 64 znaki S, szesnastkowo

inline void waHmac(const uint8_t *key, int kn, const void *d, int n, uint8_t out[32]) {
  br_hmac_key_context k;
  br_hmac_context c;
  br_hmac_key_init(&k, &br_sha256_vtable, key, kn);
  br_hmac_init(&c, &k, 0);
  br_hmac_update(&c, d, n);
  br_hmac_out(&c, out);
}
inline void waSha(const void *d, int n, uint8_t out[32]) {
  br_sha256_context c;
  br_sha256_init(&c);
  br_sha256_update(&c, d, n);
  br_sha256_out(&c, out);
}
inline void waHex(const uint8_t *d, int n, char *out) { for (int i = 0; i < n; i++) snprintf(out + i * 2, 3, "%02x", d[i]); }
inline bool waUnhex(const char *s, uint8_t *out, int n) {       // dokladnie n bajtow, tylko male litery
  auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
  for (int i = 0; i < n; i++) {
    int h = v(s[i * 2]), l = h < 0 ? -1 : v(s[i * 2 + 1]);
    if (l < 0) return false;
    out[i] = (uint8_t)(h << 4 | l);
  }
  return s[n * 2] == 0;
}

// Klucz sprawdzajacy z hasla (tylko do przeliczenia hasla zapisanego przez starsza wersje)
inline void webauthMake(const char *pass, const uint8_t salt[16], char out[WEBKEY_LEN + 1]) {
  uint8_t msg[20], u[32], k[32], s[32];
  memcpy(msg, salt, 16);
  msg[16] = msg[17] = msg[18] = 0;
  msg[19] = 1;
  br_hmac_key_context hk;
  br_hmac_context c;
  br_hmac_key_init(&hk, &br_sha256_vtable, pass, strlen(pass));
  br_hmac_init(&c, &hk, 0);
  br_hmac_update(&c, msg, sizeof(msg));
  br_hmac_out(&c, u);
  memcpy(k, u, 32);
  for (int i = 1; i < WEBAUTH_ITER; i++) {
    br_hmac_init(&c, &hk, 0);
    br_hmac_update(&c, u, 32);
    br_hmac_out(&c, u);
    for (int j = 0; j < 32; j++) k[j] ^= u[j];
  }
  waHmac(k, 32, "Client Key", 10, u);
  waSha(u, 32, s);
  waHex(salt, 16, out);
  waHex(s, 32, out + 32);
}

inline bool webauthCheck(const char *webKey, const char *nonce, const char *proofHex) {
  uint8_t s[32], p[32], sig[32], h[32];
  if (strlen(webKey) != WEBKEY_LEN || !waUnhex(webKey + 32, s, 32) || !waUnhex(proofHex, p, 32)) return false;
  waHmac(s, 32, nonce, (int)strlen(nonce), sig);
  for (int i = 0; i < 32; i++) p[i] ^= sig[i];
  waSha(p, 32, h);
  uint8_t d = 0;
  for (int i = 0; i < 32; i++) d |= h[i] ^ s[i];
  return d == 0;
}

// Strona dziala przez http, a tam przegladarki nie udostepniaja crypto.subtle - stad wlasny SHA-256
static const char AUTH_JS[] =
  "var A=(function(){var K=[],I=[],n=2,i,p;for(;K.length<64;n++){p=1;for(i=2;i*i<=n;i++)if(n%i==0){p=0;break}if(p){if(I.length<8)I.push(Math.sqrt(n)*4294967296|0);K.push(Math.pow(n,1/3)*4294967296|0)}}"
  "function R(x,n){return x>>>n|x<<32-n}"
  "function C(h,m){var w=m.slice(0,16),a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],k=h[7],i,x,y,t;for(i=0;i<64;i++){"
  "if(i>15){x=w[i-15];y=w[i-2];w[i]=w[i-16]+(R(x,7)^R(x,18)^x>>>3)+w[i-7]+(R(y,17)^R(y,19)^y>>>10)|0}"
  "t=k+(R(e,6)^R(e,11)^R(e,25))+(e&f^~e&g)+K[i]+w[i]|0;y=(R(a,2)^R(a,13)^R(a,22))+(a&b^a&c^b&c)|0;k=g;g=f;f=e;e=d+t|0;d=c;c=b;b=a;a=t+y|0}"
  "return[h[0]+a|0,h[1]+b|0,h[2]+c|0,h[3]+d|0,h[4]+e|0,h[5]+f|0,h[6]+g|0,h[7]+k|0]}"
  "function S(h,d,q){var b=d.concat(128),i,j,w,l=(q+d.length)*8;while(b.length%64!=56)b.push(0);b.push(0,0,0,0,l>>>24,l>>>16&255,l>>>8&255,l&255);"
  "for(i=0;i<b.length;i+=64){w=[];for(j=0;j<64;j+=4)w.push(b[i+j]<<24|b[i+j+1]<<16|b[i+j+2]<<8|b[i+j+3]);h=C(h,w)}return h}"
  "function B(w){var r=[];w.forEach(function(x){r.push(x>>>24,x>>>16&255,x>>>8&255,x&255)});return r}"
  "function H(k){if(k.length>64)k=B(S(I,k,0));k=k.slice();while(k.length<64)k.push(0);function P(v){var w=[];for(var j=0;j<64;j+=4)w.push((k[j]^v)<<24|(k[j+1]^v)<<16|(k[j+2]^v)<<8|k[j+3]^v);return C(I,w)}"
  "var a=P(54),o=P(92);return{m:function(d){return S(o,B(S(a,d,64)),64)},r:function(u){var t=[-2147483648,0,0,0,0,0,0,768];return C(o,C(a,u.concat(t)).concat(t))}}}"
  "function T(s){return Array.from(new TextEncoder().encode(s))}"
  "function X(b){return b.map(function(x){return(x<16?'0':'')+x.toString(16)}).join('')}"
  "function U(s){return s.match(/../g).map(function(x){return parseInt(x,16)})}"
  "function Q(p,s,n){var h=H(T(p)),u=h.m(U(s).concat(0,0,0,1)),k=u.slice(),i,j;for(i=1;i<n;i++){u=h.r(u);for(j=0;j<8;j++)k[j]^=u[j]}var c=B(H(B(k)).m(T('Client Key')));return{c:c,s:B(S(I,c,0))}}"
  "return{klucz:function(p,s,n){return X(Q(p,s,n).s)},dowod:function(p,s,n,w){var q=Q(p,s,n),g=B(H(q.s).m(T(w)));return X(q.c.map(function(x,i){return x^g[i]}))},"
  "sol:function(){return X(Array.from(crypto.getRandomValues(new Uint8Array(16))))}}})();";
