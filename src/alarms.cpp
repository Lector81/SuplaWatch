#include "alarms.h"
#include "audio.h"
#include "config.h"
#include "eventlog.h"
#include "tts.h"
#include "ui.h"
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

void alarmsTick() {
  static uint32_t last = 0, startAt = 0, soundAt = 0;
  static int shown = -1, times = 0;
  static uint32_t shownRev = 0;
  time_t now;
  bool clock = alarmsClock(now);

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
