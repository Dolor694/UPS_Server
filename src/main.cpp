#include <iostream>
#include <string>
#include <unistd.h>
#include <fstream>
#include <unordered_map>
#include <stdexcept>
#include <memory>
#include <csignal>
#include <format>

#include "MessageParser.h"
#include "Server.h"
#include "Logger.h"

/**
 * @brief Loads the configuration settings from the file.
 * @param filepath The path to the configuration file.
 * @return The configuration.
 */
Config LoadConfig(const std::string& filepath) {
    std::ifstream config(filepath);

    if (!config.is_open()) {
        throw std::invalid_argument("Failed to open server configuration!");
    }

    Config configuration;
    std::string line;

    while (getline(config, line)) {
        std::vector splitLine = MessageParser::SplitString(line, '=');

        if (splitLine.size() != 2) {
            throw std::invalid_argument("Unknown configuration format!");
        }

        if (splitLine[0] == "ip") {
            configuration.ip = splitLine[1];
        }
        else if (splitLine[0] == "port") {
            configuration.port = std::stoi(splitLine[1]);
        }
        else if (splitLine[0] == "max_rooms") {
            configuration.maxRooms = std::stoi(splitLine[1]);
        }
        else {
            throw std::invalid_argument("Unknown configuration value!");
        }

    }
    
    return configuration;
}


// Atomic value to signalize stop to the server
volatile sig_atomic_t serverStop = 0;
// Set the server stop flag to 1
void OnSignal(int) {
    serverStop = 1;
}

int main(int argc, char** argv) {
    // sanity check
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << "<config filepath>" << std::endl;
        return EXIT_FAILURE;
    }
    Config serverConfiguration;

    // load the server configuration
    try {
        serverConfiguration = LoadConfig(argv[1]);
    }
    catch (std::exception& ex) {
        std::cerr << std::format("Error: {}\n", ex.what());
        return EXIT_FAILURE;
    }

    // set the signal of broke pipe to ignore (prevents crashing if write to a
    // closed socked occurs)
    signal(SIGPIPE, SIG_IGN); 
    // sets the interupt function to switch the serverStop flag (ctrl+C will stop the server)
    signal(SIGINT, OnSignal);

    // create the instance of the logger
    Logger::Instance().Init("server.log");

    // create and run the server
    std::cout << std::format("Server is listenning on {}:{}", serverConfiguration.ip, serverConfiguration.port) << std::endl;
    std::unique_ptr<Server> server = std::make_unique<Server>(serverConfiguration);
    server->Run();

    return EXIT_SUCCESS;
}