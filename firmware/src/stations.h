#pragma once
#include <Arduino.h>

struct Station {
  String name;
  String url;
};

// Zoznam staníc uložený vo flash pamäti (LittleFS, súbor /stations.json).
// Pri prvom spustení sa naplní predvolenými stanicami zo stations.cpp.
// Upravuje sa cez webovú stránku rádia.
namespace Stations {
  void begin();
  int  count();
  const Station& get(int index);

  int  add(const String& name, const String& url);  // vráti index alebo -1
  bool remove(int index);                           // posledná sa nedá zmazať
  bool move(int index, int dir);                    // dir = -1 hore, +1 dole
  bool rename(int index, const String& name);
  void resetToDefaults();
  int  maxCount();
}
