#include "Room.h"

#include "ClientHandler.h"
#include "Protocol.h"

/* Constructs the game room. */
Room::Room(int id) : id_(id) {}

/* Gets the room id. */
int Room::GetId() const {
    return id_;
}

/* Gets the player count. */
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

/* Checks if the game is demo. */
bool Room::IsGameDemo() const {
    return settings_.demo;
}

/* Gets the phase of the room. */
RoomState Room::GetPhase() const {
    return phase_;
}

/* Gets the nick of the owner. */
std::string Room::GetOwnerNick() const {
    if (ownerIndex_ < 0 || ownerIndex_ >= static_cast<int>(players_.size())) {
        return "";
    }

    std::shared_ptr<ClientHandler> owner = players_[ownerIndex_].lock();
    return owner ? owner->GetNick() : "";
}

/* Gets the game context of the room. */
const std::unique_ptr<GameContext>& Room::GetGameContext() const {
    return game_;
}

/* Gets the opponent. */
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

/* Gets the starting player. */
std::shared_ptr<ClientHandler> Room::GetStartingPlayer() const {
    return players_[0].lock();
}

/* Gets the index of the player in the room. */
int Room::GetPlayerIndex(const ClientHandler& player) const {
    for (size_t i = 0; i < players_.size(); ++i) {
        std::shared_ptr<ClientHandler> locked = players_[i].lock();

        if (locked && locked.get() == &player) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

/* Checks if the room has a certain token. */
bool Room::HasToken(const std::string& token) const {
    return tokens_[0] == token || tokens_[1] == token;
}

/* Checks if the room if full. */
bool Room::IsFull() const {
    return (GetPlayerCount() >= 2);
}

/* Checks if both players has set their ships. */
bool Room::AreAllShipsSet() const {
    return (shipsPlaced_[0] && shipsPlaced_[1]);
}

/* Adds a player to the room. */
int Room::AddPlayer(const std::shared_ptr<ClientHandler>& player) {
    // Can't add to a full room
    if (IsFull()) {
        return -1;
    }

    for (size_t i = 0; i < players_.size(); ++i) {
        if (players_[i].expired()) {
            players_[i] = player;
            tokens_[i] = player->GetToken();
            return static_cast<int>(i);
        }
    }

    return -1;
}

/* Removes a player from the room. */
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
            tokens_[i].clear();
            return true;
        }
    }

    // player not found
    return false;
}

/* Sets the gamemode of the game. (demo/standard) */
void Room::SetGamemode(ClientHandler& from, const GamemodeMessage& message) {
    if (from.GetPlayerIndex() != ownerIndex_) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Only the room owner can set the game");
    }

    if (phase_ != RoomState::WAITING_FOR_PLAYER && phase_ != RoomState::SETUP) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "Game already set up");
    }

    // Set the demo
    settings_.demo = message.demo;
    phase_ = RoomState::PLACEMENT;

    // Create the game
    game_ = std::make_unique<GameContext>(settings_, players_[0].lock()->GetNick(), players_[1].lock()->GetNick());
    game_->SetDemo(message.demo);
}

/* Sets the ships of a player. */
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

    // Set the room phase to playing
    if (AreAllShipsSet()) {
        phase_ = RoomState::PLAYING;
    }
}

/* Shoots to the board of the other player. */
ShotReport Room::Shoot(ClientHandler& from, const ShootMessage& message) {
    if (phase_ != RoomState::PLAYING || !game_) {
        throw ProtocolError(ErrorCode::WRONG_STATE, "The game is not running");
    }

    // Shoot
    ShotReport report = game_->Shoot(message.coord, message.type);

    if (report.outcome != ShotOutcome::SHOT_SUCCESS) {
        throw ProtocolError(ErrorCode::BAD_VALUE, ToString(report.outcome));
    }

    return report;
}

/* Checks if the game is over. */
bool Room::IsGameOver() const {
    return game_->IsOver();
}

/* Checks if the timeout for the disconnection has ran out. */
void Room::CheckDisconnectTimeout() {
    if (!isWaitingForReconnect_ || phase_ != RoomState::WAITING_FOR_DISCONNECTED) {
        return;
    }

    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - disconnectTime_).count();

    if (elapsed < 30) {
        return;
    }

    // If the player hasn't reconnected in time end the game
    int winnerIndex = disconnectedPlayerIndex_ ^ 1;
    std::shared_ptr<ClientHandler> winner = players_[winnerIndex].lock();

    if (winner) {
        winner->SendMessage(Protocol::Over(true));
        winner->SetState(ClientState::LOBBY);
        winner->SetRoom(nullptr, -1);
    }

    phase_ = RoomState::FINISHED;
    isWaitingForReconnect_ = false;

    RemovePlayer(winner);
}

