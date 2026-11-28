/**
 * @file symbol_table.hpp
 * @brief Symbol table mapping propositional variable names to integer IDs and back.
 */
#ifndef LOGIC_SYMBOL_TABLE_HPP
#define LOGIC_SYMBOL_TABLE_HPP

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace logic {

/**
 * @brief Maps propositional variable names to small integer IDs (and back).
 *
 * Interning atom identifiers keeps Token and Node sizes small and turns
 * variable evaluation into a direct vector/array index lookup.
 */
class SymbolTable {
public:
    SymbolTable() = default;

    /**
     * @brief Return the integer ID of @p name, allocating a new ID on first encounter.
     * @param name Name of the propositional atom (e.g., "p", "x1").
     * @return 0-based integer identifier.
     * @par Complexity Amortised O(1).
     */
    int intern(const std::string& name);

    /**
     * @brief Retrieve the name associated with @p id.
     * @param id Valid atom ID previously assigned by intern().
     * @return Reference to the interned name.
     */
    const std::string& name(int id) const {
        return names_[static_cast<std::size_t>(id)];
    }

    /**
     * @brief Total number of distinct interned atoms.
     */
    std::size_t size() const noexcept {
        return names_.size();
    }

    /**
     * @brief Approximate memory footprint of the symbol table on the heap in bytes.
     */
    std::size_t approxBytes() const;

private:
    std::vector<std::string> names_;
    std::unordered_map<std::string, int> index_;
};

}  // namespace logic

#endif  // LOGIC_SYMBOL_TABLE_HPP
