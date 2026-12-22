// Compares the min-heap and sort versions of autocomplete.
// Compile: g++ -std=c++14 -Wall -Wextra -O2 benchmark.cpp -o benchmark.exe

#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include <windows.h>

#include "trie.h"

using namespace std;

const int SEED = 42;
const int PREFIX_COUNT = 1000;
const int SIMULATED_SEARCHES = 1000000;

// Windows' high-precision timer. The std::chrono clocks in MinGW 6.3
// tick too slowly to time a single lookup.
double nowMicroseconds() {

    LARGE_INTEGER ticks, ticksPerSecond;

    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&ticksPerSecond);

    return ticks.QuadPart * 1000000.0 / ticksPerSecond.QuadPart;
}

void printStats(const string& name, vector<double> times) {

    double total = 0;

    for (double t : times) {
        total += t;
    }

    sort(times.begin(), times.end());

    // 95% of the times are less than or equal to this one.
    int p95Index = (int)times.size() * 95 / 100 - 1;

    cout << name
         << ": average " << total / times.size() << " us"
         << ", 95th percentile " << times[p95Index] << " us\n";
}

int main() {

    Trie trie;
    vector<string> words;

    ifstream fin("dictionary.txt");
    string word;

    while (fin >> word) {
        if (trie.insert(word))
            words.push_back(cleanWord(word));
    }

    if (words.empty()) {
        cout << "Could not load dictionary.txt\n";
        return 1;
    }

    // The fixed seed gives the same random choices on every run.
    mt19937 rng(SEED);

    // Made-up searches, so that words have different frequencies.
    for (int i = 0; i < SIMULATED_SEARCHES; i++) {
        trie.search(words[rng() % words.size()]);
    }

    // Each prefix is the first 2-4 letters of a random word.
    vector<string> prefixes;

    while ((int)prefixes.size() < PREFIX_COUNT) {

        string randomWord = words[rng() % words.size()];
        size_t length = 2 + rng() % 3;

        if (randomWord.size() >= length)
            prefixes.push_back(randomWord.substr(0, length));
    }

    // Untimed pass: check the results match. It also warms up the cache.
    int mismatches = 0;

    for (const string& prefix : prefixes) {
        if (trie.autocomplete(prefix) != trie.autocompleteSort(prefix))
            mismatches++;
    }

    vector<double> heapTimes;
    vector<double> sortTimes;

    for (const string& prefix : prefixes) {

        double start = nowMicroseconds();
        vector<Suggestion> results = trie.autocomplete(prefix);
        double end = nowMicroseconds();

        heapTimes.push_back(end - start);
    }

    for (const string& prefix : prefixes) {

        double start = nowMicroseconds();
        vector<Suggestion> results = trie.autocompleteSort(prefix);
        double end = nowMicroseconds();

        sortTimes.push_back(end - start);
    }

    cout << "Unique words: " << words.size() << "\n";
    cout << "Prefixes tested: " << prefixes.size() << "\n";
    cout << "Different top 10 results: " << mismatches << "\n";

    printStats("Min-heap", heapTimes);
    printStats("Sort", sortTimes);

    return mismatches == 0 ? 0 : 1;
}
