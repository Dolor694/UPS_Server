CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -g
SRC = $(wildcard src/*.cpp)

server: $(SRC)
	$(CXX) $(CXXFLAGS) -o server $(SRC) -pthread