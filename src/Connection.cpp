#include "Connection.h"

/* Constructs the Connection class. */
Connection::Connection(int socket) : socket_(socket), closed_(false), closeAfterSend_(false), lastRead_(std::chrono::steady_clock::now()) {
    // Get the file status flags (socket like a file descriptor)
    int flags = fcntl(socket_, F_GETFL, 0);
    // Set the status flags and nonblocking flag (close on -1 - error)
    if (flags == -1 || fcntl(socket_, F_SETFL, flags | O_NONBLOCK) == -1) {
        Close();
    }
}

/* Closes the connection. */
Connection::~Connection() {
    Close();
}

/* Gets the socket. */
int Connection::GetSocket() const {
    return socket_;
}

/* Checks if the connection is closed. */
bool Connection::IsClosed() const {
    return closed_;
}

/* Closes the socket. */
void Connection::Close() {
    if (closed_) {
        return;
    }

    closed_ = true;
    close(socket_);
    // set to -1 to be skipped by poll
    socket_ = -1;
}

/* Reads everything from the socket stream. */
void Connection::ReadAvailable() {
    if (closed_) {
        return;
    }

    char buffer[1024];

    ssize_t n = recv(socket_, buffer, sizeof(buffer), 0);

    if (n > 0) {
        inBuffer_.append(buffer, n);
        lastRead_ = std::chrono::steady_clock::now();

        // close the connection in case of too long message
        if (inBuffer_.find('\n') == std::string::npos && inBuffer_.size() > maxLineSize) {
            Close();
        }
    }
    // if client closed connection close the socket
    else if (n == 0) {
        Close();
    }
    // if an error occured close the connection
    else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
        Close();
    }
}

/* Gets one line from the input buffer. (without "\n") */
std::optional<std::string> Connection::NextLine() {
    size_t pos = inBuffer_.find('\n');

    // if no \n was found the whole line is not in the buffer yet
    if (pos == std::string::npos) {
        return std::nullopt;
    }

    // get the line
    std::string line = inBuffer_.substr(0, pos);
    inBuffer_.erase(0, pos + 1);

    // clear any \r from the back
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    // line too long (possible abuse) close the socket
    if (line.size() > maxLineSize) {
        Close();
        return std::nullopt;
    }

    return line;
}

/* Adds a line to the output buffer. */
void Connection::AddToOutput(const std::string& line) {
    if (closed_) {
        return;
    }

    outBuffer_.append(line);
    outBuffer_.append("\n");

    // too many messages in the output buffer (nobody is reading the messages)
    if (outBuffer_.size() >= maxOutputSize) {
        Close();
    }
}

/* Sends the output buffer. */
void Connection::Send() {
    // keep sending from the output buffer until it is empty
    while (!closed_ && !outBuffer_.empty()) {
        // MSG_NOSIGNAL to not crash the server in case of closed connection form the client
        ssize_t n = send(socket_, outBuffer_.data(), outBuffer_.size(), MSG_NOSIGNAL);

        // delete the message from the output buffer
        if (n > 0) {
            outBuffer_.erase(0, n);
        }
        // in case of interrupt keep sending the data
        else if (errno == EINTR) {
            continue;
        }
        // in case of block end the function rest will be sent later
        else if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return;
        }
        // in cace of other errors close the socket
        else {
            Close();
        }
    }

    // If this was the last message, close the connection.
    if (closeAfterSend_ && outBuffer_.empty()) {
        Close();
    }
}

/* Checks if a message is waiting to be sent. */
bool Connection::WantsToWrite() const {
    return !outBuffer_.empty();
}

/* Checks for how long the connection did not receive any data. */
std::chrono::milliseconds Connection::IdleFor() const {
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - lastRead_);
}

/* Closes the socket after sending one last message. */
void Connection::CloseAfterSend() {
    closeAfterSend_ = true;
    Send();
}