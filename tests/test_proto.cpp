// Test na komputerze: prawdziwy kod klienta (supla_proto.cpp) rozmawia z atrapa serwera zbudowana na tym samym srpc.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <assert.h>
#include "supla_proto.h"
#include "supla_common/srpc.h"

struct Pipe { std::vector<uint8_t> q; };
static Pipe c2s, s2c;

static int cliRead(void *buf, int n, void *) {
  if (s2c.q.empty()) return -1;
  int k = (int)s2c.q.size() < n ? (int)s2c.q.size() : n;
  memcpy(buf, s2c.q.data(), k);
  s2c.q.erase(s2c.q.begin(), s2c.q.begin() + k);
  return k;
}
static int cliWrite(const void *buf, int n, void *) {
  c2s.q.insert(c2s.q.end(), (const uint8_t *)buf, (const uint8_t *)buf + n);
  return n;
}

// ---- atrapa serwera ----
static void *srv = nullptr;
static int getNextCount = 0, lastAction = 0, lastSubject = 0, regCount = 0;
static int lastPercent = -1, lastTilt = 0, serverVersion = 29;
static TAction_RGBW_Parameters lastRgbw;
static TAction_HVAC_Parameters lastHvac;
static bool tokenOk = true;
static bool wantReject = false;
static char regEmail[64];

static _supla_int_t srvRead(void *buf, _supla_int_t n, void *) {
  if (c2s.q.empty()) return -1;
  int k = (int)c2s.q.size() < n ? (int)c2s.q.size() : n;
  memcpy(buf, c2s.q.data(), k);
  c2s.q.erase(c2s.q.begin(), c2s.q.begin() + k);
  return k;
}
static _supla_int_t srvWrite(void *buf, _supla_int_t n, void *) {
  s2c.q.insert(s2c.q.end(), (uint8_t *)buf, (uint8_t *)buf + n);
  return n;
}

template <typename T> static void fillChan(T &c, int id, int func, const char *cap, int sub0, int sub1, bool online) {
  memset(&c, 0, sizeof(c));
  c.Id = id; c.Func = func; c.online = online ? 1 : 0;
  c.value.sub_value[0] = sub0; c.value.sub_value[1] = sub1; c.value.sub_value_type = SUBV_TYPE_SENSOR;
  snprintf(c.Caption, sizeof(c.Caption), "%s", cap);
  c.CaptionSize = strlen(cap) + 1;
}

template <typename P> static void fillPack(P *p) {
  p->count = 5; p->total_left = 0;
  fillChan(p->items[0], 101, 20, "Brama wjazdowa", 1, 0, true);   // zamknieta
  fillChan(p->items[1], 102, 30, "Brama garazowa", 0, 0, true);   // otwarta
  fillChan(p->items[2], 103, 10, "Furtka", 1, 0, true);           // inna funkcja
  fillChan(p->items[3], 104, 420, "Termostat", 0, 0, true);
  fillChan(p->items[4], 105, 40, "Salon", 0, 0, true);
  p->items[4].EOL = 1;
}

static void srvVersionError(void *s, unsigned char remote, void *) { srpc_sdc_async_versionerror(s, remote); }

