# Smart Racing Championship: Tutorial

This guide walks you through the whole game, one screen at a time, and then
explains every algorithm inside it: what it does, where you meet it in the
game, and how the algorithms work together.

- Part 1: Getting started
- Part 2: The rules in one page
- Part 3: Every screen, step by step
- Part 4: The algorithms, one by one
- Part 5: How the algorithms tie together
- Part 6: Quick reference

---

## Part 1: Getting started

### Running the game

1. Open the folder that contains `smartrace.exe` and the `data` folder. In the
   submission ZIP this is the `bin` folder.
2. Double-click `smartrace.exe`.
3. The window opens on the **Paddock** (main menu). If your screen is small or
   uses 125-150% scaling, the window shrinks itself to fit.

If you see "Circuit data could not load", the game cannot find the `data`
folder. Keep `data` next to the exe (or run from the repository root) and
press **Retry data load**.

### Moving around the interface

| What you want | How |
|---|---|
| Press a button | Click it, or press **Tab** until it has a green outline and then press **Enter** or **Space** |
| Go to the previous control | **Shift + Tab** |
| Change a picker (`< Balanced >`) | Click `<` or `>`, or focus it and press the **Left / Right** arrow keys |
| Change a number box | Click the arrows, or focus it and press **Left / Right** |
| Zoom the map | Mouse **scroll wheel** over the map |
| Pan the map | Hold the **middle mouse button** and drag |
| Reset the map view | Press **F** while the mouse is over the map |
| Scroll a long side panel | Scroll wheel over it, or **Page Up / Page Down** (a gold "Scroll for more" hint appears when there is more) |

The screen name is always shown at the top right, and the footer reminds you of
**TAB focus | ENTER activate**.

---

## Part 2: The rules in one page

**The track is a graph.** Junctions are *vertices* and roads are *edges*. Some
roads are one-way (shown with an arrow). Purple roads are *shortcuts*.

**Your goal:** complete every lap, passing the mandatory checkpoints **CP1 to
CP10 in order** on each lap, then reach **FINISH**. The default is 3 laps; you
can choose 2 or 3.

**Map symbols**

| Symbol | Meaning |
|---|---|
| `START`, `FINISH` | Start and finish vertices |
| `CP1` ... `CP10` | Mandatory checkpoints, visited in order |
| `F12` (gold) | Fuel station; `OFF` means it is temporarily closed |
| `N20` (purple) | Nitro pickup; `OFF` means none is available right now |
| `V7` | Ordinary junction |
| Red road with `X` | Blocked: no one can use it |
| Gold road with `!` | Restricted (oil spill or speed limit): slower or riskier |
| Number on a road | Its scalar cost under the current preset (can be turned off in Race configuration) |

**Fuel**

- You start with **100 units**. Driving costs fuel, and harder roads cost more
  (+10% per difficulty level above 1).
- An active fuel station sells **up to 40 units per stop**, and stopping takes
  **3 seconds**.
- If you run dry, or no route is open, you wait. After **60 seconds** stuck you
  are out of the race (**DNF**).

**Nitro**

- You start with the number of charges set in Race configuration (0-3, default
  1). You can hold at most **3**.
- A boost gives **1.5x speed for 4 seconds** but burns **2x fuel**.
- If the boost would leave you without enough fuel for the road you are on, the
  game holds it ("nitro held") until it is safe.
- Driving through a nitro pickup collects a charge.

**Track events.** The circuit has a script of events that happen at set times:
roads close and reopen, oil spills (20 s, harder road), speed restrictions
(15 s, half speed), fuel station outages (30 s) and nitro boosters (25 s).
Every racer re-plans when the graph changes.

**Points.** Places 1-10 earn **25, 18, 15, 12, 10, 8, 6, 4, 2, 1** points, plus
**1 bonus point** for the fastest lap. Ties are broken by: more wins, then
lower sum of finishing positions, then faster best lap, then lower racer ID.

**Opponents.** Every opponent follows one of three fixed, predictable
strategies, so the same race always plays out the same way:

| Opponent | Strategy |
|---|---|
| Opponent 1 (fixed route) | Drives the circuit's documented main route; if a road is blocked it takes the documented detour, otherwise it waits |
| Opponent 2 (shortcut lover) | Like Opponent 1, but takes its favourite shortcuts whenever they are open |
| Opponent 3 (shortest path) | Always takes the shortest-distance route, recomputed with Dijkstra whenever it plans |

