#pragma once

#include <string>
#include <optional>
#include <chrono>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>

class Connection {
private:
static constexpr size_t maxLineSize = 512;
static constexpr size_t maxOutputSize = 64 * 1024;

int socket_;
bool closed_;
bool closeAfterSend_;
std::string inBuffer_;
std::string outBuffer_;
std::chrono::steady_clock::time_point lastRead_;


public:
    /**
     * @brief Constructs the Connection class.
     * @param socket An open socket.
     */
    explicit Connection(int socket);

    /**
     * @brief Closes the connection.
     */
    ~Connection();

    /* Deletes the copy constructor and assignment operator. */
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    /**
     * @brief Gets the socket.
     * @return The opened socket.
     */
    int GetSocket() const;

    /**
     * @brief Checks if the connection is closed.
     * @return True is the connection is closed, false otherwise.
     */
    bool IsClosed() const;

    /**
     * @brief Closes the socket.
     */
    void Close();

    /**
     * @brief Reads everything from the socket stream.
     */
    void ReadAvailable();

    /**
     * @brief Gets one line from the input buffer. (without "\n")
     * @return The line from the buffer.
     */
    std::optional<std::string> NextLine();

    /**
     * @brief Adds a line to the output buffer.
     * @param line The line to be added to the buffer.
     */
    void AddToOutput(const std::string& line);
    
    /**
     * @brief Sends the output buffer.
     */
    void Send();

    /**
     * @brief Checks if a message is waiting to be sent.
     * @return True if message is waiting, False otherwise.
     */
    bool WantsToWrite() const;

    /**
     * @brief Checks for how long the connection did not receive any data.
     * @return The time since last data receive in milliseconds.
     */
    std::chrono::milliseconds IdleFor() const;

    /**
     * @brief Closes the socket after sending one last message.
     */
    void Connection::CloseAfterSend();
};