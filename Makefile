CXX = g++
CXXFLAGS = -std=c++11 -Wall -pthread

all: server client

server: game_server.cpp
	$(CXX) $(CXXFLAGS) -o game_server game_server.cpp

client: game_client.cpp
	$(CXX) $(CXXFLAGS) -o game_client game_client.cpp

clean:
	rm -f game_server game_client

.PHONY: all clean
