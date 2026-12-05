#pragma once
// TLS (HTTPS) pamäť v PSRAM (v11.10).
//
// mbedTLS v Arduino core 3.x berie buffery (~20–40 kB na jedno HTTPS spojenie)
// len z vnútornej RAM. Keď hrá stanica a beží web, vnútornej RAM ostáva
// ~45 kB a HTTPS na lietadlá / počasie / ISS / hlas zlyhá pri nadväzovaní
// spojenia ("Server s lietadlami je nedostupný"). Toto presmeruje alokácie
// mbedTLS do 8 MB PSRAM (vnútorná RAM len ako záloha).
namespace TlsMem {
  void begin();   // volať čo najskôr v setup(), pred prvým HTTPS spojením
}
