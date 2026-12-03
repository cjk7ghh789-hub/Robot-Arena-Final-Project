#include "Bullet.hpp"
#include "methods.hpp"
#include "Geometry.hpp"
#include <stdexcept>

Bullet::Bullet(std::pair<double, double> start, double radius, double deg,
               char shooter)
    : start(start), radius(radius), deg(deg), shooter(shooter) {
  if (!fitsInArena(start, radius) || !std::isfinite(deg) ||
      (shooter != 'a' && shooter != 'b')) {
    throw std::invalid_argument(
        "invalid bullet position, radius, angle or shooter");
  }
  this->deg = normalizeDegrees(deg);
}

std::pair<double, double> Bullet::getEnd() const {
  return rayToBoundary(start, deg, radius);
}

std::vector<std::pair<double, double>> Bullet::getProjectile() const {
  const Point end = getEnd();
  const double travel = distancepairs(start, end);
  std::vector<Point> path{start};
  for (double distance = 0.3; distance < travel; distance += 0.3)
    path.push_back(pointAlong(start, end, distance / travel));
  if (travel > 0) path.push_back(end);
  return path;
}
