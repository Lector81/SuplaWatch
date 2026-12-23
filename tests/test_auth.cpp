// Logowanie bez hasla: test_auth klucz <haslo> <sol>  |  test_auth sprawdz <klucz> <wyzwanie> <dowod>  |  test_auth js
#include "webauth.h"
int main(int c, char **v) {
  if (c > 1 && !strcmp(v[1], "js")) { printf("%s", AUTH_JS); return 0; }
  if (c == 4 && !strcmp(v[1], "klucz")) { uint8_t s[16]; char o[WEBKEY_LEN + 1]; if (!waUnhex(v[3], s, 16)) return 2; webauthMake(v[2], s, o); puts(o); return 0; }
  if (c == 5) return webauthCheck(v[2], v[3], v[4]) ? 0 : 1;
  return 2;
}
