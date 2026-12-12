#include "plan.hpp"
using namespace std;

namespace relay {

const char* robotName(Robot r)
{
    if (r == Engineer)
        return "Engineer";
    if (r == Scout)
        return "Scout";
    return "Runner";
}

Cell robotStart(const Level& level, Robot r)
{
    if (r == Engineer)
        return level.engineer;
    if (r == Scout)
        return level.scout;
    return level.runner;
}

vector<Plans::Command>& commandsOf(Plans& plans, Robot r)
{
    if (r == Engineer)
        return plans.engineer;
    if (r == Scout)
        return plans.scout;
    return plans.runner;
}

const vector<Plans::Command>& commandsOf(const Plans& plans, Robot r)
{
    if (r == Engineer)
        return plans.engineer;
    if (r == Scout)
        return plans.scout;
    return plans.runner;
}

string commandText(const Plans::Command& cmd)
{
    if (cmd)
        return cellName(*cmd);
    return "Wait";
}

Cell plannedEnd(const Level& level, const Plans& plans, Robot r)
{
    const vector<Plans::Command>& list = commandsOf(plans, r);
    for (int i = (int)list.size() - 1; i >= 0; i--)
        if (list[i])
            return *list[i];  // last Move, waits don't change the position
    return robotStart(level, r);
}

bool addRoute(const Level& level, Plans& plans, Robot r, Cell goal, string& error)
{
    if (!inBounds(level, goal))
    {
        error = "out of bounds";
        return false;
    }
    if (!isFloor(level, goal))
    {
        error = cellName(goal) + " is a wall";
        return false;
    }

    vector<Cell> route;
    if (!findPath(level, plannedEnd(level, plans, r), goal, route))
    {
        error = cellName(goal) + " is unreachable";
        return false;
    }
    for (Cell c : route)
        commandsOf(plans, r).push_back(c);
    return true;
}

void addWait(Plans& plans, Robot r)
{
    commandsOf(plans, r).push_back(nullopt);
}

void clearPlan(Plans& plans, Robot r)
{
    commandsOf(plans, r).clear();
}

}
