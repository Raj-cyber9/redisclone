#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "database.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <thread>
#include <chrono>

using namespace std;

//  Handle each client
void handleClient(int client_socket, Database& db) {
    char buffer[1024] = {0};

    while (true) {
        memset(buffer, 0, sizeof(buffer));

        int valread = read(client_socket, buffer, 1024);

        if (valread <= 0) {
            cout << "Client disconnected\n";
            break;
        }

        string input(buffer);
        cout << "Client says: " << input;

        stringstream ss(input);
        string command;
        ss >> command;

        string response;

        //  Convert command to uppercase
        transform(command.begin(), command.end(), command.begin(),
                  [](unsigned char c){ return toupper(c); });

        //  SET with optional TTL
        if (command == "SET") {
            string key, value;
            string ex;
            int ttl = -1;

            if (!(ss >> key >> value)) {
                response = "Error: SET requires key and value\n";
            } 
            else {
                ss >> ex;

                // Convert EX to uppercase
                transform(ex.begin(), ex.end(), ex.begin(),
                          [](unsigned char c){ return toupper(c); });

                if (ex == "EX") {
                    ss >> ttl;
                }

                db.set(key, value, ttl);
                db.saveToFile("data.txt");

                response = "OK\n";
            }
        }

        //  GET
        else if (command == "GET") {
            string key;
            ss >> key;
            response = db.get(key) + "\n";
        }

        //  DEL
        else if (command == "DEL") {
            string key;
            ss >> key;
            db.del(key);
            db.saveToFile("data.txt");
            response = "OK\n";
        }

        //  EXIT
        else if (command == "EXIT") {
            response = "Bye\n";
            send(client_socket, response.c_str(), response.size(), 0);
            break;
        }

        //  Unknown command
        else {
            response = "Unknown command\n";
        }

        send(client_socket, response.c_str(), response.size(), 0);
    }

    close(client_socket);
}


void expiryWorker(Database& db) {
    while (true) {
        db.cleanupExpired();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

int main() {
    Database db;
    db.loadFromFile("data.txt");
    thread cleaner(expiryWorker, ref(db));
    cleaner.detach();

    int server_fd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    //  Create socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);

    //  Bind
    bind(server_fd, (struct sockaddr*)&address, sizeof(address));

    //  Listen
    listen(server_fd, 10);

    cout << "Server started on port 8080...\n";

    // Accept multiple clients
    while (true) {
        int client_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);

        if (client_socket < 0) {
            cerr << "Accept failed\n";
            continue;
        }

        cout << "New client connected!\n";

        thread t(handleClient, client_socket, ref(db));
        t.detach();
    }

    close(server_fd);
    return 0;
}