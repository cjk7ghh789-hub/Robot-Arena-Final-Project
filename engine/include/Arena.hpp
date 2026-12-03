#pragma once
#include "Geometry.hpp"
#include "Player.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

enum class ActionType { Move, Turn, Shoot, PickUpFlag, ThrowFlag, Wait };

struct Action {
  ActionType type;
  double amount = 0;
  bool operator==(const Action &) const = default;
};

enum class Result {
  Ok, InvalidPlayer, InvalidParameter, Blocked, InsufficientElixir, NoFlag,
  AlreadyCarrying, CarryingFlag, Dead, PlanLocked, TooManyActions, NotReady,
  GameOver, Stunned, TooClose
};

enum class FlagState { AtBase, OnGround, Carried, Captured };

struct Flag {
  char owner;
  Point base;
  Point position;
  FlagState state = FlagState::AtBase;
  std::optional<char> carrier;
  std::optional<std::uint64_t> returnTurn;
};

enum class WinReason { Elimination, Capture };

struct Victory {
  char winner;
  WinReason reason;
  bool operator==(const Victory &) const = default;
};

enum class EventType {
  ShotBoundary, WallDestroyed, PlayerHit, FlagPickedUp, FlagDropped,
  FlagThrown, FlagReturned, ThrowRefunded, Victory, WallHit, FlagCaptured
};

struct Event {
  EventType type;
  char actor;
  char target = 0;
  Point position{};
  std::optional<Point> shotStart = std::nullopt;
  std::optional<double> shotRadius = std::nullopt;
  std::optional<Wall> destroyedWall = std::nullopt;
  bool operator==(const Event &) const = default;
};

struct ActionResult {
  char player;
  Action action;
  Result result;
  bool operator==(const ActionResult &) const = default;
};

struct TurnResult {
  Result result;
  std::uint64_t turn;
  std::vector<ActionResult> actions;
  std::vector<Event> events;
  bool operator==(const TurnResult &) const = default;
};

class Arena {
private:
  std::array<Player, 2> players;
  std::array<Flag, 2> flags;
  std::vector<Wall> walls;
  std::array<std::vector<Action>, 2> plans;
  std::array<std::array<std::uint64_t, maxActionsPerTurn>, 2> receivedAt{};
  std::uint64_t nextReceipt = 0;
  std::array<bool, 2> confirmed{};
  std::array<unsigned, 2> stunnedCommands{};
  std::array<unsigned, 2> captures{};
  std::uint64_t roundCount = 1;
  std::mt19937 random;
  std::optional<Victory> victory;
  bool setupOpen = true;

  Result canEdit(char id) const;
  Result execute(int index, Action action, std::vector<Event> &events);
  Result move(int index, double amount, std::vector<Event> &events);
  Result shoot(int index, double radius, std::vector<Event> &events);
  Result pickUp(int index, std::vector<Event> &events);
  Result throwFlag(int index, std::vector<Event> &events);
  std::optional<Point> flagLanding(Point carrier, Point base);
  void setFlag(Flag &flag, FlagState state, Point position, std::optional<char> carrier = std::nullopt);
  void declareVictory(int index, WinReason reason, std::vector<Event> &events);

public:
  explicit Arena(std::uint32_t seed = 0);
  bool canStandAt(Point loc, double r) const;
  bool addWall(double xStart, double yStart, double width, double length);
  const Player *getPlayer(char id) const;
  const Flag *getFlag(char owner) const;
  const std::vector<Wall> &getWalls() const { return walls; }
  std::uint64_t getTurn() const { return roundCount; }
  std::optional<Victory> getVictory() const { return victory; }
  const std::vector<Action> *getPlan(char id) const;
  bool isConfirmed(char id) const;
  unsigned getCaptures(char id) const;
  bool isCarryingFlag(char id) const;
  Result setPlan(char id, const std::vector<Action> &actions);
  Result submitAction(char id, Action action);
  Result confirm(char id);
  TurnResult runTurn();
};
