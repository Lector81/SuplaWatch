#include "supla_proto.h"
#include <string.h>
#include <stdio.h>
#include "supla_common/srpc.h"
#include "version.h"

// Wersja 29: od 21 serwer pokazuje termostaty, od 25 pompy i zrodla ciepla, od 26 zbiorniki, od 29 czujniki dymu i gazu.
// Paczki kanalow przychodza wtedy w wersji E, a ze starszego serwera (< 23) w wersji D.

static _supla_int_t cbRead(void *buf, _supla_int_t count, void *user) {
  SuplaProto *p = (SuplaProto *)user;
  return p->io_.read ? p->io_.read(buf, count, p->io_.ctx) : 0;
}

static _supla_int_t cbWrite(void *buf, _supla_int_t count, void *user) {
  SuplaProto *p = (SuplaProto *)user;
  return p->io_.write ? p->io_.write(buf, count, p->io_.ctx) : 0;
}

static void cbCall(void *srpc, unsigned _supla_int_t rrId, unsigned _supla_int_t callType, void *user,
                   unsigned char protoVersion) {
  (void)srpc; (void)rrId; (void)callType; (void)protoVersion;
  ((SuplaProto *)user)->onCall();
}

SuplaProto::SuplaProto() { memset(ch_, 0, sizeof(ch_)); }
SuplaProto::~SuplaProto() { end(); }

bool SuplaProto::start(const SuplaProtoIO &io) {
  end();
  io_ = io;
  nch_ = 0;
  relNew_ = true;
  memset(ch_, 0, sizeof(ch_));
  resultCode_ = 0;
  state_ = SP_REGISTERING;

  TsrpcParams params;
  srpc_params_init(&params);
  params.data_read = cbRead;
  params.data_write = cbWrite;
  params.on_remote_call_received = cbCall;
  params.user_params = this;
  srpc_ = srpc_init(&params);
  if (!srpc_) return false;
  srpc_set_proto_version(srpc_, version_);
  return true;
}

SuplaVerify suplaVerifyResult(int code) {
  switch (code) {
    case SUPLA_RESULTCODE_TRUE:
    case SUPLA_RESULTCODE_CHANNEL_IS_OFFLINE: return SV_OK;             // dane poprawne, a kanal nalezy do tego konta
    case SUPLA_RESULTCODE_CLIENT_NOT_EXISTS:
    case SUPLA_RESULTCODE_SUBJECT_NOT_FOUND: return SV_OTHER_ACCOUNT;   // haslo dobre, ale to inne konto
    case SUPLA_RESULTCODE_ACCESSID_DISABLED:
    case SUPLA_RESULTCODE_INACTIVE:
    case SUPLA_RESULTCODE_CLIENT_DISABLED: return SV_DISABLED;
    case SUPLA_RESULTCODE_TEMPORARILY_UNAVAILABLE: return SV_NET;
    default: return SV_BAD;
  }
}

bool SuplaProto::beginVerify(const SuplaProtoIO &io, int32_t accessId, const char *accessPwd, const uint8_t guid[16], const uint8_t authKey[16],
                             const char *serverName, int32_t channelId) {
  verifyDone_ = false;
  verifyCode_ = 0;
  verifyChannel_ = channelId;
  if (!start(io)) return false;
  TCS_GetChannelValueWithAuth q;
  memset(&q, 0, sizeof(q));
  q.ChannelId = channelId;
  q.Auth.AccessID = accessId;                // pusty Email = serwer sprawdza identyfikator, a nie klucz panelu
  snprintf(q.Auth.AccessIDpwd, sizeof(q.Auth.AccessIDpwd), "%s", accessPwd);
  snprintf(q.Auth.ServerName, sizeof(q.Auth.ServerName), "%s", serverName ? serverName : "");
  memcpy(q.Auth.GUID, guid, SUPLA_GUID_SIZE);
  memcpy(q.Auth.AuthKey, authKey, SUPLA_AUTHKEY_SIZE);
  return srpc_cs_async_get_channel_value_with_auth(srpc_, &q) != SUPLA_RESULT_FALSE;
}

