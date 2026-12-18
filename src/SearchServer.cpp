#include "SearchServer.h"
#include "ConverterJSON.h"
#include <sstream>
#include <set>
#include <algorithm>
#include <map>
#include <cmath>

using namespace std;

vector<vector<RelativeIndex>> SearchServer::search(const vector<string>& queries_input) {
    vector<vector<RelativeIndex>> results;
    results.reserve(queries_input.size());

    int maxResponses = 5;
    try {
        ConverterJSON converter;
        maxResponses = converter.GetResponsesLimit();
    } catch (...) {
        maxResponses = 5;
    }

    for (const auto& query : queries_input) {
        istringstream stream(query);
        string word;
        set<string> uniqueWordsSet;
        while (stream >> word) {
            uniqueWordsSet.insert(word);
        }

        if (uniqueWordsSet.empty()) {
            results.emplace_back();
            continue;
        }

        struct WordInfo {
            string word;
            size_t totalFreq;
            vector<Entry> entries;
        };

        vector<WordInfo> wordsInfo;
        bool hasMissingWord = false;

        for (const auto& w : uniqueWordsSet) {
            auto entries = _index.GetWordCount(w);
            if (entries.empty()) {
                hasMissingWord = true;
                break;
            }
            size_t totalFreq = 0;
            for (const auto& entry : entries) {
                totalFreq += entry.count;
            }
            wordsInfo.push_back({w, totalFreq, move(entries)});
        }

        if (hasMissingWord) {
            results.emplace_back();
            continue;
        }

        sort(wordsInfo.begin(), wordsInfo.end(), [](const WordInfo& a, const WordInfo& b) {
            return a.totalFreq < b.totalFreq;
        });

        map<size_t, size_t> candidateDocs;
        for (const auto& entry : wordsInfo[0].entries) {
            candidateDocs[entry.doc_id] = entry.count;
        }

        for (size_t i = 1; i < wordsInfo.size() && !candidateDocs.empty(); ++i) {
            map<size_t, size_t> nextCandidates;
            for (const auto& entry : wordsInfo[i].entries) {
                auto it = candidateDocs.find(entry.doc_id);
                if (it != candidateDocs.end()) {
                    nextCandidates[entry.doc_id] = it->second + entry.count;
                }
            }
            candidateDocs = move(nextCandidates);
        }

        if (candidateDocs.empty()) {
            results.emplace_back();
            continue;
        }

        size_t maxAbsRelevance = 0;
        for (const auto& [docId, absRel] : candidateDocs) {
            if (absRel > maxAbsRelevance) {
                maxAbsRelevance = absRel;
            }
        }

        vector<RelativeIndex> queryResult;
        queryResult.reserve(candidateDocs.size());
        for (const auto& [docId, absRel] : candidateDocs) {
            float relRank = static_cast<float>(absRel) / static_cast<float>(maxAbsRelevance);
            queryResult.push_back({docId, relRank});
        }

        sort(queryResult.begin(), queryResult.end(), [](const RelativeIndex& a, const RelativeIndex& b) {
            if (fabs(a.rank - b.rank) > 1e-6f) {
                return a.rank > b.rank;
            }
            return a.doc_id < b.doc_id;
        });

        if (maxResponses > 0 && queryResult.size() > static_cast<size_t>(maxResponses)) {
            queryResult.resize(static_cast<size_t>(maxResponses));
        }

        results.push_back(move(queryResult));
    }

    return results;
}
