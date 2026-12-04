#pragma once
#include <stdint.h>

// Meniny (oficiálny slovenský kalendár) a sviatky SR – všetko offline vo flash.
namespace Namedays {
  // Mená na daný deň (UTF-8, napr. "Andrej, Ondrej, Andreas"), "" ak nik nemá meniny.
  // 29. február má mená len v prestupnom roku.
  const char* names(int year, int month, int day);

  enum Kind : uint8_t { NONE = 0, DAY_OFF, STATE, MEMORIAL };
  struct Holiday {
    Kind        kind = NONE;   // DAY_OFF = deň pracovného pokoja (voľno)
    const char* name = "";     // STATE = štátny sviatok, ale pracovný deň
    const char* shortName = "";// MEMORIAL = pamätný deň bez voľna (napr. Pamiatka zosnulých)
  };
  Holiday holiday(int year, int month, int day);

  // Veľkonočná nedeľa (gregoriánsky kalendár)
  void easter(int year, int& month, int& day);

  // Najbližší sviatok s voľnom odo dňa (vrátane). Vráti počet dní (0 = dnes), -1 ak nič.
  int nextDayOff(int year, int month, int day, Holiday& h, int& hy, int& hm, int& hd);

  // Hľadanie mena (bez ohľadu na veľkosť písmen a diakritiku): vráti počet nájdených dní
  // a prvý z nich v month/day. Hľadá sa celé meno, napr. "lubos" -> 10. 3.? (Ľuboš)
  int find(const char* name, int& month, int& day);

  int daysInMonth(int year, int month);
  int weekday(int year, int month, int day);      // 0 = nedeľa
  void addDays(int& year, int& month, int& day, int delta);

  extern const char* const kDayName[7];           // "Nedeľa", "Pondelok", ...
  extern const char* const kDayShort[7];          // "Ne", "Po", ...
  extern const char* const kMonthGen[12];         // "januára", "februára", ...
}
