#include "Game.h"
#include "Utils.h"
#include <iostream>
#include <chrono>
#include <thread>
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
    running(false), paused(false), game_over(false),
    bombActive(false),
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
    snakes.clear();
    
    // Player 1
    PlayerSnake p1;
    p1.body.push_back({WIDTH/2, HEIGHT/3});
    p1.body.push_back({WIDTH/2 - 1, HEIGHT/3});
    p1.body.push_back({WIDTH/2 - 2, HEIGHT/3});
    p1.dir = RIGHT;
    p1.score = 0;
    p1.lastBombScore = 0;
    p1.lost = false;
    snakes.push_back(p1);

    // Player 2
    PlayerSnake p2;
    p2.body.push_back({WIDTH/2, 2 * HEIGHT/3});
    p2.body.push_back({WIDTH/2 - 1, 2 * HEIGHT/3});
    p2.body.push_back({WIDTH/2 - 2, 2 * HEIGHT/3});
    p2.dir = RIGHT;
    p2.score = 0;
    p2.lastBombScore = 0;
    p2.lost = false;
    snakes.push_back(p2);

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
    for (const auto &snake : snakes) {
        for (const auto &s : snake.body) {
            if (s == p) return true;
        }
    }
    return false;
}

void Game::processInput() {
    if (!kbhit()) return;
    int c = getch_nonblock();
    if (c == -1) return;

    if (snakes.empty()) return;

    if (c == 27) {
        int c1 = getch_nonblock();
        int c2 = getch_nonblock();
        if (c1 == '[') {
            switch (c2) {
                case 'A': if (snakes[0].dir != DOWN) snakes[0].dir = UP; break;
                case 'B': if (snakes[0].dir != UP) snakes[0].dir = DOWN; break;
                case 'C': if (snakes[0].dir != LEFT) snakes[0].dir = RIGHT; break;
                case 'D': if (snakes[0].dir != RIGHT) snakes[0].dir = LEFT; break;
            }
        }
        return;
    }

#ifdef _WIN32
    if (c == 0 || c == 224) {
        int c2 = _getch();
        switch (c2) {
            case 72: if (snakes[0].dir != DOWN) snakes[0].dir = UP; break;
            case 80: if (snakes[0].dir != UP) snakes[0].dir = DOWN; break;
            case 75: if (snakes[0].dir != RIGHT) snakes[0].dir = LEFT; break;
            case 77: if (snakes[0].dir != LEFT) snakes[0].dir = RIGHT; break;
        }
        return;
    }
#endif

    char ch = std::tolower((char)c);
    switch (ch) {
        case 'w':
            if (snakes.size() > 1) {
                if (snakes[1].dir != DOWN) snakes[1].dir = UP;
            } else {
                if (snakes[0].dir != DOWN) snakes[0].dir = UP;
            }
            break;
        case 's':
            if (snakes.size() > 1) {
                if (snakes[1].dir != UP) snakes[1].dir = DOWN;
            } else {
                if (snakes[0].dir != UP) snakes[0].dir = DOWN;
            }
            break;
        case 'a':
            if (snakes.size() > 1) {
                if (snakes[1].dir != RIGHT) snakes[1].dir = LEFT;
            } else {
                if (snakes[0].dir != RIGHT) snakes[0].dir = LEFT;
            }
            break;
        case 'd':
            if (snakes.size() > 1) {
                if (snakes[1].dir != LEFT) snakes[1].dir = RIGHT;
            } else {
                if (snakes[0].dir != LEFT) snakes[0].dir = RIGHT;
            }
            break;
        case 'p': paused = !paused; break;
        case 'q': running = false; break;
        default: break;
    }
}

