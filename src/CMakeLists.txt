cmake_minimum_required(VERSION 3.15)
project(BattleshipServer CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
	main.cpp
	ClientHandler.cpp
	Connection.cpp
	GameBoard.cpp
	GameContext.cpp
	Lobby.cpp
	Logger.cpp
	MessageParser.cpp
	MessageProcessor.cpp
	Protocol.cpp
	Room.cpp
	Server.cpp
	Ship.cpp
)

set(HEADER
	ClientHandler.h
	Connection.h
	Coord2D.h
	GameBoard.h
	GameContext.h
	Lobby.h
	Logger.h
	Matrix.h
	MessageParser.h
	MessageProcessor.h
	Protocol.h
	ProtocolError.h
	Room.h
	Server.h
	Ship.h
	Tile.h
)

add_executable(BattleshipServer ${SOURCES} ${HEADERS})