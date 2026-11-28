/**
 * @file truth_table_evaluator.hpp
 * @brief TruthTableEvaluator class for recursive and iterative formula evaluation and truth-table enumeration.
 */
#ifndef LOGIC_TRUTH_TABLE_EVALUATOR_HPP
#define LOGIC_TRUTH_TABLE_EVALUATOR_HPP

#include <cstdint>
#include <iosfwd>
#include <vector>

#include "parse_tree.hpp"

namespace logic {

/** @brief Truth value (0 or 1) of every atom, indexed by SymbolTable ID. */
using Assignment = std::vector<std::uint8_t>;

/** @brief Result summary of truth-table evaluation. */
struct TruthTableResult {
    std::vector<int> atoms;      ///< Atom IDs in column order (first column = most significant bit)
    std::uint64_t rows = 0;      ///< Total 2^k rows (0 if enumeration was refused/skipped)
    std::uint64_t trueRows = 0;  ///< Number of assignments evaluating to true
    bool computed = false;       ///< True if table was computed (false if atoms > maxAtoms)

    /** @brief Whether formula evaluates to true under all assignments. */
    bool tautology() const noexcept { return computed && trueRows == rows; }

    /** @brief Whether formula evaluates to false under all assignments (unsatisfiable). */
    bool contradiction() const noexcept { return computed && trueRows == 0; }
};

/**
 * @brief Evaluator for propositional logic formulas represented by a ParseTree.
 *
 * Implements Task 5:
 *  - Bottom-up recursive evaluation: O(n) time, O(h) call stack.
 *  - Bottom-up iterative evaluation: O(n) time, O(n) auxiliary space (post-order node list + reusable value stack buffer; O(1) extra allocation per row).
 *  - Complete truth-table streaming: O(2^k * n) time, O(n) memory (never stores the table).
 */
class TruthTableEvaluator {
public:
    /**
     * @brief Construct an evaluator bound by reference to an existing ParseTree.
     * @param tree Parse tree to evaluate (must outlive the evaluator).
     */
    explicit TruthTableEvaluator(const ParseTree& tree) noexcept;

    /**
     * @brief Evaluate formula truth value using bottom-up recursion.
     * @param assignment Values for each atom index.
     * @return Resulting boolean truth value.
     */
    bool evaluateRecursive(const Assignment& assignment) const;

    /**
     * @brief Evaluate formula truth value using iterative post-order traversal.
     * @param assignment Values for each atom index.
     * @return Resulting boolean truth value.
     */
    bool evaluateIterative(const Assignment& assignment) const;

    /**
     * @brief Evaluate formula truth value iteratively using an explicit reusable scratch buffer.
     * @param assignment Values for each atom index.
     * @param scratch Scratch buffer for value stack (expanded as needed).
     * @return Resulting boolean truth value.
     */
    bool evaluateIterative(const Assignment& assignment, std::vector<std::uint8_t>& scratch) const;

    /**
     * @brief Stream the complete truth table and count satisfying assignments.
     * @param out Output stream for ASCII table formatting (nullptr to only count without printing).
     * @param maxAtoms Maximum atom limit (refuses if unique atoms exceed this to prevent freeze).
     * @param rowLimit Limit on rows printed to screen (0 = unlimited; counting always spans all rows).
     * @return Summary result containing counts, column atoms, and tautology/contradiction status.
     */
    TruthTableResult generateTruthTable(std::ostream* out = nullptr, int maxAtoms = 20,
                                        std::uint64_t rowLimit = 0) const;

        //  Static evaluation helpers
    
    /** @brief Bottom-up recursive evaluation from a root node pointer. */
    static bool evalRecursive(const Node* root, const Assignment& values);

    /** @brief Bottom-up iterative evaluation from precomputed post-order node list. */
    static bool evalIterative(const std::vector<const Node*>& postorder, const Assignment& values,
                              std::vector<std::uint8_t>& scratch);

private:
    const ParseTree& tree_;
};

//  Free-function wrappers

inline bool evalRecursive(const Node* root, const Assignment& values) {
    return TruthTableEvaluator::evalRecursive(root, values);
}

inline bool evalIterative(const std::vector<const Node*>& postorder, const Assignment& values,
                          std::vector<std::uint8_t>& scratch) {
    return TruthTableEvaluator::evalIterative(postorder, values, scratch);
}

inline bool evalIterative(const ParseTree& tree, const Assignment& values) {
    TruthTableEvaluator eval(tree);
    return eval.evaluateIterative(values);
}

inline TruthTableResult truthTable(const ParseTree& tree, std::ostream* out, int maxAtoms,
                                  std::uint64_t rowLimit = 0) {
    TruthTableEvaluator eval(tree);
    return eval.generateTruthTable(out, maxAtoms, rowLimit);
}

}  // namespace logic

#endif  // LOGIC_TRUTH_TABLE_EVALUATOR_HPP