bool SuplaProto::begin(const SuplaProtoIO &io, const char *email, const char *password, const uint8_t guid[16],
                       const uint8_t authKey[16], const char *clientName, const char *serverName) {
  if (!start(io)) return false;
  TCS_SuplaRegisterClient_D reg;
  memset(&reg, 0, sizeof(reg));
  snprintf(reg.Email, SUPLA_EMAIL_MAXSIZE, "%s", email ? email : "");
  snprintf(reg.Password, SUPLA_PASSWORD_MAXSIZE, "%s", password ? password : "");
  snprintf(reg.Name, SUPLA_CLIENT_NAME_MAXSIZE, "%s", clientName ? clientName : "ESP32");
  snprintf(reg.SoftVer, SUPLA_SOFTVER_MAXSIZE, "%s", "SuplaWatch " APP_VERSION);
  snprintf(reg.ServerName, SUPLA_SERVER_NAME_MAXSIZE, "%s", serverName ? serverName : "");
  memcpy(reg.AuthKey, authKey, SUPLA_AUTHKEY_SIZE);
  memcpy(reg.GUID, guid, SUPLA_GUID_SIZE);
  return srpc_cs_async_registerclient_d(srpc_, &reg) != SUPLA_RESULT_FALSE;
}

void SuplaProto::end() {
  if (srpc_) {
    srpc_free(srpc_);
    srpc_ = nullptr;
  }
  state_ = SP_IDLE;
}

bool SuplaProto::iterate() {
  if (!srpc_) return false;
  return srpc_iterate_device(srpc_) != SUPLA_RESULT_FALSE;
}

void SuplaProto::pingIfNeeded(uint32_t nowMs) {
  if (!srpc_ || state_ != SP_REGISTERED) return;
  uint32_t every = (activityTimeout_ > 20 ? (activityTimeout_ - 10) : 10) * 1000UL;
  if (nowMs - lastPing_ >= every) {
    lastPing_ = nowMs;
    srpc_dcs_async_ping_server(srpc_);
  }
}

bool SuplaProto::sendAction(int32_t channelId, int actionId, const void *param, int size) {
  if (!srpc_ || state_ != SP_REGISTERED) return false;
  TCS_Action a;
  memset(&a, 0, sizeof(a));
  a.ActionId = actionId;
  a.SubjectId = channelId;
  a.SubjectType = ACTION_SUBJECT_TYPE_CHANNEL;
  a.ParamSize = size;
  if (size) memcpy(a.Param, param, size);
  return srpc_cs_async_execute_action(srpc_, &a) != SUPLA_RESULT_FALSE;
}

bool SuplaProto::requestToken() {
  return srpc_ && state_ == SP_REGISTERED && srpc_cs_async_oauth_token_request(srpc_) != SUPLA_RESULT_FALSE;
}

bool SuplaProto::executeAction(int32_t channelId, int actionId) { return sendAction(channelId, actionId, nullptr, 0); }

bool SuplaProto::shutPartially(int32_t channelId, int percent) {
  if (percent < 0 || percent > 100) return false;
  TAction_ShadingSystem_Parameters p;
  memset(&p, 0, sizeof(p));
  p.Percentage = (char)percent;
  p.Tilt = -1;   // bez zmiany pochylenia lameli
  return sendAction(channelId, ACTION_SHUT_PARTIALLY, &p, sizeof(p));
}

bool SuplaProto::setBrightness(int32_t channelId, int percent, bool rgb, bool cct) {
  if (percent < 0 || percent > 100) return false;
  TAction_RGBW_Parameters p;
  memset(&p, 0, sizeof(p));
  p.Brightness = rgb ? -1 : (char)percent;   // -1 = bez zmiany
  p.ColorBrightness = rgb ? (char)percent : -1;
  p.WhiteTemperature = cct ? -1 : 0;
  return sendAction(channelId, ACTION_SET_RGBW_PARAMETERS, &p, sizeof(p));
}

