#include <iostream>
#include <sstream>   //for the string stream
#include <algorithm> //to use the transform function
#include <cctype>    //to use the uppercase function
#include "database.h"

using namespace std;

int main()
{
    Database db;
    db.loadFromFile("data.txt");
    cout << "Data Loaded Successfully\n";
    string line;

    cout << "Mini Redis Started (type EXIT to quit)\n";

    while (true)
    {
        cout << "> ";
        getline(cin, line);

        stringstream ss(line);
        string command;
        ss >> command;
        transform(command.begin(), command.end(), command.begin(), ::toupper);

        if (command == "SET")
        {
            string key, value;

            if (!(ss >> key >> value))
            {
                cout << "Error: SET requires key and value\n";

                continue;
            }

            db.set(key, value);
            db.saveToFile("data.txt");
            cout << "OK\n";
        }
        else if (command == "GET")
        {
            string key;
            ss >> key;
            cout << db.get(key) << endl;
        }
        else if (command == "DEL")
        {
            string key;
            ss >> key;
            db.del(key);
            db.saveToFile("data.txt");
            cout << "OK\n";
        }
        else if (command == "EXIT")
        {
            db.saveToFile("data.txt");

            break;
        }
        else
        {
            cout << "Unknown command\n";
        }
    }

    return 0;
}