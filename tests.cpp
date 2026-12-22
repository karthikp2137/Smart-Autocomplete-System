// Simple tests for the Trie, with no test library.
// Compile: g++ -std=c++14 -Wall -Wextra tests.cpp -o tests.exe

#include <iostream>
#include <string>
#include <vector>

#include "trie.h"

using namespace std;

int failures = 0;

// Runs both versions and checks that each gives the expected list.
void check(const string& name,
           Trie& trie,
           const string& prefix,
           const vector<Suggestion>& expected) {

    bool heapOk = trie.autocomplete(prefix) == expected;
    bool sortOk = trie.autocompleteSort(prefix) == expected;

    if (heapOk && sortOk) {
        cout << "PASS: " << name << "\n";
    }
    else {
        cout << "FAIL: " << name
             << " (heap " << (heapOk ? "ok" : "wrong")
             << ", sort " << (sortOk ? "ok" : "wrong") << ")\n";
        failures++;
    }
}

void searchTimes(Trie& trie, const string& word, int times) {

    for (int i = 0; i < times; i++) {
        trie.search(word);
    }
}

// An empty prefix matches every word, so we get the top 10 overall.
void testEmptyPrefix() {

    Trie trie;

    // 12 words, added in reverse order: l, k, j, ... a
    for (char ch = 'l'; ch >= 'a'; ch--) {
        trie.insert(string(1, ch));
    }

    searchTimes(trie, "l", 2);
    searchTimes(trie, "k", 1);

    check("empty prefix", trie, "",
          {{"l", 2}, {"k", 1}, {"a", 0}, {"b", 0}, {"c", 0},
           {"d", 0}, {"e", 0}, {"f", 0}, {"g", 0}, {"h", 0}});
}

void testNoMatches() {

    Trie trie;
    trie.insert("apple");

    check("no matches", trie, "xyz", {});
    check("prefix longer than the word", trie, "apples", {});
    check("prefix with a digit", trie, "app1", {});
}

void testUppercaseInput() {

    Trie trie;
    trie.insert("Apple");
    trie.search("APPLE");

    check("uppercase input", trie, "APP", {{"apple", 1}});
}

void testFewerThanTen() {

    Trie trie;
    trie.insert("cat");
    trie.insert("car");
    trie.insert("dog");
    searchTimes(trie, "cat", 3);

    check("fewer than 10 matches", trie, "ca", {{"cat", 3}, {"car", 0}});
}

// 12 words with the same frequency: the first 10 alphabetically win.
void testTiedFrequencies() {

    Trie trie;

    for (char ch = 'l'; ch >= 'a'; ch--) {
        string word = string("t") + ch;
        trie.insert(word);
        searchTimes(trie, word, 2);
    }

    check("tied frequencies", trie, "t",
          {{"ta", 2}, {"tb", 2}, {"tc", 2}, {"td", 2}, {"te", 2},
           {"tf", 2}, {"tg", 2}, {"th", 2}, {"ti", 2}, {"tj", 2}});
}

int main() {

    testEmptyPrefix();
    testNoMatches();
    testUppercaseInput();
    testFewerThanTen();
    testTiedFrequencies();

    if (failures == 0) {
        cout << "\nAll tests passed\n";
        return 0;
    }

    cout << "\n" << failures << " test(s) failed\n";
    return 1;
}
