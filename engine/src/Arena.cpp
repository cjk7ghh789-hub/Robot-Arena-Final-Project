#include "Arena.hpp"
#include "methods.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
int playerIndex(char id) {
  if (id == 'a') return 0;
  if (id == 'b') return 1;
  return -1;
}

bool validAction(Action action) {
  if (!std::isfinite(action.amount)) return false;
  switch (action.type) {
    case ActionType::Move:
    case ActionType::Turn: return true;
    case ActionType::Shoot:
      return action.amount > 0 && action.amount <= std::min(xSize, ySize) / 2.0;
    case ActionType::PickUpFlag:
    case ActionType::ThrowFlag:
    case ActionType::Wait: return action.amount == 0;
  }
  return false;
}

double flagActionCost(double baseCost) {
  return baseCost == 0 ? 0 : Player::commandCost(baseCost);
}

double skippedActionCost(Action action) {
  switch (action.type) {
    case ActionType::Move: return Player::moveCost(action.amount);
    case ActionType::Turn: return Player::rotationCost(action.amount);
    case ActionType::Shoot: return Player::shotCost(action.amount);
    case ActionType::PickUpFlag: return failedFlagActionCost;
    case ActionType::ThrowFlag: return flagActionCost(flagThrowCost);
    case ActionType::Wait: return stunnedWaitCost;
  }
  return 0;
}

Flag baseFlag(const Player &player) {
  return {player.getType(), player.getPosition(), player.getPosition(),
          FlagState::AtBase, std::nullopt, std::nullopt};
}
}

Arena::Arena(std::uint32_t seed)
    : players{Player('a'), Player('b')},
      flags{baseFlag(players[0]), baseFlag(players[1])}, random(seed) {
  if (openingWallTurns > 0)
    walls.push_back({(xSize - openingWallSize) / 2, (ySize - openingWallSize) / 2,
                     openingWallSize, openingWallSize, true});
}

const Player *Arena::getPlayer(char id) const {
  const int index = playerIndex(id);
  return index < 0 ? nullptr : &players[index];
}

const Flag *Arena::getFlag(char owner) const {
  const int index = playerIndex(owner);
  return index < 0 ? nullptr : &flags[index];
}

const std::vector<Action> *Arena::getPlan(char id) const {
  const int index = playerIndex(id);
  return index < 0 ? nullptr : &plans[index];
}

bool Arena::isConfirmed(char id) const {
  const int index = playerIndex(id);
  return index >= 0 && confirmed[index];
}

unsigned Arena::getCaptures(char id) const {
  const int index = playerIndex(id);
  return index < 0 ? 0 : captures[index];
}

bool Arena::canStandAt(Point loc, double r) const {
  if (r == 0) {
    if (!std::isfinite(loc.first) || !std::isfinite(loc.second) ||
        loc.first < 0 || loc.first > xSize || loc.second < 0 || loc.second > ySize)
      return false;
  } else if (!fitsInArena(loc, r)) {
    return false;
  }
  for (const Wall &wall : walls)
    if (touchesWall(loc, r, wall)) return false;
  return true;
}

bool Arena::addWall(double xStart, double yStart, double width, double length) {
  if (!setupOpen || !std::isfinite(xStart) || !std::isfinite(yStart) ||
      !std::isfinite(width) || !std::isfinite(length) ||
      width <= 0 || length <= 0 || xStart < 0 || yStart < 0 ||
      width > xSize - xStart || length > ySize - yStart)
    return false;
  const Wall wall{xStart, yStart, width, length};
  for (const Player &player : players)
    if (touchesWall(player.getPosition(), playerRadiusSize, wall)) return false;
  walls.push_back(wall);
  return true;
}

Result Arena::canEdit(char id) const {
  const int index = playerIndex(id);
  if (index < 0) return Result::InvalidPlayer;
  if (victory) return Result::GameOver;
  if (confirmed[index]) return Result::PlanLocked;
  return Result::Ok;
}