bool SuplaProto::setTemperature(int32_t channelId, bool heat, int heat100, bool cool, int cool100) {
  TAction_HVAC_Parameters p;
  memset(&p, 0, sizeof(p));                  // Mode = NOT_SET: zmienia tylko temperature zadana
  if (heat) { p.SetpointTemperatureHeat = heat100; p.Flags |= SUPLA_HVAC_VALUE_FLAG_SETPOINT_TEMP_HEAT_SET; }
  if (cool) { p.SetpointTemperatureCool = cool100; p.Flags |= SUPLA_HVAC_VALUE_FLAG_SETPOINT_TEMP_COOL_SET; }
  return p.Flags && sendAction(channelId, ACTION_HVAC_SET_PARAMETERS, &p, sizeof(p));
}

const SuplaChannel *SuplaProto::find(int32_t id) const {
  for (int i = 0; i < nch_; i++)
    if (ch_[i].id == id) return &ch_[i];
  return nullptr;
}

SuplaChannel *SuplaProto::upsert(int32_t id) {
  for (int i = 0; i < nch_; i++)
    if (ch_[i].id == id) return &ch_[i];
  if (nch_ >= MAX_CHANNELS) return nullptr;
  SuplaChannel *c = &ch_[nch_++];
  memset(c, 0, sizeof(*c));
  c->id = id;
  return c;
}

void SuplaProto::applyValue(int32_t id, int online, const char *value, const char *sub, int subType,
                            bool hasSubType) {
  SuplaChannel *c = upsert(id);
  if (!c) return;
  c->online = (online & SUPLA_CHANNEL_ONLINE_FLAG_ONLINE) != 0;
  static_assert(sizeof(c->value) == SUPLA_CHANNELVALUE_SIZE, "rozmiar stanu kanalu");
  memcpy(c->value, value, sizeof(c->value));
  c->sub0 = (uint8_t)sub[0];
  c->sub1 = (uint8_t)sub[1];
  if (hasSubType) c->hasSensor = (subType == SUBV_TYPE_SENSOR);
  else if (c->sub0 || c->sub1) c->hasSensor = true;
  changes_++;
}

template <typename Pack> void SuplaProto::takePack(Pack &p) {
  for (int i = 0; i < p.count && i < SUPLA_CHANNELPACK_MAXCOUNT; i++) {
    auto &it = p.items[i];
    SuplaChannel *c = upsert(it.Id);
    if (!c) continue;
    c->func = it.Func;
    unsigned n = it.CaptionSize;
    if (n > sizeof(c->caption)) n = sizeof(c->caption);
    if (n > SUPLA_CHANNEL_CAPTION_MAXSIZE) n = SUPLA_CHANNEL_CAPTION_MAXSIZE;
    if (n > 0) memcpy(c->caption, it.Caption, n);
    c->caption[n > 0 ? n - 1 : 0] = 0;
    applyValue(it.Id, it.online, it.value.value, it.value.sub_value, it.value.sub_value_type, true);
  }
}

// Powiazanie liczy sie tylko wtedy, gdy panel widzi oba kanaly - inaczej czujnik nie bylby widoczny nigdzie
void SuplaProto::takeRelation(int32_t child, int32_t parent, int type) {
  if (!child || !parent || child == parent) return;       // (0, 0) = pusta lista
  SuplaChannel *c = nullptr, *p = nullptr;
  for (int k = 0; k < nch_; k++) {
    if (ch_[k].id == child) c = &ch_[k];
    if (ch_[k].id == parent) p = &ch_[k];
  }
  if (!p) return;
  if (type == CHANNEL_RELATION_TYPE_MAIN_TERMOMETER) p->thermoId = child;
  if (c && p->func && p->parentId != child && !c->parentId) c->parentId = parent;   // dwa kanaly przypisane do siebie nawzajem: jeden zostaje
}

