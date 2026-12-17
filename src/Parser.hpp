#pragma once
#include <string>
#include <vector>

using Args = std::vector<std::string>;
Args parse(const std::string& line);
