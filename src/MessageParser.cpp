#include "MessageParser.h"

// Parse function blueprint
using ParseFunction = Message (*)(const std::optional<std::string>& payload);

// A template for parse function without parameters
template <MessageType T>
Message ParseNoArgs(const std::optional<std::string>& payload) {
    // no payload is expected in functions without arguments
    if (payload) {
        throw ProtocolError(ErrorCode::BAD_FORMAT, "Unexpected parameters");
    }
    
    return Message{T, std::monostate{}};
}

Message ParseNick(const std::optional<std::string>& payload) {
    if (!payload) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Empty name");
    }

    std::string name = payload.value();
    
    if (name.size() > 30) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Name too long");
    }

    for (char& c : name) {
        // Check for valid characters
        if (!MessageParser::IsAlphabetical(c) && !MessageParser::IsNumeric(c) && c != '_'){
            throw ProtocolError(ErrorCode::BAD_VALUE, "Name has invalid characters");
        }
    }

    NickMessage nickMessage{name};

    return Message{MessageType::NICK, nickMessage};
}

Message ParseReconnect(const std::optional<std::string>& payload) {
    if (!payload) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "No token for reconnection");
    }

    std::string token = payload.value();

    if (token.size() > 30) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Token too long");
    }

    ReconnectMessage reconnectMessage{token};

    return Message{MessageType::RECONNECT, reconnectMessage};
}

Message ParseJoin(const std::optional<std::string>& payload) {
    if (!payload) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Room number empty");
    }

    std::string stringRoomNumber = payload.value();

    int roomNumber;

    try {
        roomNumber = std::stoi(stringRoomNumber);
    }
    catch (std::exception& ex) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Room number not numeric");
    }    

    if (roomNumber <= 0) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Room number negative");
    }

    JoinMessage joinMessage{roomNumber};

    return Message{MessageType::JOIN, joinMessage};
}

Message ParseGamemode(const std::optional<std::string>& payload) {
    if (!payload) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "No gamemode chosen");
    }

    std::string stringDemo = payload.value();

    bool demo;

    if (stringDemo == "DEMO") {
        demo = true;
    }
    else if (stringDemo == "STD") {
        demo = false;
    }
    else {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid demo value");
    }

    GamemodeMessage gamemodeMessage{demo};

    return Message{MessageType::GAMEMODE, gamemodeMessage};
}

Message ParseShips(const std::optional<std::string>& payload) {
    if (!payload) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "No ships entered");
    }

    std::string fleet = payload.value();

    // Split to -> (A1,A3;B1,B4;...) (MINE;C3)
    std::vector<std::string> fleetMine = MessageParser::SplitString(fleet, '|');

    if (fleetMine.size() != 2) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Missing ships or mine");
    }

    // Split to -> (A1,A3) (B1,B4)...
    std::vector<std::string> fleetPositions = MessageParser::SplitString(fleetMine[0], ';');
    // Split to -> (MINE) (C3)
    std::vector<std::string> minePosition = MessageParser::SplitString(fleetMine[1], ';');


    if (fleetPositions.size() > 10) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Too many ships");
    }
    if (minePosition.size() != 2 || minePosition[0] != "MINE") {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Invailid mine data");
    }

    std::vector<ShipSpec> ships;

    for (auto& oneShip : fleetPositions) {
        std::vector<std::string> shipData = MessageParser::SplitString(oneShip, ',');
        // Check for starting and ending position of the ship
        if (shipData.size() != 2) {
            throw ProtocolError(ErrorCode::BAD_VALUE, "Invailid coordinates of a ship");
        }

        Coord2D start = MessageParser::ParseCoord(shipData[0]);
        Coord2D end = MessageParser::ParseCoord(shipData[1]);

        // Check for ships that are not vertical or horizontal
        if (start.mRow != end.mRow && start.mCol != end.mCol) {
            throw ProtocolError(ErrorCode::BAD_VALUE, "Invailid coordinates of a ship");
        }

        ships.emplace_back(ShipSpec{start, end});
    }

    Coord2D mineCoord = MessageParser::ParseCoord(minePosition[1]);

    ShipsMessage shipsMessage{ships, mineCoord};

    return Message{MessageType::SHIPS, shipsMessage};
}


