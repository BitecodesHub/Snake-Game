# Code Smell Audit - lab1-head (Lab 1 Branch Head)

This audit identifies code smells on the Lab 1 branch head (commit `1a51295`) after adding the second player feature.

## Audited Smells

### 1. Primitive Obsession (and Data Clumps)
- **Location**: `Game.h:35-45` (variables `body`, `body2`, `dir`, `dir2`, `score`, `score2`, `lastBombScore`, `lastBombScore2`, `p1_lost`, `p2_lost`)
- **Category**: Bloaters
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: The state of each player's snake is represented by scattered primitive and standard library variables inside `Game.h`. There is no cohesive `Snake` or `Player` abstraction. This leads to duplicate fields and logic when adding a second player.

### 2. Duplicate Code
- **Location**: `Game.cpp:150-178` (inside `Game::move()`)
- **Category**: Dispensables
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: The collision detection blocks for Player 1 and Player 2 are copy-pasted duplicates. They check wall boundaries, self-collisions, and collisions with the other snake's body using separate, identical control flows that only differ in variable suffixes.

### 3. Duplicate Code
- **Location**: `Game.cpp:197-253` (inside `Game::move()`)
- **Category**: Dispensables
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: The execution of snake movement (growth upon eating an apple, score modification, bomb detection, beep audio generation, and tail popping) is duplicated for Player 1 (lines 197-224) and Player 2 (lines 226-253) as separate, near-identical code blocks.

### 4. Long Method
- **Location**: `Game.cpp:129` (`Game::move()`)
- **Category**: Bloaters
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: Due to the introduction of multiplayer logic and duplicated state checks, `Game::move()` has grown from 54 lines to 125 lines. It has become extremely difficult to read and maintain.

### 5. Long Method
- **Location**: `Game.cpp:288` (`Game::gameOver()`)
- **Category**: Bloaters
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: `Game::gameOver()` is now 108 lines long and incorporates multiplayer loss checks alongside its original responsibilities of name prompting, program selection, leaderboard persistence, and color display formatting.

### 6. Divergent Change
- **Location**: `Game.h:17` (`Game` class)
- **Category**: Change Preventers
- **Severity**: HIGH
- **Confidence**: C3 (High)
- **Description**: The class still handles game loop scheduling, multi-character rendering, double-key input mappings, and file-based JSON logging.

### 7. Feature Envy
- **Location**: `Game.cpp:342` (inside `Game::gameOver()`)
- **Category**: Couplers
- **Severity**: MEDIUM
- **Confidence**: C3 (High)
- **Description**: The leaderboard display code inside `Game::gameOver()` is envious of `Leaderboard`'s score entries, manually looping over rankings and formatting display string layouts instead of delegating to a member function of `Leaderboard`.
