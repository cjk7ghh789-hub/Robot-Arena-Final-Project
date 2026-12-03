#pragma once
#include "Bullet.hpp"
#include "config.hpp"
#include <array>
#include <optional>
#include <utility>

class Player {
private:
  std::pair<double, double> pos;
  double degHeading;
  int health;
  double elixir;
  char type;
public:
  explicit Player(char type);
  void returnToStart();
  static double commandCost(double baseCost);
  static double moveCost(double amount);
  static double rotationCost(double degrees);
  static double shotCost(double radius);
  bool turn(double deg);
  bool move(double amount);
  bool canAfford(double amount) const;
  bool chargeElixir(double amount);
  bool addElixir(double amount);
  void startNewTurn();
  bool takeDamage();
  bool getIt() { return takeDamage(); }
  bool isAlive() const { return health > 0; }
  int getHealth() const { return health; }
  double getElixir() const { return elixir; }
  double getHeading() const { return degHeading; }
  std::pair<double, double> getPosition() const { return pos; }
  char getType() const { return type; }
  std::optional<std::array<std::pair<double, double>, 2>>
  getMovePath(double amount) const;
  std::optional<std::pair<double, double>> getMoveTarget(double amount) const;
  std::optional<Bullet> getShot(double radius) const;
  std::optional<Bullet> shoot(double radius);
};
