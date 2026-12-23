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
    // insert: walks down like find and attaches the new node at the empty spot
    Player* insert(const string& name) {
        Node* node = new Node;
        node->data.name = name;
        size++;
        if (root == nullptr) {
            root = node;
            return &node->data;
        }

        Node* cur = root;
        while (true) {
            if (name < cur->data.name) {
                if (cur->left == nullptr) { cur->left = node; break; }
                cur = cur->left;
            } else {
                if (cur->right == nullptr) { cur->right = node; break; }
                cur = cur->right;
            }
        }
        return &node->data;
    }

    // remove: deletes a player from the tree
    bool remove(const string& name) {
        bool removed = false;
        root = removeNode(root, name, removed);
        if (removed) size--;
        return removed;
    }

    // listTopByRuns: builds a tree ordered by runs and prints the top N
    void listTopByRuns(int topN) {
        RankNode* rank = nullptr;
        buildRank(root, rank, true);
        int printed = 0;
        printTop(rank, topN, printed);
        freeRank(rank);
    }

    // rangeByAverage: builds a tree ordered by average and searches the range
    int rangeByAverage(double low, double high, int minInnings, int maxShow) {
        RankNode* rank = nullptr;
        buildRank(root, rank, false);
        int found = 0;
        rangeSearch(rank, low, high, minInnings, maxShow, found);
        freeRank(rank);
        return found;
    }

    // memoryMB: approximate memory used by the structure
    double memoryMB() { return size * sizeof(Node) / (1024.0 * 1024.0); }

    // printNamesContaining: prints names that contain the given text
    void printNamesContaining(const string& text) {
        int shown = 0;
        printMatches(root, text, shown);
        if (shown == 0) cout << "  (none)\n";
    }
};

PlayerBST store;

// addInnings: adds one innings to a player (creates the player if new)
void addInnings(const string& name, int runs, int balls, bool out) {
    Player* p = store.find(name);
    if (p == nullptr) p = store.insert(name);
    p->innings++;
    p->runs += runs;
    p->balls += balls;
    if (out) p->outs++;
}

// removeInnings: takes one innings away; deletes the player if none are left
bool removeInnings(const string& name, int runs, int balls, bool out) {
    Player* p = store.find(name);
    if (p == nullptr) return false;
    p->innings--;
    p->runs = max(0, p->runs - runs);
    p->balls = max(0, p->balls - balls);
    if (out && p->outs > 0) p->outs--;
    if (p->innings <= 0) store.remove(name);
    return true;
}

// splitCSV: breaks one CSV line into fields (handles "quoted, text")
int splitCSV(const string& line, string fields[], int maxFields) {
    int n = 0;
    string current;
    bool inQuotes = false;
    for (char c : line) {
        if (c == '"') inQuotes = !inQuotes;
        else if (c == ',' && !inQuotes) {
            if (n < maxFields) fields[n++] = current;
            current = "";
        }
        else if (c != '\r') current += c;
    }
    if (n < maxFields) fields[n++] = current;
    return n;
}

// Batter: runs and balls of one batter in the innings being read
struct Batter {
    string name;
    int runs = 0;
    int balls = 0;
    bool out = false;
};

// findBatter: finds a batter in the current innings, adding them if new
int findBatter(Batter batters[], int& count, const string& name) {
    for (int i = 0; i < count; i++)
        if (batters[i].name == name) return i;
    if (count == 30) return 29;
    batters[count] = Batter();
    batters[count].name = name;
    return count++;
}

// saveInnings: adds every batter of the finished innings to the data structure
void saveInnings(Batter batters[], int& count, int& total) {
    for (int i = 0; i < count; i++)
        addInnings(batters[i].name, batters[i].runs, batters[i].balls, batters[i].out);
    total += count;
    count = 0;
}

// column: finds the position of a column name in the header row
int column(string header[], int n, const string& name) {
    for (int i = 0; i < n; i++)
        if (header[i] == name) return i;
    return -1;
}

