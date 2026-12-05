#pragma once
#include <stdint.h>

// Jazyk rozhrania (displej, web, hlasová hláška) – od verzie 11.
// Nastavuje sa na webe (hlavička stránky), uloží sa do NVS "radio" / "lang".
// Kalendár menín a sviatkov (SK / CZ) je samostatné nastavenie – Namedays.
namespace I18n {
  enum Lang : uint8_t { SK = 0, CS = 1, EN = 2, COUNT = 3 };

  void    begin();                 // načíta jazyk z NVS
  uint8_t lang();
  void    setLang(uint8_t l);      // uloží do NVS
  const char* code();              // "sk" / "cs" / "en" (TTS, geokódovanie, web)
  const char* label(uint8_t l);    // "SK" / "CZ" / "EN"
  int     parse(const char* s);    // "sk"/"cz"/"cs"/"en"/"0".. -> Lang, -1 neznámy

  // Vyberie text podľa aktuálneho jazyka
  inline const char* L(const char* sk, const char* cs, const char* en);

  // Názvy dní a mesiacov v aktuálnom jazyku
  const char* dayName(int wd);     // 0 = nedeľa: "Nedeľa" / "Neděle" / "Sunday"
  const char* dayShort(int wd);    // "Ne" / "Ne" / "Sun"
  const char* monthGen(int m);     // 1..12: "januára" / "ledna" / "January"
  const char* monthShort(int m);   // 1..12: "JAN" / "LED" / "JAN"

  // Číslovka + tvar slova: plural(5, "minúta"...) – vyberie podľa jazyka a čísla.
  // forms = { 1, 2–4, 5+ } (EN: { 1, 2+, 2+ })
  const char* pick(long n, const char* one, const char* few, const char* many);

  // Kompas (8 smerov) – skratky: S/SV/V... (SK), S/SV/V... s J (CZ), N/NE/E... (EN)
  const char* compass(double azDeg);

  extern volatile uint8_t gLang;
}

inline const char* I18n::L(const char* sk, const char* cs, const char* en) {
  return gLang == CS ? cs : gLang == EN ? en : sk;
}
using I18n::L;
