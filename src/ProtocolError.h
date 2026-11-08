#pragma once

#include <string>
#include <stdexcept>

/* An enum representing the error codes */ 
enum ErrorCode {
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