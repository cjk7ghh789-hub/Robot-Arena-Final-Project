#pragma once
#include "config.hpp"
#include <cmath>
#include <utility>

inline double distancepairs(const std::pair<double, double>& a,
                            const std::pair<double, double>& b) {
  return std::hypot(a.first - b.first, a.second - b.second);
}
inline double degToRad(double deg) { return deg * (PI / 180.0); }
inline double normalizeDegrees(double deg) {
  double result = std::fmod(deg, 360.0);
  return result < 0 ? result + 360.0 : result;
}
inline std::pair<double, double> headingDirection(double heading) {
  if (heading == 0) return {1, 0};
  if (heading == 90) return {0, 1};
  if (heading == 180) return {-1, 0};
  if (heading == 270) return {0, -1};
  return {std::cos(degToRad(heading)), std::sin(degToRad(heading))};
}
inline bool fitsInArena(const std::pair<double, double>& p, double radius) {
  return std::isfinite(p.first) && std::isfinite(p.second) &&
         std::isfinite(radius) && radius > 0 &&
         p.first >= radius && p.first <= xSize - radius &&
         p.second >= radius && p.second <= ySize - radius;
}