**Driving presets.** A preset tells the route planner what you care about.
Each road gets one *scalar cost* that mixes five things: distance, time, fuel,
risk (difficulty) and obstacles. The preset sets the weights:

| Preset | Distance | Time | Fuel | Risk | Obstacles | Use it when |
|---|---|---|---|---|---|---|
| Balanced | 0.25 | 0.25 | 0.20 | 0.15 | 0.15 | You want a sensible all-round route |
| Speed | 0.15 | 0.55 | 0.05 | 0.15 | 0.10 | You want the fastest lap |
| Economy | 0.20 | 0.10 | 0.55 | 0.05 | 0.10 | Fuel is tight |
| Safety | 0.10 | 0.15 | 0.10 | 0.35 | 0.30 | You want to avoid difficult and obstructed roads |

---

## Part 3: Every screen, step by step

### 3.1 Paddock (main menu)

| Button | What it does |
|---|---|
| **Start championship** | Starts a 3-race championship on Harbor Loop, then Twin Peaks, then Downtown. Becomes **Continue session** while a championship or race is running |
| **Quick race** | One race on a circuit you pick. While a championship or race is running, this slot becomes **End championship** (or **Abandon race**) |
| **Algorithm lab** | Opens the Lab, where you can replay every algorithm step by step |
| **Driver handbook** | A short summary of the rules |
| **Race configuration** | Settings for the next race (locked during a session) |
| **Exit** | Closes the game |
| **View championship standings** | Appears once a championship exists |

**Ending a session.** While a championship or an unfinished race is running,
Quick race and Race configuration are locked. To unlock them:

1. Go back to the Paddock (the **Paddock** button on any screen).
2. Press **End championship** (or **Abandon race** for a quick race).
3. Press it again when it says **Click again to end (progress is lost)**.
   Leaving the menu instead cancels it.
4. The standings and the unfinished race are discarded, the circuit is
   reloaded, and every menu option is available again.

You can also press **End championship** (twice) on the Championship screen.

### 3.2 Race configuration

1. Open **Race configuration** from the Paddock.
2. Set **Laps** (2 or 3).
3. Set **Opponents** (3 to 9).
4. Pick a **Driving preset** with `<` and `>`. This is the preset your car
   starts the race with.
5. Set **Starting nitro** (0 to 3 charges).
6. **Event seed** is the number random events are drawn from.
7. **Random events** switches between each circuit's authored event script
   (OFF) and a fresh random event stream drawn from the event seed (ON). See
   4.14 for what can happen and why it is always fair.
8. **Map scalar-cost labels** turns the cost numbers on roads on or off.
9. Press **Save configuration**, or **Cancel** to throw the changes away.

### 3.3 Choose a circuit (Quick race)

1. Press **Quick race**.
2. Click one of the circuits: **Harbor Loop**, **Twin Peaks** or **Downtown**.
3. The Track explorer opens on that circuit.

**Random circuit.** Below the three circuits:

- **New random circuit** builds a brand-new circuit with the track generator
  (4.7) from a fresh seed and opens it in the Track explorer. Its name shows
  the seed, for example *Random circuit #302145*.
- To play a circuit again (or share it), type its number in **Seed** and press
  **Generate from seed**. The same seed always builds the same circuit.
- **Race again** on the results screen, and **Abandon race**, keep the same
  random circuit.

### 3.4 Track explorer: plan before you race

The explorer has a map on the left, a details panel on the right and five tabs
along the top. Click a road on the map to see its distance, time, fuel,
difficulty and exact cost. Click a junction to select it.

**Overview tab**

1. Read the circuit size (vertices, roads, checkpoints, shortcuts).
2. Check **VALIDATION PASSED**. Each `+` line is one check the circuit passed
   (connected, has a loop, has a dead end, checkpoints reachable in order, and
   so on). A circuit that fails validation cannot be raced.
3. Read the map legend.

**BFS tab** (fewest roads)

1. Set **Source** and **Target**, or click the map: a click sets the target,
   **Shift + click** sets the source. Target `-1` means "just show what is
   reachable".
2. Press **Run BFS**.
3. The path is highlighted, with "Minimum N roads". BFS counts roads, not
   distance.
4. "Reachable checkpoints" lists every checkpoint you can get to from the source.

**DFS tab** (track structure)

