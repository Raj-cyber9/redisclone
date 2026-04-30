#include "database.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace std;

void Database::set(const std::string& key, const std::string& value, int ttl ) {
    std::lock_guard<std::mutex> lock(mtx);

    store[key] = value;

    if (ttl > 0) {
        expiry[key] = std::chrono::steady_clock::now() + std::chrono::seconds(ttl);
    } else {
        expiry.erase(key);
    }
}

std::string Database::get(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx);

    // check expiry
    if (expiry.find(key) != expiry.end()) {
        if (std::chrono::steady_clock::now() > expiry[key]) {
            store.erase(key);
            expiry.erase(key);
            return "NULL";
        }
    }

    if (store.find(key) != store.end()) {
        return store[key];
    }

    return "NULL";
}

void Database::del(const std::string& key) {
    std::lock_guard<std::mutex> lock(mtx);
    store.erase(key);
    expiry.erase(key);
}

//(phase 2) SAVE
void Database::saveToFile(const std::string &filename)
{
    ofstream file(filename);

    for (auto &pair : store)
    {
        file << pair.first << " " << pair.second << endl;
    }

    file.close();
}

// LOAD
void Database::loadFromFile(const std::string &filename)
{
    ifstream file(filename);

    if (!file)
    {
        cout << "file not found\n";
        return;
    }

    string key, value;

    while (file >> key >> value)
    {
        store[key] = value;
    }

    file.close();
}

//automatically cleaning the expired values

void Database::cleanupExpired() {
    std::lock_guard<std::mutex> lock(mtx);

    auto now = std::chrono::steady_clock::now();

    for (auto it = expiry.begin(); it != expiry.end(); ) {
        if (now > it->second) {
            store.erase(it->first);
            it = expiry.erase(it);
        } else {
            ++it;
        }
    }
}