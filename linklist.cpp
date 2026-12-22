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
    // mergeSort: splits the list in the middle, sorts both halves, merges them
    SortNode* mergeSort(SortNode* first) {
        if (first == nullptr || first->next == nullptr) return first;

        SortNode* slow = first;
        SortNode* fast = first->next;
        while (fast != nullptr && fast->next != nullptr) {
            slow = slow->next;
            fast = fast->next->next;
        }
        SortNode* second = slow->next;
        slow->next = nullptr;

        return merge(mergeSort(first), mergeSort(second));
    }

public:
    PlayerList() {
        head = nullptr;
        size = 0;
    }

    ~PlayerList() { clear(); }

    int count() { return size; }

    // clear: deletes every node
    void clear() {
        while (head != nullptr) {
            Node* old = head;
            head = head->next;
            delete old;
        }
        size = 0;
    }

    // find: walks the list from the head until the name matches
    Player* find(const string& name) {
        for (Node* cur = head; cur != nullptr; cur = cur->next)
            if (cur->data.name == name) return &cur->data;
        return nullptr;
    }

    // insert: adds a new player at the front of the list
    Player* insert(const string& name) {
        Node* node = new Node;
        node->data.name = name;
        node->next = head;
        head = node;
        size++;
        return &node->data;
    }

    // remove: unlinks a player's node and deletes it
    bool remove(const string& name) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur != nullptr && cur->data.name != name) {
            prev = cur;
            cur = cur->next;
        }
        if (cur == nullptr) return false;

        if (prev == nullptr) head = cur->next;
        else prev->next = cur->next;
        delete cur;
        size--;
        return true;
    }

    // listTopByRuns: sorts a temporary list by runs and prints the top N
    void listTopByRuns(int topN) {
        SortNode* temp = nullptr;
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            SortNode* s = new SortNode;
            s->p = &cur->data;
            s->next = temp;
            temp = s;
        }
        temp = mergeSort(temp);

        int rank = 0;
        while (temp != nullptr) {
            if (rank < topN) {
                cout << setw(4) << right << rank + 1 << ".";
                printPlayer(*temp->p);
            }
            rank++;
            SortNode* old = temp;
            temp = temp->next;
            delete old;
        }
    }

    // rangeByAverage: checks every node and prints players inside the range
    int rangeByAverage(double low, double high, int minInnings, int maxShow) {
        int found = 0;
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            Player& p = cur->data;
            if (p.average() >= low && p.average() <= high && p.innings >= minInnings) {
                if (found < maxShow) printPlayer(p);
                found++;
            }
        }
        return found;
    }
