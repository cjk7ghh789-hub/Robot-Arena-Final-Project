#pragma once

#define xSize 40
#define ySize 20
#define openingWallSize 3.0
#define openingWallTurns 2
#define playerRadius 3
#define walkCost 0.4
#define turnCost 0.02
#define bulletRadiusCost 0.5
#define startElixir 4
#define newElixirPerMove 2
#define ttlFlag 3
#define startHealth 3
#define PI 3.141592653
#define playerRadiusSize 1

#define flagPickupRange (1.0 * playerRadius)
#define flagPickupCost 0.0
#define flagThrowCost 1.0
#define flagThrowAttempts 12
#define minCommandCost 0.2
#define wallStunCommands 2
#define stunnedWaitCost 0.5
#define flagToWin 2
static_assert(flagToWin > 0);
#define minTurnCost 0.02
#define maxActionsPerTurn 16
#define failedFlagActionCost 1.0