void Game::move() {
    if (game_over || paused) return;

    std::vector<Point> newHeads(snakes.size());
    for (size_t i = 0; i < snakes.size(); ++i) {
        Point head = snakes[i].body.front();
        Point newHead = head;
        switch (snakes[i].dir) {
            case UP: newHead.y--; break;
            case DOWN: newHead.y++; break;
            case LEFT: newHead.x--; break;
            case RIGHT: newHead.x++; break;
        }
        newHeads[i] = newHead;
    }

    // Collision checks
    for (size_t i = 0; i < snakes.size(); ++i) {
        auto& s = snakes[i];
        Point nh = newHeads[i];

        // Wall collision
        if (nh.x <= 0 || nh.x >= WIDTH-1 || nh.y <= 0 || nh.y >= HEIGHT-1) {
            s.lost = true;
        }

        // Collision with other snakes or self
        for (size_t j = 0; j < snakes.size(); ++j) {
            for (const auto &seg : snakes[j].body) {
                if (seg == nh) {
                    s.lost = true;
                }
            }
        }

        // Head-on collision with other snakes
        for (size_t j = 0; j < snakes.size(); ++j) {
            if (i != j && nh == newHeads[j]) {
                s.lost = true;
            }
        }
    }

    // Check if anyone lost
    bool any_lost = false;
    for (const auto& s : snakes) {
        if (s.lost) {
            any_lost = true;
        }
    }

    if (any_lost) {
        game_over = true;
        return;
    }

    // Capture initial state for eating/bombs
    std::vector<bool> eats(snakes.size(), false);
    std::vector<bool> bombs(snakes.size(), false);
    for (size_t i = 0; i < snakes.size(); ++i) {
        eats[i] = (newHeads[i] == apple);
        bombs[i] = (bombActive && newHeads[i] == bomb);
    }

    // Move snakes
    for (size_t i = 0; i < snakes.size(); ++i) {
        auto& s = snakes[i];
        Point nh = newHeads[i];
        s.body.push_front(nh);

        if (eats[i]) {
            s.score += 10;
            std::cout << "\a" << std::flush;

            if (s.score - s.lastBombScore >= 20) {
                generateBomb();
                s.lastBombScore = s.score;
            }
            generateApple();
        } 
        else if (bombs[i]) {
            s.score -= 10;
            if (s.score < 0) {
                s.lost = true;
                game_over = true;
                return;
            }
            int segmentsToRemove = std::min(2, (int)s.body.size() - 1);
            for (int j = 0; j < segmentsToRemove; ++j) {
                if (s.body.size() > 1) s.body.pop_back();
            }
            bombActive = false;
            std::cout << "\a" << std::flush;
            sleep_ms(100);
            std::cout << "\a" << std::flush;
        }
        else {
            s.body.pop_back();
        }
    }
}

void Game::draw() {
    setCursorPosition(0,0);
    std::cout << "\n  " << headEmoji << " TERMINAL SNAKE  " << headEmoji << "\n";
    std::cout << "  ";
    for (size_t i = 0; i < snakes.size(); ++i) {
        if (snakes.size() > 1) {
            std::cout << "Score P" << (i+1) << ": " << snakes[i].score << "  ";
        } else {
            std::cout << "Score: " << snakes[i].score << "  ";
        }
        if (i < snakes.size() - 1) std::cout << "|  ";
    }
    std::cout << (paused ? "  [PAUSED]" : "") << "    \n\n";

    for (int y=0;y<HEIGHT;y++) {
        std::cout << "  ";
        for (int x=0;x<WIDTH;x++) {
            Point p{x,y};
            if (x==0 || x==WIDTH-1 || y==0 || y==HEIGHT-1) {
                std::cout << "⬛";
            } else {
                bool isHead = false;
                for (const auto& s : snakes) {
                    if (!s.body.empty() && p == s.body.front()) {
                        isHead = true;
                        break;
                    }
                }
                if (isHead) {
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
        }
        std::cout << "\n";
    }

    if (snakes.size() > 1) {
        std::cout << "\n  Controls: P1 = Arrows, P2 = WASD | P=Pause | Q=Quit\n";
    } else {
        std::cout << "\n  Controls: W/A/S/D or Arrows | P=Pause | Q=Quit\n";
    }
    std::cout << "  💣 Bomb appears every 20 points! Avoid it!\n\n";
}

void Game::gameOver() {
    disableRawMode();
    showCursor();

    clearScreen();
    std::cout << "\n\n  💀 GAME OVER! 💀\n";
    if (snakes.size() > 1) {
        if (snakes[0].lost && snakes[1].lost) {
            std::cout << "  Both players lost!\n";
        } else if (snakes[0].lost) {
            std::cout << "  Player 1 lost!\n";
        } else if (snakes[1].lost) {
            std::cout << "  Player 2 lost!\n";
        }
        std::cout << "  Final Scores - P1: " << snakes[0].score << " | P2: " << snakes[1].score << "\n\n";
    } else {
        if (!snakes.empty()) {
            std::cout << "  Final Score: " << snakes[0].score << "\n\n";
        }
    }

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

    int final_score = 0;
    if (!snakes.empty()) {
        final_score = snakes[0].score;
        if (snakes.size() > 1) {
            final_score = std::max(snakes[0].score, snakes[1].score);
        }
    }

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
