#pragma once

#include <algorithm>
#include <cctype>
#include <fstream>
#include <queue>
#include <string>
#include <utility>
#include <vector>

// A word and how many times it has been searched.
using Suggestion = std::pair<std::string, int>;

const int MAX_RESULTS = 10;

// Ranking rule: higher frequency first, ties in alphabetical order.
struct IsBetter {
    bool operator()(const Suggestion& a, const Suggestion& b) const {
        if (a.second != b.second)
            return a.second > b.second;

        return a.first < b.first;
    }
};

// priority_queue keeps the item that ranks last at the top.
// With IsBetter, that is the worst of the suggestions we are keeping.
using MinHeap = std::priority_queue<Suggestion,
                                    std::vector<Suggestion>,
                                    IsBetter>;

inline std::string toLowerCase(std::string text) {

    for (char& ch : text) {
        ch = char(std::tolower((unsigned char)ch));
    }

    return text;
}

// Returns the word in lowercase with everything except a-z removed.
inline std::string cleanWord(const std::string& word) {

    std::string cleaned;

    for (char ch : toLowerCase(word)) {
        if (ch >= 'a' && ch <= 'z')
            cleaned += ch;
    }

    return cleaned;
}

class TrieNode {
public:
    TrieNode* children[26];
    bool isEnd;
    int frequency;

    TrieNode() {
        isEnd = false;
        frequency = 0;

        for (int i = 0; i < 26; i++) {
            children[i] = nullptr;
        }
    }
};

class Trie {
private:
    TrieNode* root;

    // Walks down the Trie. Returns nullptr if the path does not exist.
    TrieNode* findNode(const std::string& text) {

        TrieNode* curr = root;

        for (char ch : text) {

            if (ch < 'a' || ch > 'z')
                return nullptr;

            curr = curr->children[ch - 'a'];

            if (curr == nullptr)
                return nullptr;
        }

        return curr;
    }

    // Collects every word below this node.
    void collectAll(TrieNode* node,
                    std::string current,
                    std::vector<Suggestion>& results) {

        if (node->isEnd) {
            results.push_back({current, node->frequency});
        }

        for (int i = 0; i < 26; i++) {
            if (node->children[i] != nullptr) {
                collectAll(node->children[i],
                           current + char('a' + i),
                           results);
            }
        }
    }

    // Visits every word below this node but keeps only the best 10.
    void collectTop(TrieNode* node,
                    std::string current,
                    MinHeap& heap) {

        if (node->isEnd) {

            Suggestion candidate = {current, node->frequency};

            if ((int)heap.size() < MAX_RESULTS) {
                heap.push(candidate);
            }
            else if (IsBetter()(candidate, heap.top())) {
                heap.pop();
                heap.push(candidate);
            }
        }

        for (int i = 0; i < 26; i++) {
            if (node->children[i] != nullptr) {
                collectTop(node->children[i],
                           current + char('a' + i),
                           heap);
            }
        }
    }

    // Writes "word count" for every searched word below this node.
    void saveNode(TrieNode* node,
                  std::string current,
                  std::ofstream& fout) {

        if (node->isEnd && node->frequency > 0) {
            fout << current << " " << node->frequency << "\n";
        }

        for (int i = 0; i < 26; i++) {
            if (node->children[i] != nullptr) {
                saveNode(node->children[i],
                         current + char('a' + i),
                         fout);
            }
        }
    }

    // Deletes the children first, then the node itself.
    void deleteNode(TrieNode* node) {

        if (node == nullptr)
            return;

        for (int i = 0; i < 26; i++) {
            deleteNode(node->children[i]);
        }

        delete node;
    }

public:
    Trie() {
        root = new TrieNode();
    }

    ~Trie() {
        deleteNode(root);
    }

    // Copying is blocked: two Tries sharing a root would delete it twice.
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    // Returns true only if the word was not already in the Trie.
    bool insert(std::string word) {

        word = cleanWord(word);

        if (word.empty())
            return false;

        TrieNode* curr = root;

        for (char ch : word) {

            int idx = ch - 'a';

            if (curr->children[idx] == nullptr) {
                curr->children[idx] = new TrieNode();
            }

            curr = curr->children[idx];
        }

        if (curr->isEnd)
            return false;

        curr->isEnd = true;
        return true;
    }

    // Returns true if the word exists, and adds 1 to its frequency.
    bool search(const std::string& word) {

        TrieNode* node = findNode(toLowerCase(word));

        if (node == nullptr || !node->isEnd)
            return false;

        node->frequency++;
        return true;
    }

    // Returns false if the file could not be written.
    bool saveFrequencies(const std::string& filename) {

        std::ofstream fout(filename);

        if (!fout.is_open())
            return false;

        saveNode(root, "", fout);
        fout.close();

        return !fout.fail();
    }

    // A missing file is fine: on the first run nothing has been searched.
    void loadFrequencies(const std::string& filename) {

        std::ifstream fin(filename);

        std::string word;
        int count;

        while (fin >> word >> count) {

            TrieNode* node = findNode(word);

            if (node != nullptr && node->isEnd && count > 0)
                node->frequency = count;
        }
    }

    // Top 10 using a min-heap that never holds more than 10 words.
    std::vector<Suggestion> autocomplete(std::string prefix) {

        prefix = toLowerCase(prefix);

        TrieNode* node = findNode(prefix);

        if (node == nullptr)
            return {};

        MinHeap heap;
        collectTop(node, prefix, heap);

        // The heap gives the worst word first, so reverse at the end.
        std::vector<Suggestion> results;

        while (!heap.empty()) {
            results.push_back(heap.top());
            heap.pop();
        }

        std::reverse(results.begin(), results.end());

        return results;
    }

    // Old version, kept for comparison: sort every match, then keep 10.
    std::vector<Suggestion> autocompleteSort(std::string prefix) {

        prefix = toLowerCase(prefix);

        TrieNode* node = findNode(prefix);

        if (node == nullptr)
            return {};

        std::vector<Suggestion> results;
        collectAll(node, prefix, results);

        std::sort(results.begin(), results.end(), IsBetter());

        if ((int)results.size() > MAX_RESULTS)
            results.resize(MAX_RESULTS);

        return results;
    }
};
