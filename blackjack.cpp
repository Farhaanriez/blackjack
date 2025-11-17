#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
  #include <windows.h>
#else
  #include <unistd.h>
#endif

using namespace std;

#define RESET   "\033[0m"
#define RED     "\033[31m"
#define BLACK   "\033[30m"
#define CYAN    "\033[36m"
#define MAGENTA "\033[35m"
#define YELLOW  "\033[33m"
#define GREEN   "\033[32m"
#define BOLD    "\033[1m"

struct Card {
    string rank;
    string suit;
    int    value;
};

class Deck {
private:
    vector<Card> cards;
    mt19937      rng;

public:
    Deck() {
        rng.seed(random_device{}());
        reset();
    }

    void reset() {
        cards.clear();

        const vector<string> suits = {"♠", "♥", "♦", "♣"};
        const vector<string> ranks = {"2","3","4","5","6","7","8","9","10","J","Q","K","A"};

        for (const auto& s : suits) {
            for (size_t i = 0; i < ranks.size(); ++i) {
                int val = (i < 9) ? static_cast<int>(i) + 2 : 10;
                if (ranks[i] == "A") val = 11;
                cards.push_back({ranks[i], s, val});
            }
        }
        shuffle(cards.begin(), cards.end(), rng);
    }

    Card draw() {
        if (cards.empty()) reset();
        Card c = cards.back();
        cards.pop_back();
        return c;
    }
};

void slowPrint(const string& text, int ms = 30) {
    for (char c : text) {
        cout << c << flush;
        this_thread::sleep_for(chrono::milliseconds(ms));
    }
    cout << '\n';
}

int handValue(const vector<Card>& hand) {
    int value = 0;
    int aces  = 0;

    for (const auto& c : hand) {
        value += c.value;
        if (c.rank == "A") ++aces;
    }
    while (value > 21 && aces > 0) {
        value -= 10;
        --aces;
    }
    return value;
}

void printHand(const vector<Card>& hand) {
    // baris atas
    for (size_t i = 0; i < hand.size(); ++i) cout << "┌─────────┐ ";
    cout << '\n';
    // rank kiri
    for (const auto& c : hand) cout << "│" << setw(2) << left << c.rank << "       │ ";
    cout << '\n';
    // spasi
    for (size_t i = 0; i < hand.size(); ++i) cout << "│         │ ";
    cout << '\n';
    // suit tengah dengan warna
    for (const auto& c : hand) {
        string suitColor = (c.suit == "♥" || c.suit == "♦") ? RED : BLACK;
        cout << "│    " << suitColor << c.suit << RESET << "    │ ";
    }
    cout << '\n';
    // spasi
    for (size_t i = 0; i < hand.size(); ++i) cout << "│         │ ";
    cout << '\n';
    // rank kanan
    for (const auto& c : hand) cout << "│       " << setw(2) << right << c.rank << "│ ";
    cout << '\n';
    // baris bawah
    for (size_t i = 0; i < hand.size(); ++i) cout << "└─────────┘ ";
    cout << "\n\n";

    for (const auto& c : hand) {
        string suitColor = (c.suit == "♥" || c.suit == "♦") ? RED : BLACK;
        cout << c.rank << suitColor << c.suit << RESET << " (" << c.value << ")   ";
    }
    cout << "\nTotal: " << handValue(hand) << "\n" << RESET << endl;
}

map<string, int> leaderboard;

void loadLeaderboard() {
    ifstream file("leaderboard.txt");
    string name;
    int    score;
    while (file >> name >> score) {
        leaderboard[name] = score;
    }
}

void saveLeaderboard() {
    ofstream file("leaderboard.txt");
    for (const auto& p : leaderboard) {
        file << p.first << ' ' << p.second << '\n';
    }
}

void showLeaderboard() {
    cout << CYAN << BOLD << "\n=== LEADERBOARD ===" << RESET << '\n';
    cout << "+----------------+--------+\n";
    cout << "| Nama           | Wins   |\n";
    cout << "+----------------+--------+\n";
    for (const auto& p : leaderboard) {
        cout << "| " << setw(14) << left << p.first
             << " | " << setw(6)  << p.second << " |\n";
    }
    cout << "+----------------+--------+\n";
}

