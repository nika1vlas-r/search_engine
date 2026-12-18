#include <iostream>
#include <vector>
#include <utility>
#include <exception>
#include "ConverterJSON.h"
#include "InvertedIndex.h"
#include "SearchServer.h"

using namespace std;

int main() {
    try {
        cout << "Starting Search Engine..." << endl;

        ConverterJSON converter;
        vector<string> docs = converter.GetTextDocuments();
        vector<string> requests = converter.GetRequests();

        InvertedIndex index;
        index.UpdateDocumentBase(docs);

        SearchServer server(index);
        vector<vector<RelativeIndex>> searchResults = server.search(requests);

        vector<vector<pair<int, float>>> answers;
        answers.reserve(searchResults.size());

        for (const auto& queryRes : searchResults) {
            vector<pair<int, float>> formattedQueryRes;
            for (const auto& item : queryRes) {
                formattedQueryRes.emplace_back(static_cast<int>(item.doc_id), item.rank);
            }
            answers.push_back(move(formattedQueryRes));
        }

        converter.putAnswers(answers);
        cout << "Search completed. Results saved to answers.json" << endl;

    } catch (const exception& e) {
        cerr << "Critical error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
