#pragma once
#include <Arduino.h>

// Prevedie UTF-8 text (napr. "Rádio Žilina") na čisté ASCII ("Radio Zilina").
String toAscii(const char* s);
inline String toAscii(const String& s) { return toAscii(s.c_str()); }

// Prevedie UTF-8 text na text pre displej: slovenské a české písmená s diakritikou
// ostanú (1 bajt na znak, pozri lcd_font.h), ostatné sa nahradia ako v toAscii.
String toLcd(const char* s);
inline String toLcd(const String& s) { return toLcd(s.c_str()); }
