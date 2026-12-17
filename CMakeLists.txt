cmake_minimum_required(VERSION 3.15)
project(BattleshipServer CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
	src/main.cpp
	src/ClientHandler.cpp
	src/Connection.cpp
	src/GameBoard.cpp
	src/GameContext.cpp
	src/Lobby.cpp
	src/Logger.cpp
	src/MessageParser.cpp
	src/MessageProcessor.cpp
	src/Protocol.cpp
	src/Room.cpp
	src/Server.cpp
	src/Ship.cpp
)

set(HEADER
	src/ClientHandler.h
	src/Connection.h
	src/Coord2D.h
	src/GameBoard.h
	src/GameContext.h
	src/Lobby.h
	src/Logger.h
	src/Matrix.h
	src/MessageParser.h
	src/MessageProcessor.h
	src/Protocol.h
	src/ProtocolError.h
	src/Room.h
	src/Server.h
	src/Ship.h
	src/Tile.h
)

add_executable(BattleshipServer ${SOURCES} ${HEADERS})