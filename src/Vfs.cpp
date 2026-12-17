#include "Vfs.hpp"
#include "Zip.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
std::vector<std::string> components(const std::string& path) {
    std::istringstream input(path);
    std::vector<std::string> parts;
    std::string part;
    while (std::getline(input, part, '/')) {
        if (!part.empty()) parts.push_back(part);
    }
    return parts;
}
}

std::string resolve(const std::string& cwd, const std::string& path) {
    auto parts = path.starts_with('/') ? std::vector<std::string>{} : components(cwd);
    for (const auto& part : components(path)) {
        if (part == ".") continue;
        if (part == "..") {
            if (!parts.empty()) parts.pop_back();
        } else {
            parts.push_back(part);
        }
    }
    std::string result;
    for (const auto& part : parts) result += "/" + part;
    return result.empty() ? "/" : result;
}

std::string parent(const std::string& path) {
    auto pos = path.find_last_of('/');
    auto result = path.substr(0, pos);
    return result.empty() ? "/" : result;
}

std::string basename(const std::string& path) {
    return path.substr(path.find_last_of('/') + 1);
}

bool Vfs::exists(const std::string& path) const { return entries.contains(path); }

const Entry& Vfs::get(const std::string& path) const {
    if (!exists(path)) throw std::runtime_error("No such path: " + path);
    return entries.at(path);
}

void Vfs::ensureDirectory(const std::string& path) {
    std::vector<std::string> pending;
    auto current = path;
    while (!exists(current)) {
        pending.push_back(current);
        current = parent(current);
    }
    if (!get(current).directory) throw std::runtime_error("Not a directory: " + current);
    for (auto it = pending.rbegin(); it != pending.rend(); ++it) {
        entries.emplace(*it, Entry{true, {}});
    }
}

void Vfs::addArchive(const std::string& name, const Entry& entry) {
    if (name.empty() || name.starts_with('/') || name.find_first_of("\\:") != std::string::npos) {
        throw std::runtime_error("Unsafe ZIP path: " + name);
    }
    for (const auto& part : components(name)) {
        if (part == "." || part == "..") throw std::runtime_error("Unsafe ZIP path: " + name);
    }
    auto path = resolve("/", name);
    if (entry.directory) {
        ensureDirectory(path);
        return;
    }
    ensureDirectory(parent(path));
    if (!entries.emplace(path, entry).second) throw std::runtime_error("Duplicate ZIP path: " + name);
}

void Vfs::load(const std::string& archive) {
    if (!archive.empty()) readZip(archive, *this);
}

void Vfs::info() const {
    for (const auto& [path, entry] : entries) {
        std::cout << (entry.directory ? "dir " : "file ") << path;
        if (!entry.directory) std::cout << " (" << entry.data.size() << " bytes)";
        std::cout << '\n';
    }
}

std::vector<std::string> Vfs::list(const std::string& path, bool hidden) const {
    if (!get(path).directory) return {basename(path)};
    std::vector<std::string> result;
    for (const auto& [name, entry] : entries) {
        if (name == path || parent(name) != path) continue;
        const auto label = basename(name);
        if (!hidden && label.starts_with('.')) continue;
        result.push_back(label + (entry.directory ? "/" : ""));
    }
    return result;
}

void Vfs::mkdir(const std::string& path, bool parents) {
    if (parents) {
        ensureDirectory(path);
        return;
    }
    if (exists(path)) throw std::runtime_error("Path already exists: " + path);
    if (!get(parent(path)).directory) throw std::runtime_error("Not a directory: " + parent(path));
    entries.emplace(path, Entry{true, {}});
}

void Vfs::remove(const std::string& path, const std::string& cwd, bool recursive, bool force) {
    if (path == "/" || path == cwd || cwd.starts_with(path + "/")) {
        throw std::runtime_error("Cannot remove root or current directory");
    }
    if (!exists(path)) {
        if (force) return;
        throw std::runtime_error("No such path: " + path);
    }
    if (get(path).directory && !recursive) throw std::runtime_error("rm: directory requires -r");
    const auto prefix = path + "/";
    auto it = entries.lower_bound(prefix);
    while (it != entries.end() && it->first.starts_with(prefix)) it = entries.erase(it);
    entries.erase(path);
}
