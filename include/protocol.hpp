#pragma once
#include "reply.hpp"
#include <string>
#include <string_view>
#include <vector>

// encode a reply into a string (acting as raw bytes) to send
std::string encode(const Reply &);

std::vector<std::string> decode(std::string_view);