void playGameVsBot(const string& player1, const string& dealer = "Dealer") {
    int playerTokens = 100;

    while (playerTokens > 0) {
        cout << "\n=============================================\n";
        cout << "    NEW ROUND - You have " << playerTokens << " tokens.\n";
        cout << "=============================================\n\n";

        int bet;
        cout << "Enter your bet: ";
        cin  >> bet;
        while (bet <= 0 || bet > playerTokens) {
            cout << "Invalid bet. Please enter a bet between 1 and " << playerTokens << ": ";
            cin  >> bet;
        }

        Deck deck;
        vector<Card> hand1, hand2;

        hand1.push_back(deck.draw());
        hand1.push_back(deck.draw());
        hand2.push_back(deck.draw());
        hand2.push_back(deck.draw());

        slowPrint("\nKartu " + player1 + ":", 20);
        printHand(hand1);

        slowPrint("\nKartu " + dealer + ":", 20);
        printHand({hand2[0]});
        cout << "(Kartu kedua tersembunyi)\n";

        while (handValue(hand1) < 21) {
            cout << GREEN << player1 << ", Hit (h) atau Stand (s)? " << RESET;
            char choice;
            cin >> ws >> choice;

            if (choice == 'h') {
                hand1.push_back(deck.draw());
                printHand(hand1);
                if (handValue(hand1) > 21) {
                    cout << "\nBust! You lose " << bet << " tokens.\n";
                    playerTokens -= bet;
                    break;
                }
            } else {
                break;
            }
        }

        if (handValue(hand1) <= 21) {
            slowPrint("\nGiliran Dealer...", 40);
            while (handValue(hand2) < 17) {
                hand2.push_back(deck.draw());
            }

            cout << CYAN << "\n=== HASIL AKHIR ===" << RESET << '\n';
            cout << player1 << " (" << handValue(hand1) << ")\n";
            printHand(hand1);
            cout << dealer  << " (" << handValue(hand2) << ")\n";
            printHand(hand2);

            const int v1 = handValue(hand1);
            const int v2 = handValue(hand2);

            if (v1 > 21) {
                cout << "\nDealer wins. You lose " << bet << " tokens.\n";
                playerTokens -= bet;
            } else if (v2 > 21 || v1 > v2) {
                cout << "\nYou win " << bet << " tokens!\n";
                playerTokens += bet;
                leaderboard[player1]++;
            } else if (v1 < v2) {
                cout << "\nDealer wins. You lose " << bet << " tokens.\n";
                playerTokens -= bet;
            } else {
                cout << "\nIt's a push (tie). Your bet is returned.\n";
            }
        }

        if (playerTokens <= 0) {
            cout << "\nGame Over! You've run out of tokens. Thanks for playing!\n";
            break;
        }

        char again;
        cout << "\nMain lagi? (y/n): ";
        cin  >> again;
        if (again != 'y') break;
    }

    saveLeaderboard();
}

