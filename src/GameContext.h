#pragma once

#include <string>
#include <map>

#include "GameBoard.h"

class GameContext {
public:
    GameContext(std::string playerName1, std::string playerName2);

private:
    std::string player1_;
    std::string player2_;
    std::map<std::string, GameBoard> playerBoards_;
    //TODO: Implement the cooldown class;
    //std::map<std::string, Cooldown> cooldowns_;
    bool turn_;
    bool demo_;
};