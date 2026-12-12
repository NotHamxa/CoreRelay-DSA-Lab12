#pragma once
#include "board.hpp"
#include <string>
#include <vector>

namespace relay {

enum Robot { Engineer, Scout, Runner };  // also the processing order

const char* robotName(Robot r);
Cell robotStart(const Level& level, Robot r);
std::vector<Plans::Command>& commandsOf(Plans& plans, Robot r);
const std::vector<Plans::Command>& commandsOf(const Plans& plans, Robot r);
std::string commandText(const Plans::Command& cmd);  // "B3" or "Wait"

// where the robot ends up after its current plan
Cell plannedEnd(const Level& level, const Plans& plans, Robot r);

// appends a BFS route from the planned end, plan stays the same on failure
bool addRoute(const Level& level, Plans& plans, Robot r, Cell goal, std::string& error);
void addWait(Plans& plans, Robot r);
void clearPlan(Plans& plans, Robot r);

}
