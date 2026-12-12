#pragma once
#include "relay_support.hpp"
#include <string>
#include <vector>

namespace relay {

// Terrain is stored in Level, robots and cart are stored separately in the simulation
enum class Tile { Wall, Floor, Plate, Gate, Switch, Core, Exit, Parking };

// up, right, down, left
const int dRow[4] = {-1, 0, 1, 0};
const int dCol[4] = {0, 1, 0, -1};

int numRows(const Level& level);
int numCols(const Level& level);
bool inBounds(const Level& level, Cell c);
bool isFloor(const Level& level, Cell c);
Tile tileAt(const Level& level, Cell c);
std::string cellName(Cell c);  // {2, 0} -> "A3"

// BFS from start, dist = -1 for unreached cells
void bfs(const Level& level, Cell start, bool blockGate,
         std::vector<std::vector<int>>& dist, std::vector<std::vector<Cell>>& parent);

std::vector<Cell> reachableCells(const Level& level, Cell start, bool blockGate);

// route from start to goal, start not included
std::vector<Cell> buildRoute(const std::vector<std::vector<Cell>>& parent, Cell start, Cell goal);

// false if goal is a wall, out of bounds or unreachable
bool findPath(const Level& level, Cell start, Cell goal, std::vector<Cell>& route, bool blockGate = false);

}
