#include "iss_calc.h"
#include "astro.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#ifdef ARDUINO
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
// Výpočet beží na pozadí desiatky sekúnd. Občas treba pustiť k slovu ostatné
// úlohy (aj IDLE), inak zasiahne watchdog a rádio sa reštartuje (v9: zvuk
// teraz dekóduje na tom istom jadre).
static inline void yieldCalc() { vTaskDelay(1); }
#else
static inline void yieldCalc() {}
#endif

namespace {
  const double D2R = M_PI / 180.0;
  const double XPDOTP = 1440.0 / (2.0 * M_PI);

  bool checksum(const char* l) {
    if (strlen(l) < 69) return false;
    int s = 0;
    for (int i = 0; i < 68; i++) {
      char c = l[i];
      if (c >= '0' && c <= '9') s += c - '0';
      else if (c == '-') s += 1;
    }
    return (s % 10) == l[68] - '0';
  }

  double field(const char* l, int from, int len) {     // stĺpce od 1
    char b[24];
    memcpy(b, l + from - 1, len);
    b[len] = 0;
    return atof(b);
  }

  // "-12345-6" -> -0.12345e-6 (zápis TLE s implicitnou desatinnou čiarkou)
  double expField(const char* l, int from) {
    char b[12];
    memcpy(b, l + from - 1, 8);
    b[8] = 0;
    double sign = b[0] == '-' ? -1 : 1;
    char mant[8];
    memcpy(mant, b + 1, 5);
    mant[5] = 0;
    double m = atof(mant) * 1e-5;
    int e = atoi(b + 6);
    if (b[6] == '-' || b[6] == '+') e = atoi(b + 6);
    return sign * m * pow(10.0, e);
  }

  void ecefObserver(double lat, double lon, double hKm, double o[3]) {
    const double a = 6378.137, f = 1 / 298.257223563, e2 = f * (2 - f);
    double la = lat * D2R, lo = lon * D2R;
    double N = a / sqrt(1 - e2 * sin(la) * sin(la));
    o[0] = (N + hKm) * cos(la) * cos(lo);
    o[1] = (N + hKm) * cos(la) * sin(lo);
    o[2] = (N * (1 - e2) + hKm) * sin(la);
  }
}

