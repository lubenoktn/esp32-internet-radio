#include "tls_mem.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>

namespace {
  void* tlsCalloc(size_t n, size_t size) {
    void* p = heap_caps_calloc(n, size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) p = heap_caps_calloc(n, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return p;
  }
  // heap_caps_free uvoľní blok z PSRAM aj z vnútornej RAM (aj tie, čo
  // mbedTLS alokoval ešte pred begin())
  void tlsFree(void* p) { heap_caps_free(p); }
}

namespace TlsMem {
void begin() {
  if (!psramFound()) return;
  int r = mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
  Serial.printf("[tls] buffery HTTPS v PSRAM %s\n", r == 0 ? "OK" : "nie");
}
}
