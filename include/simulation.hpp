#pragma once
#include "plan.hpp"
#include <queue>
#include <string>

namespace relay {

struct RobotStep
{
    Cell at = {-1, -1};        // position after the action
    std::string tried = "-";   // front command, "-" if the queue was empty
    bool moved = false;
    bool blocked = false;
    Cell target = {-1, -1};    // blocked destination
    std::string reason;        // why it was blocked
    std::string event;         // gate, switch, core or delivery
};

class Simulation
{
public:
    Level level;
    Cell pos[3];
    Cell cart;
    bool gateOpen = false;
    bool cartFrozen = false;
    bool hasCore = false;
    int tick = 0;
    ReplayResult result = ReplayResult::Running;
    std::queue<Plans::Command> queues[3];

    void load(const Level& lvl);              // new level, empty queues
    void reset();                             // back to tick 0 on the same level
    void start(const Plans& plans);           // reset and copy plans into the queues
    RobotStep moveRobot(Robot r);
    std::string blockReason(Robot r, Cell target);

private:
    std::string applyTile(Robot r);
};

}