void SuplaProto::onCall() {
  if (!srpc_) return;
  TsrpcReceivedData rd;
  memset(&rd, 0, sizeof(rd));
  if (srpc_getdata(srpc_, &rd, 0) != SUPLA_RESULT_TRUE) return;

  bool next = false;  // po paczkach danych klient prosi serwer o kolejne (jak w oficjalnym kliencie)

  switch (rd.call_id) {
    case SUPLA_SDC_CALL_VERSIONERROR:
      state_ = SP_VERSION_ERROR;
      if (rd.data.sdc_version_error && rd.data.sdc_version_error->server_version >= 19 && rd.data.sdc_version_error->server_version < version_)
        version_ = rd.data.sdc_version_error->server_version;
      break;

    case SUPLA_SC_CALL_REGISTER_CLIENT_RESULT_D: {
      TSC_SuplaRegisterClientResult_D *r = rd.data.sc_register_client_result_d;
      if (r) {
        resultCode_ = r->result_code;
        if (r->result_code == SUPLA_RESULTCODE_TRUE) {
          state_ = SP_REGISTERED;
          if (r->activity_timeout > 0) activityTimeout_ = r->activity_timeout;
        } else {
          state_ = SP_REJECTED;
        }
      }
      break;
    }

    case SUPLA_SC_CALL_CHANNELPACK_UPDATE_D:
      if (rd.data.sc_channel_pack_d) takePack(*rd.data.sc_channel_pack_d);
      next = true;
      break;

    case SUPLA_SC_CALL_CHANNELPACK_UPDATE_E:
      if (rd.data.sc_channel_pack_e) takePack(*rd.data.sc_channel_pack_e);
      next = true;
      break;

    case SUPLA_SC_CALL_CHANNEL_RELATION_PACK_UPDATE: {   // ktory kanal jest przypisany do ktorego
      TSC_SuplaChannelRelationPack *p = rd.data.sc_channel_relation_pack;
      for (int i = 0; p && i < p->count && i < SUPLA_CHANNEL_RELATION_PACK_MAXCOUNT; i++) {
        // Pole EOL to dwa znaczniki: 2 = poczatek listy, 1 = koniec. Po zmianie serwer przysyla cala liste jeszcze raz.
        if (relNew_ || (p->items[i].EOL & 2))
          for (int k = 0; k < nch_; k++) ch_[k].thermoId = ch_[k].parentId = 0;
        relNew_ = (p->items[i].EOL & 1) != 0;
        takeRelation(p->items[i].Id, p->items[i].ParentId, p->items[i].Type);
        changes_++;
      }
      next = true;
      break;
    }

    case SUPLA_SC_CALL_CHANNEL_VALUE_UPDATE: {
      TSC_SuplaChannelValue *v = rd.data.sc_channel_value;
      if (v) applyValue(v->Id, v->online, v->value.value, v->value.sub_value, 0, false);
      next = true;
      break;
    }

    case SUPLA_SC_CALL_CHANNEL_VALUE_UPDATE_B: {
      TSC_SuplaChannelValue_B *v = rd.data.sc_channel_value_b;
      if (v) applyValue(v->Id, v->online, v->value.value, v->value.sub_value, v->value.sub_value_type, true);
      next = true;
      break;
    }

    case SUPLA_SC_CALL_CHANNELVALUE_PACK_UPDATE: {
      TSC_SuplaChannelValuePack *p = rd.data.sc_channelvalue_pack;
      if (p)
        for (int i = 0; i < p->count && i < SUPLA_CHANNELVALUE_PACK_MAXCOUNT; i++)
          applyValue(p->items[i].Id, p->items[i].online, p->items[i].value.value, p->items[i].value.sub_value, 0,
                     false);
      next = true;
      break;
    }

    case SUPLA_SC_CALL_CHANNELVALUE_PACK_UPDATE_B: {
      TSC_SuplaChannelValuePack_B *p = rd.data.sc_channelvalue_pack_b;
      if (p)
        for (int i = 0; i < p->count && i < SUPLA_CHANNELVALUE_PACK_MAXCOUNT; i++)
          applyValue(p->items[i].Id, p->items[i].online, p->items[i].value.value, p->items[i].value.sub_value,
                     p->items[i].value.sub_value_type, true);
      next = true;
      break;
    }

    case SUPLA_SC_CALL_ACTION_EXECUTION_RESULT: {
      TSC_ActionExecutionResult *r = rd.data.sc_action_execution_result;
      if (r) {
        actionResult_ = r->ResultCode;
        actionSeq_++;
      }
      break;
    }

    case SUPLA_SC_CALL_GET_CHANNEL_VALUE_RESULT:
      if (rd.data.sc_get_value_result && rd.data.sc_get_value_result->ChannelId == verifyChannel_) {
        verifyCode_ = rd.data.sc_get_value_result->ResultCode;
        verifyDone_ = true;
      }
      break;

    case SUPLA_SC_CALL_OAUTH_TOKEN_REQUEST_RESULT: {
      TSC_OAuthTokenRequestResult *r = rd.data.sc_oauth_tokenrequest_result;
      token_[0] = 0;
      if (r && r->ResultCode == SUPLA_OAUTH_RESULTCODE_SUCCESS && r->Token.TokenSize > 0 && r->Token.TokenSize <= SUPLA_OAUTH_TOKEN_MAXSIZE) {
        memcpy(token_, r->Token.Token, r->Token.TokenSize);
        token_[r->Token.TokenSize - 1] = 0;
        tokenLife_ = r->Token.ExpiresIn;
      }
      tokenSeq_++;
      break;
    }

    // Pozostale paczki (lokalizacje, grupy, sceny, relacje...) nie sa potrzebne, ale serwer czeka na potwierdzenie.
    case SUPLA_SC_CALL_LOCATION_UPDATE:
    case SUPLA_SC_CALL_LOCATIONPACK_UPDATE:
    case SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE:
    case SUPLA_SC_CALL_CHANNELGROUP_PACK_UPDATE_B:
    case SUPLA_SC_CALL_CHANNELGROUP_RELATION_PACK_UPDATE:
    case SUPLA_SC_CALL_SCENE_PACK_UPDATE:
    case SUPLA_SC_CALL_SCENE_STATE_PACK_UPDATE:
    case SUPLA_SC_CALL_CHANNELEXTENDEDVALUE_PACK_UPDATE:
    case SUPLA_SC_CALL_CHANNEL_STATE_PACK_UPDATE:
      next = true;
      break;

    default:
      break;
  }

  srpc_rd_free(&rd);
  if (next) srpc_cs_async_get_next(srpc_);
}

