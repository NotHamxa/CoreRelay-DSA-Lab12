#include "board.hpp"
#include <iostream>
#include <string>
#include <vector>
using namespace std;
using namespace relay;

string routeText(const vector<Cell>& route)
{
    if (route.empty())
        return "(no moves)";
    string text;
    for (int i = 0; i < (int)route.size(); i++)
    {
        if (i > 0)
            text += ", ";
        text += cellName(route[i]);
    }
    return text;
}

bool check(string name, bool ok)
{
    cout << (ok ? "  PASS  " : "  FAIL  ") << name << endl;
    return ok;
}

// Task 1
bool testRouting()
{
    Level level = trainingLevel();
    vector<Cell> route;
    bool ok = true;
    cout << "Task 1 - BFS routing on the training map" << endl;

    bool found = findPath(level, {2, 0}, {2, 4}, route);
    cout << "  A3 -> E3: " << (found ? routeText(route) : "rejected") << endl;
    vector<Cell> expected = {{2, 1}, {2, 2}, {2, 3}, {2, 4}};
    ok &= check("A3 -> E3 gives B3, C3, D3, E3 with the gate closed", found && route == expected);

    ok &= check("A3 -> C2 rejected (wall)", !findPath(level, {2, 0}, {1, 2}, route));
    ok &= check("A3 -> F3 rejected (out of bounds)", !findPath(level, {2, 0}, {2, 5}, route));

    found = findPath(level, {2, 0}, {2, 0}, route);
    ok &= check("A3 -> A3 adds zero moves", found && route.empty());

    found = findPath(level, {1, 0}, {1, 1}, route);
    cout << "  A2 -> B2: " << routeText(route) << endl;
    ok &= check("A2 -> B2 is one move", found && route.size() == 1);

    ok &= check("A3 -> E3 unreachable when gate is blocked", !findPath(level, {2, 0}, {2, 4}, route, true));

    cout << (ok ? "All routing checks passed" : "Some routing checks failed") << endl;
    return ok;
}

int main(int argc, char** argv)
{
    string mode = argc > 1 ? argv[1] : "bfs";
    if (mode == "bfs")
        return testRouting() ? 0 : 1;

    cout << "Usage: relay_console bfs" << endl;
    return 1;
}
