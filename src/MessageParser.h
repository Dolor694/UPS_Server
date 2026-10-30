#pragma once

#include <string>
#include <vector>
#include <variant>
#include <unordered_map>
#include <optional>
#include <stdexcept>
#include <ranges>
#include <string_view>
#include <iostream>
#include <regex>

#include "Coord2D.h"
#include "GameBoard.h"

/* An enum class representing the type of message from the client */
enum class MessageType {
    HELLO,
    NICK,
    RECONNECT,
    ROOMLIST,
    JOIN,
    CREATE,
    GAMEMODE,
    SHIPS,
    SHOOT,
    PING,
    QUIT
};

struct NickMessage {
    std::string nick;
};

struct ReconnectMessage {
    std::string token;
};

struct JoinMessage {
    int roomNumber;
};

struct GamemodeMessage {
    bool demo;
};


struct ShipSpec {
    Coord2D start;
    Coord2D end;
};

struct ShipsMessage {
    std::vector<ShipSpec> ships;
    Coord2D mine;
};

struct ShootMessage {
    ShotType type;
    Coord2D coord;
};

/* A struct representing a generic message. */
struct Message {
    MessageType type;
    std::variant<std::monostate, NickMessage, ReconnectMessage, 
                JoinMessage, GamemodeMessage, ShipsMessage, ShootMessage> data;
};

/* An enum class representing the error codes */ 
enum class ErrorCode {
    BAD_FORMAT,
    UNKNOWN_TYPE,
    BAD_VALUE,
    WRONG_STATE
};

// Custom error to throw only one type of exception and still indicating the misstake in message
class ProtocolError : public std::runtime_error {
private:
    ErrorCode code_;

public:
    /**
     * @brief Constructs the ProtocolError.
     * @param code The code of the error.
     * @param what The message of the error.
     */
    ProtocolError(ErrorCode code, const std::string& what) : std::runtime_error(what), code_(code) {}
    
    /**
     * @brief Returns the error code.
     * @return The error code.
     */
    ErrorCode GetCode() const {
        return code_;
    }
};




class MessageParser {
public:
    MessageParser() = default;

    /**
     * @brief Parses the message based on the message type.
     * @param message The message accepted.
     * @return The parsed Message.
     */
    Message ParseMessage(const std::string& message) const;

    /**
     * @brief Splits a string by a delimiter and returns a vector of substrings.
     * @param string The string to be split.
     * @param delimiter The delimiter to split the string by.
     * @return The vector of substrings.
     */
    static std::vector<std::string> SplitString(const std::string& string, const char delimiter);

    /**
     * @brief Checks if a character is alphabetical.
     * @param c The character to be checked.
     * @return True if the character is aphabetical, false otherwise.
     */
    static bool IsAlphabetical(char c);

    /**
     * @brief Checks if a character has numeric value.
     * @param c The character to be checked.
     * @return True if the character is numeric, false otherwise.
     */
    static bool IsNumeric(char c);

    /**
     * @brief Parses string representation of coordinate. (eg. A2 -> 01)
     * @param coord The string representation of coordinate. 
     * @return The coordinate.
     */
    static Coord2D ParseCoord(std::string& coord);

        /**
     * @brief Sanitizes the message.
     * @param message The message to sanitize.
     * @param maxLength Maximal length of the message.
     * @return The sanitized string.
     */
    static std::string SanitizeMessage(const std::string& message, size_t maxLength = 100);

    
private:
    /**
     * @brief Splits the message to type and the rest of the message.
     * @param message The accepted message.
     * @return A pair of message type and the rest of the message.
     */
    std::pair<std::string, std::optional<std::string>> SplitMessage(const std::string& message) const;
};