#include "board.hpp"
#include "maze.hpp"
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

// Task 5
bool testMaze(unsigned int seed)
{
    cout << "Task 5 - DFS maze, seed " << seed << endl;
    mt19937 rng(seed);
    Maze m = carveMaze(rng);
    for (string row : m.terrain)
        cout << "  " << row << endl;
    cout << "  rooms " << m.rooms << ", passages " << m.passages << ", floor " << m.floorTiles << endl;

    bool ok = check("9 rooms, 8 passages, 17 reachable floor tiles", mazeOk(m));

    mt19937 again(seed);
    ok &= check("same seed gives the same maze", carveMaze(again).terrain == m.terrain);

    Maze second = carveMaze(rng);  // reuse the same generator for a second attempt
    ok &= check("second maze from the same generator is also valid", mazeOk(second));
    return ok;
}

int main(int argc, char** argv)
{
    string mode = argc > 1 ? argv[1] : "bfs";
    if (mode == "bfs")
        return testRouting() ? 0 : 1;
    if (mode == "maze")
    {
        unsigned int seed;
        if (argc > 2)
            seed = stoul(argv[2]);
        else
        {
            cout << "Enter seed: ";
            cin >> seed;
        }
        return testMaze(seed) ? 0 : 1;
    }

    cout << "Usage: relay_console bfs | maze [seed]" << endl;
    return 1;
}