Result Arena::setPlan(char id, const std::vector<Action> &actions) {
  const Result status = canEdit(id);
  if (status != Result::Ok) return status;
  const auto count = std::min<std::size_t>(actions.size(), maxActionsPerTurn);
  const auto end = actions.begin() + count;
  if (!std::all_of(actions.begin(), end, validAction)) return Result::InvalidParameter;
  const int index = playerIndex(id);
  std::vector<Action> accepted(actions.begin(), end);
  plans[index].swap(accepted);
  for (std::size_t step = 0; step < count; ++step) receivedAt[index][step] = nextReceipt++;
  if (count < actions.size()) players[index].chargeElixir(1.0);
  return Result::Ok;
}

Result Arena::submitAction(char id, Action action) {
  const Result status = canEdit(id);
  if (status != Result::Ok) return status;
  const int index = playerIndex(id);
  auto &plan = plans[index];
  if (plan.size() >= maxActionsPerTurn) {
    players[index].chargeElixir(1.0);
    return Result::TooManyActions;
  }
  if (!validAction(action)) return Result::InvalidParameter;
  plan.push_back(action);
  receivedAt[index][plan.size() - 1] = nextReceipt++;
  return Result::Ok;
}

Result Arena::confirm(char id) {
  const Result status = canEdit(id);
  if (status != Result::Ok) return status;
  confirmed[playerIndex(id)] = true;
  setupOpen = false;
  return Result::Ok;
}

bool Arena::isCarryingFlag(char id) const {
  const int index = playerIndex(id);
  return index >= 0 && flags[1 - index].carrier == id;
}

Result Arena::move(int index, double amount, std::vector<Event> &events) {
  Player &player = players[index];
  if (amount < 0) {
    player.move(amount);
    return Result::InvalidParameter;
  }
  const double cost = Player::moveCost(amount);
  if (!player.canAfford(cost)) {
    player.chargeElixir(cost);
    return Result::InsufficientElixir;
  }
  const auto path = player.getMovePath(amount);
  if (!path) return Result::InvalidParameter;
  Point start = player.getPosition();
  for (const Point &end : *path) {
    for (const Wall &wall : walls) {
      if (firstWallHit(start, end, playerRadiusSize, wall)) {
        stunnedCommands[index] = wallStunCommands;
        return Result::Blocked;
      }
    }
    start = end;
  }
  if (!player.move(amount)) return Result::InsufficientElixir;
  Flag &flag = flags[1 - index];
  if (flag.carrier == player.getType()) {
    const Point base = flags[index].base;
    Point segmentStart = flag.position;
    for (const Point &end : *path) {
      if (distancepairs(segmentStart, base) > playerRadiusSize + collisionTolerance) {
        const auto entry = firstCircleHit(segmentStart, end, base, playerRadiusSize);
        if (entry) {
          ++captures[index];
          events.push_back({EventType::FlagCaptured, player.getType(), flag.owner,
                            pointAlong(segmentStart, end, *entry)});
          setFlag(flag, FlagState::Captured, base);
          return Result::Ok;
        }
      }
      segmentStart = end;
    }
    flag.position = path->back();
  }
  return Result::Ok;
}

