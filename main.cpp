#include <iostream>
#include <fstream>
#include <string>
#include <limits>

#include "trie.h"

using namespace std;

int main() {

    Trie trie;

    ifstream fin("dictionary.txt");

    if (!fin.is_open()) {
        cout << "Could not open dictionary.txt\n";
        return 1;
    }

    string word;
    int uniqueWords = 0;

    while (fin >> word) {
        if (trie.insert(word))
            uniqueWords++;
    }

    fin.close();

    cout << "Unique words loaded: " << uniqueWords << "\n";

    trie.loadFrequencies("frequencies.txt");

    int choice;

    while (true) {

        cout << "\n=============================\n";
        cout << " SMART AUTOCOMPLETE SYSTEM\n";
        cout << "=============================\n";
        cout << "1. Search Word\n";
        cout << "2. Add Word\n";
        cout << "3. Autocomplete\n";
        cout << "4. Exit\n";
        cout << "Enter Choice: ";

        if (!(cin >> choice)) {

            // Input has ended (Ctrl+Z), so stop instead of looping forever.
            if (cin.eof())
                return 0;

            cout << "\nInvalid input! Please enter a number.\n";

            cin.clear();

            cin.ignore(
                numeric_limits<streamsize>::max(),
                '\n'
            );

            continue;
        }

        switch (choice) {

        case 1: {

            cout << "\nEnter word: ";
            cin >> word;

            if (trie.search(word)) {
                cout << "Word Found\n";

                if (!trie.saveFrequencies("frequencies.txt"))
                    cout << "Could not save frequencies.txt\n";
            }
            else {
                cout << "Word Not Found\n";
            }

            break;
        }

        case 2: {

            cout << "\nEnter new word: ";
            cin >> word;

            word = cleanWord(word);

            if (word.empty()) {
                cout << "Please use letters a-z\n";
                break;
            }

            if (!trie.insert(word)) {
                cout << "Word Already Exists\n";
                break;
            }

            ofstream fout("dictionary.txt", ios::app);

            if (fout.is_open()) {
                fout << word << "\n";
                fout.close();
            }

            cout << "Word Added Successfully\n";

            break;
        }

        case 3: {

            string prefix;

            cout << "\nEnter prefix: ";
            cin >> prefix;

            auto suggestions =
                trie.autocomplete(prefix);

            if (suggestions.empty()) {

                cout << "No Suggestions Found\n";
            }
            else {

                cout << "\nSuggestions:\n";

                for (auto& p : suggestions) {

                    cout << "- "
                         << p.first
                         << " (searched "
                         << p.second
                         << " times)\n";
                }
            }

            break;
        }

        case 4:

            cout << "\nThank you for using the system.\n";
            return 0;

        default:

            cout << "\nInvalid Choice. Try Again.\n";
        }
    }

    return 0;
}