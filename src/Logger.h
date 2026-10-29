#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <chrono>
#include <format>
#include <iostream>
#include <utility>
#include <thread>

enum class LogLevel {
    ERROR,
    WARN,
    INFO,
    DEBUG
};

class Logger {
private:
    std::ofstream file_;
    LogLevel minLevel_ = LogLevel::INFO;
    std::mutex mutex_;


public:
    /**
     * @brief Creates an instance of a logger.
     * @return The logger.
     */
    static Logger& Instance();

    /**
     * @brief Initializes the logger with minimum logging level an a file.
     * @param filepath The relative path to the log file.
     * @param minimalLevel The minimal level for the logger.
     */
    void Init(const std::string& filepath, LogLevel minimalLevel = LogLevel::INFO);

    /**
     * @brief Logs a message with a certain level.
     * @param level The log level of the message.
     * @param message The message to be logged.
     */
    void Log(LogLevel level, const std::string& message);

    /* All loggers call the log function to log a message with certain level. */
    void Debug(const std::string& message) {
        Log(LogLevel::DEBUG, message);
    }
    void Info(const std::string& message)  {
        Log(LogLevel::INFO, message);
    }
    void Warn(const std::string& message)  {
        Log(LogLevel::WARN, message);
    }
    void Error(const std::string& message) {
        Log(LogLevel::ERROR, message);
    }

    // Delete copy constructor and "=" operator to forbid copies
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;


private:
    /**
     * @brief Creates the logger.
     */
    Logger() = default;

    /**
     * @brief Gets a string representation of a log level.
     * @param level The logged level.
     */
    static std::string LevelName(LogLevel level);

    /**
     * @brief Gets the current timestamp for the log.
     */
    static std::string Timestamp();

    /**
     * @brief Sanitizes the message.
     * @param message The message to sanitize.
     * @param maxLength Maximal length of the message.
     * @return The sanitized string.
     */
    static std::string SanitizeMessage(const std::string& message, size_t maxLength = 100);
};