Result Arena::shoot(int index, double radius, std::vector<Event> &events) {
  Player &player = players[index];
  Player &opponent = players[1 - index];
  if (isCarryingFlag(player.getType())) return Result::CarryingFlag;
  const auto preview = player.getShot(radius);
  if (!preview) return Result::InvalidParameter;
  const auto shot = player.shoot(radius);
  if (!shot) return Result::InsufficientElixir;

  const Point start = shot->getStart();
  const Point end = shot->getEnd();
  std::optional<double> firstHit;
  std::size_t wallIndex = walls.size();
  for (std::size_t i = 0; i < walls.size(); ++i) {
    const auto hit = firstWallHit(start, end, radius, walls[i]);
    if (hit && (!firstHit || *hit < *firstHit)) {
      firstHit = hit;
      wallIndex = i;
    }
  }
  const Point shooter = player.getPosition();
  const Point target = opponent.getPosition();
  const auto [dx, dy] = headingDirection(shot->getHeading());
  const double forward = (target.first - shooter.first) * dx + (target.second - shooter.second) * dy;
  const auto robotHit = forward < 0 ? std::nullopt
                                    : firstCircleHit(start, end, target, radius + playerRadiusSize);
  const char actor = player.getType();
  if (robotHit && (!firstHit || *robotHit < *firstHit)) {
    events.push_back({EventType::PlayerHit, actor, opponent.getType(),
                      pointAlong(start, end, *robotHit), start, radius});
    Flag &flag = flags[index];
    if (flag.carrier == opponent.getType()) {
      const auto landing = flagLanding(opponent.getPosition(), flag.base);
      setFlag(flag, FlagState::OnGround, landing.value_or(opponent.getPosition()));
      events.push_back({EventType::FlagDropped, opponent.getType(), flag.owner, flag.position});
    }
    opponent.takeDamage();
  } else if (firstHit) {
    const Point impact = pointAlong(start, end, *firstHit);
    const Wall &wall = walls[wallIndex];
    const auto thickness = wallPenetrationLength(start, shot->getHeading(), wall);
    const double roundoff = 8 * std::numeric_limits<double>::epsilon() * std::max(xSize, ySize);
    if (!wall.openingBarrier && thickness && 3.0 * radius + roundoff >= *thickness) {
      events.push_back({EventType::WallDestroyed, actor, 0, impact, start, radius, walls[wallIndex]});
      walls.erase(walls.begin() + wallIndex);
    } else {
      events.push_back({EventType::WallHit, actor, 0, impact, start, radius});
    }
  } else {
    events.push_back({EventType::ShotBoundary, actor, 0, end, start, radius});
  }
  return Result::Ok;
}

void Arena::setFlag(Flag &flag, FlagState state, Point position,
                    std::optional<char> carrier) {
  flag.state = state;
  flag.position = position;
  flag.carrier = carrier;
  flag.returnTurn.reset();
  if (state == FlagState::OnGround) flag.returnTurn = roundCount + ttlFlag;
}

Result Arena::pickUp(int index, std::vector<Event> &events) {
  Player &player = players[index];
  const Point position = player.getPosition();
  Flag &own = flags[index];
  Flag &opponent = flags[1 - index];
  Flag *selected = nullptr;
  if (own.state == FlagState::OnGround &&
      distancepairs(position, own.position) <= flagPickupRange + collisionTolerance) {
    selected = &own;
  } else if ((opponent.state == FlagState::AtBase || opponent.state == FlagState::OnGround) &&
             distancepairs(position, opponent.position) <= flagPickupRange + collisionTolerance) {
    selected = &opponent;
  }
  if (!selected) {
    player.chargeElixir(failedFlagActionCost);
    return isCarryingFlag(player.getType()) ? Result::AlreadyCarrying : Result::NoFlag;
  }
  if (!player.chargeElixir(flagActionCost(flagPickupCost))) return Result::InsufficientElixir;
  if (selected == &own) {
    setFlag(own, FlagState::AtBase, own.base);
    events.push_back({EventType::FlagReturned, player.getType(), own.owner, own.base});
  } else {
    setFlag(opponent, FlagState::Carried, position, player.getType());
    events.push_back({EventType::FlagPickedUp, player.getType(), opponent.owner, position});
  }
  return Result::Ok;
}

std::optional<Point> Arena::flagLanding(Point carrier, Point base) {
  std::uniform_real_distribution<double> fraction(0.0, 1.0);
  for (int attempt = 0; attempt < flagThrowAttempts; ++attempt) {
    const Point landing = pointAlong(carrier, base, fraction(random));
    if (canStandAt(landing, 0)) return landing;
  }
  return std::nullopt;
}

