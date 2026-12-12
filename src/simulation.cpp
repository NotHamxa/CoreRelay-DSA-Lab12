#include "simulation.hpp"
#include <cstdlib>
#include <iomanip>
using namespace std;

namespace relay {

string resultText(ReplayResult r)
{
    if (r == ReplayResult::Delivered)
        return "delivered";
    if (r == ReplayResult::Failed)
        return "failed";
    return "running";
}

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
    history.clear();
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

string Simulation::moveCart()
{
    if (cartFrozen)
        return "frozen at " + cellName(cart);
    Cell other = cart == level.cartParking ? level.exit : level.cartParking;
    for (int r = 0; r < 3; r++)
        if (pos[r] == other)
            return "stays at " + cellName(cart) + ", " + cellName(other) + " is occupied";
    cart = other;
    return "moves to " + cellName(cart);
}

ReplayResult Simulation::stepTick()
{
    if (result != ReplayResult::Running)
        return result;

    tick++;
    TickLog log;
    log.tick = tick;
    for (int r = 0; r < 3; r++)
    {
        log.robots[r] = moveRobot((Robot)r);
        if (result == ReplayResult::Delivered)
            break;  // stop right away on a win
    }
    if (result != ReplayResult::Delivered)
    {
        log.cart = moveCart();
        if (tick >= tickLimit)
            result = ReplayResult::Failed;
    }

    log.gateOpen = gateOpen;
    log.hasCore = hasCore;
    log.result = result;
    history.push_back(log);
    return result;
}

void Simulation::printTick(ostream& out, const TickLog& log)
{
    out << "Tick " << log.tick << endl;
    for (int r = 0; r < 3; r++)
    {
        const RobotStep& s = log.robots[r];
        if (s.at.row < 0)
            continue;  // not processed, the run already ended
        out << "  " << left << setw(9) << robotName((Robot)r) << " at " << setw(3) << cellName(s.at)
            << "  tried " << setw(5) << s.tried;
        if (s.moved)
            out << "  moved";
        else if (s.blocked)
            out << "  blocked: " << cellName(s.target) << " " << s.reason << ", Move kept";
        else if (s.tried == "Wait")
            out << "  waited";
        else
            out << "  stayed";
        if (!s.event.empty())
            out << ", " << s.event;
        out << endl;
    }
    if (!log.cart.empty())
        out << "  Cart      " << log.cart << endl;
    out << "  Gate " << (log.gateOpen ? "open" : "closed") << " | Core "
        << (log.hasCore ? "carried" : "not collected") << " | Result " << resultText(log.result) << endl;
}

}