1. Open the tab; it runs on its own.
2. Read the number of connected components (1 means everything is joined up).
3. "Cycle detected" and the highlighted witness cycle show a loop exists, so
   there are alternative routes.
4. "Dead-end vertices" lists junctions you can only leave the way you came.

**Routes tab** (the route planner)

1. Pick a **Preset**.
2. Choose the **Scope**:
   - *ordered lap*: the full lap through CP1 to CP10 to the finish.
   - *selected endpoints*: any two junctions (click sets the target, Shift +
     click the source). This search does not force checkpoints.
3. Pick a **Method**: **Dijkstra** or **A\***.
4. Press **Compute and compare**. You get the cost, distance, time and fuel, and
   a check that Dijkstra and A\* agree on the cost. A\* usually expands fewer
   vertices.
5. Under **ORDERED RACE ALTERNATIVES**, click a candidate to preview it on the
   map, then press **Use selected race route** to adopt that candidate's preset
   for your race.
6. **EXPLORATION ALTERNATIVES** are Start-to-Finish routes that may skip
   checkpoints. They are for comparison only and can never be applied.

**Resources tab** (fuel and pickups)

1. Pick a **Preset**.
2. Set **Budget .1s**: how many tenths of a second of detour you allow (150 =
   15 s).
3. Press **Plan resources**.
4. Compare the **DP** (knapsack) choice with the **Greedy** choice. Each pickup
   shows its detour cost, its benefit, and whether each method takes it.
5. Read the **REFUEL PLAN**: whether the race can be finished on fuel, how many
   stops, and how much to buy at each station.

**Top buttons:** **Paddock** returns to the menu, **Lab** opens the Algorithm
lab, and **Start race** starts the race with the preset you picked.

### 3.5 Live race

**Top bar:** Paddock, **Pause [P]**, **Manual [A]**, **Nitro [N]**,
**Lab [L]**. Under it: race time, your lap and your next checkpoint.

**Right panel:**

| Item | What it does |
|---|---|
| **Preset: Balanced** | Click to switch to the next preset mid-race; your route is re-planned |
| **Routes** | Freezes the race and opens the explorer on the Routes tab with your live position |
| FUEL bar | Your fuel; turns red below 25 |
| NITRO | Charges left, and ACTIVE while boosting |
| **1x/2x/4x/8x playback** | Speeds the race up |
| **1 tick** | While paused, advances exactly one 20 ms step |
| RUNNING ORDER | Live positions; you are highlighted |
| **Older log / Newer** | Scroll through race events |

**Driving on autopilot (the default)**

1. Press **Pause [P]** to start or stop the clock.
2. Your car follows the best route for your preset, through the checkpoints
   in order.
3. Press **Nitro [N]** on a long, easy road for a 4-second boost.
4. When the track changes (a road closes, oil is spilled) your route is
   re-planned automatically. Watch the log.

**Driving manually**

1. Press **Manual [A]**.
2. Each time you reach a junction the race pauses and shows **AWAITING YOUR
   DECISION** with **CHOOSE YOUR NEXT ROAD**.
3. Click one of the roads (`E5 -> V9`). Blocked roads are greyed out.
4. If every useful road is blocked, press **Wait for a road to reopen**. Waiting
   more than 60 seconds is a DNF.
5. Press **Autopilot [A]** to hand control back.

**Refuelling** (manual mode, at an active fuel station)

1. A **FUEL STATION** box appears with a suggested amount, in tenths of a unit
   (250 = 25.0 units). The suggestion comes from the refuelling planner.
2. Change it if you like (up to 400 tenths, and never above a full tank).
3. Press **Purchase** (costs 3 s) or **Skip**.

On autopilot the game makes this decision for you.

**Lab [L]** opens the Algorithm lab with the race frozen. **Back** returns you
to the same moment.

### 3.6 Race results

1. When the race ends you see the classification: position, driver, status,
   finish time, best lap and points.
2. In a championship, press **Record race and continue** (once) to add the
   points and go to the Championship screen.
3. In a quick race, press **Race again** for a rematch, or **Paddock**.

### 3.7 Championship

1. The top line shows races completed, or **CHAMPION** once all three are done.
2. **Standings and top-k** tab:
   - Pick **Merge sort**, **Quick sort** or **Heap sort** to rank the drivers.
     All three must agree; the comparisons and moves each one used are shown.
   - Set **Top k** to fetch the top k drivers with a heap, and compare its cost
     with a full sort.
