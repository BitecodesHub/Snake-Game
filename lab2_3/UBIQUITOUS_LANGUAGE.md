# Ubiquitous Language

## Game Elements

| Term        | Definition                                                                                      | Aliases to avoid                | In code                                               |
| ----------- | ----------------------------------------------------------------------------------------------- | ------------------------------- | ----------------------------------------------------- |
| **Snake**   | The primary entity controlled by a player, consisting of a head and a segment-based body.        | Player, worm, character         | `body`, `dir` — `Game.h:35` ⚠                         |
| **Apple**   | The edible item randomly spawned on the grid. Eating it increases score and grows the snake.     | Fruit, food, point item         | `apple` — `Game.h:37`                                 |
| **Bomb**    | A hazard obstacle spawned on the grid every 20 points. Eating it reduces score and body size.    | Hazard, obstacle, trap          | `bomb`, `bombActive` — `Game.h:38`                    |
| **Grid**    | The bounded play area of specified width and height where the snake moves.                      | Board, map, screen              | `WIDTH`, `HEIGHT` — `Game.h:33`                       |
| **Point**   | A 2D grid coordinate representing a position on the grid.                                       | Coordinate, location, vector    | `Point` — `Game.h:8`                                  |
| **Direction**| The cardinal direction (UP, DOWN, LEFT, RIGHT) in which a snake moves.                          | Heading, angle, orientation     | `Direction` — `Game.h:14`                             |

## Rankings

| Term            | Definition                                                                                  | Aliases to avoid                | In code                                               |
| --------------- | ------------------------------------------------------------------------------------------- | ------------------------------- | ----------------------------------------------------- |
| **Leaderboard** | A persisted list of the top 20 player names and their final scores.                        | High scores, score list, rank   | `Leaderboard` — `Game.h:57`                           |
| **Score**       | The points accumulated by a player during a game, which increases when eating apples.      | Points, total                   | `score` — `Game.h:42`                                 |

## Relationships

- A **Snake** moves within the **Grid** and changes its **Direction** based on input.
- A **Snake** grows in length and increases its **Score** when its head occupies the same **Point** as an **Apple**.
- A **Snake** shrinks in length and decreases its **Score** when its head occupies the same **Point** as a **Bomb**.
- The game terminates if the **Snake's** head collides with the **Grid** boundary, another **Snake's** body, or its own body.
- When the game terminates, the final **Score** can be added to the **Leaderboard**.

## Example dialogue

> **Dev:** "When a **Snake** runs into a **Bomb**, is it game over?"
> **Domain expert:** "No, hitting a **Bomb** just penalizes the player: it reduces their **Score** and cuts the **Snake** body size. It is only game over if their **Score** falls below 0, or if they crash into a wall boundary of the **Grid**."
> **Dev:** "What about when we have multiple **Snakes**? Does eating an **Apple** increase the score for everyone?"
> **Domain expert:** "No, only the **Snake** that eats the **Apple** gets the **Score** increment. A new **Apple** is then spawned on a free **Point** on the **Grid**."

## Flagged ambiguities

- **Score**: Used to refer to both the active player's transient score in the running game (`score` in `Game`), and a saved record entry in the leaderboard files (`ScoreEntry`). Recommendation: Use **Current Score** for active games and **Final Score** for leaderboard entries.
- **Leaderboard**: The class name `Leaderboard` is used to load and write to different files (`leaderboard_overall.json` and `leaderboard_daiict.json`). Recommendation: Distinguish between the **Global Leaderboard** and the **DAIICT Leaderboard**.

## Code drift

Places where the code's name for a concept is not the canonical term.

| Canonical term | Called in code | Location              | Note                                                                                                                      |
| -------------- | -------------- | --------------------- | ------------------------------------------------------------------------------------------------------------------------- |
| **Snake**      | *(absent)*     | `Game.h:35`           | The concept of a Snake is not represented as a unified object/class; it is scattered as member variables in `Game`.       |
| **Grid**       | `WIDTH`/`HEIGHT`| `Game.h:33`           | No explicit `Grid` or `Board` class exists; the boundaries are checked against width and height primitives.               |
| **Leaderboard**| `leaderboard`  | `Game.h:57`           | The member variable `leaderboard` in `Game` uses `"leaderboard.json"`, but that file is never used for display. It is dead. |
