/**
 * @file symbol_table.cpp
 * @brief Implementation of SymbolTable methods.
 */
#include "symbol_table.hpp"

namespace logic {

int SymbolTable::intern(const std::string& name) {
    const auto it = index_.find(name);
    if (it != index_.end()) {
        return it->second;
    }
    const int id = static_cast<int>(names_.size());
    names_.push_back(name);
    index_.emplace(name, id);
    return id;
}

std::size_t SymbolTable::approxBytes() const {
    std::size_t bytes = names_.capacity() * sizeof(std::string);
    for (const std::string& s : names_) {
        bytes += s.capacity();
    }
    bytes += index_.size() * (sizeof(std::string) + sizeof(int) + 2 * sizeof(void*));
    return bytes;
}

}  // namespace logic