3. **History and tie-breaks** tab:
   - Pick a **Recorded race** to see its result.
   - Pick **Racer A** and **Racer B**, then press **Explain distinguishing
     criterion** to see which rule (points, wins, positions, best lap, ID)
     separates them.
4. Press **Plan next race** to go to the explorer for the next circuit, then
   **Start race**.
5. To give up the season, press **End championship**, then press it again to
   confirm. You return to the Paddock with everything unlocked.

### 3.8 Algorithm lab

The Lab runs the same code the game uses and records every step, so you can
watch it work.

1. Use `<` and `>` next to the title to choose a module (13 in total).
2. Set the inputs on the left:
   - **Steps/sec**: playback speed.
   - **Source / Target** (graph searches): **Auto** lets the game choose, or
     pick a vertex.
   - **Preset** (route and resource modules).
   - **Budget** and the input source (knapsack and greedy).
   - **Seed**, **Vertices** or **Array size** (generator and sorting).
3. Press **Run algorithm**.
4. Use the playback bar at the bottom:

   | Button | Meaning |
   |---|---|
   | `\|<` | Jump to the start |
   | `<` | One step back |
   | **Play / Pause** | Play the steps at Steps/sec |
   | `>` | One step forward |
   | `>\|` | Jump to the end |
   | Slider | Drag to any step |

5. Watch three things together: the picture (graph, table, array or event list),
   the **highlighted pseudocode line**, and the **trace counters** on the left
   (visited, relaxed, heap pushes and pops, comparisons, DP cells...). The
   counters count steps in this one run; they are not benchmark timings.
6. For the **Track generator** you can press **Save generated circuit**, or
   **Save and explore** to race on it (not during a session).
7. Press **Back** to return to where you came from.

---

## Part 4: The algorithms, one by one

Each entry says what the algorithm does in plain words, where you meet it, and
what it costs to run (V = vertices, E = roads).

### 4.1 Breadth-first search (BFS)

**Idea:** explore the track in rings: first every junction one road away, then
two roads away, and so on. The first time you reach the target you have used
the fewest possible roads.

**Steps:**
1. Put the source in a queue.
2. Take the front junction, look at each road leaving it, and queue every
   neighbour not seen before (remembering where it came from).
3. Repeat until the target comes out of the queue or the queue is empty.
4. Walk the "came from" links back to get the path.

**Where:** the explorer's **BFS tab**; the circuit validator, to check that
each checkpoint can be reached from the previous one; Lab module **BFS**.

**Cost:** O(V + E). **Watch out:** fewest *roads* is not shortest *distance*.

### 4.2 Depth-first search (DFS)

**Idea:** follow one road as far as it goes, then back up and try the next one.

**Steps:**
1. Visit a junction and mark it.
2. For each unmarked neighbour, visit it the same way.
3. When a junction has no unmarked neighbours, back up one step.

**What the game uses it for:**
- **Connected components:** start a DFS from every unmarked junction; each start
  is one component. A good circuit has exactly 1.
- **Cycle detection:** reaching a junction that is still on the current path
  means there is a loop. The loop proves alternative routes exist.
- **Dead ends:** junctions you can enter but only leave the way you came.
- **Alternative routes:** a depth-limited DFS lists different Start-to-Finish
  routes for validation.

**Where:** the explorer's **DFS tab**; the validator's "has a cycle", "has a
dead end" and connectivity checks; Lab module **DFS**.

**Cost:** O(V + E).

### 4.3 Dijkstra's shortest path

**Idea:** always settle the closest unsettled junction next. When a junction is
settled, its cost can never get any lower.

**Steps:**
1. Set every junction's cost to infinity, and the source's to 0. Push the source
   into a min-heap.
2. Pop the cheapest junction. If it was already settled, skip it.
3. For each open road out of it: if going through this junction is cheaper than
   the neighbour's current cost, lower that cost and push the neighbour
   (*relaxation*).
4. Stop when the target is popped.

**Road cost:** the preset's weighted mix of distance, time, fuel, risk and
obstacles, each scaled to the circuit's averages so different units can be
added together. Blocked roads are skipped.

**Where:**
- **Opponent 3** plans every route with Dijkstra under the pure Distance preset.
- The **resource planner** uses it to find the nearest fuel station and to cost
  detours to pickups.
