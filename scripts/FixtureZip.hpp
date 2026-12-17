#pragma once
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

using FixtureFiles = std::vector<std::pair<std::string, std::string>>;
enum class Compression { Stored, Deflated };

void writeFixture(const std::filesystem::path& path, const FixtureFiles& files,
                  Compression compression = Compression::Stored);
