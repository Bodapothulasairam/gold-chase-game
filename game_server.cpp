#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <pthread.h>

#define PORT 8080
#define MAX_PLAYERS 4
#define BOARD_SIZE 10

// Shared memory structure
struct GameState {
    int board[BOARD_SIZE][BOARD_SIZE];
    int playerPositions[MAX_PLAYERS][2];
    int goldPosition[2];
    int playerCount;
    int gameActive;
    pthread_mutex_t mutex;
};

class GoldChaseServer {
private:
    int serverSocket;
    struct sockaddr_in serverAddr;
    GameState* gameState;
    int shmId;
    std::vector<int> clientSockets;
    
public:
    GoldChaseServer() {
        // Create shared memory
        shmId = shmget(IPC_PRIVATE, sizeof(GameState), IPC_CREAT | 0666);
        gameState = (GameState*)shmat(shmId, NULL, 0);
        
        // Initialize game state
        memset(gameState, 0, sizeof(GameState));
        gameState->gameActive = 1;
        gameState->playerCount = 0;
        pthread_mutex_init(&gameState->mutex, NULL);
        
        // Initialize board
        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = 0; j < BOARD_SIZE; j++) {
                gameState->board[i][j] = 0;
            }
        }
        
        // Place gold randomly
        gameState->goldPosition[0] = rand() % BOARD_SIZE;
        gameState->goldPosition[1] = rand() % BOARD_SIZE;
    }
    
    ~GoldChaseServer() {
        shmdt(gameState);
        shmctl(shmId, IPC_RMID, NULL);
    }
    
    bool initialize() {
        serverSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket < 0) {
            std::cerr << "Error creating socket" << std::endl;
            return false;
        }
        
        int opt = 1;
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(PORT);
        
        if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            std::cerr << "Error binding socket" << std::endl;
            return false;
        }
        
        if (listen(serverSocket, MAX_PLAYERS) < 0) {
            std::cerr << "Error listening" << std::endl;
            return false;
        }
        
        std::cout << "Gold Chase Server started on port " << PORT << std::endl;
        return true;
    }
    
    void handleClient(int clientSocket, int playerId) {
        char buffer[1024];
        std::string welcomeMsg = "Welcome Player " + std::to_string(playerId) + "\n";
        send(clientSocket, welcomeMsg.c_str(), welcomeMsg.length(), 0);
        
        while (gameState->gameActive) {
            memset(buffer, 0, sizeof(buffer));
            int bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0);
            
            if (bytesRead <= 0) {
                break;
            }
            
            std::string command(buffer);
            command = command.substr(0, command.find('\n'));
            
            pthread_mutex_lock(&gameState->mutex);
            
            if (command == "MOVE_UP" && gameState->playerPositions[playerId][0] > 0) {
                gameState->playerPositions[playerId][0]--;
            } else if (command == "MOVE_DOWN" && gameState->playerPositions[playerId][0] < BOARD_SIZE - 1) {
                gameState->playerPositions[playerId][0]++;
            } else if (command == "MOVE_LEFT" && gameState->playerPositions[playerId][1] > 0) {
                gameState->playerPositions[playerId][1]--;
            } else if (command == "MOVE_RIGHT" && gameState->playerPositions[playerId][1] < BOARD_SIZE - 1) {
                gameState->playerPositions[playerId][1]++;
            }
            
            // Check if player found gold
            if (gameState->playerPositions[playerId][0] == gameState->goldPosition[0] &&
                gameState->playerPositions[playerId][1] == gameState->goldPosition[1]) {
                std::string winMsg = "YOU WIN! Player " + std::to_string(playerId) + " found the gold!\n";
                send(clientSocket, winMsg.c_str(), winMsg.length(), 0);
                gameState->gameActive = 0;
            } else {
                std::string posMsg = "Position: (" + 
                    std::to_string(gameState->playerPositions[playerId][0]) + "," +
                    std::to_string(gameState->playerPositions[playerId][1]) + ")\n";
                send(clientSocket, posMsg.c_str(), posMsg.length(), 0);
            }
            
            pthread_mutex_unlock(&gameState->mutex);
        }
        
        close(clientSocket);
    }
    
    void run() {
        while (gameState->playerCount < MAX_PLAYERS && gameState->gameActive) {
            struct sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            
            int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientLen);
            if (clientSocket < 0) {
                continue;
            }
            
            int playerId = gameState->playerCount++;
            clientSockets.push_back(clientSocket);
            
            // Initialize player position
            pthread_mutex_lock(&gameState->mutex);
            gameState->playerPositions[playerId][0] = rand() % BOARD_SIZE;
            gameState->playerPositions[playerId][1] = rand() % BOARD_SIZE;
            pthread_mutex_unlock(&gameState->mutex);
            
            // Fork process for each client
            pid_t pid = fork();
            if (pid == 0) {
                // Child process
                close(serverSocket);
                handleClient(clientSocket, playerId);
                exit(0);
            } else if (pid > 0) {
                // Parent process
                close(clientSocket);
            }
        }
        
        // Wait for all child processes
        while (wait(NULL) > 0);
    }
};

int main() {
    signal(SIGCHLD, SIG_IGN); // Ignore zombie processes
    
    GoldChaseServer server;
    if (!server.initialize()) {
        return 1;
    }
    
    server.run();
    
    return 0;
}
