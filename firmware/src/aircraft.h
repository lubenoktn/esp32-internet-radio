#pragma once
#include <stdint.h>

// Lietadlá v okolí – údaje ADS-B z https://api.adsb.lol (zadarmo, bez kľúča),
// záloha https://opendata.adsb.fi. Sťahuje sa na pozadí, ale len keď je
// obrazovka "Lietadlá" zapnutá (alebo je otvorená záložka na webe).
// Poloha domova sa berie z nastavenia počasia.
namespace Aircraft {
  struct Plane {
    char     hex[8];       // ICAO adresa (napr. "4bb261")
    char     call[9];      // volací znak, inak registrácia
    char     type[5];      // typ lietadla (A320, B738…)
    float    x, y;         // km na východ / sever od domova (v čase seenMs)
    float    dist;         // km
    int16_t  bearing;      // smer od domova 0..359°
    int32_t  altFt;        // barometrická výška v stopách
    bool     hasAlt, ground, hasTrack;
    float    speed;        // km/h
    float    track;        // kurz 0..360°
    int16_t  vrate;        // stúpanie ft/min (+ hore)
    uint32_t seenMs;       // millis(), kedy bola poloha platná
  };
  const int MAX = 30;      // uchová sa max. 30 najbližších

  struct Data {
    bool     valid = false;    // máme platný zoznam
    bool     error = false;    // posledné sťahovanie zlyhalo
    uint32_t gen = 0;          // zvýši sa pri každej zmene
    uint32_t fetchedMs = 0;
    uint16_t radiusKm = 0;     // okruh, pre ktorý platí zoznam
    int      total = 0;        // počet lietadiel v okruhu (aj nad MAX)
    int      count = 0;
    Plane    p[MAX];
  };

  void begin();
  void setActive(bool on);     // obrazovka Lietadlá zapnutá / vypnutá
  void webTouch();             // web práve zobrazuje zoznam (na 20 s zapne sťahovanie)
  void locationChanged();      // poloha domova sa zmenila
  uint32_t gen();
  void get(Data& out);

  uint16_t radiusKm();
  void     setRadiusKm(uint16_t km);
  bool     hideGround();
  void     setHideGround(bool on);

  // Poloha lietadla teraz (dopočítaná z rýchlosti a kurzu), km od domova
  void position(const Plane& p, uint32_t nowMs, float& x, float& y);
  // Svetová strana po slovensky: S, SV, V, JV, J, JZ, Z, SZ
  const char* compass(int deg);
}
