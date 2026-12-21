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

// PlayerArray: a growable array of players, kept sorted by name
class PlayerArray {
    Player* data;
    int size;
    int capacity;

    // grow: doubles the capacity when the array is full
    void grow() {
        capacity *= 2;
        Player* bigger = new Player[capacity];
        for (int i = 0; i < size; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
    }
    // position: binary search, returns where a name is (or where it should go)
    int position(const string& name) {
        int low = 0, high = size;
        while (low < high) {
            int mid = (low + high) / 2;
            if (data[mid].name < name) low = mid + 1;
            else high = mid;
        }
        return low;
    }

    // mergeSort: sorts player pointers by runs, highest first
    void mergeSort(Player** list, Player** temp, int low, int high) {
        if (high - low < 2) return;
        int mid = (low + high) / 2;
        mergeSort(list, temp, low, mid);
        mergeSort(list, temp, mid, high);

        int i = low, j = mid, k = low;
        while (i < mid && j < high) {
            if (list[i]->runs >= list[j]->runs) temp[k++] = list[i++];
            else temp[k++] = list[j++];
        }
        while (i < mid) temp[k++] = list[i++];
        while (j < high) temp[k++] = list[j++];
        for (k = low; k < high; k++) list[k] = temp[k];
    }

public:
    PlayerArray() {
        size = 0;
        capacity = 16;
        data = new Player[capacity];
    }

    ~PlayerArray() { delete[] data; }

    int count() { return size; }

    // clear: removes all players
    void clear() {
        delete[] data;
        size = 0;
        capacity = 16;
        data = new Player[capacity];
    }

    // find: binary search for a player by name
    Player* find(const string& name) {
        int i = position(name);
        if (i < size && data[i].name == name) return &data[i];
        return nullptr;
    }
    // insert: puts a new player in its sorted place (shifts the others right)
    Player* insert(const string& name) {
        if (size == capacity) grow();
        int pos = position(name);
        for (int i = size; i > pos; i--) data[i] = data[i - 1];
        data[pos] = Player();
        data[pos].name = name;
        size++;
        return &data[pos];
    }

    // remove: deletes a player and shifts the rest left
    bool remove(const string& name) {
        int pos = position(name);
        if (pos == size || data[pos].name != name) return false;
        for (int i = pos; i < size - 1; i++) data[i] = data[i + 1];
        size--;
        return true;
    }

    // listTopByRuns: sorts the players by runs and prints the top N
    void listTopByRuns(int topN) {
        Player** list = new Player*[size];
        Player** temp = new Player*[size];
        for (int i = 0; i < size; i++) list[i] = &data[i];
        mergeSort(list, temp, 0, size);

        for (int i = 0; i < topN && i < size; i++) {
            cout << setw(4) << right << i + 1 << ".";
            printPlayer(*list[i]);
        }
        delete[] list;
        delete[] temp;
    }

    // rangeByAverage: checks every player and prints those inside the range
    int rangeByAverage(double low, double high, int minInnings, int maxShow) {
        int found = 0;
        for (int i = 0; i < size; i++) {
            Player& p = data[i];
            if (p.average() >= low && p.average() <= high && p.innings >= minInnings) {
                if (found < maxShow) printPlayer(p);
                found++;
            }
        }
        return found;
    }

    // memoryMB: approximate memory used by the structure
    double memoryMB() { return capacity * sizeof(Player) / (1024.0 * 1024.0); }

    // printNamesContaining: prints names that contain the given text
    void printNamesContaining(const string& text) {
        int shown = 0;
        for (int i = 0; i < size && shown < 15; i++) {
            if (data[i].name.find(text) != string::npos) {
                cout << "  " << data[i].name << "\n";
                shown++;
            }
        }
        if (shown == 0) cout << "  (none)\n";
    }
};

PlayerArray store;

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