// loadData: reads all_matches.csv ball by ball and builds each player's totals
void loadData() {
    ifstream file(DATA_FILE);
    if (!file) {
        cout << "Could not open " << DATA_FILE << ". Put it in the same folder as the program.\n";
        return;
    }
    store.clear();

    string line, f[40];
    int cMatch = -1, cInnings = -1, cStriker = -1, cNonStriker = -1;
    int cRuns = -1, cWides = -1, cWicket = -1, cOut = -1;
    Batter batters[30];
    int count = 0, deliveries = 0, totalInnings = 0;
    string currentInnings = "";

    while (getline(file, line)) {
        int n = splitCSV(line, f, 40);

        if (f[0] == "match_id") {
            cMatch = column(f, n, "match_id");
            cInnings = column(f, n, "innings");
            cStriker = column(f, n, "striker");
            cNonStriker = column(f, n, "non_striker");
            cRuns = column(f, n, "runs_off_bat");
            cWides = column(f, n, "wides");
            cWicket = column(f, n, "wicket_type");
            cOut = column(f, n, "player_dismissed");
            continue;
        }
        if (cMatch == -1 || n <= cOut) continue;

        string inningsId = f[cMatch] + "-" + f[cInnings];
        if (inningsId != currentInnings) {
            saveInnings(batters, count, totalInnings);
            currentInnings = inningsId;
        }
        deliveries++;

        int s = findBatter(batters, count, f[cStriker]);
        findBatter(batters, count, f[cNonStriker]);
        batters[s].runs += atoi(f[cRuns].c_str());
        if (f[cWides] == "") batters[s].balls++;

        string wicket = f[cWicket];
        if (f[cOut] != "" && wicket != "retired hurt" && wicket != "retired not out")
            batters[findBatter(batters, count, f[cOut])].out = true;
    }
    saveInnings(batters, count, totalInnings);

    cout << "Loaded " << deliveries << " deliveries, " << totalInnings
         << " innings, " << store.count() << " players\n";
}

// readLine / readInt / readNumber: read what the user types
string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) exit(0);
    return s;
}

int readInt(const string& prompt) { return atoi(readLine(prompt).c_str()); }

double readNumber(const string& prompt) { return atof(readLine(prompt).c_str()); }

// searchPlayer: shows a player's stats, or suggests names if there is no exact match
void searchPlayer() {
    string name = readLine("Player name (e.g. V Kohli): ");
    Player* p = store.find(name);
    if (p != nullptr) {
        printPlayer(*p);
        return;
    }
    cout << "No exact match. Names containing \"" << name << "\":\n";
    store.printNamesContaining(name);
}

// randomNumber: simple random generator (same numbers on every run), returns 0 to max-1
unsigned long long seed = 12345;
int randomNumber(int max) {
    seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (int)((seed >> 33) % max);
}

// microsSince: time passed since 'start', in microseconds
double microsSince(chrono::high_resolution_clock::time_point start) {
    return chrono::duration<double, micro>(chrono::high_resolution_clock::now() - start).count();
}

