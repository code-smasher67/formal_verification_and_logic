/**
 * @file dimacs.hpp
 * @brief Reading DIMACS `.cnf` benchmark files (SAT competition format) and turning them into
 *        fully parenthesised infix formulas for the parse-tree pipeline.
 *
 * A CNF file lists clauses as lines of non-zero integers terminated by `0`
 * (`3 -1 0` is the clause x3 + ~x1). The corresponding formula is the conjunction of
 * the clauses, each clause being the disjunction of its literals, e.g. for `1 -2 0  2 3 0`:
 * `((x1 + ~x2) * (x2 + x3))`.
 */
#ifndef DIMACS_HPP
#define DIMACS_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "symbol_table.hpp"

namespace logic {

/**
 * @brief A CNF formula in flat (cache-friendly) storage.
 *
 * Clause @c i occupies `lits[ends[i-1] .. ends[i])` (with `ends[-1] = 0`); a literal is `+v` or `-v`
 * for variable `v >= 1`.
 */
struct Cnf {
    int numVars = 0;                  ///< variables announced in the `p cnf` line (or the largest index seen)
    std::vector<int> lits;            ///< all literals, clause after clause
    std::vector<std::size_t> ends;    ///< one-past-the-end offset of every clause inside #lits

    /** @brief Number of clauses. */
    std::size_t numClauses() const { return ends.size(); }

    /**
     * @brief Independent oracle: is the CNF satisfied by @p valueOfVar ?
     * @param valueOfVar  valueOfVar[v] is the 0/1 value of variable v (index 0 unused)
     */
    bool eval(const std::vector<std::uint8_t>& valueOfVar) const;
};

/** @brief How clauses / literals are bracketed when the formula text is generated. */
enum class Shape {
    Chain,     ///< left-nested `(((a + b) + c) + d)` - tree height grows linearly with the clause count
    Balanced   ///< halves are bracketed recursively - tree height is O(log n)
};

/**
 * @brief Parse a DIMACS CNF file.
 *
 * Handles comment lines (`c ...`), the header `p cnf <vars> <clauses>`, clauses spanning several lines,
 * and the `%` terminator that some SATLIB files use. The header counts are not trusted: the clauses
 * actually present are returned.
 * @throws std::runtime_error if the file cannot be opened or contains no clause
 * @par Complexity  O(file size).
 */
Cnf readDimacs(const std::string& path);

/**
 * @brief Generate the infix formula text of a CNF (fully parenthesised, atoms named `x1`, `x2`, ...).
 *
 * An empty clause (which is unsatisfiable) is written `(x1 * ~x1)`.
 * @param cnf    the clauses
 * @param shape  Shape::Chain or Shape::Balanced bracketing
 * @par Complexity  O(size of output).
 */
std::string cnfToInfix(const Cnf& cnf, Shape shape);

/**
 * @brief Intern `x<v>` in ascending order of v for every variable that occurs in @p cnf.
 *
 * Doing this before tokenising makes the truth-table columns appear in numerical order.
 */
void internCnfAtoms(const Cnf& cnf, SymbolTable& symbols);

}  // namespace logic

#endif  // DIMACS_HPP
