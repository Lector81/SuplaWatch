#include "alarms.h"
#include "audio.h"
#include "config.h"
#include "eventlog.h"
#include "tts.h"
#include "ui.h"
#include "voice.h"
#include "voice_alarm.h"
#include <Preferences.h>

AlarmBook alarms;
static const uint32_t RING_MS = 10 * 60000;    // budzik dzwoni najwyzej tyle, potem zostaje sam napis
static const int REMIND_TIMES = 5;             // przypomnienie powtarza sygnal co minute

bool alarmsClock(time_t &now) { now = time(nullptr); return now > 1700000000; }

void alarmsLoad() {
  Preferences p;
  p.begin("gatepanel", false);
  alarms.decode(p.getString("alarms", "").c_str());
  p.end();
}
static void save() {
  char *b = (char *)malloc(1200);
  if (!b) return;
  alarms.encode(b, 1200);
  Preferences p;
  p.begin("gatepanel", false);
  p.putString("alarms", b);
  p.end();
  free(b);
  alarms.dirty = false;
}

void alarmSpeech(const Alarm &a, char *out, int n) {
  if (a.reminder) snprintf(out, n, "Przypomnienie: %s.", a.text);
  else snprintf(out, n, "%s%s", a.text, a.text[0] ? "." : "");
}

// Budzik lub przypomnienie podane glosem: zapisuje i powtarza, co zrozumial
static void applyVoice(const VoiceAlarm &v, time_t now) {
  const Alarm &a = v.a;
  char when[140], say[136];
  String show;
  say[0] = 0;
  if (v.cmd == VA_SET) {
    int same = -1;
    for (int i = 0; i < alarms.n; i++) {
      const Alarm &x = alarms.a[i];
      if (x.reminder == a.reminder && x.minute == a.minute && x.days == a.days && (a.days || x.date == a.date) && !strcmp(x.text, a.text)) same = i;
    }
    alarmWhen(a, now, when, sizeof(when));
    if (alarms.set(same, a, now) < 0) show = "Lista budzików jest pełna";
    else {
      show = String(a.reminder ? "Przypomnę " : "Budzik ") + when;
      if (a.reminder) {
        int n = snprintf(say, sizeof(say), "Przypomnę %s: %s.", when, a.text);
        if (n >= (int)sizeof(say)) snprintf(say, sizeof(say), "Przypomnienie ustawione.");
      } else snprintf(say, sizeof(say), "Budzik ustawiony %s.", when);
    }
  } else {                                        // wylacz najblizszy wlaczony (albo ten o podanej godzinie)
    int best = -1;
    for (int i = 0; i < alarms.n; i++) {
      const Alarm &x = alarms.a[i];
      if (x.on && x.reminder == a.reminder && (a.minute == 1440 || x.minute == a.minute) && (best < 0 || x.next < alarms.a[best].next)) best = i;
    }
    if (best < 0) show = a.reminder ? "Nie ma takiego przypomnienia" : "Nie ma takiego budzika";
    else {
      const Alarm &x = alarms.a[best];
      char t[12];
      snprintf(t, sizeof(t), "%d:%02d", x.minute / 60, x.minute % 60);
      show = String(a.reminder ? "Wyłączono przypomnienie " : "Wyłączono budzik ") + t;
      snprintf(say, sizeof(say), "%s.", show.c_str());
      if (x.reminder && !x.days) alarms.remove(best); else alarms.toggle(best, now);
    }
  }
  logf("glos: %s", show.c_str());
  uiWake();
  uiToast(show);
  audioBeep(say[0] ? 1200 : 400);
  if (say[0] && ttsReady()) audioSayNow(say);
  else if (say[0]) logf("glos: bez mowionego potwierdzenia - synteza mowy nie jest ustawiona");
  if (v.cmd == VA_SET && say[0] && ttsReady()) {   // tresc przypomnienia pobrana na zapas
    alarmSpeech(a, say, sizeof(say));
    if (say[0]) audioPrepare(say);
  }
}

void alarmsTick() {
  static uint32_t last = 0, startAt = 0, soundAt = 0;
  static int shown = -1, times = 0;
  static uint32_t shownRev = 0;
  time_t now;
  bool clock = alarmsClock(now);

  VoiceAlarm va;
  if (voiceAlarmTake(va) && clock) applyVoice(va, now);

  int key = uiRingKey(), r = alarms.ringing();
  if (key && r >= 0) {
    audioWarnStop();
    logf("%s: %s", alarms.a[r].reminder ? "przypomnienie" : "budzik", key == 1 ? "drzemka" : "wylaczony");
    if (key == 1) alarms.snoozeFor(r, now, cfg.alSnooze); else alarms.stop(r);
    shown = -1;                                  // nastepny czekajacy zaczyna od poczatku
  }
  int t = uiAlarmTapped();
  if (t >= 0 && clock) alarms.toggle(t, now);
  if (key || t >= 0 || millis() - last >= 250) {
    last = millis();
    if (clock) alarms.tick(now);
  }
  if (alarms.dirty) save();

  r = alarms.ringing();
  if (r != shown || (r >= 0 && shownRev != alarms.rev)) {
    if (r < 0 && shown >= 0) audioWarnStop();      // wylaczony na stronie panelu
    if (r >= 0 && r != shown) { startAt = millis(); soundAt = 0; times = 0; logf("%s dzwoni", alarms.a[r].reminder ? "przypomnienie" : "budzik"); }
    shown = r;
    shownRev = alarms.rev;
  }
  if (r < 0) return;
  const Alarm &a = alarms.a[r];
  bool play = a.reminder ? times < REMIND_TIMES : millis() - startAt < RING_MS;
  if (!play) return;
  uiWake();
  if (!audioIdle() || (soundAt && millis() - soundAt < (a.reminder ? 60000u : 1500u))) return;
  soundAt = millis() | 1;
  audioWarn(a.reminder ? cfg.rmSound : cfg.alSound, cfg.alVol);
  char s[136];
  alarmSpeech(a, s, sizeof(s));
  if (s[0] && ttsReady() && (a.reminder || times % 5 == 0)) audioWarnSay(s, cfg.alVol);
  times++;
}
