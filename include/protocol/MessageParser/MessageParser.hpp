#pragma once

#include "../MessageType.hpp"
#include <string>
#include <unordered_map>
#include <sstream>


struct ParsedMessage{
    MessageType tp;
    std::string payload;
};

ParsedMessage parseMessage(const std::string message);
