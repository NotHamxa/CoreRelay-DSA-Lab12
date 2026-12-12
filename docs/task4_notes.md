# Task 4 - Fixed mission traces

Full console output: `task4_traces.txt` (from `relay_console task4`).

## Successful plan

| Robot | Commands |
|---|---|
| Engineer | B2, Wait, Wait, A2 |
| Scout | B4 |
| Runner | B3, C3, D3, E3 |

Prediction matched the trace: gate opens and cart freezes at E4 on tick 1, Runner enters the gate on tick 2, collects the core on tick 3 and delivers on tick 4.

## Broken plan (Engineer: B2, A2)

- Prediction: first blocked tick is 2, Runner keeps C3 at the front of its queue.
- Observed: same. The Engineer leaves the plate on tick 2 before the Runner moves, so C3 is a closed gate. The Move stays at the front every tick and the run fails after tick 12.

## Repaired plan (Engineer: B2, Wait, A2)

One wait is the minimum. Robots are processed Engineer, Scout, Runner, so the Engineer has to still be on the plate when the Runner moves into C3 on tick 2. With zero waits it is already back on A2 by then. Once the Runner is inside the gate it can leave even if the gate closes, so the Engineer can go back on tick 3.

## Additional checks

| Change | Expected | Observed |
|---|---|---|
| Clear the Scout plan | Cart blocks E3 on tick 4, Runner retries and wins on tick 5 | Same |
| Delay the Scout by one tick | Cart freezes on E3, no delivery before the deadline | Same, failed on tick 12 |
| Append waypoint C2 | Wall rejected, commands intact | Same |
| Reset and repeat | Same events and outcome | Same |
