#include "Game.h"
#include "Utils.h"
#include <iostream>
#include <chrono>
#include <cctype>
#include <algorithm>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

static void sleep_ms(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

Game::Game(int w, int h, int delay) :
    WIDTH(w), HEIGHT(h), DELAY_MS(delay),
    dir(RIGHT), dir2(RIGHT), running(false), paused(false), game_over(false),
    score(0), score2(0), lastBombScore(0), lastBombScore2(0), bombActive(false),
    p1_lost(false), p2_lost(false),
    rng(std::chrono::steady_clock::now().time_since_epoch().count()),
    wx(1, w-2), hy(1, h-2),
    leaderboard("leaderboard.json")
{
    headEmoji = "🐍";
    bodyEmoji = "🟢";
    appleEmoji = "🍎";
    bombEmoji = "💣";
}

void Game::init() {
    body.clear();
    body.push_back({WIDTH/2, HEIGHT/3});
    body.push_back({WIDTH/2 - 1, HEIGHT/3});
    body.push_back({WIDTH/2 - 2, HEIGHT/3});
    dir = RIGHT;
    score = 0;
    lastBombScore = 0;

    body2.clear();
    body2.push_back({WIDTH/2, 2 * HEIGHT/3});
    body2.push_back({WIDTH/2 - 1, 2 * HEIGHT/3});
    body2.push_back({WIDTH/2 - 2, 2 * HEIGHT/3});
    dir2 = RIGHT;
    score2 = 0;
    lastBombScore2 = 0;

    p1_lost = false;
    p2_lost = false;

    bombActive = false;
    game_over = false;
    paused = false;
    generateApple();
}

void Game::generateApple() {
    do {
        apple = { wx(rng), hy(rng) };
    } while (isOnSnake(apple) || (bombActive && apple == bomb));
}

void Game::generateBomb() {
    do {
        bomb = { wx(rng), hy(rng) };
    } while (isOnSnake(bomb) || bomb == apple);
    bombActive = true;
}

bool Game::isOnSnake(const Point& p) const {
    for (auto &s : body) if (s == p) return true;
    for (auto &s : body2) if (s == p) return true;
    return false;
}

void Game::processInput() {
    if (!kbhit()) return;
    int c = getch_nonblock();
    if (c == -1) return;

    if (c == 27) {
        int c1 = getch_nonblock();
        int c2 = getch_nonblock();
        if (c1 == '[') {
            switch (c2) {
                case 'A': if (dir != DOWN) dir = UP; break;
                case 'B': if (dir != UP) dir = DOWN; break;
                case 'C': if (dir != LEFT) dir = RIGHT; break;
                case 'D': if (dir != RIGHT) dir = LEFT; break;
            }
        }
        return;
    }

#ifdef _WIN32
    if (c == 0 || c == 224) {
        int c2 = _getch();
        switch (c2) {
            case 72: if (dir != DOWN) dir = UP; break;
            case 80: if (dir != UP) dir = DOWN; break;
            case 75: if (dir != RIGHT) dir = LEFT; break;
            case 77: if (dir != LEFT) dir = RIGHT; break;
        }
        return;
    }
#endif

    char ch = std::tolower((char)c);
    switch (ch) {
        case 'w': if (dir2 != DOWN) dir2 = UP; break;
        case 's': if (dir2 != UP) dir2 = DOWN; break;
        case 'a': if (dir2 != RIGHT) dir2 = LEFT; break;
        case 'd': if (dir2 != LEFT) dir2 = RIGHT; break;
        case 'p': paused = !paused; break;
        case 'q': running = false; break;
        default: break;
    }
}

void Game::move() {
    if (game_over || paused) return;

    Point head1 = body.front();
    Point newHead1 = head1;
    switch (dir) {
        case UP: newHead1.y--; break;
        case DOWN: newHead1.y++; break;
        case LEFT: newHead1.x--; break;
        case RIGHT: newHead1.x++; break;
    }

    Point head2 = body2.front();
    Point newHead2 = head2;
    switch (dir2) {
        case UP: newHead2.y--; break;
        case DOWN: newHead2.y++; break;
        case LEFT: newHead2.x--; break;
        case RIGHT: newHead2.x++; break;
    }

    // Check collision for Player 1
    if (newHead1.x <= 0 || newHead1.x >= WIDTH-1 || newHead1.y <= 0 || newHead1.y >= HEIGHT-1) {
        p1_lost = true;
    }
    for (const auto &seg : body) {
        if (seg == newHead1) {
            p1_lost = true;
        }
    }
    for (const auto &seg : body2) {
        if (seg == newHead1) {
            p1_lost = true;
        }
    }

    // Check collision for Player 2
    if (newHead2.x <= 0 || newHead2.x >= WIDTH-1 || newHead2.y <= 0 || newHead2.y >= HEIGHT-1) {
        p2_lost = true;
    }
    for (const auto &seg : body2) {
        if (seg == newHead2) {
            p2_lost = true;
        }
    }
    for (const auto &seg : body) {
        if (seg == newHead2) {
            p2_lost = true;
        }
    }

    // Check head-on collision
    if (newHead1 == newHead2) {
        p1_lost = true;
        p2_lost = true;
    }

    if (p1_lost || p2_lost) {
        game_over = true;
        return;
    }

    // Capture initial state for eating/bombs
    bool p1_eat = (newHead1 == apple);
    bool p2_eat = (newHead2 == apple);
    bool p1_bomb = (bombActive && newHead1 == bomb);
    bool p2_bomb = (bombActive && newHead2 == bomb);

    // Move Player 1
    body.push_front(newHead1);
    if (p1_eat) {
        score += 10;
        std::cout << "\a" << std::flush;
        if (score - lastBombScore >= 20) {
            generateBomb();
            lastBombScore = score;
        }
        generateApple();
    } else if (p1_bomb) {
        score -= 10;
        if (score < 0) {
            p1_lost = true;
            game_over = true;
            return;
        }
        int segmentsToRemove = std::min(2, (int)body.size() - 1);
        for (int i = 0; i < segmentsToRemove; ++i) {
            if (body.size() > 1) body.pop_back();
        }
        bombActive = false;
        std::cout << "\a" << std::flush;
        sleep_ms(100);
        std::cout << "\a" << std::flush;
    } else {
        body.pop_back();
    }

    // Move Player 2
    body2.push_front(newHead2);
    if (p2_eat) {
        score2 += 10;
        std::cout << "\a" << std::flush;
        if (score2 - lastBombScore2 >= 20) {
            generateBomb();
            lastBombScore2 = score2;
        }
        generateApple();
    } else if (p2_bomb) {
        score2 -= 10;
        if (score2 < 0) {
            p2_lost = true;
            game_over = true;
            return;
        }
        int segmentsToRemove = std::min(2, (int)body2.size() - 1);
        for (int i = 0; i < segmentsToRemove; ++i) {
            if (body2.size() > 1) body2.pop_back();
        }
        bombActive = false;
        std::cout << "\a" << std::flush;
        sleep_ms(100);
        std::cout << "\a" << std::flush;
    } else {
        body2.pop_back();
    }
}

void Game::draw() {
    setCursorPosition(0,0);
    std::cout << "\n  " << headEmoji << " TERMINAL SNAKE  " << headEmoji << "\n";
    std::cout << "  Score P1: " << score << "  |  Score P2: " << score2 << (paused ? "  [PAUSED]" : "") << "    \n\n";

    for (int y=0;y<HEIGHT;y++) {
        std::cout << "  ";
        for (int x=0;x<WIDTH;x++) {
            Point p{x,y};
            if (x==0 || x==WIDTH-1 || y==0 || y==HEIGHT-1) {
                std::cout << "⬛";
            } else if (p == body.front()) {
                std::cout << headEmoji;
            } else if (p == body2.front()) {
                std::cout << headEmoji;
            } else if (isOnSnake(p)) {
                std::cout << bodyEmoji;
            } else if (p == apple) {
                std::cout << appleEmoji;
            } else if (bombActive && p == bomb) {
                std::cout << bombEmoji;
            } else {
                std::cout << "　";
            }
        }
        std::cout << "\n";
    }

    std::cout << "\n  Controls: P1 = Arrows, P2 = WASD | P=Pause | Q=Quit\n";
    std::cout << "  💣 Bomb appears every 20 points! Avoid it!\n\n";
}

void Game::gameOver() {
    disableRawMode();
    showCursor();

    clearScreen();
    std::cout << "\n\n  💀 GAME OVER! 💀\n";
    if (p1_lost && p2_lost) {
        std::cout << "  Both players lost!\n";
    } else if (p1_lost) {
        std::cout << "  Player 1 lost!\n";
    } else if (p2_lost) {
        std::cout << "  Player 2 lost!\n";
    }
    std::cout << "  Final Scores - P1: " << score << " | P2: " << score2 << "\n\n";

    std::string name = promptLine("  Enter your name: ");
    if (name.empty()) name = "Anonymous";

    std::cout << "\n  Are you a DAIICT student? (y/n): ";
    std::string choice;
    std::getline(std::cin, choice);
    bool isDAIICT = (!choice.empty() && (choice[0] == 'y' || choice[0] == 'Y'));

    std::string program;
    if (isDAIICT) {
        std::cout << "\n  Select your program:\n";
        std::cout << "   1) BTECH\n   2) MTECH\n   3) MSC (IT)\n   4) MDES\n   5) MSC (DATA SCIENCE)\n";
        std::cout << "   Enter choice (1-5): ";

        int progChoice = 0;
        if (!(std::cin >> progChoice)) {
            std::cin.clear(); progChoice = 1;
        }
        std::string temp; std::getline(std::cin, temp);
        switch (progChoice) {
            case 1: program = "BTECH"; break;
            case 2: program = "MTECH"; break;
            case 3: program = "MSCIT"; break;
            case 4: program = "MDES"; break;
            case 5: program = "MSC DS"; break;
            default: program = "BTECH";
        }
        name = "DAIICT-" + program + "-" + name;
    }

    int final_score = std::max(score, score2);
    Leaderboard overall("leaderboard_overall.json");
    overall.add(name, final_score);
    if (isDAIICT) {
        Leaderboard daiict("leaderboard_daiict.json");
        daiict.add(name, final_score);
    }

    // 🏆 STUNNING LEADERBOARD DISPLAY
    auto color = [](std::string t, std::string c){ return "\033[" + c + "m" + t + "\033[0m"; };
    auto line = [](int w){ std::cout << "  "; for(int i=0;i<w;i++) std::cout << "═"; std::cout<<"\n"; };

    clearScreen();
    std::cout << "\n";
    std::cout << color("╔═══════════════════════════════════════════════════════╗\n", "38;5;214");
    std::cout << color("║              🐍  TERMINAL SNAKE LEADERBOARD  🐍       ║\n", "1;93");
    std::cout << color("╚═══════════════════════════════════════════════════════╝\n\n", "38;5;214");

    auto showBoard = [&](std::string title, auto &list) {
        std::cout << color("   " + title + "\n", "1;96");
        std::cout << color("   ────────────────────────────────────────────────\n", "36");
        int rank = 1;
        for (auto &e : list) {
            std::string medal = rank==1?"🥇":rank==2?"🥈":rank==3?"🥉":" *";
            std::string clr = rank==1?"1;93":rank==2?"1;37":rank==3?"38;5;208":"0;36";
            std::cout << "   " << medal << "  "
                      << std::left << std::setw(25) << e.name
                      << " |  " << color(std::to_string(e.score)+" pts", clr) << "\n";
            rank++;
        }
        std::cout << "\n";
    };

    auto topO = overall.top(10);
    showBoard("🌍  GLOBAL LEADERBOARD  🌍", topO);

    Leaderboard daiict("leaderboard_daiict.json");
    auto topD = daiict.top(10);
    if (!topD.empty()) showBoard("🎓  DAIICT LEADERBOARD  🎓", topD);

    std::cout << color("   💡 Beat the Top 3 and earn your medal!\n\n", "1;92");

    std::cout << "  Play again? (y/n): ";
    std::string restart;
    std::getline(std::cin, restart);

    if (!restart.empty() && (restart[0]=='y'||restart[0]=='Y')) {
        std::cout << "\n  Restarting...\n";
        sleep_ms(1000);
        clearScreen();
        enableRawMode(); hideCursor();
        init(); running = true; game_over = false;
        while (running && !game_over) {
            processInput();
            if (!paused) move();
            draw();
            sleep_ms(DELAY_MS);
        }
        disableRawMode(); showCursor(); gameOver();
    } else {
        std::cout << "\n  Thanks for playing! 👋\n";
        sleep_ms(1500);
    }
}

void Game::run() {
    clearScreen();
    std::cout << "Choose head emoji:\n 1) 🐍 Snake \n 2) 🐇 Rabbit \n 3) 🐀 Mouse \n 4) 🐭 Rat \n 5) Custom\n";
    std::cout << "Enter choice: ";
    int c = 0;
    if (!(std::cin >> c)) { c=1; std::cin.clear(); }
    std::string trash; std::getline(std::cin, trash);
    switch(c){case 1:headEmoji="🐍";break;case 2:headEmoji="🐇";break;
        case 3:headEmoji="🐀";break;case 4:headEmoji="🐭";break;
        case 5:{std::string e=promptLine("Enter emoji: ");if(!e.empty())headEmoji=e;}break;default:headEmoji="🐍";}

    std::string b=promptLine("Body emoji (default 🟢): ");if(!b.empty())bodyEmoji=b;
    std::string a=promptLine("Apple emoji (default 🍎): ");if(!a.empty())appleEmoji=a;
    std::cout << "\nDifficulty: 1) Easy 2) Normal 3) Hard: "; int d=2;
    if(!(std::cin>>d)){d=2;std::cin.clear();} std::getline(std::cin,trash);
    if(d==1)DELAY_MS*=2;else if(d==3)DELAY_MS=std::max(30,DELAY_MS/2);

    enableRawMode(); hideCursor(); init(); running=true; clearScreen(); draw();
    while(running && !game_over){ processInput(); if(!paused) move(); draw();
        sleep_ms(DELAY_MS); }
    disableRawMode(); showCursor(); gameOver();
}
