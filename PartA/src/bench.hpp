/**
 * @file bench.hpp
 * @brief Task 6 support: measuring the algorithms on CNF benchmark files and checking them.
 *
 * For each `.cnf` file and each bracketing shape the harness runs the whole pipeline
 * (CNF -> infix text -> tokens -> prefix -> parse tree -> traversals -> height -> evaluation ->
 * truth table), records wall-clock times, memory figures and tree statistics, and verifies the
 * results against independent oracles (round trip of the text, recursive vs. iterative agreement,
 * and a direct CNF evaluator).
 */
#ifndef BENCH_HPP
#define BENCH_HPP

#include <string>
#include <vector>

#include "dimacs.hpp"

namespace logic {

/** @brief Settings of a benchmark run. */
struct BenchOptions {
    int maxAtoms = 20;         ///< enumerate a truth table only up to this many atoms (2^20 = 1 048 576 rows)
    int maxDepth = 10000;      ///< run recursive algorithms only if the tree height is at most this
    int samples = 200;         ///< random assignments used to time/check evaluation
    unsigned seed = 12345;     ///< seed of the pseudo-random assignments
    double minTimeMs = 15.0;   ///< repeat very fast operations until at least this much time has passed
};

/** @brief Everything measured for one (file, shape) pair. -1 in a time means "skipped". */
struct BenchRow {
    std::string file, shape;
    int vars = 0;
    std::size_t clauses = 0, literals = 0;
    // sizes
    std::size_t formulaChars = 0, infixTokens = 0, prefixTokens = 0;
    std::size_t nodes = 0, leaves = 0, nots = 0, binaries = 0;
    int height = 0;
    // times (milliseconds)
    double tRead = -1, tGenerate = -1, tTokenize = -1, tPrefix = -1, tBuild = -1;
    double tInRec = -1, tInIter = -1, tPreRec = -1, tPreIter = -1, tPostRec = -1, tPostIter = -1;
    double tHeightRec = -1, tHeightBfs = -1, tHeightDfs = -1;
    double tEvalRec = -1, tEvalIter = -1;   ///< per assignment
    double tTruthTable = -1;
    // truth table
    int ttAtoms = 0;
    unsigned long long ttRows = 0, ttTrue = 0;
    bool ttDone = false;
    // memory in bytes (analytic) and resident set size (measured, KiB, -1 = unavailable)
    std::size_t bytesText = 0, bytesInfix = 0, bytesPrefix = 0, bytesTree = 0, bytesPostList = 0, bytesSymbols = 0;
    long rssKiB = -1;
    // correctness checks: 1 = passed, 0 = FAILED, -1 = not applicable
    int okInorder = -1, okPreorder = -1, okPostorder = -1, okHeight = -1, okEval = -1, okTruthTable = -1;

    /** @brief True if no check failed. */
    bool allOk() const {
        return okInorder != 0 && okPreorder != 0 && okPostorder != 0 && okHeight != 0 && okEval != 0 && okTruthTable != 0;
    }
};

/** @brief Run the full pipeline on one CNF file with the given bracketing shape. */
BenchRow benchmarkCnf(const std::string& path, Shape shape, const BenchOptions& opt);

/** @brief Print one human-readable summary line (and a header when @p first is true). */
void printBenchRow(const BenchRow& row, bool first);

/** @brief Write the rows as `window.BENCH = {...};` for the HTML results page. @return false on I/O error */
bool writeResultsJs(const std::vector<BenchRow>& rows, const BenchOptions& opt, const std::string& path);

/** @brief Current resident set size in KiB (Linux), -1 where unsupported. */
long currentRssKiB();

/**
 * @brief Randomised self-test: 1000+ random formulas plus hand-written cases.
 * @return 0 if every check passed, 1 otherwise
 */
int runSelfTest();

}  // namespace logic

#endif  // BENCH_HPP