Message ParseShoot(const std::optional<std::string>& payload) {
    static const std::unordered_map<std::string, ShotType> shotMap = {{ "STD", ShotType::SINGLE }, {"AREA", ShotType::AREA_3X3},
                                                                      { "VERT", ShotType::LINE_VERT }, { "HORIZ", ShotType::LINE_HORIZ },
                                                                      { "RADAR", ShotType::RADAR_3X3 }};

    if (!payload) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "No shoot data");
    }

    std::string shot = payload.value();

    std::vector<std::string> shotData = MessageParser::SplitString(shot, ',');

    if (shotData.size() != 2) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid shot data");
    }

    auto shotType = shotMap.find(shotData[0]);

    if (shotType == shotMap.end()) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Unknown shot type");
    }

    ShotType typeOfShot = shotType->second;
    Coord2D shotCoord = MessageParser::ParseCoord(shotData[1]);

    ShootMessage shootMessage{typeOfShot, shotCoord};

    return Message{MessageType::SHOOT, shootMessage};
}

// Map function pointers to the message type (avoiding if-else)
const std::unordered_map<std::string, ParseFunction> parserMap = {
    { "HELLO", ParseNoArgs<MessageType::HELLO> },
    { "PING", ParseNoArgs<MessageType::PING> },
    { "PONG", ParseNoArgs<MessageType::PONG> },
    { "ROOMLIST", ParseNoArgs<MessageType::ROOMLIST> },
    { "CREATE", ParseNoArgs<MessageType::CREATE> },
    { "QUIT", ParseNoArgs<MessageType::QUIT> },
    { "NICK", ParseNick },
    { "RECONNECT", ParseReconnect },
    { "JOIN", ParseJoin },
    { "GAMEMODE", ParseGamemode },
    { "SHIPS", ParseShips },
    { "SHOOT", ParseShoot }
};




/*** THE MESSAGE PARSER CLASS ***/

/* Parses the message based on the message type. */
Message MessageParser::ParseMessage(const std::string& message) const {
    auto [messageType, payload] = SplitMessage(message);

    auto parseFunction = parserMap.find(messageType);

    // invalid type, throw the error
    if (parseFunction == parserMap.end()) {
        throw ProtocolError(ErrorCode::UNKNOWN_TYPE, "Unknown message type");
    }

    return parseFunction->second(payload);
}

/* Splits a string by a delimiter and returns a vector of substrings. */
std::vector<std::string> MessageParser::SplitString(const std::string& string, const char delimiter) {
    std::vector<std::string> result;
    size_t start = 0;
    size_t end = string.find(delimiter);

    while (end != std::string::npos) {
        result.push_back(string.substr(start, end - start));
        start = end + 1;
        end = string.find(delimiter, start);
    }

    result.push_back(string.substr(start));
    
    return result;
}

/* Checks if a character is alphabetical. */
bool MessageParser::IsAlphabetical(char c) {
    return (c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z');
}

/* Checks if a character has numeric value. */
bool MessageParser::IsNumeric(char c) {
    return (c >= '0' && c <= '9');
}

/* Parses string representation of coordinate. (eg. A2 -> 01) */
Coord2D MessageParser::ParseCoord(std::string& coord) {
    if (coord.empty()) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Empty coordinate value");
    }

    // regex for the coordinate format
    static const std::regex pattern("^[A-Z][0-9]0?$");

    if (!std::regex_match(coord, pattern)) {
        throw ProtocolError(ErrorCode::BAD_FORMAT, "Invalid coordinate format");
    }

    char rowChar = coord[0];
    coord.erase(coord.begin());

    rowChar -= 'A';
    int row = static_cast<int>(rowChar);

    if (row < 0 || row > 9) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid row value in coordinate");
    }

    int col;

    try {
        col = std::stoi(coord) - 1;
    }
    catch (std::exception& ex) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid column value in coordinate");
    }

    if (col < 0 || col > 9) {
        throw ProtocolError(ErrorCode::BAD_VALUE, "Invalid column value in coordinate");
    }

    return Coord2D(static_cast<size_t>(row), static_cast<size_t>(col));
}

/* Sanitizes the message. */
std::string MessageParser::SanitizeMessage(const std::string& message, size_t maxLength) {
    std::string out;
    for (char c : message.substr(0, maxLength)) {
        out += (c >= 32 && c < 127) ? c : '?';
    }

    return out;
}

// PRIVATE FUNCTIONS //

/* Splits the message to type and the rest of the message. */
std::pair<std::string, std::optional<std::string>> MessageParser::SplitMessage(const std::string& message) const {
    if (message.empty()) {
        throw ProtocolError(ErrorCode::BAD_FORMAT, "Empty message");
    }

    size_t position = message.find('|');

    // if no '|' is find, the message is just the type.
    if (position == std::string::npos) {
        return std::pair(message, std::nullopt);
    }

    // extract the message type
    std::string messageType = message.substr(0, position);

    // extract the rest of the message
    std::string cutMessage = message.substr(position + 1);

    // accidental '|' at the end of message with no data
    if (cutMessage == "") {
        return std::pair(messageType, std::nullopt);
    }

    return std::pair(messageType, cutMessage);
}