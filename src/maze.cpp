#include "maze.hpp"
#include <stack>
using namespace std;

namespace relay {

bool mazeOk(const Maze& m)
{
    return m.rooms == 9 && m.passages == 8 && m.floorTiles == 17;
}

vector<Cell> mazeRooms()
{
    vector<Cell> rooms;
    for (int r = 1; r < mazeSize; r += 2)
        for (int c = 1; c < mazeSize; c += 2)
            rooms.push_back({r, c});
    return rooms;
}

Maze carveMaze(mt19937& rng)
{
    Maze m;
    m.terrain.assign(mazeSize, string(mazeSize, '#'));
    vector<vector<bool>> visited(mazeSize, vector<bool>(mazeSize, false));

    stack<Cell> st;
    m.terrain[1][1] = '.';
    visited[1][1] = true;
    m.rooms = 1;
    st.push({1, 1});

    while (!st.empty())
    {
        Cell cur = st.top();

        // unvisited rooms two tiles away, border stays intact
        vector<Cell> options;
        for (int d = 0; d < 4; d++)
        {
            Cell next = {cur.row + 2 * dRow[d], cur.col + 2 * dCol[d]};
            if (next.row < 1 || next.row > mazeSize - 2 || next.col < 1 || next.col > mazeSize - 2)
                continue;
            if (!visited[next.row][next.col])
                options.push_back(next);
        }

        if (options.empty())
        {
            st.pop();  // dead end, backtrack
            continue;
        }

        uniform_int_distribution<int> pick(0, options.size() - 1);
        Cell next = options[pick(rng)];
        m.terrain[(cur.row + next.row) / 2][(cur.col + next.col) / 2] = '.';  // wall in between
        m.terrain[next.row][next.col] = '.';
        visited[next.row][next.col] = true;
        m.rooms++;
        m.passages++;
        st.push(next);
    }

    Level probe{};
    probe.terrain = m.terrain;
    m.floorTiles = reachableCells(probe, {1, 1}, false).size();
    return m;
}

}
