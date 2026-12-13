# Task 10 - Playtest both levels

## Playtest (fixed map, broken Engineer plan)

Steps given to the tester:

1. Load the fixed map and press **Broken** (Engineer: B2, A2 with no waits).
2. Press **Run** and watch until the mission fails.
3. Find the failed move (red BLOCKED tile and the line under the board).
4. Press **Reset**, select the Engineer, **Clear plan**, then click B2, **Wait**, click A2.
5. Press **Run** again and complete the mission.

| Item | Record |
|---|---|
| Tester | _fill in_ |
| Failed move identified | _fill in (expected: tick 2, Runner at B3, C3 blocked by closed gate)_ |
| Edit made | _fill in_ |
| Result after edit | _fill in (expected: delivered on tick 4)_ |
| Observation (what helped or confused them) | _fill in_ |

## Demonstrations

| Demonstration | What to do | Observed |
|---|---|---|
| Pause and step | Run, Pause for five seconds, then Step once. Tick should stay fixed while paused and go up by exactly one. | _fill in_ |
| Compare two runs | Run `relay_console trace` and step the Sample plan in the window. Positions, next commands and outcome should match each tick. | _fill in_ |
| Change map size | Generate a 7 x 7 board, select a robot and click a tile near the edge. The route should end on the clicked tile. | _fill in_ |
| Repeat a seed | Generate seed 2026, press Sample and Run (delivers on tick 7). Reset and Run again, same result. | _fill in_ |
