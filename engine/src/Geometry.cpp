#include "Geometry.hpp"
#include "methods.hpp"
#include <algorithm>
#include <limits>

namespace {
bool clipToBox(Point start, Point direction, Point low, Point high, double &entry, double &exit) {
  const auto clip = [&](double origin, double delta, double min, double max) {
    if (delta == 0) return origin >= min && origin <= max;
    double near = (min - origin) / delta;
    double far = (max - origin) / delta;
    if (near > far) std::swap(near, far);
    entry = std::max(entry, near);
    exit = std::min(exit, far);
    return entry <= exit;
  };
  return clip(start.first, direction.first, low.first, high.first) &&
         clip(start.second, direction.second, low.second, high.second);
}

std::optional<double> firstBoxHit(Point start, Point end, Point low, Point high) {
  double entry = 0;
  double exit = 1;
  const Point direction{end.first - start.first, end.second - start.second};
  if (!clipToBox(start, direction, low, high, entry, exit)) return std::nullopt;
  return entry;
}
}

bool touchesWall(Point point, double radius, const Wall &wall) {
  const Point closest{std::clamp(point.first, wall.xStart, wall.xStart + wall.width),
                      std::clamp(point.second, wall.yStart, wall.yStart + wall.length)};
  return distancepairs(point, closest) <= radius + collisionTolerance;
}

Point pointAlong(Point start, Point end, double fraction) {
  return {std::lerp(start.first, end.first, fraction),
          std::lerp(start.second, end.second, fraction)};
}

std::optional<double> firstCircleHit(Point start, Point end, Point center,
                                     double radius) {
  radius += collisionTolerance;
  if (distancepairs(start, center) <= radius) return 0;
  const double length = distancepairs(start, end);
  if (length == 0) return std::nullopt;
  const double ux = (end.first - start.first) / length;
  const double uy = (end.second - start.second) / length;
  const double x = center.first - start.first;
  const double y = center.second - start.second;
  const double projection = x * ux + y * uy;
  const double perpendicular = std::abs(x * uy - y * ux);
  if (projection < 0 || perpendicular > radius) return std::nullopt;
  const double offset = std::sqrt((radius - perpendicular) * (radius + perpendicular));
  const double entry = std::max(0.0, projection - offset);
  if (entry > length) return std::nullopt;
  return entry / length;
}

std::optional<double> firstWallHit(Point start, Point end, double radius,
                                   const Wall &wall) {
  const double left = wall.xStart;
  const double right = left + wall.width;
  const double bottom = wall.yStart;
  const double top = bottom + wall.length;
  const double padding = radius + collisionTolerance;
  auto first = firstBoxHit(start, end, {left - padding, bottom}, {right + padding, top});
  const auto consider = [&](std::optional<double> hit) {
    if (hit && (!first || *hit < *first)) first = hit;
  };
  consider(firstBoxHit(start, end, {left, bottom - padding}, {right, top + padding}));
  for (double x : {left, right})
    for (double y : {bottom, top})
      consider(firstCircleHit(start, end, {x, y}, radius));
  return first;
}

std::optional<double> wallPenetrationLength(Point start, double heading, const Wall &wall) {
  const Point low{wall.xStart, wall.yStart};
  const Point high{low.first + wall.width, low.second + wall.length};
  const Point direction = headingDirection(heading);
  double entry = 0;
  double exit = std::numeric_limits<double>::infinity();
  if (!clipToBox(start, direction, low, high, entry, exit) || exit <= entry)
    return std::nullopt;
  if ((direction.first == 0 && (start.first == low.first || start.first == high.first)) ||
      (direction.second == 0 && (start.second == low.second || start.second == high.second)))
    return std::nullopt;
  return exit - entry;
}

Point rayToBoundary(Point start, double heading, double radius) {
  const auto [dx, dy] = headingDirection(heading);
  double travel = std::numeric_limits<double>::infinity();
  if (dx > 0) travel = std::min(travel, (xSize - radius - start.first) / dx);
  if (dx < 0) travel = std::min(travel, (radius - start.first) / dx);
  if (dy > 0) travel = std::min(travel, (ySize - radius - start.second) / dy);
  if (dy < 0) travel = std::min(travel, (radius - start.second) / dy);
  return {std::clamp(start.first + dx * travel, radius, xSize - radius),
          std::clamp(start.second + dy * travel, radius, ySize - radius)};
}
