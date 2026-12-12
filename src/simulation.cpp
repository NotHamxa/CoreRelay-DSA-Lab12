#include "simulation.hpp"
#include <cstdlib>
using namespace std;

namespace relay {

void Simulation::load(const Level& lvl)
{
    level = lvl;
    reset();
}

void Simulation::reset()
{
    pos[Engineer] = level.engineer;
    pos[Scout] = level.scout;
    pos[Runner] = level.runner;
    cart = level.cartParking;
    gateOpen = pos[Engineer] == level.plate;
    cartFrozen = false;
    hasCore = false;
    tick = 0;
    result = ReplayResult::Running;
    for (int r = 0; r < 3; r++)
        queues[r] = queue<Plans::Command>();
}

void Simulation::start(const Plans& plans)
{
    reset();
    for (int r = 0; r < 3; r++)
        for (const Plans::Command& cmd : commandsOf(plans, (Robot)r))
            queues[r].push(cmd);
}

string Simulation::blockReason(Robot r, Cell target)
{
    if (!inBounds(level, target))
        return "out of bounds";
    if (!isFloor(level, target))
        return "wall";
    if (abs(target.row - pos[r].row) + abs(target.col - pos[r].col) != 1)
        return "not next to the robot";
    if (target == level.gate && !gateOpen)
        return "closed gate";
    for (int o = 0; o < 3; o++)
        if (o != r && pos[o] == target)
            return string("occupied by ") + robotName((Robot)o);
    if (target == cart)
        return "occupied by cart";
    return "";
}

// effects of the tile the robot just entered
string Simulation::applyTile(Robot r)
{
    if (r == Engineer)
    {
        bool open = pos[Engineer] == level.plate;
        if (open == gateOpen)
            return "";
        gateOpen = open;
        return open ? "opens the gate" : "closes the gate";
    }
    if (r == Scout && pos[Scout] == level.switchTile && !cartFrozen)
    {
        cartFrozen = true;
        return "freezes the cart at " + cellName(cart);
    }
    if (r == Runner)
    {
        if (pos[Runner] == level.core && !hasCore)
        {
            hasCore = true;
            return "collects the core";
        }
        if (pos[Runner] == level.exit && hasCore)
        {
            result = ReplayResult::Delivered;
            return "delivers the core";
        }
    }
    return "";
}

RobotStep Simulation::moveRobot(Robot r)
{
    RobotStep step;
    queue<Plans::Command>& q = queues[r];
    if (!q.empty())
    {
        Plans::Command cmd = q.front();
        step.tried = commandText(cmd);
        if (!cmd)
        {
            q.pop();  // wait one tick
        }
        else
        {
            string reason = blockReason(r, *cmd);
            if (reason.empty())
            {
                pos[r] = *cmd;
                q.pop();
                step.moved = true;
                step.event = applyTile(r);
            }
            else
            {
                step.blocked = true;  // move stays at the front for next tick
                step.target = *cmd;
                step.reason = reason;
            }
        }
    }
    step.at = pos[r];
    return step;
}

}
