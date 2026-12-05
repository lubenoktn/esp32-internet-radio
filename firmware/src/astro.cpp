#include "astro.h"
#include <math.h>
#include "i18n.h"

namespace {
  const double D2R = M_PI / 180.0;
  double norm360(double a) { a = fmod(a, 360.0); return a < 0 ? a + 360.0 : a; }

  // GMST v radiánoch
  double gmst(double jd) {
    double T = (jd - 2451545.0) / 36525.0;
    double g = 280.46061837 + 360.98564736629 * (jd - 2451545.0) + 0.000387933 * T * T;
    return norm360(g) * D2R;
  }

  double elevationOf(double jd, double ra, double dec, double lat, double lon, double* az = nullptr) {
    double H = gmst(jd) + lon * D2R - ra;
    double la = lat * D2R;
    double sinEl = sin(la) * sin(dec) + cos(la) * cos(dec) * cos(H);
    double el = asin(sinEl);
    if (az) {
      double y = -sin(H) * cos(dec);
      double x = sin(dec) * cos(la) - cos(dec) * sin(la) * cos(H);
      *az = norm360(atan2(y, x) / D2R);
    }
    return el / D2R;
  }

  // Mesiac – nízka presnosť (Astronomical Almanac), ~0,3°
  void moonEcl(double jd, double& lam, double& bet) {
    double T = (jd - 2451545.0) / 36525.0;
    lam = 218.32 + 481267.881 * T
        + 6.29 * sin((135.0 + 477198.87 * T) * D2R)
        - 1.27 * sin((259.3 - 413335.36 * T) * D2R)
        + 0.66 * sin((235.7 + 890534.22 * T) * D2R)
        + 0.21 * sin((269.9 + 954397.74 * T) * D2R)
        - 0.19 * sin((357.5 + 35999.05 * T) * D2R)
        - 0.11 * sin((186.5 + 966404.03 * T) * D2R);
    bet = 5.13 * sin((93.3 + 483202.02 * T) * D2R)
        + 0.28 * sin((228.2 + 960400.89 * T) * D2R)
        - 0.28 * sin((318.3 + 6003.15 * T) * D2R)
        - 0.17 * sin((217.6 - 407332.21 * T) * D2R);
    lam = norm360(lam) * D2R;
    bet *= D2R;
  }

  double elongAt(time_t t) {
    double jd = Astro::julian(t), ra, dec, ls, lm, bm;
    Astro::sunRaDec(jd, ra, dec, ls);
    moonEcl(jd, lm, bm);
    return norm360((lm - ls) / D2R);
  }

  // Nájde v intervale [a, b] okamih, keď f(t) - level zmení znamienko
  template <class F>
  time_t bisect(F f, time_t a, time_t b, double level) {
    double fa = f(a) - level;
    for (int i = 0; i < 20 && b - a > 5; i++) {
      time_t m = a + (b - a) / 2;
      double fm = f(m) - level;
      if ((fm < 0) == (fa < 0)) { a = m; fa = fm; } else b = m;
    }
    return a + (b - a) / 2;
  }
}