static void srvCall(void *s, unsigned _supla_int_t, unsigned _supla_int_t, void *, unsigned char) {
  TsrpcReceivedData rd; memset(&rd, 0, sizeof(rd));
  if (srpc_getdata(s, &rd, 0) != SUPLA_RESULT_TRUE) return;
  switch (rd.call_id) {
    case SUPLA_CS_CALL_REGISTER_CLIENT_D: {
      regCount++;
      snprintf(regEmail, sizeof(regEmail), "%s", rd.data.cs_register_client_d->Email);
      TSC_SuplaRegisterClientResult_D r; memset(&r, 0, sizeof(r));
      r.result_code = wantReject ? SUPLA_RESULTCODE_REGISTRATION_DISABLED : SUPLA_RESULTCODE_TRUE;
      r.activity_timeout = 120; r.ChannelCount = 3; r.version = 20; r.version_min = 1;
      srpc_sc_async_registerclient_result_d(s, &r);
      if (!wantReject) {
        if (serverVersion >= 23) {
          TSC_SuplaChannelPack_E *p = (TSC_SuplaChannelPack_E *)calloc(1, sizeof(TSC_SuplaChannelPack_E));
          fillPack(p); srpc_sc_async_channelpack_update_e(s, p); free(p);
          TSC_SuplaChannelRelationPack *rp = (TSC_SuplaChannelRelationPack *)calloc(1, sizeof(TSC_SuplaChannelRelationPack));
          rp->count = 2; rp->items[0].Id = 105; rp->items[0].ParentId = 104; rp->items[0].Type = CHANNEL_RELATION_TYPE_MAIN_TERMOMETER;
          rp->items[1].Id = 101; rp->items[1].ParentId = 102; rp->items[1].EOL = 1;
          srpc_sc_async_channel_relation_pack_update(s, rp); free(rp);
        } else {
          TSC_SuplaChannelPack_D *p = (TSC_SuplaChannelPack_D *)calloc(1, sizeof(TSC_SuplaChannelPack_D));
          fillPack(p); srpc_sc_async_channelpack_update_d(s, p); free(p);
        }
      }
      break;
    }
    case SUPLA_CS_CALL_OAUTH_TOKEN_REQUEST: {
      TSC_OAuthTokenRequestResult t; memset(&t, 0, sizeof(t));
      t.ResultCode = tokenOk ? SUPLA_OAUTH_RESULTCODE_SUCCESS : SUPLA_OAUTH_RESULTCODE_ERROR;
      snprintf(t.Token.Token, sizeof(t.Token.Token), "abc.aHR0cHM6Ly9zdnI1LnN1cGxhLm9yZw==");
      t.Token.TokenSize = strlen(t.Token.Token) + 1; t.Token.ExpiresIn = 300;
      srpc_cs_async_oauth_token_request_result(s, &t);
      break;
    }
    case SUPLA_CS_CALL_GET_CHANNEL_VALUE_WITH_AUTH: {      // jak supla-server: konto rozpoznawane po identyfikatorze, kanal musi do niego nalezec
      TCS_GetChannelValueWithAuth *q = rd.data.cs_get_value_with_auth;
      TSC_GetChannelValueResult r; memset(&r, 0, sizeof(r));
      r.ChannelId = q->ChannelId;
      bool mine = q->Auth.AccessID == 77 && !strcmp(q->Auth.AccessIDpwd, "abcd1234"), other = q->Auth.AccessID == 88 && !strcmp(q->Auth.AccessIDpwd, "obce");
      r.ResultCode = q->Auth.Email[0] || !(mine || other) ? SUPLA_RESULTCODE_BAD_CREDENTIALS : other ? SUPLA_RESULTCODE_SUBJECT_NOT_FOUND : q->ChannelId == 101 ? SUPLA_RESULTCODE_TRUE : SUPLA_RESULTCODE_CHANNEL_IS_OFFLINE;
      srpc_sc_async_get_channel_value_result(s, &r);
      break;
    }
    case SUPLA_CS_CALL_GET_NEXT: getNextCount++; break;
    case SUPLA_CS_CALL_EXECUTE_ACTION: {
      lastAction = rd.data.cs_action->ActionId; lastSubject = rd.data.cs_action->SubjectId;
      if (rd.data.cs_action->ParamSize == sizeof(TAction_ShadingSystem_Parameters)) {
        TAction_ShadingSystem_Parameters *sp = (TAction_ShadingSystem_Parameters *)rd.data.cs_action->Param;
        lastPercent = sp->Percentage; lastTilt = sp->Tilt;
      }
      if (lastAction == ACTION_SET_RGBW_PARAMETERS && rd.data.cs_action->ParamSize == sizeof(lastRgbw)) memcpy(&lastRgbw, rd.data.cs_action->Param, sizeof(lastRgbw));
      if (lastAction == ACTION_HVAC_SET_PARAMETERS && rd.data.cs_action->ParamSize == sizeof(lastHvac)) memcpy(&lastHvac, rd.data.cs_action->Param, sizeof(lastHvac));
      TSC_ActionExecutionResult res; memset(&res, 0, sizeof(res));
      res.ResultCode = SUPLA_RESULTCODE_TRUE; res.ActionId = lastAction; res.SubjectId = lastSubject; res.SubjectType = 1;
      srpc_sc_async_action_execution_result(s, &res);
      break;
    }
  }
  srpc_rd_free(&rd);
}

