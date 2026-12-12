#include "generator.hpp"
#include <algorithm>
#include <random>
using namespace std;

namespace relay {

bool contains(const vector<Cell>& cells, Cell c)
{
    return find(cells.begin(), cells.end(), c) != cells.end();
}

Mission generateMission(unsigned int seed, bool forceReject)
{
    Mission m;
    m.seed = seed;
    mt19937 rng(seed);  // one generator for all attempts

    Simulation trial;  // separate from the player's board
    ReplayHooks hooks;
    hooks.start = [&trial](const Level& level, const Plans& plans)
    {
        trial.load(level);
        trial.start(plans);
    };
    hooks.step = [&trial]() { return trial.stepTick(); };

    int attempt = 0;
    while (attempt < maxAttempts)
    {
        attempt++;
        string tag = "attempt " + to_string(attempt) + ": ";

        Maze maze = carveMaze(rng);
        if (!mazeOk(maze))
        {
            m.log.push_back(tag + "bad maze");
            continue;
        }

        Level level{};
        level.terrain = maze.terrain;
        vector<Cell> rooms = mazeRooms();
        uniform_int_distribution<int> pick(0, rooms.size() - 1);
        level.runner = rooms[pick(rng)];

        // farthest floor tile, ties go to the smallest row then column
        vector<vector<int>> dist;
        vector<vector<Cell>> parent;
        bfs(level, level.runner, false, dist, parent);
        Cell far = level.runner;
        for (int r = 0; r < mazeSize; r++)
            for (int c = 0; c < mazeSize; c++)
                if (dist[r][c] > dist[far.row][far.col])
                    far = {r, c};

        vector<Cell> route = buildRoute(parent, level.runner, far);
        route.insert(route.begin(), level.runner);  // index 0 is the start

        level.cartParking = route.back();  // dead end
        route.pop_back();
        level.exit = route.back();
        int moves = route.size() - 1;
        if (moves < 4 || moves > tickLimit)
        {
            m.log.push_back(tag + "route has " + to_string(moves) + " moves");
            continue;
        }
        level.gate = route[moves / 2];
        level.core = route[moves / 2 + 1];

        vector<Cell> reachable = reachableCells(level, level.runner, true);
        if (contains(reachable, level.core))
        {
            m.log.push_back(tag + "core reachable with the gate closed");
            continue;
        }

        vector<SupportPlacement> placements = supportPlacements(reachable, route);
        if (placements.empty())
        {
            m.log.push_back(tag + "not enough room for support robots");
            continue;
        }

        for (int i = 0; i < (int)placements.size(); i++)
        {
            if (i > 0)
            {
                if (attempt >= maxAttempts)
                    break;
                attempt++;  // every extra placement is a new attempt
                tag = "attempt " + to_string(attempt) + ": ";
            }

            SupportPlacement p = placements[i];
            level.engineer = p.engineer;
            level.plate = p.plate;
            level.scout = p.scout;
            level.switchTile = p.switchTile;

            vector<Cell> engineerPath, scoutPath;
            if (!findPath(level, p.engineer, p.plate, engineerPath, true) ||
                !findPath(level, p.scout, p.switchTile, scoutPath, true))
            {
                m.log.push_back(tag + "support robot can't reach its objective");
                continue;
            }

            Plans direct;
            for (Cell c : engineerPath)
                direct.engineer.push_back(c);
            for (Cell c : scoutPath)
                direct.scout.push_back(c);
            for (int k = 1; k < (int)route.size(); k++)
                direct.runner.push_back(route[k]);

            optional<WinningReplay> win = validateReplay(level, direct, hooks);
            if (!win || forceReject)
            {
                m.log.push_back(tag + (win ? "rejected (forced)" : "replay did not deliver by tick 12"));
                continue;
            }

            m.ok = true;
            m.attempt = attempt;
            m.deliveryTick = win->deliveryTick;
            m.level = level;
            m.plans = win->plans;
            m.log.push_back(tag + "accepted, delivered on tick " + to_string(win->deliveryTick));
            return m;
        }
    }

    m.attempt = attempt;
    m.log.push_back("no winning board after " + to_string(maxAttempts) + " attempts");
    return m;
}

}
