#pragma once
#include <stdint.h>

// Meniny a sviatky – všetko offline vo flash.
// Od verzie 11 dva kalendáre: slovenský (meniny + sviatky SR) a český
// (jmeniny + svátky ČR). Názvy sviatkov sú v jazyku rozhrania (I18n).
namespace Namedays {
  enum Cal : uint8_t { CAL_SK = 0, CAL_CZ = 1, CAL_COUNT = 2 };
  void    begin();              // načíta kalendár z NVS ("radio" / "cal")
  uint8_t calendar();
  void    setCalendar(uint8_t c);
  const char* calLabel(uint8_t c); // "SK" / "CZ"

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
  // a prvý z nich v month/day. Hľadá sa celé meno, napr. "lubos" -> 10. 3. (Ľuboš) v SK kalendári
  int find(const char* name, int& month, int& day);

  int daysInMonth(int year, int month);
  int weekday(int year, int month, int day);      // 0 = nedeľa
  void addDays(int& year, int& month, int& day, int delta);

  // Názvy dní a mesiacov: I18n::dayName(), dayShort(), monthGen()
}
