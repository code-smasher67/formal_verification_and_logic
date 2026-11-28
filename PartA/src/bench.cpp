/**
 * @file bench.cpp
 * @brief Implementation of the benchmark harness (Task 6).
 */
#include "bench.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <random>
#include <sstream>

#if defined(__linux__) || defined(__APPLE__)
#include <sys/resource.h>
#include <unistd.h>
#endif

#include "logic_expression.hpp"
#include "parse_tree.hpp"
#include "symbol_table.hpp"
#include "truth_table_evaluator.hpp"

#ifndef __VERSION__
#define __VERSION__ "unknown compiler"
#endif

#ifndef BUILD_FLAGS
#define BUILD_FLAGS "unknown"
#endif

namespace logic {

namespace {

using Clock = std::chrono::steady_clock;

volatile std::size_t g_sink = 0;   // prevent dead-code elimination during timing

double elapsedMs(Clock::time_point since) {
    return std::chrono::duration<double, std::milli>(Clock::now() - since).count();
}

/** Average wall-clock time of f() in ms; operations faster than @p minTimeMs are repeated. */
template <class F>
double timeAvg(F&& f, double minTimeMs) {
    auto t0 = Clock::now();
    f();
    const double first = elapsedMs(t0);
    if (first >= minTimeMs) return first;
    const int reps = static_cast<int>(std::min(200000.0, std::ceil(minTimeMs / std::max(first, 1e-4))));
    t0 = Clock::now();
    for (int i = 0; i < reps; ++i) f();
    return elapsedMs(t0) / reps;
}

std::string stripSpaces(const std::string& s) {
    std::string r;
    r.reserve(s.size());
    for (char c : s)
        if (c != ' ') r.push_back(c);
    return r;
}

std::string baseName(const std::string& path) {
    const std::size_t p = path.find_last_of("/\\");
    return p == std::string::npos ? path : path.substr(p + 1);
}

std::size_t countTokens(const std::string& s) {
    if (s.empty()) return 0;
    return static_cast<std::size_t>(std::count(s.begin(), s.end(), ' ')) + 1;
}

long peakRssKiB() {
#if defined(__linux__)
    rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) return ru.ru_maxrss;           // already KiB on Linux
#elif defined(__APPLE__)
    rusage ru{};
    if (getrusage(RUSAGE_SELF, &ru) == 0) return ru.ru_maxrss / 1024;    // bytes on macOS
#endif
    return -1;
}

std::string jsonNum(double v) {
    if (v < 0) return "null";
    char buf[48];
    std::snprintf(buf, sizeof buf, "%.4f", v);
    return buf;
}

std::string jsonStr(const std::string& s) {
    std::string r = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') { r.push_back('\\'); r.push_back(c); }
        else if (static_cast<unsigned char>(c) < 0x20) r += ' ';
        else r.push_back(c);
    }
    return r + "\"";
}

}  // namespace

long currentRssKiB() {
#if defined(__linux__)
    std::ifstream f("/proc/self/statm");
    long size = 0, resident = 0;
    if (f >> size >> resident) return resident * (sysconf(_SC_PAGESIZE) / 1024);
#endif
    return -1;
}

