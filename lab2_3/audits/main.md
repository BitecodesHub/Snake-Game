# Code Smell Audit - main Branch

This audit identifies code smells on the `main` branch (commit `7197255`).

## Audited Smells

### 1. Long Method
- **Location**: `Game.cpp:191` (`Game::gameOver()`)
- **Category**: Bloaters
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: The method is 100 lines long and handles name entry prompts, student status checking, program selection dropdown options, leaderboard persistence, global/local leaderboard formatting and color output, and the restart input loop. It violates the Single Responsibility Principle (SRP) and should be split into smaller, focused helper methods.

### 2. Long Method
- **Location**: `Game.cpp:105` (`Game::move()`)
- **Category**: Bloaters
- **Severity**: HIGH
- **Confidence**: C4 (Certain)
- **Description**: The method is 54 lines long and handles movement coordinate updates, grid boundary checks, self-collision verification, apple eating triggers, score tracking, bomb generation triggers, bomb collision penalties (reducing score and shrinking body), and rendering beep sounds.

### 3. Divergent Change
- **Location**: `Game.h:17` (`Game` class)
- **Category**: Change Preventers
- **Severity**: HIGH
- **Confidence**: C3 (High)
- **Description**: The `Game` class has multiple reasons to change. It manages the core game state (snake position, score), handles terminal rendering and colors, processes user keystroke input, and performs leaderboard file I/O operations. Modifying terminal drawing rules or leaderboard formats requires changes to this same class.

### 4. Feature Envy
- **Location**: `Game.cpp:246` (inside `Game::gameOver()`)
- **Category**: Couplers
- **Severity**: MEDIUM
- **Confidence**: C3 (High)
- **Description**: The lambda `showBoard` inside `Game::gameOver()` retrieves leaderboard entries and formats their rankings, medal icons, and point displays. This formatting logic is envious of `Leaderboard`'s data and should reside within the `Leaderboard` class itself.

### 5. Switch Statements
- **Location**: `Game.cpp:61` (`Game::processInput()`)
- **Category**: Object-Orientation Abusers
- **Severity**: MEDIUM
- **Confidence**: C3 (High)
- **Description**: Nested switch blocks handle escape sequences, arrow keys, and keyboard letters ('w', 'a', 's', 'd'). This structure is hard to maintain and can be simplified using polymorphism or key-to-direction maps.

### 6. Switch Statements
- **Location**: `Game.cpp:218` (inside `Game::gameOver()`)
- **Category**: Object-Orientation Abusers
- **Severity**: LOW
- **Confidence**: C3 (High)
- **Description**: A switch block maps choices 1-5 to student program strings. This represents a type-code smell that can be refactored using an array lookup or enum.

### 7. Primitive Obsession
- **Location**: `Game.h:51-54` (`headEmoji`, `bodyEmoji`, `appleEmoji`, `bombEmoji`)
- **Category**: Bloaters
- **Severity**: LOW
- **Confidence**: C3 (High)
- **Description**: Emojis are represented as raw `std::string` primitives. This scatters emoji validation across the code (e.g. checking for custom emojis) rather than encapsulating them in a dedicated `Emoji` wrapper or theme struct.
