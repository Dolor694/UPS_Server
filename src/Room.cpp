#include "Room.h"

#include "ClientHandler.h"

Room::Room(int id) : id_(id) {}

int Room::GetId() const {
    return id_;
}

int Room::GetPlayerCount() const {
    int count = 0;

    // count the players
    for (const auto& slot : players_) {
        if (!slot.expired()) {
            ++count;
        }
    }

    return count;
}

RoomState Room::GetPhase() const {
    return phase_;
}

std::string Room::GetOwnerNick() const {
    for (auto player : players_) {
        if (!player.expired()) {
            return player.lock()->GetNick();
        }
    }

    return "";
}

std::shared_ptr<ClientHandler> Room::GetOpponent(const ClientHandler& player) const {
    if (!IsFull()) {
        return nullptr;
    }

    int index = player.GetPlayerIndex();

    if (index != 0 && index != 1) {
        return nullptr;
    }

    return players_[index ^ 1].lock();
}

bool Room::IsFull() const {
    return (GetPlayerCount() >= 2);
}

int Room::AddPlayer(const std::shared_ptr<ClientHandler>& player) {
    // Can't add to a full room
    if (IsFull()) {
        return -1;
    }

    for (size_t i = 0; i < players_.size(); ++i) {
        if (players_[i].expired()) {
            players_[i] = player;
            return static_cast<int>(i);
        }
    }

    return -1;
}

bool Room::RemovePlayer(const std::shared_ptr<ClientHandler>& player) {
    if (!player || GetPlayerCount() <= 0) {
        return false;
    }

    for (size_t i = 0; i < players_.size(); ++i) {
        
        std::shared_ptr<ClientHandler> current = players_[i].lock();

        if (!current) {
            continue;
        }

        // if the reference is the same release the reference
        if (player.get() == current.get()) {
            players_[i].reset();
            return true;
        }
    }

    // player not found
    return false;
}

void Room::SetGamemode(ClientHandler& from, const GamemodeMessage& message) {
    if (&from != players_[0].lock().get()) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Only the owner can set the game");
    }

    if (phase_ != RoomState::WAITING_FOR_PLAYER && phase_ != RoomState::SETUP) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Game already set up");
    }

    settings_.demo = message.demo;
}

void Room::SetShips(ClientHandler& from, const ShipsMessage& message) {
    if (phase_ != RoomState::PLACEMENT || !game_) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Not in ship placement");
    }

    int index = from.GetPlayerIndex();

    if (shipsPlaced_[index]) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Ships already placed");
    }

    // create the ships
    std::vector<std::shared_ptr<Ship>> ships;
    for (auto& spec : message.ships) {
        ships.emplace_back(std::make_unique<Ship>(spec.start, spec.end));
    }

    // try to place the fleet
    ShipPlacementOutcome outcome = game_->PlaceFleet(index, ships, message.mine);
    if (outcome != ShipPlacementOutcome::SUCCESS) {
        throw ProtocolError(ErrorCode::BAD_VALUE, ToString(outcome));
    }

    shipsPlaced_[index] = true;
    from.SetState(ClientState::WAITING_FOR_SETUP);

    if (shipsPlaced_[0] && shipsPlaced_[1]) {
        //TODO: Send the ready message and the turn to a player
    }
}

void Shoot(ClientHandler& from, const ShootMessage& message) {
    //TODO: Implement the method
}

// PRIVATE FUNCTIONS

std::string Room::ToString(const ShipPlacementOutcome& outcome) {
    static const std::unordered_map<ShipPlacementOutcome, std::string> map = { {ShipPlacementOutcome::SUCCESS, "Success"},
                                                                               {ShipPlacementOutcome::OUT_OF_BOUNDS, "Out of bounds"},
                                                                               {ShipPlacementOutcome::SHIP_OVER_SHIP, "Ship placed over ship"},
                                                                               {ShipPlacementOutcome::MINE_OVER_SHIP, "Mine placed over ship"},
                                                                               {ShipPlacementOutcome::WRONG_AMOUNT_OF_SHIPS, "Wrong ammount of ships"},
                                                                               {ShipPlacementOutcome::WRONG_SHIP_LENGTHS, "Wrong ship lengths of the ships"} };
    
    auto out = map.find(outcome);
    
    if (out != map.end()) {
        return out->second;
    }

    return "Unknown error";
}