#include "ConverterJSON.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;

static json loadConfig() {
    ifstream file("config.json");
    if (!file.is_open()) {
        throw runtime_error("config file is missing");
    }

    json configJson;
    file >> configJson;

    if (configJson.is_null() || !configJson.contains("config") || configJson["config"].is_null()) {
        throw runtime_error("config file is empty");
    }

    return configJson;
}

vector<string> ConverterJSON::GetTextDocuments() {
    json configJson = loadConfig();

    vector<string> documents;
    if (!configJson.contains("files") || !configJson["files"].is_array()) {
        return documents;
    }

    for (const auto& filePath : configJson["files"]) {
        string path = filePath.get<string>();
        ifstream docFile(path);

        if (!docFile.is_open()) {
            cerr << "Error: file not found at path: " << path << endl;
            documents.emplace_back("");
            continue;
        }

        stringstream buffer;
        buffer << docFile.rdbuf();
        documents.push_back(buffer.str());
    }

    return documents;
}

int ConverterJSON::GetResponsesLimit() {
    json configJson = loadConfig();

    if (configJson["config"].contains("max_responses")) {
        return configJson["config"]["max_responses"].get<int>();
    }
    return 5;
}

vector<string> ConverterJSON::GetRequests() {
    ifstream file("requests.json");
    if (!file.is_open()) {
        throw runtime_error("requests.json file is missing");
    }

    json requestsJson;
    file >> requestsJson;

    vector<string> requests;
    if (requestsJson.contains("requests") && requestsJson["requests"].is_array()) {
        for (const auto& req : requestsJson["requests"]) {
            requests.push_back(req.get<string>());
        }
    }

    return requests;
}

void ConverterJSON::putAnswers(vector<vector<pair<int, float>>> answers) {
    json root;
    json answersObj = json::object();

    for (size_t i = 0; i < answers.size(); ++i) {
        ostringstream keyStream;
        keyStream << "request" << setw(3) << setfill('0') << (i + 1);
        string reqKey = keyStream.str();

        json reqObj;
        if (answers[i].empty()) {
            reqObj["result"] = "false";
        } else {
            reqObj["result"] = "true";
            json relevanceArr = json::array();
            for (const auto& [docId, rank] : answers[i]) {
                float roundedRank = round(rank * 1000.0f) / 1000.0f;
                relevanceArr.push_back({
                    {"docid", docId},
                    {"rank", roundedRank}
                });
            }
            reqObj["relevance"] = relevanceArr;
        }
        answersObj[reqKey] = reqObj;
    }

    root["answers"] = answersObj;

    ofstream outFile("answers.json");
    outFile << setw(4) << root << endl;
}
