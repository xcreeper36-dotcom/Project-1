#pragma once
#include <map>
#include <string>
#include <vector>

struct Entry {
    bool directory = false;
    std::string data;
};

std::string resolve(const std::string& cwd, const std::string& path);
std::string parent(const std::string& path);
std::string basename(const std::string& path);

class Vfs {
    std::map<std::string, Entry> entries{{"/", Entry{true, {}}}};
    void ensureDirectory(const std::string& path);
public:
    void load(const std::string& archive);
    void addArchive(const std::string& name, const Entry& entry);
    void info() const;
    const Entry& get(const std::string& path) const;
    bool exists(const std::string& path) const;
    std::vector<std::string> list(const std::string& path, bool hidden) const;
    void mkdir(const std::string& path, bool parents);
    void remove(const std::string& path, const std::string& cwd, bool recursive, bool force);
};