- The explorer's **Routes tab** (Method: Dijkstra) and Lab module **Dijkstra**.

**Cost:** O((V + E) log V) with a binary heap.

### 4.4 A\* search

**Idea:** Dijkstra plus a sense of direction. Each junction's priority is "cost
so far + an estimate of the cost left". The estimate is the straight-line
distance to the target, scaled so it never overestimates. That makes A\* find
the same optimal cost as Dijkstra while usually exploring fewer junctions.

**Where:**
- **Your autopilot** plans its route with A\*, leg by leg through the
  checkpoints. This is A\*'s in-race job.
- The Routes tab (Method: A\*) shows that A\* and Dijkstra agree on cost and
  compares how many junctions each expanded.
- Lab module **A\***.

**Cost:** same worst case as Dijkstra; usually fewer expansions in practice.

### 4.5 Checkpoint-aware lap planning (built on Dijkstra / A\*)

A lap is not one search. The planner runs one search per **leg**: from where
you are to the next checkpoint, then to the one after that, ..., then to the
finish. That way no route can ever skip a checkpoint. If a leg is impossible
(every road to that checkpoint is blocked), planning reports which leg failed,
and the race engine's recovery rule takes over (wait, then DNF after 60 s).

### 4.6 Kruskal's minimum spanning tree

**Idea:** connect every junction using the least total road length, with no
loops.

**Steps:**
1. Sort the candidate roads from shortest to longest.
2. Take each road in turn. If its two ends are already connected (checked with
   a union-find structure), skip it, because it would close a loop. Otherwise
   keep it.
3. Stop when V - 1 roads are kept.

**Where:** it is the backbone of the **track generator**: the generated circuit
starts as a minimum spanning tree, then extra roads are added to create loops
and shortcuts. Lab module **Kruskal MST** runs it on the loaded circuit and
shows which roads are kept and which are rejected as cycle-closing.

**Cost:** O(E log E).

### 4.7 Track generator (Kruskal + backtracking)

**Idea:** build a brand-new valid circuit from a seed.

**Steps:**
1. Scatter the vertices on a jittered grid.
2. Connect each vertex to its 4 nearest neighbours as candidate roads. If they
   are not all connected, reject this attempt.
3. Run **Kruskal** to get the backbone.
4. Add the shortest extra roads to make loops; the two longest of these become
   difficulty-5 shortcuts.
5. **Backtracking** places Start, CP1-CP10, Finish, 2 fuel stations and 2 nitro
   pickups. When a rule fails (for example, consecutive checkpoints must be 2
   or 3 roads apart, and dead ends are never given a role) it undoes the last
   placement and tries the next vertex.
6. Backtracking places obstacles, never on a *bridge* road (one whose loss would
   cut the track in two).
7. Run the full **validator**. If it fails, retry with the next attempt (up to
   50).

**Where:** **New random circuit** and **Generate from seed** on the circuit
screen (3.3), and Lab module **Track generator**, with **Save generated
circuit** and **Save and explore**. The Lab lists each attempt, how many placements it
tried, how many branches it pruned, and why a rejected attempt failed.

### 4.8 0/1 knapsack (dynamic programming): which pickups to take

**Problem:** optional pickups (nitro, and fuel stations when fuel is short)
each cost some detour time and give some benefit. With a detour budget, which
set gives the most benefit?

- Nitro pickup: worth **2.0 s** (4 s at 1.5x covers 6 s of driving).
- Fuel station: worth **60 s**, but only when your fuel plan is infeasible
  without it (running dry costs the 60 s wait). Otherwise it is not offered.

**Steps (DP table):**
1. Rows are items, columns are budgets 0..B.
2. `best[i][b]` = the best benefit using the first i items within budget b:
   either skip item i (`best[i-1][b]`) or take it
   (`best[i-1][b - cost] + benefit`), whichever is larger.
3. Walk back from `best[n][B]` to read which items were taken.

The game then checks the chosen set is actually drivable (enough fuel, active
pickups, checkpoint order kept). If not, it drops the item that adds the most
fuel use and solves again.

**Where:** the explorer's **Resources tab** (the DP line) and Lab module
**Knapsack DP**. Use the "brief A/B/C example" input to see the textbook case
where DP gets 48 and greedy only 30.

**Cost:** O(n x B) time.

### 4.9 Greedy pickup selection