void playGameVsPlayer(const string& p1, const string& p2) {
    int tokens1 = 100;
    int tokens2 = 100;

    while (tokens1 > 0 && tokens2 > 0) {
        cout << "\n=============================================\n";
        cout << " NEW ROUND - " << p1 << " has " << tokens1 << " tokens, "
             << p2 << " has " << tokens2 << " tokens.\n";
        cout << "=============================================\n\n";

        int bet;
        cout << "Enter your bet (both players): ";
        cin  >> bet;
        while (bet <= 0 || bet > tokens1 || bet > tokens2) {
            cout << "Invalid bet. Enter a bet between 1 and min("
                 << tokens1 << "," << tokens2 << "): ";
            cin  >> bet;
        }

        Deck deck;
        vector<Card> hand1, hand2;

        hand1.push_back(deck.draw());
        hand1.push_back(deck.draw());
        hand2.push_back(deck.draw());
        hand2.push_back(deck.draw());

        bool roundOver = false;

        slowPrint("\nKartu " + p1 + ":", 20);
        printHand(hand1);
        while (handValue(hand1) < 21) {
            cout << GREEN << p1 << ", Hit (h) atau Stand (s)? " << RESET;
            char choice;
            cin >> ws >> choice;

            if (choice == 'h') {
                hand1.push_back(deck.draw());
                printHand(hand1);
                if (handValue(hand1) > 21) {
                    cout << "\nBust! " << p2 << " wins this round!\n";
                    tokens1 -= bet;
                    tokens2 += bet;
                    leaderboard[p2]++;
                    roundOver = true;
                    break;
                }
            } else {
                break;
            }
        }

        if (!roundOver) {
            slowPrint("\nKartu " + p2 + ":", 20);
            printHand(hand2);
            while (handValue(hand2) < 21) {
                cout << MAGENTA << p2 << ", Hit (h) atau Stand (s)? " << RESET;
                char choice;
                cin >> ws >> choice;

                if (choice == 'h') {
                    hand2.push_back(deck.draw());
                    printHand(hand2);
                    if (handValue(hand2) > 21) {
                        cout << "\nBust! " << p1 << " wins this round!\n";
                        tokens2 -= bet;
                        tokens1 += bet;
                        leaderboard[p1]++;
                        roundOver = true;
                        break;
                    }
                } else {
                    break;
                }
            }
        }

        if (!roundOver) {
            cout << CYAN << "\n=== HASIL AKHIR ===" << RESET << '\n';
            cout << p1 << " (" << handValue(hand1) << ")\n";
            printHand(hand1);
            cout << p2 << " (" << handValue(hand2) << ")\n";
            printHand(hand2);

            const int v1 = handValue(hand1);
            const int v2 = handValue(hand2);

            if (v1 > v2) {
                cout << p1 << " wins this round!\n";
                tokens1 += bet;
                tokens2 -= bet;
                leaderboard[p1]++;
            } else if (v2 > v1) {
                cout << p2 << " wins this round!\n";
                tokens2 += bet;
                tokens1 -= bet;
                leaderboard[p2]++;
            } else {
                cout << "It's a tie! No tokens exchanged.\n";
            }
        }

        if (tokens1 <= 0 || tokens2 <= 0) {
            cout << "\nGame Over! ";
            if (tokens1 <= 0) cout << p1 << " has run out of tokens. " << p2 << " wins overall!\n";
            if (tokens2 <= 0) cout << p2 << " has run out of tokens. " << p1 << " wins overall!\n";
            break;
        }

        char again;
        cout << "\nMain lagi? (y/n): ";
        cin  >> again;
        if (again != 'y') break;
    }

    saveLeaderboard();
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    loadLeaderboard();

    cout << BOLD << "=== GAME BLACKJACK ===" << RESET << '\n';

    int choice;
    while (true) {
        cout << "\n1. Player vs Bot\n"
                "2. Player vs Player\n"
                "3. Lihat Leaderboard\n"
                "4. Hapus Leaderboard\n"
                "5. Keluar\n";
        cout << "Pilih mode: ";
        cin  >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << RED << "Input tidak valid. Silakan coba lagi." << RESET << '\n';
            continue;
        }

        if (choice == 1) {
            string name;
            cout << "Masukkan nama Anda: ";
            cin  >> name;
            playGameVsBot(name, "Dealer");
        } else if (choice == 2) {
            string p1, p2;
            cout << "Masukkan nama Player 1: ";
            cin  >> p1;
            cout << "Masukkan nama Player 2: ";
            cin  >> p2;
            playGameVsPlayer(p1, p2);
        } else if (choice == 3) {
            showLeaderboard();
        } else if (choice == 4) {
            char confirm;
            cout << RED << "Anda yakin ingin menghapus semua histori? (y/n): " << RESET;
            cin  >> confirm;
            if (confirm == 'y') {
                leaderboard.clear();
                saveLeaderboard();
                cout << GREEN << "Leaderboard berhasil dihapus." << RESET << '\n';
            } else {
                cout << "Penghapusan dibatalkan.\n";
            }
        } else if (choice == 5) {
            cout << "Terima kasih telah bermain!\n";
            break;
        } else {
            cout << RED << "Pilihan tidak valid." << RESET << '\n';
        }
    }

    return 0;
}