static void pump(SuplaProto &c, int rounds = 20) {
  for (int i = 0; i < rounds; i++) { assert(c.iterate()); srpc_iterate_device(srv); }
}

int main() {
  TsrpcParams sp; srpc_params_init(&sp);
  sp.data_read = srvRead; sp.data_write = srvWrite; sp.on_remote_call_received = srvCall; sp.user_params = nullptr;
  srv = srpc_init(&sp); srpc_set_proto_version(srv, 29);

  SuplaProto c;
  SuplaProtoIO io = {cliRead, cliWrite, nullptr};
  uint8_t guid[16], key[16]; for (int i = 0; i < 16; i++) { guid[i] = i; key[i] = 100 + i; }
  assert(c.begin(io, "ja@example.com", "", guid, key, "Panel bram", "svr5.supla.org"));
  pump(c);

  printf("stan: %d (2=zarejestrowany), email na serwerze: %s\n", c.state(), regEmail);
  assert(c.state() == SP_REGISTERED);
  assert(c.channelCount() == 5);
  const SuplaChannel *g = c.find(101), *k = c.find(102);
  printf("brama: func=%d '%s' online=%d sensor=%d sub0=%d\n", g->func, g->caption, g->online, g->hasSensor, g->sub0);
  printf("garaz: func=%d '%s' sub0=%d\n", k->func, k->caption, k->sub0);
  assert(g->func == 20 && g->sub0 == 1 && strcmp(g->caption, "Brama wjazdowa") == 0);
  assert(k->func == 30 && k->sub0 == 0);
  printf("serwer dostal GET_NEXT: %d razy\n", getNextCount);
  assert(getNextCount >= 1);

  // zmiana stanu: brama wjazdowa otwiera sie, potem czesciowo
  uint32_t before = c.changeCounter();
  TSC_SuplaChannelValue_B v; memset(&v, 0, sizeof(v));
  v.Id = 101; v.online = 1; v.value.sub_value[0] = 0; v.value.sub_value_type = SUBV_TYPE_SENSOR;
  srpc_sc_async_channel_value_update_b(srv, &v);
  pump(c);
  g = c.find(101);
  printf("po aktualizacji: sub0=%d, zmian=%u -> %u\n", g->sub0, before, c.changeCounter());
  assert(g->sub0 == 0 && c.changeCounter() > before);

  TSC_SuplaChannelValuePack_B *vp = (TSC_SuplaChannelValuePack_B *)calloc(1, sizeof(TSC_SuplaChannelValuePack_B));
  vp->count = 1; vp->items[0].Id = 102; vp->items[0].online = 1; vp->items[0].value.sub_value[0] = 1;
  vp->items[0].value.sub_value[1] = 1; vp->items[0].value.sub_value_type = SUBV_TYPE_SENSOR; vp->items[0].EOL = 1;
  srpc_sc_async_channelvalue_pack_update_b(srv, vp); free(vp);
  pump(c);
  k = c.find(102);
  printf("garaz po paczce: sub0=%d sub1=%d\n", k->sub0, k->sub1);
  assert(k->sub0 == 1 && k->sub1 == 1);

  // komenda
  assert(c.executeAction(101, ACTION_OPEN));
  pump(c);
  printf("serwer dostal akcje %d na kanale %d; wynik akcji u klienta: %d (seq %u)\n", lastAction, lastSubject, c.actionResult(), c.actionSeq());
  assert(lastAction == ACTION_OPEN && lastSubject == 101 && c.actionSeq() == 1 && c.actionResult() == SUPLA_RESULTCODE_TRUE);

  // termostat widoczny razem ze swoim termometrem, temperatura zadana i jasnosc
  assert(c.find(104) && c.find(104)->func == 420 && c.find(104)->thermoId == 105 && c.find(102)->thermoId == 0);
  // przypisane kanaly: czujnik ma kanal glowny, a glowny nie; 101 i 102 z paczki testowej
  assert(c.find(105)->parentId == 104 && c.find(104)->parentId == 0 && c.find(101)->parentId == 102 && c.find(102)->parentId == 0);
  // EOL jak w supla-server: 2 = poczatek listy, 1 = koniec, 3 = jedyna pozycja
  auto rel = [&](std::initializer_list<TSC_SuplaChannelRelation> l) {
    TSC_SuplaChannelRelationPack *rp = (TSC_SuplaChannelRelationPack *)calloc(1, sizeof(TSC_SuplaChannelRelationPack));
    for (auto &r : l) rp->items[rp->count++] = r;
    srpc_sc_async_channel_relation_pack_update(srv, rp); free(rp); pump(c);
  };
  rel({{2, 101, 102, 1}, {0, 105, 104, 4}});                              // lista w dwoch paczkach
  rel({{0, 102, 101, 1}, {0, 103, 999, 3}, {0, 104, 104, 0}, {1, 0, 0, 0}});   // wzajemne, nieznany kanal glowny, sam do siebie
  assert(c.find(105)->parentId == 104 && c.find(101)->parentId == 102 && c.find(102)->parentId == 0 && c.find(103)->parentId == 0 && c.find(104)->parentId == 0);
  rel({{3, 0, 0, 0}});                                                    // powiazania usuniete w SUPLA Cloud
  assert(c.find(105)->parentId == 0 && c.find(101)->parentId == 0 && c.find(104)->thermoId == 0);
  printf("powiazania: ok\n");
  assert(c.setTemperature(104, true, 2150, false, 0));
  pump(c);
  assert(lastAction == ACTION_HVAC_SET_PARAMETERS && lastHvac.SetpointTemperatureHeat == 2150 && lastHvac.Mode == 0 && lastHvac.Flags == SUPLA_HVAC_VALUE_FLAG_SETPOINT_TEMP_HEAT_SET);
  assert(c.setBrightness(103, 60, false, false));
  pump(c);
  assert(lastRgbw.Brightness == 60 && lastRgbw.ColorBrightness == -1 && lastRgbw.Color == 0);
  printf("termostat: %d, jasnosc: %d\n", lastHvac.SetpointTemperatureHeat, lastRgbw.Brightness);

  // token do SUPLA Cloud
  assert(c.requestToken()); pump(c);
  assert(c.tokenSeq() == 1 && !strcmp(c.cloudToken(), "abc.aHR0cHM6Ly9zdnI1LnN1cGxhLm9yZw==") && c.tokenLifetime() == 300);
  tokenOk = false; assert(c.requestToken()); pump(c); assert(c.tokenSeq() == 2 && !c.cloudToken()[0]);
  printf("token: ok\n");

  // roleta: procent zamkniecia
  assert(c.shutPartially(102, 40));
  pump(c);
  assert(lastAction == ACTION_SHUT_PARTIALLY && lastSubject == 102 && lastPercent == 40 && lastTilt == -1 && !c.shutPartially(102, 101));
  printf("roleta: akcja %d, %d%%\n", lastAction, lastPercent);

  // ping
  c.pingIfNeeded(200000); pump(c);

  // odrzucenie rejestracji
  c.end(); c2s.q.clear(); s2c.q.clear();
  wantReject = true;
  SuplaProto c2; assert(c2.begin(io, "ja@example.com", "", guid, key, "Panel bram", "svr5.supla.org"));
  pump(c2);
  printf("odrzucenie: stan=%d kod=%d (%s)\n", c2.state(), c2.resultCode(), suplaProtoResultText(c2.resultCode()));
  assert(c2.state() == SP_REJECTED && c2.resultCode() == SUPLA_RESULTCODE_REGISTRATION_DISABLED);

  // starszy serwer (22): odrzuca wersje 29, druga proba juz z jego wersja i paczka D
  wantReject = false; serverVersion = 22;
  srpc_free(srv); c2.end(); c2s.q.clear(); s2c.q.clear();
  SuplaProto c3;
  assert(c3.begin(io, "ja@example.com", "", guid, key, "Panel bram", "svr5.supla.org"));
  c2s.q.clear();                       // serwer nie rozumie wersji 29 i odpowiada swoja
  TSDC_SuplaVersionError ve = {1, 22};
  TsrpcParams sp2; srpc_params_init(&sp2);
  sp2.data_read = srvRead; sp2.data_write = srvWrite; sp2.on_remote_call_received = srvCall;
  srv = srpc_init(&sp2); srpc_set_proto_version(srv, 22);
  srpc_sdc_async_versionerror(srv, 29);
  for (int i = 0; i < 20; i++) srpc_iterate_device(srv);
  // biblioteka testowa podaje w odpowiedzi wlasna wersje - podmieniamy ja na 22 (ostatni bajt tresci przed znacznikiem konca)
  for (size_t i = 0; i + 1 < s2c.q.size(); i++) if (s2c.q[i] == SUPLA_PROTO_VERSION_MIN && s2c.q[i + 1] == SUPLA_PROTO_VERSION) { s2c.q[i + 1] = ve.server_version; }
  for (int i = 0; i < 20 && c3.state() != SP_VERSION_ERROR; i++) c3.iterate();
  assert(c3.state() == SP_VERSION_ERROR);
  c3.end(); c2s.q.clear(); s2c.q.clear();
  assert(c3.begin(io, "ja@example.com", "", guid, key, "Panel bram", "svr5.supla.org"));
  pump(c3);
  printf("starszy serwer: stan=%d kanalow=%d\n", c3.state(), c3.channelCount());
  assert(c3.state() == SP_REGISTERED && c3.channelCount() == 5);
  // sprawdzenie identyfikatora dostepu (reset hasla do strony)
  srpc_free(srv); c3.end(); c2s.q.clear(); s2c.q.clear(); serverVersion = 29; srv = srpc_init(&sp2); srpc_set_proto_version(srv, 29);
  auto ver = [&](int id, const char *pwd, int ch) { SuplaProto v; int before = regCount; assert(v.beginVerify(io, id, pwd, guid, key, "svr5.supla.org", ch)); pump(v); assert(v.verifyDone() && regCount == before); int r = suplaVerifyResult(v.verifyCode()); v.end(); return r; };
  assert(ver(77, "abcd1234", 101) == SV_OK); assert(ver(77, "abcd1234", 102) == SV_OK);
  assert(ver(77, "abcd123", 101) == SV_BAD); assert(ver(78, "abcd1234", 101) == SV_BAD); assert(ver(88, "obce", 101) == SV_OTHER_ACCOUNT);
  assert(suplaVerifyResult(SUPLA_RESULTCODE_CLIENT_NOT_EXISTS) == SV_OTHER_ACCOUNT); assert(suplaVerifyResult(0) == SV_BAD && suplaVerifyResult(SUPLA_RESULTCODE_ACCESSID_DISABLED) == SV_DISABLED);
  printf("identyfikator dostepu: dobre haslo, zle haslo, obce konto - ok\n");
  printf("WSZYSTKIE TESTY OK\n");
  return 0;
}
extern "C" void serialPrintLn(const char *m) { /* log biblioteki - pomijamy w tescie */ (void)m; }
