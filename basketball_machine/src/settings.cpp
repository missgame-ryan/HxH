#include "settings.h"
#include <Preferences.h>

static Settings    g;
static Preferences prefs;
static const char* NS = "bball";

void settingsBegin() {
    prefs.begin(NS, false);
    g.gainBg     = prefs.getFloat("gBg",     0.02f);
    g.gainBallin = prefs.getFloat("gBallin", 0.02f);
    g.gainWin    = prefs.getFloat("gWin",    0.05f);
    g.gainLose   = prefs.getFloat("gLose",   0.05f);
    Serial.printf("[settings] bg=%.3f ballin=%.3f win=%.3f lose=%.3f\n",
                  g.gainBg, g.gainBallin, g.gainWin, g.gainLose);
}

Settings& settings() { return g; }

void settingsSave() {
    prefs.putFloat("gBg",     g.gainBg);
    prefs.putFloat("gBallin", g.gainBallin);
    prefs.putFloat("gWin",    g.gainWin);
    prefs.putFloat("gLose",   g.gainLose);
    Serial.println("[settings] saved");
}
