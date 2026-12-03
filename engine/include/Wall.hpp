#pragma once

struct Wall {
  double xStart;
  double yStart;
  double width;
  double length;
  bool openingBarrier = false;
  bool operator==(const Wall &) const = default;
};
