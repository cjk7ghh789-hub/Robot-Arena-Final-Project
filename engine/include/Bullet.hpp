#pragma once
#include "config.hpp"
#include <utility>
#include <vector>

class Bullet {
private:
  std::pair<double, double> start;
  double radius;
  double deg;
  char shooter;
public:
  Bullet(std::pair<double, double> start, double radius, double deg,
         char shooter);
  std::vector<std::pair<double, double>> getProjectile() const;
  std::pair<double, double> getEnd() const;
  double getRadius() const { return radius; }
  double getHeading() const { return deg; }
  std::pair<double, double> getStart() const { return start; }
  char getShooter() const { return shooter; }
};