namespace Astro {

double julian(time_t t) { return (double)t / 86400.0 + 2440587.5; }

void sunRaDec(double jd, double& ra, double& dec, double& lambda) {
  double n = jd - 2451545.0;
  double L = norm360(280.460 + 0.9856474 * n);
  double g = norm360(357.528 + 0.9856003 * n) * D2R;
  double lam = (L + 1.915 * sin(g) + 0.020 * sin(2 * g)) * D2R;
  double eps = (23.439 - 0.0000004 * n) * D2R;
  ra = atan2(cos(eps) * sin(lam), cos(lam));
  dec = asin(sin(eps) * sin(lam));
  lambda = lam;
}

void sunDir(double jd, double v[3]) {
  double ra, dec, lam;
  sunRaDec(jd, ra, dec, lam);
  v[0] = cos(dec) * cos(ra);
  v[1] = cos(dec) * sin(ra);
  v[2] = sin(dec);
}

double sunElevation(time_t t, double lat, double lon) {
  double jd = julian(t), ra, dec, lam;
  sunRaDec(jd, ra, dec, lam);
  return elevationOf(jd, ra, dec, lat, lon);
}

double sunAzimuth(time_t t, double lat, double lon) {
  double jd = julian(t), ra, dec, lam, az;
  sunRaDec(jd, ra, dec, lam);
  elevationOf(jd, ra, dec, lat, lon, &az);
  return az;
}

SunDay sunDay(time_t a, time_t b, double lat, double lon) {
  SunDay s;
  auto f = [&](time_t t) { return sunElevation(t, lat, lon); };
  const double H0 = -0.833;                     // refrakcia + polomer Slnka
  const time_t step = 600;
  double prev = f(a), best = prev;
  time_t bestT = a;
  for (time_t t = a + step; ; t += step) {
    if (t > b) t = b;
    double e = f(t);
    if (prev < H0 && e >= H0 && !s.rise) s.rise = bisect(f, t - step, t, H0);
    if (prev >= H0 && e < H0 && !s.set)  s.set  = bisect(f, t - step, t, H0);
    if (prev < -6 && e >= -6 && !s.dawn) s.dawn = bisect(f, t - step, t, -6);
    if (prev >= -6 && e < -6 && !s.dusk) s.dusk = bisect(f, t - step, t, -6);
    if (e > best) { best = e; bestT = t; }
    prev = e;
    if (t >= b) break;
  }
  // spresni poludnie (maximum) okolo bestT
  time_t lo = bestT - step, hi = bestT + step;
  for (int i = 0; i < 20 && hi - lo > 10; i++) {
    time_t m1 = lo + (hi - lo) / 3, m2 = hi - (hi - lo) / 3;
    if (f(m1) < f(m2)) lo = m1; else hi = m2;
  }
  s.noon = (lo + hi) / 2;
  s.noonElev = f(s.noon);
  if (!s.rise && !s.set) s.polar = s.noonElev > H0 ? 1 : -1;
  return s;
}

Moon moon(time_t t) {
  Moon m;
  m.elong = elongAt(t);
  m.illum = (1 - cos(m.elong * D2R)) / 2;
  m.ageDays = m.elong / 360.0 * 29.530589;
  return m;
}

time_t nextPhase(time_t t, int which) {
  double target = (which & 3) * 90.0;
  // vzdialenosť do cieľa v stupňoch (0..360), klesá s časom
  auto f = [&](time_t x) { return norm360(target - elongAt(x)); };
  const time_t step = 6 * 3600;
  double prev = f(t);
  for (time_t x = t + step; x < t + 31 * 86400; x += step) {
    double d = f(x);
    if (d > prev + 180) {                          // prešli sme cez cieľ (skok 0 -> 360)
      time_t a = x - step, b = x;
      for (int i = 0; i < 22 && b - a > 30; i++) {
        time_t m = a + (b - a) / 2;
        if (f(m) > 180) b = m; else a = m;
      }
      return a;
    }
    prev = d;
  }
  return 0;
}

const char* phaseName(double e) {
  if (e < 8 || e >= 352)  return L("Nov", "Nov", "New Moon");
  if (e < 82)             return L("Dorastajúci kosák", "Dorůstající srpek", "Waxing crescent");
  if (e < 98)             return L("Prvá štvrť", "První čtvrť", "First quarter");
  if (e < 172)            return L("Dorastajúci Mesiac", "Dorůstající Měsíc", "Waxing gibbous");
  if (e < 188)            return L("Spln", "Úplněk", "Full Moon");
  if (e < 262)            return L("Cúvajúci Mesiac", "Couvající Měsíc", "Waning gibbous");
  if (e < 278)            return L("Posledná štvrť", "Poslední čtvrť", "Last quarter");
  return L("Cúvajúci kosák", "Couvající srpek", "Waning crescent");
}

double moonElevation(time_t t, double lat, double lon) {
  double jd = julian(t), lam, bet;
  moonEcl(jd, lam, bet);
  double eps = 23.439 * D2R;
  double ra = atan2(sin(lam) * cos(eps) - tan(bet) * sin(eps), cos(lam));
  double dec = asin(sin(bet) * cos(eps) + cos(bet) * sin(eps) * sin(lam));
  // paralaxa Mesiaca ~0,95° – hrubá oprava
  return elevationOf(jd, ra, dec, lat, lon) - 0.95 * cos(elevationOf(jd, ra, dec, lat, lon) * D2R);
}

}