// runBenchmark: for N = 10k, 25k, 50k, 100k builds a new structure, runs 10,000
// mixed operations on it and saves the average times to a CSV file
void runBenchmark() {
    int sizes[4] = {10000, 25000, 50000, 100000};
    ofstream csv("benchmark_bst.csv");
    csv << "structure,N,build_ms,search_us,insert_us,remove_us,range_us,top_us,memory_mb\n";

    cout << "Benchmark: 10,000 mixed operations at each size (generated players)\n";
    cout << left << setw(9) << "N" << setw(11) << "build_ms" << setw(11) << "search_us"
         << setw(11) << "insert_us" << setw(11) << "remove_us" << setw(11) << "range_us"
         << setw(11) << "top_us" << "memory_MB\n";

    for (int s = 0; s < 4; s++) {
        int n = sizes[s];
        seed = 12345;

        // shuffle the player ids so they are not inserted in sorted order
        int* ids = new int[n];
        for (int i = 0; i < n; i++) ids[i] = i;
        for (int i = n - 1; i > 0; i--) {
            int j = randomNumber(i + 1);
            int temp = ids[i];
            ids[i] = ids[j];
            ids[j] = temp;
        }

        // build: insert n players with random stats
        PlayerBST* ds = new PlayerBST;
        auto start = chrono::high_resolution_clock::now();
        for (int i = 0; i < n; i++) {
            Player* p = ds->insert("Player " + to_string(ids[i]));
            p->innings = 1 + randomNumber(150);
            p->outs = 1 + randomNumber(p->innings);
            p->runs = randomNumber(6000);
            p->balls = p->runs + randomNumber(3000);
        }
        double buildMs = microsSince(start) / 1000;

        // 10,000 mixed operations: 50% search, 25% insert, 22% remove, 2% range, 1% top list
        double total[5] = {0, 0, 0, 0, 0};
        int count[5] = {0, 0, 0, 0, 0};
        int searchesFound = 0, rangeResults = 0;
        for (int i = 0; i < 10000; i++) {
            int r = randomNumber(100);
            string name = "Player " + to_string(randomNumber(n));
            double low = randomNumber(60);
            int type;

            auto t = chrono::high_resolution_clock::now();
            if (r < 50) {
                type = 0;
                if (ds->find(name) != nullptr) searchesFound++;
            } else if (r < 75) {
                type = 1;
                Player* p = ds->insert("New Player " + to_string(i));
                p->innings = 1;
                p->outs = 1;
                p->runs = randomNumber(100);
                p->balls = p->runs + randomNumber(50);
            } else if (r < 97) {
                type = 2;
                ds->remove(name);
            } else if (r < 99) {
                type = 3;
                rangeResults += ds->rangeByAverage(low, low + 10, 0, 0);
            } else {
                type = 4;
                ds->listTopByRuns(0);
            }
            total[type] += microsSince(t);
            count[type]++;
        }

        // average time of each operation type, then print and save one row
        double avg[5];
        for (int k = 0; k < 5; k++) avg[k] = count[k] > 0 ? total[k] / count[k] : 0;
        double memory = ds->memoryMB();

        cout << fixed << setprecision(2) << left << setw(9) << n << setw(11) << buildMs;
        for (int k = 0; k < 5; k++) cout << setw(11) << avg[k];
        cout << memory << "   (found " << searchesFound << ", range results " << rangeResults << ")\n";

        csv << "BST," << n << "," << buildMs;
        for (int k = 0; k < 5; k++) csv << "," << avg[k];
        csv << "," << memory << "\n";

        delete ds;
        delete[] ids;
    }
    cout << "Saved to benchmark_bst.csv\n";
}

int main() {
    cout << "Loading " << DATA_FILE << " ...\n";
    loadData();

    while (true) {
        cout << "\n===== Cricket Stats Explorer (BST) =====  players: " << store.count() << "\n";
        cout << "1. Reload data\n";
        cout << "2. Search a player\n";
        cout << "3. Add an innings\n";
        cout << "4. Remove an innings\n";
        cout << "5. Top players by runs\n";
        cout << "6. Players with average in a range\n";
        cout << "7. Run benchmark (N = 10k, 25k, 50k, 100k)\n";
        cout << "0. Exit\n";
        int choice = readInt("Choice: ");

        if (choice == 1) {
            loadData();
        } else if (choice == 2) {
            searchPlayer();
        } else if (choice == 3) {
            string name = readLine("Player name: ");
            int runs = readInt("Runs scored: ");
            int balls = readInt("Balls faced: ");
            bool out = readInt("Was out? (1 = yes, 0 = no): ") == 1;
            addInnings(name, runs, balls, out);
            printPlayer(*store.find(name));
        } else if (choice == 4) {
            string name = readLine("Player name: ");
            int runs = readInt("Runs of that innings: ");
            int balls = readInt("Balls of that innings: ");
            bool out = readInt("Was out? (1 = yes, 0 = no): ") == 1;
            if (!removeInnings(name, runs, balls, out)) cout << "Player not found.\n";
            else if (store.find(name) != nullptr) printPlayer(*store.find(name));
            else cout << "No innings left, so the player was deleted.\n";
        } else if (choice == 5) {
            int topN = readInt("How many players? ");
            store.listTopByRuns(topN);
        } else if (choice == 6) {
            double low = readNumber("Minimum average: ");
            double high = readNumber("Maximum average: ");
            int minInnings = readInt("Minimum innings (0 = any): ");
            int found = store.rangeByAverage(low, high, minInnings, 30);
            cout << found << " players found";
            if (found > 30) cout << " (first 30 shown)";
            cout << "\n";
        } else if (choice == 7) {
            runBenchmark();
        } else if (choice == 0) {
            break;
        }
    }
    return 0;
}