BenchRow benchmarkCnf(const std::string& path, Shape shape, const BenchOptions& o) {
    BenchRow r;
    r.file = baseName(path);
    r.shape = shape == Shape::Chain ? "chain" : "balanced";

    // ---- input -----------------------------------------------------------------------
    Cnf cnf;
    r.tRead = timeAvg([&] { cnf = readDimacs(path); }, 0.0);
    r.vars = cnf.numVars;
    r.clauses = cnf.numClauses();
    r.literals = cnf.lits.size();

    std::string text;
    r.tGenerate = timeAvg([&] { text = cnfToInfix(cnf, shape); }, o.minTimeMs);
    r.formulaChars = text.size();

    // ---- Task 1 / 2 ------------------------------------------------------------------
    SymbolTable syms;
    internCnfAtoms(cnf, syms);
    std::vector<Token> infix, prefix;
    r.tTokenize = timeAvg([&] { infix = tokenize(text, syms); }, o.minTimeMs);
    r.tPrefix = timeAvg([&] { prefix = infixToPrefix(infix); }, o.minTimeMs);
    ParseTree tree;
    r.tBuild = timeAvg([&] { tree = buildParseTree(prefix, syms); }, o.minTimeMs);

    const TreeStats st = tree.stats();
    r.infixTokens = infix.size();
    r.prefixTokens = prefix.size();
    r.nodes = st.nodes;
    r.leaves = st.atoms;
    r.nots = st.nots;
    r.binaries = st.binaries;
    r.height = heightIterativeBFS(tree);
    const bool recOk = r.height <= o.maxDepth;       // recursion is only attempted when it is safe

    // ---- Task 3: traversals -----------------------------------------------------------
    std::string inIt, inRec, preIt, preRec, postIt, postRec;
    r.tInIter = timeAvg([&] { inIt = inorderIterative(tree); }, o.minTimeMs);
    r.tPreIter = timeAvg([&] { preIt = preorderIterative(tree); }, o.minTimeMs);
    r.tPostIter = timeAvg([&] { postIt = postorderIterative(tree); }, o.minTimeMs);
    if (recOk) {
        r.tInRec = timeAvg([&] { inRec = inorderRecursive(tree); }, o.minTimeMs);
        r.tPreRec = timeAvg([&] { preRec = preorderRecursive(tree); }, o.minTimeMs);
        r.tPostRec = timeAvg([&] { postRec = postorderRecursive(tree); }, o.minTimeMs);
    }
    g_sink += inIt.size() + preIt.size() + postIt.size() + inRec.size() + preRec.size() + postRec.size();

    r.okInorder = (stripSpaces(inIt) == stripSpaces(text) && (!recOk || inRec == inIt)) ? 1 : 0;
    r.okPreorder = (preIt == tokensToString(prefix, tree.symbols(), TokenStyle::Prefix) && (!recOk || preRec == preIt)) ? 1 : 0;
    r.okPostorder = (countTokens(postIt) == r.nodes && (!recOk || postRec == postIt)) ? 1 : 0;

    // ---- Task 4: height ---------------------------------------------------------------
    int hRec = -1, hBfs = 0, hDfs = 0;
    r.tHeightBfs = timeAvg([&] { hBfs = heightIterativeBFS(tree); }, o.minTimeMs);
    r.tHeightDfs = timeAvg([&] { hDfs = heightIterativeDFS(tree); }, o.minTimeMs);
    if (recOk) r.tHeightRec = timeAvg([&] { hRec = heightRecursive(tree); }, o.minTimeMs);
    g_sink += static_cast<std::size_t>(hBfs + hDfs);
    r.okHeight = (hBfs == hDfs && (!recOk || hRec == hBfs)) ? 1 : 0;

    // ---- Task 5: evaluation -----------------------------------------------------------
    const std::vector<const Node*> post = postorderNodes(tree);
    std::vector<int> varOfAtom(tree.symbols().size());
    for (std::size_t i = 0; i < varOfAtom.size(); ++i) varOfAtom[i] = std::stoi(tree.symbols().name(static_cast<int>(i)).substr(1));

    std::mt19937 rng(o.seed);
    const int samples = std::max(1, o.samples);
    std::vector<Assignment> assignments(static_cast<std::size_t>(samples), Assignment(tree.symbols().size()));
    std::vector<std::vector<std::uint8_t>> varValues(static_cast<std::size_t>(samples),
                                                     std::vector<std::uint8_t>(static_cast<std::size_t>(cnf.numVars) + 1, 0));
    for (int s = 0; s < samples; ++s) {
        for (auto& v : varValues[static_cast<std::size_t>(s)]) v = static_cast<std::uint8_t>(rng() & 1u);
        for (std::size_t a = 0; a < varOfAtom.size(); ++a)
            assignments[static_cast<std::size_t>(s)][a] = varValues[static_cast<std::size_t>(s)][static_cast<std::size_t>(varOfAtom[a])];
    }
    std::vector<std::uint8_t> scratch;
    std::vector<char> viaIter(static_cast<std::size_t>(samples)), viaRec(static_cast<std::size_t>(samples), 0);
    auto t0 = Clock::now();
    for (int s = 0; s < samples; ++s) viaIter[static_cast<std::size_t>(s)] = evalIterative(post, assignments[static_cast<std::size_t>(s)], scratch);
    r.tEvalIter = elapsedMs(t0) / samples;
    if (recOk) {
        t0 = Clock::now();
        for (int s = 0; s < samples; ++s) viaRec[static_cast<std::size_t>(s)] = evalRecursive(tree.root(), assignments[static_cast<std::size_t>(s)]);
        r.tEvalRec = elapsedMs(t0) / samples;
    }
    bool evalOk = true;
    for (int s = 0; s < samples; ++s) {
        const bool oracle = cnf.eval(varValues[static_cast<std::size_t>(s)]);
        evalOk = evalOk && (viaIter[static_cast<std::size_t>(s)] != 0) == oracle &&
                 (!recOk || (viaRec[static_cast<std::size_t>(s)] != 0) == oracle);
    }
    r.okEval = evalOk ? 1 : 0;

    // ---- Task 5: truth table ----------------------------------------------------------
    const std::vector<int> used = tree.usedAtoms();
    r.ttAtoms = static_cast<int>(used.size());
    if (r.ttAtoms <= o.maxAtoms) {
        TruthTableResult tt;
        r.tTruthTable = timeAvg([&] { tt = truthTable(tree, nullptr, o.maxAtoms); }, o.minTimeMs);
        r.ttDone = tt.computed;
        r.ttRows = tt.rows;
        r.ttTrue = tt.trueRows;
        if (tt.computed && r.ttAtoms <= 20) {          // brute-force oracle on the CNF itself
            std::vector<std::uint8_t> val(static_cast<std::size_t>(cnf.numVars) + 1, 0);
            unsigned long long count = 0;
            for (unsigned long long row = 0; row < tt.rows; ++row) {
                for (int j = 0; j < r.ttAtoms; ++j)
                    val[static_cast<std::size_t>(varOfAtom[static_cast<std::size_t>(used[static_cast<std::size_t>(j)])])] =
                        static_cast<std::uint8_t>((row >> (r.ttAtoms - 1 - j)) & 1u);
                if (cnf.eval(val)) ++count;
            }
            r.okTruthTable = (count == tt.trueRows) ? 1 : 0;
        }
    }

    // ---- memory -----------------------------------------------------------------------
    r.bytesText = text.capacity();
    r.bytesInfix = infix.capacity() * sizeof(Token);
    r.bytesPrefix = prefix.capacity() * sizeof(Token);
    r.bytesTree = tree.nodeCount() * sizeof(Node);
    r.bytesPostList = post.capacity() * sizeof(const Node*);
    r.bytesSymbols = tree.symbols().approxBytes();
    r.rssKiB = currentRssKiB();
    return r;
}