const char *suplaProtoResultText(int code) {
  switch (code) {
    case SUPLA_RESULTCODE_TRUE: return "OK";
    case SUPLA_RESULTCODE_REGISTRATION_DISABLED:
      return "wlacz rejestracje aplikacji w SUPLA Cloud";
    case SUPLA_RESULTCODE_ACCESSID_NOT_ASSIGNED:
      return "przypisz aplikacji ID dostepu w SUPLA Cloud";
    case SUPLA_RESULTCODE_BAD_CREDENTIALS: return "bledny e-mail lub haslo";
    case SUPLA_RESULTCODE_CLIENT_DISABLED: return "aplikacja zablokowana w SUPLA Cloud";
    case SUPLA_RESULTCODE_CLIENT_LIMITEXCEEDED: return "przekroczony limit aplikacji";
    case SUPLA_RESULTCODE_ACCESSID_DISABLED: return "identyfikator dostepu wylaczony";
    case SUPLA_RESULTCODE_AUTHKEY_ERROR: return "usun aplikacje w Cloud i zarejestruj ponownie";
    case SUPLA_RESULTCODE_GUID_ERROR: return "blad GUID";
    case SUPLA_RESULTCODE_TEMPORARILY_UNAVAILABLE: return "serwer chwilowo niedostepny";
    default: return "nieznany blad rejestracji";
  }
}

static_assert(SP_ACTION_OPEN == ACTION_OPEN && SP_ACTION_CLOSE == ACTION_CLOSE && SP_ACTION_OPEN_CLOSE == ACTION_OPEN_CLOSE && SP_ACTION_STEP_BY_STEP == ACTION_STEP_BY_STEP, "ACTION_*");
