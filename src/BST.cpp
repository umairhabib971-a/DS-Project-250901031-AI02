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

// Node: one player, with smaller names on the left and bigger names on the right
struct Node {
    Player data;
    Node* left = nullptr;
    Node* right = nullptr;
};

// RankNode: node of a temporary tree ordered by runs or average
struct RankNode {
    double key;
    Player* p;
    RankNode* left = nullptr;
    RankNode* right = nullptr;
};

// PlayerBST: a binary search tree of players ordered by name
class PlayerBST {
    Node* root;
    int size;

    // destroy: deletes every node (children first, then the node)
    void destroy(Node* node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    // removeNode: deletes a name from the tree (no child, one child or two children)
    Node* removeNode(Node* node, const string& name, bool& removed) {
        if (node == nullptr) return nullptr;

        if (name < node->data.name) {
            node->left = removeNode(node->left, name, removed);
        } else if (name > node->data.name) {
            node->right = removeNode(node->right, name, removed);
        } else {
            removed = true;
            if (node->left == nullptr) {
                Node* child = node->right;
                delete node;
                return child;
            }
            if (node->right == nullptr) {
                Node* child = node->left;
                delete node;
                return child;
            }
            // two children: copy the smallest name from the right side, then delete it there
            Node* next = node->right;
            while (next->left != nullptr) next = next->left;
            node->data = next->data;
            bool unused = false;
            node->right = removeNode(node->right, next->data.name, unused);
        }
        return node;
    }

    // rankInsert: adds a player to the temporary rank tree (equal keys go right)
    void rankInsert(RankNode*& rank, double key, Player* p) {
        RankNode* node = new RankNode;
        node->key = key;
        node->p = p;
        if (rank == nullptr) { rank = node; return; }

        RankNode* cur = rank;
        while (true) {
            if (key < cur->key) {
                if (cur->left == nullptr) { cur->left = node; return; }
                cur = cur->left;
            } else {
                if (cur->right == nullptr) { cur->right = node; return; }
                cur = cur->right;
            }
        }
    }

    // buildRank: walks the main tree and adds every player to the rank tree
    void buildRank(Node* node, RankNode*& rank, bool byRuns) {
        if (node == nullptr) return;
        buildRank(node->left, rank, byRuns);
        if (byRuns) rankInsert(rank, node->data.runs, &node->data);
        else rankInsert(rank, node->data.average(), &node->data);
        buildRank(node->right, rank, byRuns);
    }
     // printTop: reverse in-order (right, node, left) prints the highest runs first
    void printTop(RankNode* r, int topN, int& printed) {
        if (r == nullptr || printed >= topN) return;
        printTop(r->right, topN, printed);
        if (printed < topN) {
            cout << setw(4) << right << printed + 1 << ".";
            printPlayer(*r->p);
            printed++;
        }
        printTop(r->left, topN, printed);
    }

    // rangeSearch: visits only the parts of the rank tree that can be in [low, high]
    void rangeSearch(RankNode* r, double low, double high, int minInnings, int maxShow, int& found) {
        if (r == nullptr) return;
        if (low < r->key) rangeSearch(r->left, low, high, minInnings, maxShow, found);
        if (r->key >= low && r->key <= high && r->p->innings >= minInnings) {
            if (found < maxShow) printPlayer(*r->p);
            found++;
        }
        if (r->key <= high) rangeSearch(r->right, low, high, minInnings, maxShow, found);
    }

    // freeRank: deletes the temporary rank tree
    void freeRank(RankNode* r) {
        if (r == nullptr) return;
        freeRank(r->left);
        freeRank(r->right);
        delete r;
    }

    // printMatches: in-order walk printing names that contain the text
    void printMatches(Node* node, const string& text, int& shown) {
        if (node == nullptr || shown >= 15) return;
        printMatches(node->left, text, shown);
        if (shown < 15 && node->data.name.find(text) != string::npos) {
            cout << "  " << node->data.name << "\n";
            shown++;
        }
        printMatches(node->right, text, shown);
    }

public:
    PlayerBST() {
        root = nullptr;
        size = 0;
    }

    ~PlayerBST() { destroy(root); }

    int count() { return size; }

    // clear: deletes the whole tree
    void clear() {
        destroy(root);
        root = nullptr;
        size = 0;
    }

    // find: goes left for smaller names and right for bigger names
    Player* find(const string& name) {
        Node* cur = root;
        while (cur != nullptr) {
            if (name == cur->data.name) return &cur->data;
            if (name < cur->data.name) cur = cur->left;
            else cur = cur->right;
        }
        return nullptr;
    }