**Idea:** take any pickup that is free and useful first, then sort the rest by
benefit per second of detour and take them in that order while the budget
lasts.

It is fast and simple, but it can miss the best combination. The game shows it
next to the knapsack result **on purpose**, so you can see when greedy is
worse.

**Where:** the Resources tab (Greedy line) and Lab module **Greedy pickup**.

**Cost:** O(n log n).

### 4.10 Refuelling DP: how much to buy at each station

**Problem:** your route passes several stations. How much should you buy at
each so you never run dry, while spending the least time stopped?

**Steps:**
1. The state is (station j, fuel f on arrival).
2. Start with your current fuel at stop 0.
3. For each reachable state, try every purchase amount allowed there (0 at
   inactive stations, up to 40 units and up to a full tank at active ones). If
   the fuel then covers the next stretch of road, update the next state with
   the total stop time.
4. The answer is the cheapest state at the finish. Walk the choices back to get
   the purchase at each stop.
5. If no state reaches the finish, the plan is **infeasible**.

**Where:**
- **In the race:** when any racer stops at a station, the engine solves this
  over the rest of the race and buys the first purchase in the plan. In manual
  mode, that amount is the suggestion in the FUEL STATION box.
- The Resources tab's **REFUEL PLAN**, and Lab module **Refuelling DP**, which
  can use your live race state.

### 4.11 Merge sort, quick sort and heap sort: ranking drivers

All three sort the championship table by the tie-break order: points, then
wins, then sum of positions, then best lap, then racer ID.

| Sort | Idea | Cost |
|---|---|---|
| **Merge sort** | Split the list in half, sort each half, merge them. Stable | O(n log n) always |
| **Quick sort** | Pick a pivot, put better entries before it and worse after, sort both sides | O(n log n) on average, O(n^2) worst |
| **Heap sort** | Build a heap, then repeatedly move the top to the end | O(n log n), in place |

**Where:** merge sort produces the official standings and the race finishing
order. The Championship screen lets you switch to any of the three and checks
that they agree. Lab modules **Merge sort**, **Quick sort** and **Heap sort**
replay them on real championship records (or a seeded random array).

### 4.12 Top-k with a heap

**Idea:** to find the best k drivers you do not need to sort everyone. Keep a
small heap of the best k seen so far; each new driver replaces the worst of
them only if they are better.

**Where:** **Top k** on the Championship screen. It shows the heap's comparison
count next to a full sort's, and confirms the answer matches the first k rows
of the full ranking.

**Cost:** O(n log k).

### 4.13 Event priority queue

**Idea:** all track events wait in a min-heap ordered by
(time, priority, insertion order). Each simulation step pops every event whose
time has come and applies it. Ties at the same moment are settled by priority
(road blocks first, then shortcuts, oil, speed limits, fuel stations, nitro),
then by the order they were added, so a race always replays identically.
A cancelled event is marked and skipped when popped (*lazy deletion*). For
example, collecting a nitro booster cancels its expiry event.

**Where:** it drives every event in every race. Lab module **Event priority
queue** shows the heap order, which events were applied, and which were
cancelled; step through it to watch each push and pop.

**Cost:** O(log n) per push or pop.

### 4.14 Random events (seeded, BFS-checked)

**Idea:** instead of a circuit's authored script, draw a new event stream for
each race from the event seed, without ever making the race unwinnable.

**Steps:**
1. Mix the event seed with the circuit's name, so each circuit gets its own
   stream from the same seed.
2. Pick 6 to 9 events, spread over the race (from 10 s to 130 s), each one of:
   oil spill, speed restriction, road block, shortcut toggle, station outage or
   nitro booster. Kinds the circuit cannot host (no stations, no pickups) are
   skipped.
3. **Fairness check with BFS:** before a road may be blocked, block it on a
   copy of the graph and run BFS for every leg (Start to CP1, CP1 to CP2, ...
   CP10 to Finish, and Finish to CP1 for the next lap). Only roads whose
   closure keeps every leg reachable can be blocked.
4. Every road block is cleared 12 to 25 s later and every shortcut toggle is
   undone 15 to 30 s later. Only one closure and one station outage run at a
   time, so two closures can never combine to cut the track.
5. The stream goes into the same event priority queue (4.13) as a script.

**Where:** turn on **Random events** in Race configuration. Races, the
championship and Lab module **Event priority queue** then all use the random
stream; the race log starts with how many events were drawn from which seed.

