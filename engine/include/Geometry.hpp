#pragma once
#include "Wall.hpp"
#include <optional>
#include <utility>

using Point = std::pair<double, double>;

inline constexpr double collisionTolerance = 1e-9;

bool touchesWall(Point point, double radius, const Wall &wall);
std::optional<double> firstCircleHit(Point start, Point end, Point center,
                                     double radius);
std::optional<double> firstWallHit(Point start, Point end, double radius,
                                   const Wall &wall);
Point pointAlong(Point start, Point end, double fraction);
std::optional<double> wallPenetrationLength(Point start, double heading, const Wall &wall);
Point rayToBoundary(Point start, double heading, double radius);
