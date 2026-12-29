#pragma once

#include "database.hpp"
#include "reply.hpp"
#include <string>
#include <vector>

#include <optional>
// dispatch is meant to call the correct database method given the arguments
// And return a Reply which will be encoded then sent over
Reply dispatch(Database &db, const std::vector<std::string> &args);