**Cost:** O(E x L x (V + E)) once per race for the BFS checks (E roads, L legs),
which is instant on circuits of about 30 vertices.

---

## Part 5: How the algorithms tie together

Follow one championship race from start to finish:

1. **Loading a circuit.** The validator runs **DFS** (connected? a loop? a dead
   end? alternative routes?) and **BFS** (each checkpoint reachable from the
   last). A circuit that fails cannot be raced.
2. **Planning in the explorer.** **Dijkstra** and **A\*** price the lap under
   your preset through the checkpoint-aware planner. The **knapsack DP** and
   **greedy** choose pickups within your detour budget, and the **refuelling
   DP** checks you can finish on fuel.
3. **Lights out.** Your autopilot follows its **A\*** lap plan. Opponent 3
   follows **Dijkstra**; Opponents 1 and 2 follow fixed routes.
4. **The track changes.** The **event priority queue** releases scripted events
   on time. When one changes the graph (a road closes, oil is spilled), every
   cost-optimising racer re-plans with A\* or Dijkstra, and blocked legs trigger
   the wait-then-DNF rule.
5. **Fuel stops.** When a racer's plan cannot be driven on the fuel in its
   tank (or an opponent drops below 25%), it is routed through a station.
   Opponents 1 and 2 use the first station on their own route; Opponent 3 and
   your autopilot use the nearest reachable one, found with **Dijkstra**. At
   the station the **refuelling DP** decides how much to buy.
6. **The finish.** **Merge sort** orders the finishers, and points are awarded.
7. **The championship.** **Merge / quick / heap sort** rank the season, the
   **heap top-k** pulls out the leaders, and the tie-break explainer names the
   rule that separates two drivers.
8. **Making new tracks.** The **track generator** combines **Kruskal** (the
   backbone), **backtracking** (placing checkpoints, stations and obstacles)
   and the **validator** (BFS and DFS) to produce a circuit you can race.

The Algorithm lab is the window into all of this: every module runs the real
gameplay code on the current track or race and records its steps.

| Algorithm | In the race | In the explorer | In the Lab |
|---|---|---|---|
| BFS | Validator | BFS tab | BFS |
| DFS | Validator | DFS tab | DFS |
| Dijkstra | Opponent 3, station search | Routes, Resources | Dijkstra |
| A\* | Your autopilot | Routes | A\* |
| Kruskal | (generator) | - | Kruskal MST, Track generator |
| Backtracking | (generator) | - | Track generator |
| Knapsack DP | - | Resources | Knapsack DP |
| Greedy | - | Resources | Greedy pickup |
| Refuelling DP | Every fuel stop | Resources | Refuelling DP |
| Merge sort | Finishing order, standings | - | Merge sort |
| Quick / heap sort | - | Championship screen | Quick sort, Heap sort |
| Heap top-k | - | Championship screen | - |
| Event priority queue | Every event | - | Event priority queue |

---

## Part 6: Quick reference

**Keyboard**

| Key | Where | Action |
|---|---|---|
| Tab / Shift + Tab | Everywhere | Move focus forward / back |
| Enter / Space | Everywhere | Press the focused button |
| Left / Right | Focused picker or number | Change the value |
| Page Up / Page Down | Panels | Scroll |
| P | Race | Pause / resume |
| A | Race | Manual / autopilot |
| N | Race | Nitro |
| L | Race | Open the Lab |
| F | Map | Fit the map |
| Scroll wheel | Map | Zoom |
| Middle drag | Map | Pan |

**Rule numbers**

| Rule | Value |
|---|---|
| Laps | 2-3 (default 3) |
| Checkpoints per lap | 10, in order |
| Fuel tank | 100 units |
| Fuel per station stop | up to 40 units, 3 s |
| Nitro | max 3 charges; 1.5x speed for 4 s at 2x fuel |
| Oil spill | 20 s, +2 difficulty |
| Speed restriction | 15 s, half speed |
| Station outage | 30 s |
| Nitro booster | 25 s |
| Stuck limit | 60 s, then DNF |
| Points | 25-18-15-12-10-8-6-4-2-1, +1 fastest lap |
| Championship | 3 races: Harbor Loop, Twin Peaks, Downtown |
| Random events | 6-9 per race, 10-130 s; blocks clear after 12-25 s |
