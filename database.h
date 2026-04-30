#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <unordered_map>
#include <mutex>
#include <unordered_map>
#include <chrono>

class Database
{
private:
    std::unordered_map<std::string, std::string> store;

public:
    void set(const std::string &key, const std::string &value, int ttl = -1); // (phase1)data only exists when the program is running
    std::string get(const std::string &key);
    void del(const std::string &key);

    void saveToFile(const std::string &filename); //(phase2) now we will save the data within a file and load it when the program starts
    void loadFromFile(const std::string &filename);

    std::mutex mtx;  // to handle multiple clieants at once 
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> expiry; //making an expiry time for the data 
    void cleanupExpired(); //function to automatically clean the expired values
};

#endif