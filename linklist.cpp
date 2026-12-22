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
     // memoryMB: approximate memory used by the structure
    double memoryMB() { return size * sizeof(Node) / (1024.0 * 1024.0); }

    // printNamesContaining: prints names that contain the given text
    void printNamesContaining(const string& text) {
        int shown = 0;
        for (Node* cur = head; cur != nullptr && shown < 15; cur = cur->next) {
            if (cur->data.name.find(text) != string::npos) {
                cout << "  " << cur->data.name << "\n";
                shown++;
            }
        }
        if (shown == 0) cout << "  (none)\n";
    }
};

PlayerList store;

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
