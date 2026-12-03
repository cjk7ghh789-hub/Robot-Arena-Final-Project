#include "Arena.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

using enum ActionType;

std::string_view actionName(ActionType type) {
  switch (type) {
  case Wait:
    return "wait";
  case Move:
    return "move";
  case Turn:
    return "turn";
  case Shoot:
    return "shoot";
  case PickUpFlag:
    return "pick up flag";
  case ThrowFlag:
    return "throw flag";
  }
  return "unknown action";
}

std::string_view eventName(EventType type) {
  switch (type) {
  case EventType::ShotBoundary:
    return "shot reached the boundary";
  case EventType::WallHit:
    return "shot stopped by wall";
  case EventType::WallDestroyed:
    return "wall destroyed";
  case EventType::PlayerHit:
    return "player hit";
  case EventType::FlagPickedUp:
    return "flag picked up";
  case EventType::FlagDropped:
    return "flag dropped";
  case EventType::FlagThrown:
    return "flag thrown";
  case EventType::FlagReturned:
    return "flag returned";
  case EventType::ThrowRefunded:
    return "throw refunded";
  case EventType::FlagCaptured:
    return "flag captured";
  case EventType::Victory:
    return "victory";
  }
  return "unknown event";
}

void play(Arena &arena, const std::vector<Action> &actions) {
  if (arena.setPlan('a', actions) != Result::Ok ||
      arena.confirm('a') != Result::Ok || arena.confirm('b') != Result::Ok)
    throw std::runtime_error("demo plan rejected");

  const auto turn = arena.runTurn();
  if (turn.result != Result::Ok)
    throw std::runtime_error("demo turn rejected");
  std::cout << "Turn " << turn.turn << '\n';
  for (const auto &result : turn.actions) {
    if (result.result != Result::Ok)
      throw std::runtime_error("demo action failed");
    std::cout << "  " << result.player << ": " << actionName(result.action.type)
              << ' ' << result.action.amount << '\n';
  }
  for (const auto &event : turn.events) {
    const auto [x, y] = event.position;
    std::cout << "  " << eventName(event.type) << " at (" << x << ", " << y
              << ')';
    if (event.target)
      std::cout << ", target " << event.target;
    std::cout << '\n';
  }
  for (char id : {'a', 'b'}) {
    const Player &player = *arena.getPlayer(id);
    std::cout << "  " << id << ": health " << player.getHealth() << ", elixir "
              << player.getElixir() << '\n';
  }
}

int main() {
  Arena arena(42);
  const auto [ax, ay] = arena.getPlayer('a')->getPosition();
  const auto [bx, by] = arena.getPlayer('b')->getPosition();
  const double heading = std::atan2(by - ay, bx - ax) * 180.0 / PI;
  if (!arena.addWall(29, 12, 2, 6))
    return 1;
  play(arena, {{Turn, heading}, {Shoot, 0.9}});
  play(arena, {{Wait}, {Shoot, 0.9}});
  play(arena, {{Shoot, 0.5}, {Shoot, 0.9}});
  play(arena, {{Shoot, 0.5}, {Shoot, 0.5}, {Shoot, 0.5}});
  const auto victory = arena.getVictory();
  if (!victory)
    return 1;
  std::cout << "Winner " << victory->winner << " by "
            << (victory->reason == WinReason::Elimination ? "elimination"
                                                          : "capture")
            << '\n';
}
