#include "Logger.h"

/* Creates an instance of a logger. */
Logger& Logger::Instance() {
    static Logger instance;
    return instance;
}

/* Initializes the logger with minimum logging level an a file. */
void Logger::Init(const std::string& filepath, LogLevel minLevel) {
    // lock the logger, is used by more threads
    std::lock_guard<std::mutex> lock(mutex_);

    minLevel_ = minLevel;
    file_.open(filepath, std::ios::app);

    if (!file_.is_open()) {
        std::cerr << "Cannot open log file: " << filepath << std::endl;
    }
}

/* Logs a message with a certain level. */
void Logger::Log(LogLevel level, const std::string& message) {
    if (level < minLevel_) {
        return;
    }

    // prepare the line
    std::ostringstream line;
    line << Timestamp() << " [" << LevelName(level) << "] "
         << "[" << std::this_thread::get_id() << "] " << message;

    // lock while writing to the file
    std::lock_guard<std::mutex> lock(mutex_);
    std::cout << line.str() << std::endl;

    // write to the file if it is open
    if (file_.is_open()) {
        file_ << line.str() << std::endl;
    }
}

// PRiVATE FUNCTIONS

/* Gets a string representation of a log level. */
std::string Logger::LevelName(LogLevel level) {
    switch (level) {
        case (LogLevel::ERROR):
            return "ERROR";
        case (LogLevel::WARN):
            return "WARN";
        case (LogLevel::INFO):
            return "INFO";
        case (LogLevel::DEBUG):
            return "DEBUG";
    }

    return "UNKNOWN";
}

/* Gets the current timestamp for the log. */
std::string Logger::Timestamp() {
    auto now = std::chrono::system_clock::now();
    
    return std::format("{:%Y-%m-%d %H:%M:%S}", now);
}