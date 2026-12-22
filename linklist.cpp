#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <chrono>
using namespace std;

const string DATA_FILE = "all_matches.csv";

// Player: one batter's career totals (the name is the key)
struct Player {
    string name;
    int innings = 0;
    int runs = 0;
    int balls = 0;
    int outs = 0;

    double average() const {
        if (outs == 0) return runs;
        return (double)runs / outs;
    }

    double strikeRate() const {
        if (balls == 0) return 0;
        return runs * 100.0 / balls;
    }
};

// printPlayer: shows one player's stats on a single line
void printPlayer(const Player& p) {
    cout << "  " << left << setw(24) << p.name
         << " Inn: " << setw(5) << p.innings
         << " Runs: " << setw(6) << p.runs
         << " Avg: " << fixed << setprecision(2) << setw(7) << p.average()
         << " SR: " << p.strikeRate() << "\n";
}

// Node: one player plus a link to the next node
struct Node {
    Player data;
    Node* next = nullptr;
};

// SortNode: temporary node used only for sorting (points to a player)
struct SortNode {
    Player* p;
    SortNode* next = nullptr;
};

// PlayerList: a singly linked list of players (new players go at the front)
class PlayerList {
    Node* head;
    int size;

    // merge: joins two lists that are already sorted by runs
    SortNode* merge(SortNode* a, SortNode* b) {
        SortNode start;
        SortNode* tail = &start;
        while (a != nullptr && b != nullptr) {
            if (a->p->runs >= b->p->runs) { tail->next = a; a = a->next; }
            else { tail->next = b; b = b->next; }
            tail = tail->next;
        }
        if (a != nullptr) tail->next = a;
        else tail->next = b;
        return start.next;
    }