/* Handles a disconnect outside an active game. */
void Room::HandleDisconnect(const ClientHandler& player) {
    int index = GetPlayerIndex(player);
    if (index != 0 && index != 1) {
        return;
    }

    std::shared_ptr<ClientHandler> opponent = GetOpponent(player);

    players_[index].reset();
    tokens_[index].clear();

    game_.reset();
    shipsPlaced_ = {false, false};
    isWaitingForReconnect_ = false;
    disconnectedPlayerIndex_ = -1;
    phase_ = RoomState::WAITING_FOR_PLAYER;

    if (opponent) {
        ownerIndex_ = opponent->GetPlayerIndex();
        opponent->SendMessage(Protocol::DisconnectLeft());
        opponent->SetState(ClientState::LOBBY);
    }
}

/* Handles the disconnect of the player during an active game. */
void Room::HandleInGameDisconnect(const ClientHandler& player) {
    if (phase_ != RoomState::PLAYING) {
        return;
    }

    int index = player.GetPlayerIndex();
    if (index != 0 && index != 1) {
        return;
    }

    // Set the values indicating the disconnection
    disconnectedPlayerIndex_ = index;
    isWaitingForReconnect_ = true;
    disconnectTime_ = std::chrono::steady_clock::now();
    phase_ = RoomState::WAITING_FOR_DISCONNECTED;

    Logger::Instance().Warn("ROOM " + std::to_string(id_) + " player " + std::to_string(index) +
                        " disconnected, waiting 30s for reconnect");

    // Notify the opponent
    std::shared_ptr<ClientHandler> opponent = GetOpponent(player);
    if (opponent) {
        opponent->SendMessage(Protocol::DisconnectTimeout(30));
    }
}

/* Handles the reconnection of the player. */
void Room::HandleReconnect(std::shared_ptr<ClientHandler> player, const std::string& token) {
    if (!isWaitingForReconnect_ || phase_ != RoomState::WAITING_FOR_DISCONNECTED) {
        return;
    }

    // Determine player index based on token
    int index = -1;
    if (tokens_[0] == token) {
        index = 0;
    } 
    else if (tokens_[1] == token) {
        index = 1;
    }

    if (index != disconnectedPlayerIndex_) {
        return;
    }

    // Restore room state and clear disconnect flags
    isWaitingForReconnect_ = false;
    disconnectedPlayerIndex_ = -1;
    phase_ = RoomState::PLAYING;

    Logger::Instance().Info("ROOM " + std::to_string(id_) + " player " + std::to_string(index) +
                        " reconnected");

    // Update the room's weak_ptr reference to the new client handler
    players_[index] = player;

    // Set room and player index on the client handler
    player->SetRoom(shared_from_this(), index);
    player->SetState(ClientState::PLAYING);

    // Send recovered game state to the reconnected player
    if (game_) {
        player->SendMessage(Protocol::Recover(*game_, index));
    }

    // Notify the opponent
    std::shared_ptr<ClientHandler> opponent = GetOpponent(*player);
    if (opponent) {
        opponent->SendMessage(Protocol::OpponentOnline()); 
    }
}

/* Resets the room to the initial state. */
void Room::ResetGame() {
    phase_ = RoomState::SETUP;
    game_.reset();
    
    // Reset ship placement flags
    shipsPlaced_[0] = false;
    shipsPlaced_[1] = false;
}

// PRIVATE FUNCTIONS

/* Transforms the ship placement outcome to string. */
std::string Room::ToString(const ShipPlacementOutcome& outcome) {
    static const std::unordered_map<ShipPlacementOutcome, std::string> map = {
        { ShipPlacementOutcome::SUCCESS, "Success" },
        { ShipPlacementOutcome::OUT_OF_BOUNDS, "Out of bounds" },
        { ShipPlacementOutcome::SHIP_OVER_SHIP, "Ship placed over ship" },
        { ShipPlacementOutcome::MINE_OVER_SHIP, "Mine placed over ship" },
        { ShipPlacementOutcome::WRONG_AMOUNT_OF_SHIPS, "Wrong ammount of ships" },
        { ShipPlacementOutcome::WRONG_SHIP_LENGTHS, "Wrong ship lengths of the ships" }
    };
    
    auto out = map.find(outcome);
    
    if (out != map.end()) {
        return out->second;
    }

    return "Unknown error";
}

/* Transforms the shot outcome to string. */
std::string Room::ToString(const ShotOutcome& outcome) {
    static const std::unordered_map<ShotOutcome, std::string> map = {
        { ShotOutcome::SHOT_SUCCESS, "Success" },
        { ShotOutcome::ON_COOLDOWN, "Shot type is on cooldown" },
        { ShotOutcome::SHOT_OUT_OF_BOUNDS, "Shot out of bounds" },
        { ShotOutcome::WHOLE_FOOTPRINT_SHOT, "Tiles already shot" }
    };

    auto out = map.find(outcome);
    
    if (out != map.end()) {
        return out->second;
    }

    return "Unknown error";
}