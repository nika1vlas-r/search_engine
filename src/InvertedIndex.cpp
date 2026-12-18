#include "InvertedIndex.h"
#include <sstream>
#include <thread>
#include <algorithm>

using namespace std;

void InvertedIndex::UpdateDocumentBase(vector<string> input_docs) {
    docs = move(input_docs);
    freq_dictionary.clear();

    vector<thread> threads;
    threads.reserve(docs.size());

    for (size_t docId = 0; docId < docs.size(); ++docId) {
        threads.emplace_back([this, docId]() {
            map<string, size_t> localWordCounts;
            istringstream stream(docs[docId]);
            string word;

            while (stream >> word) {
                ++localWordCounts[word];
            }

            lock_guard<mutex> lock(dict_mutex);
            for (const auto& [w, count] : localWordCounts) {
                freq_dictionary[w].push_back(Entry{docId, count});
            }
        });
    }

    for (auto& t : threads) {
        if (t.joinable()) {
            t.join();
        }
    }

    for (auto& [word, entries] : freq_dictionary) {
        sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
            return a.doc_id < b.doc_id;
        });
    }
}

vector<Entry> InvertedIndex::GetWordCount(const string& word) {
    auto it = freq_dictionary.find(word);
    if (it != freq_dictionary.end()) {
        return it->second;
    }
    return {};
}
