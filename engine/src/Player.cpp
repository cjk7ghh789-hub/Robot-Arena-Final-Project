#include "Player.hpp"
#include "methods.hpp"
#include "Geometry.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

double Player::commandCost(double baseCost) {
  return baseCost < minCommandCost ? 1.0 : baseCost;
}

double Player::moveCost(double amount) {
  const double cost = std::abs(amount) * walkCost;
  return amount < 0 ? std::max(1.0, cost) : commandCost(cost);
}

double Player::rotationCost(double degrees) {
  const double cost = std::abs(degrees) * turnCost;
  return cost < minTurnCost ? 1.0 : cost;
}

double Player::shotCost(double radius) {
  return commandCost(radius * bulletRadiusCost);
}

Player::Player(char type)
    : degHeading(0), health(startHealth),
      elixir(startElixir), type(type) {
  if (type != 'a' && type != 'b')
    throw std::invalid_argument("only a | b Player");
  returnToStart();
  if (!fitsInArena(pos, playerRadiusSize))
    throw std::invalid_argument("player does not fit inside arena");
}

void Player::returnToStart() {
  if (type == 'a') {
    pos = {playerRadiusSize, playerRadiusSize};
    degHeading = 0;
  } else {
    pos = {xSize - playerRadiusSize, ySize - playerRadiusSize};
    degHeading = 180;
  }
}

bool Player::canAfford(double amount) const {
  if (!isAlive() || !std::isfinite(amount) || amount < 0) return false;
  constexpr double paymentTolerance = 1e-9;
  const double tolerance = std::min(1.0, amount) * paymentTolerance;
  return amount == 0 || elixir - amount >= -tolerance;
}

bool Player::chargeElixir(double amount) {
  if (!isAlive() || !std::isfinite(amount) || amount < 0) return false;
  if (amount == 0) return true;
  const double remaining = elixir - amount;
  if (!canAfford(amount)) {
    elixir = std::max(-2.0, remaining - 1.0);
    return false;
  }
  elixir = std::max(0.0, remaining);
  return true;
}

bool Player::addElixir(double amount) {
  if (!isAlive() || !std::isfinite(amount) || amount < 0 ||
      !std::isfinite(elixir + amount)) return false;
  elixir += amount;
  return true;
}
void Player::startNewTurn() { addElixir(newElixirPerMove); }

bool Player::turn(double deg) {
  if (!isAlive() || !std::isfinite(deg)) return false;
  if (!chargeElixir(rotationCost(deg))) return false;
  degHeading = normalizeDegrees(degHeading + normalizeDegrees(deg));
  return true;
}

std::optional<std::array<Point, 2>> Player::getMovePath(double amount) const {
  if (!isAlive() || !std::isfinite(amount) || amount < 0) return std::nullopt;
  const auto [dx, dy] = headingDirection(degHeading);
  const double low = playerRadiusSize;
  const double maxX = xSize - playerRadiusSize;
  const double maxY = ySize - playerRadiusSize;
  const auto distanceToEdge = [low, amount](double position, double direction, double high) {
    if (direction == 0) return amount;
    const double edge = direction > 0 ? high : low;
    return std::min(amount, (edge - position) / direction);
  };
  const auto pointAt = [&](double distance) -> Point {
    return {std::clamp(pos.first + dx * distance, low, maxX),
            std::clamp(pos.second + dy * distance, low, maxY)};
  };
  const double firstEdge = std::min(distanceToEdge(pos.first, dx, maxX),
                                    distanceToEdge(pos.second, dy, maxY));
  return std::array<Point, 2>{pointAt(firstEdge), pointAt(amount)};
}

std::optional<Point> Player::getMoveTarget(double amount) const {
  const auto path = getMovePath(amount);
  if (!path) return std::nullopt;
  return path->back();
}

bool Player::move(double amount) {
  if (std::isfinite(amount) && amount < 0) {
    chargeElixir(moveCost(amount));
    return false;
  }
  const auto target = getMoveTarget(amount);
  if (!target || !chargeElixir(moveCost(amount))) return false;
  pos = *target;
  return true;
}

bool Player::takeDamage() {
  if (health > 0) --health;
  return isAlive();
}
std::optional<Bullet> Player::getShot(double radius) const {
  if (!isAlive() || !std::isfinite(radius) || radius <= 0)
    return std::nullopt;
  const double offset = playerRadiusSize + radius;
  const auto [dx, dy] = headingDirection(degHeading);
  std::pair<double, double> origin{pos.first + dx * offset, pos.second + dy * offset};
  if (!fitsInArena(origin, radius)) {
    if (!fitsInArena(pos, radius)) return std::nullopt;
    origin = rayToBoundary(pos, degHeading, radius);
  }
  return Bullet(origin, radius, degHeading, type);
}

std::optional<Bullet> Player::shoot(double radius) {
  auto bullet = getShot(radius);
  if (!bullet || !chargeElixir(shotCost(radius))) return std::nullopt;
  return bullet;
}