void printBenchRow(const BenchRow& r, bool first) {
    if (first) {
        std::printf("%-26s %-8s %6s %7s %9s %7s | %8s %8s %8s | %9s %9s %9s | %8s | %s\n", "file", "shape", "vars",
                    "clauses", "nodes", "height", "tok(ms)", "pre(ms)", "tree(ms)", "inord R/I", "preord R/I",
                    "postord R/I", "TT(ms)", "checks");
    }
    auto pair = [](double a, double b) {
        char buf[64];
        auto f = [](double v, char* out, std::size_t n) {
            if (v < 0) std::snprintf(out, n, "skip");
            else std::snprintf(out, n, "%.2f", v);
        };
        char x[24], y[24];
        f(a, x, sizeof x);
        f(b, y, sizeof y);
        std::snprintf(buf, sizeof buf, "%s/%s", x, y);
        return std::string(buf);
    };
    char tt[24];
    if (r.tTruthTable < 0) std::snprintf(tt, sizeof tt, "-");
    else std::snprintf(tt, sizeof tt, "%.2f", r.tTruthTable);
    std::printf("%-26s %-8s %6d %7zu %9zu %7d | %8.2f %8.2f %8.2f | %9s %9s %9s | %8s | %s\n", r.file.c_str(),
                r.shape.c_str(), r.vars, r.clauses, r.nodes, r.height, r.tTokenize, r.tPrefix, r.tBuild,
                pair(r.tInRec, r.tInIter).c_str(), pair(r.tPreRec, r.tPreIter).c_str(),
                pair(r.tPostRec, r.tPostIter).c_str(), tt, r.allOk() ? "all OK" : "*** FAILED ***");
}

