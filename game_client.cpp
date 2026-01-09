#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

class GoldChaseClient {
private:
    int clientSocket;
    struct sockaddr_in serverAddr;
    
public:
    bool connectToServer(const char* serverIP) {
        clientSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (clientSocket < 0) {
            std::cerr << "Error creating socket" << std::endl;
            return false;
        }
        
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(PORT);
        inet_pton(AF_INET, serverIP, &serverAddr.sin_addr);
        
        if (connect(clientSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            std::cerr << "Error connecting to server" << std::endl;
            return false;
        }
        
        return true;
    }
    
    void play() {
        char buffer[BUFFER_SIZE];
        
        // Receive welcome message
        recv(clientSocket, buffer, BUFFER_SIZE, 0);
        std::cout << buffer;
        
        std::cout << "Gold Chase Game - Find the gold!\n";
        std::cout << "Commands: UP, DOWN, LEFT, RIGHT, QUIT\n";
        
        while (true) {
            std::cout << "Enter command: ";
            std::string command;
            std::getline(std::cin, command);
            
            if (command == "QUIT") {
                break;
            }
            
            // Send command
            std::string cmd;
            if (command == "UP") cmd = "MOVE_UP\n";
            else if (command == "DOWN") cmd = "MOVE_DOWN\n";
            else if (command == "LEFT") cmd = "MOVE_LEFT\n";
            else if (command == "RIGHT") cmd = "MOVE_RIGHT\n";
            else {
                std::cout << "Invalid command\n";
                continue;
            }
            
            send(clientSocket, cmd.c_str(), cmd.length(), 0);
            
            // Receive response
            memset(buffer, 0, BUFFER_SIZE);
            int bytesRead = recv(clientSocket, buffer, BUFFER_SIZE, 0);
            if (bytesRead > 0) {
                std::cout << buffer;
                if (strstr(buffer, "WIN") != NULL) {
                    break;
                }
            }
        }
        
        close(clientSocket);
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <server_ip>" << std::endl;
        return 1;
    }
    
    GoldChaseClient client;
    if (!client.connectToServer(argv[1])) {
        return 1;
    }
    
    client.play();
    
    return 0;
}
