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
    