bool writeResultsJs(const std::vector<BenchRow>& rows, const BenchOptions& o, const std::string& path) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;

    char stamp[40] = "";
    const std::time_t now = std::time(nullptr);
    std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S UTC", std::gmtime(&now));

    f << "/* generated by `logic_tool --bench` - re-run it to refresh results.html */\nwindow.BENCH = {\n";
    f << "\"meta\":{\"generated\":" << jsonStr(stamp) << ",\"compiler\":" << jsonStr(__VERSION__)
      << ",\"flags\":" << jsonStr(BUILD_FLAGS) << ",\"maxAtoms\":" << o.maxAtoms << ",\"maxDepth\":" << o.maxDepth
      << ",\"samples\":" << o.samples << ",\"seed\":" << o.seed << ",\"nodeBytes\":" << sizeof(Node)
      << ",\"tokenBytes\":" << sizeof(Token) << ",\"peakRssKiB\":" << peakRssKiB() << "},\n\"rows\":[\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const BenchRow& r = rows[i];
        f << "{\"file\":" << jsonStr(r.file) << ",\"shape\":" << jsonStr(r.shape) << ",\"vars\":" << r.vars
          << ",\"clauses\":" << r.clauses << ",\"literals\":" << r.literals << ",\"formulaChars\":" << r.formulaChars
          << ",\"infixTokens\":" << r.infixTokens << ",\"prefixTokens\":" << r.prefixTokens << ",\"nodes\":" << r.nodes
          << ",\"leaves\":" << r.leaves << ",\"nots\":" << r.nots << ",\"binaries\":" << r.binaries
          << ",\"height\":" << r.height << ",\n \"t\":{\"read\":" << jsonNum(r.tRead) << ",\"generate\":" << jsonNum(r.tGenerate)
          << ",\"tokenize\":" << jsonNum(r.tTokenize) << ",\"prefix\":" << jsonNum(r.tPrefix) << ",\"build\":" << jsonNum(r.tBuild)
          << ",\"inRec\":" << jsonNum(r.tInRec) << ",\"inIter\":" << jsonNum(r.tInIter) << ",\"preRec\":" << jsonNum(r.tPreRec)
          << ",\"preIter\":" << jsonNum(r.tPreIter) << ",\"postRec\":" << jsonNum(r.tPostRec)
          << ",\"postIter\":" << jsonNum(r.tPostIter) << ",\"hRec\":" << jsonNum(r.tHeightRec)
          << ",\"hBfs\":" << jsonNum(r.tHeightBfs) << ",\"hDfs\":" << jsonNum(r.tHeightDfs)
          << ",\"evalRec\":" << jsonNum(r.tEvalRec) << ",\"evalIter\":" << jsonNum(r.tEvalIter)
          << ",\"truthTable\":" << jsonNum(r.tTruthTable) << "},\n \"tt\":{\"atoms\":" << r.ttAtoms
          << ",\"done\":" << (r.ttDone ? "true" : "false") << ",\"rows\":" << r.ttRows << ",\"true\":" << r.ttTrue
          << "},\n \"mem\":{\"text\":" << r.bytesText << ",\"infix\":" << r.bytesInfix << ",\"prefix\":" << r.bytesPrefix
          << ",\"tree\":" << r.bytesTree << ",\"postList\":" << r.bytesPostList << ",\"symbols\":" << r.bytesSymbols
          << ",\"rssKiB\":" << r.rssKiB << "},\n \"ok\":{\"inorder\":" << r.okInorder << ",\"preorder\":" << r.okPreorder
          << ",\"postorder\":" << r.okPostorder << ",\"height\":" << r.okHeight << ",\"eval\":" << r.okEval
          << ",\"truthTable\":" << r.okTruthTable << "}}" << (i + 1 < rows.size() ? ",\n" : "\n");
    }
    f << "]};\n";
    return static_cast<bool>(f);
}

}  // namespace logic
