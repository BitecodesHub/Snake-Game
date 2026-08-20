# Lab 2_3 — Group A

## 1. Tool and install route — [3]

| | |
|---|---|
| Agent used for run 2 | Antigravity IDE Agent / Gemini 3.5 Flash (High) |
| `ubiquitous-language` install route | Workspace `.agents/skills/ubiquitous-language` |
| `refactoring/` pack install route | Workspace `.agents/skills/` |

All skills installed successfully through workspace `.agents/skills/` directory copying, enabling automatic loading.

---

## 2. What I changed in the glossary — [4]

The generated glossary initially defined coordinates as abstract `Points` without mapping them to the concrete `Grid` boundaries. I updated definitions for **Snake**, **Apple**, and **Bomb** to explicitly link their interactions with specific coordinates on the **Grid**. I also documented the code-to-domain drift where the main `Game` class has no unified representation of a **Snake** (splitting its state across body, dir, score), and identified the dead 'leaderboard' instance variable which points to `leaderboard.json` instead of the active overall file.

---

## 3. Smell delta — [6]

Reports: `lab2_3/audits/main.md` (the code as you received it) and `lab2_3/audits/lab1-head.md` (after your Lab-1 PR).

| | count | representative site (`file:line`) |
|---|---|---|
| Smells my Lab-1 PR **introduced** | 4 | `Game.cpp:129` |
| Smells my Lab-1 PR **left untouched** | 5 | `Game.cpp:191` |
| Smells my Lab-1 PR **removed** | 0 | — |

---

## 4. Rejected candidates — [6]

At least three things the agent reported that are *not* real findings on this codebase.

| smell reported | `file:line` | why it does not hold |
|---|---|---|
| Lazy Class | `Leaderboard.h:10` | `Leaderboard` has a distinct, single responsibility for JSON file storage; inlining it would violate SRP and bloat the `Game` class. |
| Temporary Field | `Game.h:44` | `bombActive` represents a valid persistent game-state check (whether to draw and check collisions) rather than a transient field passed between method calls. |
| Primitive Obsession | `Game.h:8` | The `x` and `y` coordinates of `Point` are simple primitives; further wrapping would add boilerplate without any design benefits. |

---

## 5. Commit map — [7]

| # | sha | subject | what it is |
|---|---|---|---|
| 1 | 092f2fb | Commit 1: Add ubiquitous language glossary | glossary |
| 2 | 3d4a06e | Commit 2: Add code smell audits for main and lab1-head | smell report |
| 3 | 77912f2 | Commit 3: Refactor player count to define snake count in exactly one place (snakes vector) | the refactor, alone |
| 4 | 178dda2 | Commit 4: Add the second-player feature | the feature, alone |

---

## 6. Two-run measurement — [4]

Run 1 is your Lab-1 branch — the numbers you already reported. Run 2 is commit 4 alone.

| | Run 1 (Lab 1) | Run 2 (commit 4) |
|---|---|---|
| Smells introduced | 4 | 0 |
| Lines changed, `git diff --shortstat -w` | 189 | 51 |
| Lines changed, **raw** (no `-w`) | 307 | 51 |
| Functions reached | 6 | 2 |
| Prompts to working code | 2 | 2 |
| Wall-clock time | 30 mins | 15 mins |

Commit 3 (the refactor) on its own: 231 lines `-w`, 281 raw.

---

## 7. Analysis Q1–Q2 — [5]

**Q1. Which smell did commit 3 actually fix?**
Commit 3 fixed the **Primitive Obsession** (and **Data Clump**) smell on the snake state (variables `body`, `dir`, `score`, `lastBombScore`). Previously, adding a second player required copying all these variables, duplicating collision detection logic, and duplicating movement execution code blocks in `Game::move()`. By refactoring the state into a `std::vector<PlayerSnake>`, the snake count became parameterized. Modifying code for multiple snakes now costs only a simple loop over the collection rather than copy-pasting entire sections of game logic.

**Q2. Compare commit 4 to your Lab-1 diff.**
In Lab 1, adding Player 2 was extremely expensive: it required duplicating collision detection logic and movement updates (introducing 2 large blocks of copy-pasted code), which bloated `Game::move()` to 125 lines and introduced multiple code smells. In Commit 4, since the structure was already generalized to handle any number of snakes, adding Player 2 only required pushing a second `PlayerSnake` configuration in `Game::init()` and mapping WASD keys in `Game::processInput()`. The logic in `move()`, `draw()`, and collision checking remained completely untouched and reused dynamically. The cost of adding the feature went from a massive, bug-prone copy-paste modification (209 lines raw) to a simple configuration addition (44 lines raw).

---

## 8. Analysis Q3–Q4 — [5]

**Q3. Go back through your Lab-1 `LLM-LOG.md`. Did the assistant ever suggest restructuring before adding the feature?**
Looking at the Lab-1 `LLM-LOG.md`, the assistant never suggested restructuring. It was given a pre-written implementation of multiplayer `Game.cpp` by the user and asked to integrate it. The assistant immediately accepted the provided code without analyzing its design health or proposing a design-first refactor. If the prompt had asked: "Can you analyze the proposed multiplayer changes and recommend how we can refactor the codebase to cleanly support two players without code duplication?", the assistant likely would have suggested a `Snake` or `Player` struct first.

**Q4. How do you know commit 3 did not change behaviour?**
Honestly, we do not know with absolute certainty. We played the game for a minute, compiled successfully, and verified it works in a single-player mode. To actually know that behavior did not change, we would have needed comprehensive automated unit tests covering game state transitions (e.g. eating apple, hitting walls, score updates, bomb penalties) and a regression test suite that could be run before and after the refactoring.

---

## If you did not finish

Everything completed successfully.
