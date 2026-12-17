#pragma once

#include <memory>
#include <string>
#include <random>

#include "Connection.h"
#include "MessageParser.h"
#include "Logger.h"

// forward declaration of the classes
class Room;
class MessageProcessor;

/* An enum class representing the state of the client */
enum class ClientState{
    AWAIT_HELLO,
    AWAIT_NICK,
    LOBBY,
    GAME_SETUP,
    WAITING_FOR_SETUP,
    SHIP_PLACEMENT,
    WAITING_FOR_OPPONENT, 
    PLAYING
};

class ClientHandler : public std::enable_shared_from_this<ClientHandler> {
private:
    std::unique_ptr<Connection> connection_;
    const MessageParser& parser_;
    const MessageProcessor& processor_;
    ClientState state_ = ClientState::AWAIT_HELLO;
    std::string nick_;
    std::string token_;
    std::weak_ptr<Room> room_; // weak_ptr so the client doesnt own the room class
    int playerIndex_ = -1;
    int invalidCount_ = 0;
    bool pingSent_ = false;
    int maxInvalid = 3;

public:
    /**
     * @brief Constructs the client handler.
     * @param connection A connection layer for sending and receiving messages
     * @param parser A reference to the message parser.
     * @param processor A reference to the message processor.
     */
    ClientHandler(std::unique_ptr<Connection> connection, const MessageParser& parser, const MessageProcessor& processor);

    /**
     * @brief Gets the flag of the ping.
     * @return Indicator if the ping was already sent.
     */
    bool GetPingSent() const;

    /**
     * @brief Sets the value of the ping sent flag.
     * @param ping The ping value to be set.
     */
    void SetPingSent(bool ping);

    /**
     * @brief Gets the state of the client.
     * @return The state of the client.
     */
    ClientState GetState() const;

    /**
     * @brief Gets the nick of the player.
     * @return The nick of the player.
     */
    const std::string& GetNick() const;

    /**
     * @brief Gets the player's token.
     * @return The players token.
     */
    const std::string& GetToken() const;

    /**
     * @brief Gets the room the player is in. (nullptr = player is in lobby)
     * @return The players room.
     */
    std::shared_ptr<Room> GetRoom() const;

    /**
     * @brief Gets the players index.
     * @return The players index.
     */
    int GetPlayerIndex() const;

    /**
     * @brief Gets the players connection as const.
     * @return The players connection.
     */
    const Connection& GetConnection() const;

    /**
     * @brief Gets the players connection.
     * @return The players connection.
     */
    Connection& GetConnection();

    /**
     * @brief Sets the client state.
     * @param state The state of the client.
     */
    void SetState(ClientState state);

    /**
     * @brief Sets the nick of the player.
     * @param nick The nick to be set for the player.
     */
    void SetNick(const std::string& nick);

    /**
     * @brief Sets the room of the player and his respective index.
     * @param room The room player joined or created.
     * @param playerIndex Players index within the room.
     */
    void SetRoom(std::shared_ptr<Room> room, int playerIndex);

    /**
     * @brief Replaces the players connection after reconnection.
     * @param connection The new connection.
     */
    void ReplaceConnection(std::unique_ptr<Connection> connection);

    /**
     * @brief Processes one message from the client.
     * @param message The message to be processed.
     */
    void ProcessMessage(const std::string& message);

    /**
     * @brief Puts the message to the queue of the connection layer.
     * @param message The message to be sent.
     */
    void SendMessage(const std::string& message);

    /**
     * @brief Generates a random token for the player.
     * @return The genereted token.
     */
    std::string GenerateToken();
};