Result Arena::throwFlag(int index, std::vector<Event> &events) {
  Player &player = players[index];
  Flag &flag = flags[1 - index];
  if (flag.carrier != player.getType()) {
    player.chargeElixir(failedFlagActionCost);
    return Result::NoFlag;
  }
  const double cost = flagActionCost(flagThrowCost);
  if (!player.chargeElixir(cost)) return Result::InsufficientElixir;
  if (const auto landing = flagLanding(player.getPosition(), flag.base)) {
    setFlag(flag, FlagState::OnGround, *landing);
    events.push_back({EventType::FlagThrown, player.getType(), flag.owner, *landing});
    return Result::Ok;
  }
  setFlag(flag, FlagState::AtBase, flag.base);
  player.addElixir(cost);
  events.push_back({EventType::FlagReturned, player.getType(), flag.owner, flag.base});
  events.push_back({EventType::ThrowRefunded, player.getType(), flag.owner, flag.base});
  return Result::Ok;
}

Result Arena::execute(int index, Action action, std::vector<Event> &events) {
  Player &player = players[index];
  if (!player.isAlive()) return Result::Dead;
  if (stunnedCommands[index] > 0) {
    --stunnedCommands[index];
    player.chargeElixir(skippedActionCost(action));
    return Result::Stunned;
  }
  switch (action.type) {
    case ActionType::Move: return move(index, action.amount, events);
    case ActionType::Turn:
      return player.turn(action.amount) ? Result::Ok : Result::InsufficientElixir;
    case ActionType::Shoot: return shoot(index, action.amount, events);
    case ActionType::PickUpFlag: return pickUp(index, events);
    case ActionType::ThrowFlag: return throwFlag(index, events);
    case ActionType::Wait: return Result::Ok;
  }
  return Result::InvalidParameter;
}

void Arena::declareVictory(int index, WinReason reason, std::vector<Event> &events) {
  const Player &winner = players[index];
  victory = Victory{winner.getType(), reason};
  events.push_back({EventType::Victory, winner.getType(), players[1 - index].getType(),
                    winner.getPosition()});
}

TurnResult Arena::runTurn() {
  TurnResult result{Result::Ok, roundCount, {}, {}};
  if (victory || !confirmed[0] || !confirmed[1]) {
    result.result = victory ? Result::GameOver : Result::NotReady;
    return result;
  }
  const auto scoresAtStart = captures;
  std::optional<int> captureWinner;
  for (std::size_t step = 0; step < std::max(plans[0].size(), plans[1].size()); ++step) {
    const int first = random() % 2;
    for (int index : {first, 1 - first}) {
      if (step >= plans[index].size()) continue;
      const Action action = plans[index][step];
      const Result status = execute(index, action, result.events);
      result.actions.push_back({players[index].getType(), action, status});
      if (!players[1 - index].isAlive()) {
        declareVictory(index, WinReason::Elimination, result.events);
        return result;
      }
    }
    if (!captureWinner) {
      const bool aReachedGoal = captures[0] >= flagToWin;
      const bool bReachedGoal = captures[1] >= flagToWin;
      if (aReachedGoal && bReachedGoal)
        captureWinner = receivedAt[0][step] < receivedAt[1][step] ? 0 : 1;
      else if (aReachedGoal || bReachedGoal)
        captureWinner = aReachedGoal ? 0 : 1;
    }
  }
  if (captures != scoresAtStart) {
    for (Player &robot : players) robot.returnToStart();
    for (Flag &flag : flags) setFlag(flag, FlagState::AtBase, flag.base);
  }
  if (captureWinner) {
    declareVictory(*captureWinner, WinReason::Capture, result.events);
    return result;
  }
  for (Flag &flag : flags) {
    if (flag.returnTurn != roundCount) continue;
    setFlag(flag, FlagState::AtBase, flag.base);
    result.events.push_back({EventType::FlagReturned, 0, flag.owner, flag.base});
  }
  for (auto &plan : plans) plan.clear();
  confirmed.fill(false);
  nextReceipt = 0;
  if (roundCount == openingWallTurns)
    std::erase_if(walls, [](const Wall &wall) { return wall.openingBarrier; });
  ++roundCount;
  for (Player &player : players) player.startNewTurn();
  return result;
}