namespace IssCalc {

bool parseTle(const char* l1, const char* l2, elsetrec& rec, double& epochJd) {
  if (!l1 || !l2 || l1[0] != '1' || l2[0] != '2') return false;
  if (!checksum(l1) || !checksum(l2)) return false;
  int yy = (int)field(l1, 19, 2);
  int year = yy < 57 ? 2000 + yy : 1900 + yy;
  double days = field(l1, 21, 12);
  double ndot = field(l1, 34, 10);
  double nddot = expField(l1, 45);
  double bstar = expField(l1, 54);
  double incl = field(l2, 9, 8), raan = field(l2, 18, 8);
  char eb[10] = "0.";
  memcpy(eb + 2, l2 + 26, 7);
  eb[9] = 0;
  double ecc = atof(eb);
  double argp = field(l2, 35, 8), mo = field(l2, 44, 8), n = field(l2, 53, 11);
  if (n < 1 || n > 20) return false;

  // juliánsky dátum epochy: 0. januára roku + dni
  int y1 = year - 1;
  double jan1 = 1721425.5 + 365.0 * y1 + y1 / 4 - y1 / 100 + y1 / 400;   // JD 1. januára 0:00
  epochJd = jan1 - 1.0 + days;

  char satn[9];
  memcpy(satn, l1 + 2, 5);
  satn[5] = 0;
  memset(&rec, 0, sizeof(rec));
  bool ok = SGP4Funcs::sgp4init(wgs72, 'i', satn, epochJd - 2433281.5, bstar,
                                ndot / (XPDOTP * 1440.0), nddot / (XPDOTP * 1440.0 * 1440.0),
                                ecc, argp * D2R, incl * D2R, mo * D2R, n / XPDOTP,
                                raan * D2R, rec);
  return ok && rec.error == 0;
}

bool look(elsetrec& rec, double epochJd, time_t t, double lat, double lon, Look& out) {
  double jd = Astro::julian(t);
  double r[3], v[3];
  if (!SGP4Funcs::sgp4(rec, (jd - epochJd) * 1440.0, r, v)) return false;
  double th = SGP4Funcs::gstime_SGP4(jd);
  double x = r[0] * cos(th) + r[1] * sin(th);
  double y = -r[0] * sin(th) + r[1] * cos(th);
  double z = r[2];
  double o[3];
  ecefObserver(lat, lon, 0.2, o);
  double dx = x - o[0], dy = y - o[1], dz = z - o[2];
  double la = lat * D2R, lo = lon * D2R;
  // SEZ (juh, východ, zenit)
  double s = sin(la) * cos(lo) * dx + sin(la) * sin(lo) * dy - cos(la) * dz;
  double e = -sin(lo) * dx + cos(lo) * dy;
  double zz = cos(la) * cos(lo) * dx + cos(la) * sin(lo) * dy + sin(la) * dz;
  out.rangeKm = sqrt(dx * dx + dy * dy + dz * dz);
  out.el = asin(zz / out.rangeKm) / D2R;
  out.az = atan2(e, -s) / D2R;
  if (out.az < 0) out.az += 360;
  double rr = sqrt(x * x + y * y + z * z);
  out.latDeg = asin(z / rr) / D2R;
  out.lonDeg = atan2(y, x) / D2R;
  out.altKm = rr - 6378.137;
  // tieň Zeme (valec)
  double sd[3];
  Astro::sunDir(jd, sd);
  double dot = r[0] * sd[0] + r[1] * sd[1] + r[2] * sd[2];
  if (dot > 0) out.sunlit = true;
  else {
    double px = r[0] - dot * sd[0], py = r[1] - dot * sd[1], pz = r[2] - dot * sd[2];
    out.sunlit = sqrt(px * px + py * py + pz * pz) > 6378.137;
  }
  return true;
}

int findPasses(elsetrec& rec, double ep, time_t from, int hours, double lat, double lon,
               Pass* out, int maxN, float minEl) {
  int n = 0;
  Look L;
  auto el = [&](time_t t) { return look(rec, ep, t, lat, lon, L) ? L.el : -90.0; };
  auto edge = [&](time_t a, time_t b) {            // prechod cez 0° medzi a a b
    bool upA = el(a) >= 0;
    for (int i = 0; i < 12 && b - a > 1; i++) {
      time_t m = a + (b - a) / 2;
      if ((el(m) >= 0) == upA) a = m; else b = m;
    }
    return a + (b - a) / 2;
  };
  const time_t step = 60;
  time_t end = from + hours * 3600;
  double prev = el(from);
  time_t aos = prev >= 0 ? from : 0;
  int iter = 0;
  for (time_t t = from + step; t <= end && n < maxN; t += step) {
    if (++iter % 20 == 0) yieldCalc();
    double e = el(t);
    if (prev < 0 && e >= 0) aos = edge(t - step, t);
    if (prev >= 0 && e < 0 && aos) {
      time_t los = edge(t - step, t);
      Pass p;
      p.aos = aos; p.los = los;
      // maximum (zlatý rez nie je treba – krok 5 s stačí)
      double best = -90;
      for (time_t x = aos; x <= los; x += 5) {
        if (++iter % 20 == 0) yieldCalc();
        double v = el(x);
        if (v > best) { best = v; p.tmax = x; }
      }
      p.maxEl = best;
      if (best >= minEl) {
        double sunEl = 0;
        for (int i = 0; i < TRACK; i++) {
          time_t x = aos + (time_t)((double)(los - aos) * i / (TRACK - 1));
          look(rec, ep, x, lat, lon, L);
          p.trAz[i] = L.az; p.trEl[i] = L.el;
          sunEl = Astro::sunElevation(x, lat, lon);
          if (L.sunlit && L.el >= 10 && sunEl < -6) p.visible = true;
        }
        p.azAos = p.trAz[0]; p.azLos = p.trAz[TRACK - 1];
        look(rec, ep, p.tmax, lat, lon, L);
        p.azMax = L.az;
        out[n++] = p;
      }
      aos = 0;
    }
    prev = e;
  }
  return n;
}

}
