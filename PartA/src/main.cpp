/**
 * @file main.cpp
 * @brief Command-line front end of the Part A tool (`logic_tool`).
 *
 * Modes
 * -----
 *  -         no arguments / `-f "<formula>"` : run Tasks 1-5 on one fully parenthesised infix formula
 *  - `-c file.cnf`                              : the same on the formula of a DIMACS CNF file
 *  - `--bench f1.cnf f2.cnf ...`            : Task 6 - measure every algorithm and write the HTML data file
 *  - `--selftest`                                     : run the built-in test-suite
 */
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "bench.hpp"
#include "dimacs.hpp"
#include "draw.hpp"
#include "logic_expression.hpp"
#include "parse_tree.hpp"
#include "symbol_table.hpp"
#include "truth_table_evaluator.hpp"

using namespace logic;

namespace {

/** @brief Parsed command-line options. */
struct Options {
    std::string exeDir;
    std::string formula, cnfPath, shape = "balanced", ttFile, svgFile;
    std::string outJs = "docs/assets/results_data.js";
    std::string benchShapes = "chain,balanced";
    std::vector<std::string> benchFiles;
    int maxAtoms = 20, maxDepth = 10000, samples = 200;
    unsigned seed = 12345;
    bool bench = false, selftest = false, help = false, haveFormula = false;
};

const char* kUsage =
    "usage: logic_tool [options]\n"
    "\n"
    "  (no arguments)          ask for a formula on stdin and run Tasks 1-5 on it\n"
    "  -f, --formula TEXT      run Tasks 1-5 on TEXT, a fully parenthesised infix formula\n"
    "                          connectives: ~ not   * and   + or   > implies     e.g. \"((p + q) * ~r)\"\n"
    "  -c, --cnf FILE          run Tasks 1-5 on the formula of a DIMACS .cnf file\n"
    "      --shape S           chain | balanced : bracketing used for CNF files (default balanced)\n"
    "      --bench FILE...     Task 6: time + verify all algorithms on the given .cnf files\n"
    "      --shapes LIST       shapes for --bench, comma separated (default chain,balanced)\n"
    "      --out FILE          where --bench writes its data (default docs/assets/results_data.js)\n"
    "      --selftest          run the built-in test-suite\n"
    "\n"
    "  --max-atoms N           largest formula (in atoms) whose truth table is enumerated (default 20)\n"
    "  --max-depth N           run recursive algorithms only if the tree height is <= N (default 10000)\n"
    "  --samples N             random assignments used by --bench (default 200)\n"
    "  --seed N                random seed of --bench (default 12345)\n"
    "  --tt-file FILE          write the COMPLETE truth table to FILE\n"
    "  --svg FILE              draw the parse tree (up to 400 nodes) as an SVG picture\n"
    "  -h, --help              this text\n";

std::string dirOf(const char* argv0) {
    if (!argv0) return "";
    const std::string s(argv0);
    const std::size_t p = s.find_last_of("/\\");
    return p == std::string::npos ? "" : s.substr(0, p + 1);
}

bool parseArgs(int argc, char** argv, Options& o) {
    o.exeDir = dirOf(argc > 0 ? argv[0] : nullptr);
    auto need = [&](int& i, const char* name) -> const char* {
        if (i + 1 >= argc) {
            std::fprintf(stderr, "error: option %s needs a value\n", name);
            return nullptr;
        }
        return argv[++i];
    };
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const char* v = nullptr;
        if (a == "-h" || a == "--help") o.help = true;
        else if (a == "--selftest") o.selftest = true;
        else if (a == "--bench") o.bench = true;
        else if (a == "-f" || a == "--formula") { if (!(v = need(i, "--formula"))) return false; o.formula = v; o.haveFormula = true; }
        else if (a == "-c" || a == "--cnf") { if (!(v = need(i, "--cnf"))) return false; o.cnfPath = v; }
        else if (a == "--shape") { if (!(v = need(i, "--shape"))) return false; o.shape = v; }
        else if (a == "--shapes") { if (!(v = need(i, "--shapes"))) return false; o.benchShapes = v; }
        else if (a == "--out") { if (!(v = need(i, "--out"))) return false; o.outJs = v; }
        else if (a == "--tt-file") { if (!(v = need(i, "--tt-file"))) return false; o.ttFile = v; }
        else if (a == "--svg") { if (!(v = need(i, "--svg"))) return false; o.svgFile = v; }
        else if (a == "--max-atoms") { if (!(v = need(i, "--max-atoms"))) return false; o.maxAtoms = std::atoi(v); }
        else if (a == "--max-depth") { if (!(v = need(i, "--max-depth"))) return false; o.maxDepth = std::atoi(v); }
        else if (a == "--samples") { if (!(v = need(i, "--samples"))) return false; o.samples = std::atoi(v); }
        else if (a == "--seed") { if (!(v = need(i, "--seed"))) return false; o.seed = static_cast<unsigned>(std::strtoul(v, nullptr, 10)); }
        else if (!a.empty() && a[0] != '-' && o.bench) o.benchFiles.push_back(a);
        else {
            std::fprintf(stderr, "error: unknown argument '%s' (try --help)\n", a.c_str());
            return false;
        }
    }
    return true;
}

/** Shorten very long strings (CNF formulas can have millions of characters) for display. */
std::string preview(const std::string& s, std::size_t n = 160) {
    if (s.size() <= n) return s;
    return s.substr(0, n) + " ... (" + std::to_string(s.size()) + " characters in total)";
}

void section(const char* title) { std::printf("\n== %s ==\n", title); }

const char* verdict(const TruthTableResult& t) {
    if (t.tautology()) return "tautology (true under every assignment)";
    if (t.contradiction()) return "contradiction (unsatisfiable: false under every assignment)";
    return "contingent (satisfiable, but not a tautology)";
}

std::string jsEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                    out += buf;
                } else {
                    out += c;
                }
                break;
        }
    }
    return out;
}

struct SingleRunExport {
    std::string rawFormula;
    std::string shortHeading;
    std::string formattedInfix;
    std::string prefix;
    std::size_t nodes = 0;
    std::size_t atoms = 0;
    std::size_t nots = 0;
    std::size_t binaries = 0;
    std::size_t nodeBytes = 0;
    std::string treeAscii;
    std::string treeSvg;

    std::string inorderRec;
    std::string inorderIter;
    bool inorderMatch = false;
    std::string preorderRec;
    std::string preorderIter;
    bool preorderMatch = false;
    std::string postorderRec;
    std::string postorderIter;
    bool postorderMatch = false;
    bool recursionOk = true;
    std::string skipMsg;

    int heightRec = 0;
    int heightBfs = 0;
    int heightDfs = 0;
    int edges = 0;

    bool ttComputed = false;
    std::vector<std::string> ttAtoms;
    std::uint64_t ttRows = 0;
    std::uint64_t ttTrueRows = 0;
    std::uint64_t ttFalseRows = 0;
    std::string ttVerdict;
    struct RowData {
        std::vector<bool> vals;
        bool res = false;
    };
    std::vector<RowData> ttTable;
};

void exportLatestRun(const SingleRunExport& d, const std::string& exeDir) {
    // Cap exported strings so large CNF runs (millions of chars) never bloat latest_run.js
    const std::size_t kMaxFormulaChars = 240;
    const std::size_t kMaxTraversalChars = 300;
    const std::size_t kMaxAsciiChars = 4000;

    std::string json;
    json.reserve(16384);
    json += "// Automatically generated by logic_tool - synced with CLI execution\n";
    json += "window.LATEST_RUN = {\n";
    json += "  \"rawFormula\": \"" + jsEscape(preview(d.rawFormula, kMaxFormulaChars)) + "\",\n";
    json += "  \"shortHeading\": \"" + jsEscape(d.shortHeading) + "\",\n";
    json += "  \"formattedInfix\": \"" + jsEscape(preview(d.formattedInfix, kMaxFormulaChars)) + "\",\n";
    json += "  \"prefix\": \"" + jsEscape(preview(d.prefix, kMaxTraversalChars)) + "\",\n";
    json += "  \"stats\": {\n";
    json += "    \"nodes\": " + std::to_string(d.nodes) + ",\n";
    json += "    \"atoms\": " + std::to_string(d.atoms) + ",\n";
    json += "    \"nots\": " + std::to_string(d.nots) + ",\n";
    json += "    \"binaries\": " + std::to_string(d.binaries) + ",\n";
    json += "    \"nodeBytes\": " + std::to_string(d.nodeBytes) + "\n";
    json += "  },\n";
    json += "  \"treeAscii\": \"" + jsEscape(preview(d.treeAscii, kMaxAsciiChars)) + "\",\n";
    json += "  \"treeSvg\": \"" + jsEscape(d.treeSvg) + "\",\n";
    json += "  \"traversals\": {\n";
    json += "    \"inorder\": {\n";
    json += "      \"recursive\": \"" + jsEscape(d.recursionOk ? preview(d.inorderRec, kMaxTraversalChars) : d.skipMsg) + "\",\n";
    json += "      \"iterative\": \"" + jsEscape(preview(d.inorderIter, kMaxTraversalChars)) + "\",\n";
    json += "      \"skipped\": " + std::string(d.recursionOk ? "false" : "true") + ",\n";
    json += "      \"match\": " + std::string(d.recursionOk && d.inorderMatch ? "true" : "false") + "\n";
    json += "    },\n";
    json += "    \"preorder\": {\n";
    json += "      \"recursive\": \"" + jsEscape(d.recursionOk ? preview(d.preorderRec, kMaxTraversalChars) : d.skipMsg) + "\",\n";
    json += "      \"iterative\": \"" + jsEscape(preview(d.preorderIter, kMaxTraversalChars)) + "\",\n";
    json += "      \"skipped\": " + std::string(d.recursionOk ? "false" : "true") + ",\n";
    json += "      \"match\": " + std::string(d.recursionOk && d.preorderMatch ? "true" : "false") + "\n";
    json += "    },\n";
    json += "    \"postorder\": {\n";
    json += "      \"recursive\": \"" + jsEscape(d.recursionOk ? preview(d.postorderRec, kMaxTraversalChars) : d.skipMsg) + "\",\n";
    json += "      \"iterative\": \"" + jsEscape(preview(d.postorderIter, kMaxTraversalChars)) + "\",\n";
    json += "      \"skipped\": " + std::string(d.recursionOk ? "false" : "true") + ",\n";
    json += "      \"match\": " + std::string(d.recursionOk && d.postorderMatch ? "true" : "false") + "\n";
    json += "    }\n";
    json += "  },\n";
    json += "  \"height\": {\n";
    json += "    \"recursive\": " + (d.recursionOk ? std::to_string(d.heightRec) : "null") + ",\n";
    json += "    \"recursiveSkipped\": " + std::string(d.recursionOk ? "false" : "true") + ",\n";
    json += "    \"iterativeBfs\": " + std::to_string(d.heightBfs) + ",\n";
    json += "    \"iterativeDfs\": " + std::to_string(d.heightDfs) + ",\n";
    json += "    \"edges\": " + std::to_string(d.edges) + ",\n";
    json += "    \"convention\": \"Number of nodes on the longest root-to-leaf path (empty tree = 0, single atom = 1). A tree of height " + std::to_string(d.heightBfs) + " contains " + std::to_string(d.edges) + " edges on its longest path.\"\n";
    json += "  },\n";
    json += "  \"truthTable\": {\n";
    json += "    \"computed\": " + std::string(d.ttComputed ? "true" : "false") + ",\n";
    json += "    \"atoms\": [";
    for (std::size_t i = 0; i < d.ttAtoms.size(); ++i) {
        if (i > 0) json += ", ";
        json += "\"" + jsEscape(d.ttAtoms[i]) + "\"";
    }
    json += "],\n";
    json += "    \"totalRows\": " + std::to_string(d.ttRows) + ",\n";
    json += "    \"trueRows\": " + std::to_string(d.ttTrueRows) + ",\n";
    json += "    \"falseRows\": " + std::to_string(d.ttFalseRows) + ",\n";
    json += "    \"verdict\": \"" + jsEscape(d.ttVerdict) + "\",\n";
    json += "    \"rows\": [\n";
    for (std::size_t r = 0; r < d.ttTable.size(); ++r) {
        if (r > 0) json += ",\n";
        json += "      { \"vals\": [";
        for (std::size_t c = 0; c < d.ttTable[r].vals.size(); ++c) {
            if (c > 0) json += ", ";
            json += d.ttTable[r].vals[c] ? "true" : "false";
        }
        json += "], \"res\": " + std::string(d.ttTable[r].res ? "true" : "false") + " }";
    }
    json += "\n    ]\n";
    json += "  }\n";
    json += "};\n";

    std::vector<std::string> candidates = {
        "docs/assets/latest_run.js",
        "PartA/docs/assets/latest_run.js"
    };
    if (!exeDir.empty()) {
        candidates.push_back(exeDir + "docs/assets/latest_run.js");
        candidates.push_back(exeDir + "PartA/docs/assets/latest_run.js");
        candidates.push_back(exeDir + "../docs/assets/latest_run.js");
    }

    std::string writtenPath;
    for (const std::string& path : candidates) {
        std::ifstream probe(path);
        if (probe.good()) {
            probe.close();
            std::ofstream f(path, std::ios::binary);
            if (f.is_open()) {
                f << json;
                if (writtenPath.empty()) writtenPath = path;
            }
        }
    }
    if (!writtenPath.empty()) {
        std::printf("HTML report synced: %s updated.\n", writtenPath.c_str());
    } else {
        std::fprintf(stderr, "warning: could not locate docs/assets/latest_run.js to sync HTML report (run from PartA/ or project root).\n");
    }
}

/** Run Tasks 1-5 on the formula @p text and print everything. */
int runTasks(const std::string& text, SymbolTable syms, const Options& opt) {
    SingleRunExport exp;
    exp.rawFormula = text;
    if (!opt.cnfPath.empty()) {
        const std::size_t slash = opt.cnfPath.find_last_of("/\\");
        const std::string base = (slash == std::string::npos) ? opt.cnfPath : opt.cnfPath.substr(slash + 1);
        exp.shortHeading = "CNF(" + base + ")";
    } else if (text.size() <= 48) {
        exp.shortHeading = text;
    } else {
        exp.shortHeading = text.substr(0, 42) + "...";
    }

    // ---- Task 1 ----------------------------------------------------------------------
    section("Task 1: infix -> prefix");
    const LogicExpression expr(text, std::move(syms));
    exp.formattedInfix = expr.formattedInfix();
    exp.prefix = expr.prefix();
    std::printf("infix  : %s\n", preview(exp.formattedInfix).c_str());
    std::printf("prefix : %s\n", preview(exp.prefix).c_str());

    // ---- Task 2 ----------------------------------------------------------------------
    section("Task 2: prefix -> rooted binary parse tree");
    const ParseTree& tree = expr.tree();
    const TreeStats st = tree.stats();
    exp.nodes = st.nodes;
    exp.atoms = st.atoms;
    exp.nots = st.nots;
    exp.binaries = st.binaries;
    exp.nodeBytes = sizeof(Node);
    if (st.nodes <= 60) {
        exp.treeAscii = asciiTree(tree);
    } else {
        exp.treeAscii = "(ASCII tree omitted for large formula with " + std::to_string(st.nodes) + " nodes)\n";
    }
    if (st.nodes <= 400) {
        exp.treeSvg = svgTree(tree);
    }

    std::printf("nodes: %zu  (atoms %zu, negations %zu, binary connectives %zu), sizeof(Node) = %zu bytes\n", st.nodes,
                st.atoms, st.nots, st.binaries, sizeof(Node));
    if (st.nodes <= 60) std::printf("%s", exp.treeAscii.c_str());
    if (!opt.svgFile.empty()) {
        if (st.nodes > 400) {
            std::printf("(--svg skipped: more than 400 nodes)\n");
        } else {
            std::ofstream svg(opt.svgFile);
            svg << exp.treeSvg;
            std::printf("SVG drawing written to %s\n", opt.svgFile.c_str());
        }
    }

    const int height = tree.heightIterativeBFS();
    const bool recursionOk = height <= opt.maxDepth;
    const std::string skipMsg = "skipped (tree height " + std::to_string(height) + " > --max-depth " +
                                std::to_string(opt.maxDepth) + ": recursion could overflow the stack)";
    exp.recursionOk = recursionOk;
    exp.skipMsg = skipMsg;
    exp.heightBfs = height;
    exp.heightDfs = tree.heightIterativeDFS();
    exp.edges = height - 1;
    if (recursionOk) {
        exp.heightRec = tree.heightRecursive();
    }

    // ---- Task 3 ----------------------------------------------------------------------
    section("Task 3: traversals (recursive and iterative)");
    struct Order { const char* name; std::string (ParseTree::*rec)() const; std::string (ParseTree::*iter)() const; };
    const Order orders[] = {{"in-order  ", &ParseTree::inorderRecursive, &ParseTree::inorderIterative},
                            {"pre-order ", &ParseTree::preorderRecursive, &ParseTree::preorderIterative},
                            {"post-order", &ParseTree::postorderRecursive, &ParseTree::postorderIterative}};

    exp.inorderIter = tree.inorderIterative();
    exp.preorderIter = tree.preorderIterative();
    exp.postorderIter = tree.postorderIterative();
    if (recursionOk) {
        exp.inorderRec = tree.inorderRecursive();
        exp.preorderRec = tree.preorderRecursive();
        exp.postorderRec = tree.postorderRecursive();
        exp.inorderMatch = (exp.inorderRec == exp.inorderIter);
        exp.preorderMatch = (exp.preorderRec == exp.preorderIter);
        exp.postorderMatch = (exp.postorderRec == exp.postorderIter);
    }

    for (const Order& ord : orders) {
        const std::string it = (tree.*(ord.iter))();
        std::printf("%s iterative: %s\n", ord.name, preview(it).c_str());
        if (recursionOk) {
            const std::string rc = (tree.*(ord.rec))();
            std::printf("%s recursive: %s   [%s]\n", ord.name, preview(rc).c_str(), rc == it ? "same as iterative" : "MISMATCH");
        } else {
            std::printf("%s recursive: %s\n", ord.name, skipMsg.c_str());
        }
    }

    // ---- Task 4 ----------------------------------------------------------------------
    section("Task 4: height of the parse tree (nodes on the longest root-to-leaf path)");
    if (recursionOk) std::printf("recursive            : %d\n", exp.heightRec);
    else std::printf("recursive            : %s\n", skipMsg.c_str());
    std::printf("iterative (BFS/queue): %d\n", exp.heightBfs);
    std::printf("iterative (DFS/stack): %d\n", exp.heightDfs);
    std::printf("(= %d edges on the longest path)\n", exp.edges);

    // ---- Task 5 ----------------------------------------------------------------------
    section("Task 5: bottom-up evaluation and truth table");
    const TruthTableEvaluator evaluator(tree);
    const std::vector<int> used = tree.usedAtoms();
    if (static_cast<int>(used.size()) > opt.maxAtoms) {
        std::printf("The formula has %zu atoms; a truth table needs 2^%zu rows (limit --max-atoms %d), so it is skipped.\n",
                    used.size(), used.size(), opt.maxAtoms);
        Assignment allTrue(tree.symbols().size(), 1);
        std::printf("Evaluating once with every atom = T: iterative %s", evaluator.evaluateIterative(allTrue) ? "T" : "F");
        if (recursionOk) std::printf(", recursive %s", evaluator.evaluateRecursive(allTrue) ? "T" : "F");
        std::printf("\n");
        exportLatestRun(exp, opt.exeDir);
        return 0;
    }
    const std::uint64_t kRowsOnScreen = 64;
    const TruthTableResult t = evaluator.generateTruthTable(&std::cout, opt.maxAtoms, kRowsOnScreen);
    std::cout.flush();
    if (!opt.ttFile.empty()) {
        std::ofstream f(opt.ttFile);
        evaluator.generateTruthTable(&f, opt.maxAtoms, 0);
        std::printf("complete truth table (%llu rows) written to %s\n", static_cast<unsigned long long>(t.rows), opt.ttFile.c_str());
    } else if (t.rows > kRowsOnScreen) {
        std::printf("(use --tt-file FILE to write all %llu rows to a file)\n", static_cast<unsigned long long>(t.rows));
    }
    std::printf("rows: %llu   true: %llu   false: %llu   ->  %s\n", static_cast<unsigned long long>(t.rows),
                static_cast<unsigned long long>(t.trueRows), static_cast<unsigned long long>(t.rows - t.trueRows), verdict(t));

    if (t.computed) {
        exp.ttComputed = true;
        exp.ttRows = t.rows;
        exp.ttTrueRows = t.trueRows;
        exp.ttFalseRows = t.rows - t.trueRows;
        exp.ttVerdict = verdict(t);
        const int k = static_cast<int>(t.atoms.size());
        for (int a : t.atoms) {
            exp.ttAtoms.push_back(tree.symbols().name(a));
        }

        const std::uint64_t maxExportRows = std::min<std::uint64_t>(t.rows, 1024);
        const std::vector<const Node*> post = tree.postorderNodes();
        Assignment values(tree.symbols().size(), 0);
        std::vector<std::uint8_t> scratch;

        for (std::uint64_t r = 0; r < maxExportRows; ++r) {
            SingleRunExport::RowData rowData;
            rowData.vals.reserve(k);
            for (int j = 0; j < k; ++j) {
                const std::uint8_t bit = static_cast<std::uint8_t>((r >> (k - 1 - j)) & 1u);
                values[static_cast<std::size_t>(t.atoms[static_cast<std::size_t>(j)])] = bit;
                rowData.vals.push_back(bit != 0);
            }
            rowData.res = TruthTableEvaluator::evalIterative(post, values, scratch);
            exp.ttTable.push_back(std::move(rowData));
        }
    }

    exportLatestRun(exp, opt.exeDir);
    return 0;
}

int runBench(const Options& opt) {
    if (opt.benchFiles.empty()) {
        std::fprintf(stderr, "error: --bench needs at least one .cnf file\n");
        return 2;
    }
    BenchOptions bo;
    bo.maxAtoms = opt.maxAtoms;
    bo.maxDepth = opt.maxDepth;
    bo.samples = opt.samples;
    bo.seed = opt.seed;

    std::vector<Shape> shapes;
    if (opt.benchShapes.find("chain") != std::string::npos) shapes.push_back(Shape::Chain);
    if (opt.benchShapes.find("balanced") != std::string::npos) shapes.push_back(Shape::Balanced);
    if (shapes.empty()) {
        std::fprintf(stderr, "error: --shapes must contain chain and/or balanced\n");
        return 2;
    }

    std::vector<BenchRow> rows;
    bool allOk = true;
    for (const std::string& file : opt.benchFiles) {
        for (Shape shape : shapes) {
            try {
                rows.push_back(benchmarkCnf(file, shape, bo));
                printBenchRow(rows.back(), rows.size() == 1);
                allOk = allOk && rows.back().allOk();
                std::fflush(stdout);
            } catch (const std::exception& e) {
                std::fprintf(stderr, "error: %s: %s\n", file.c_str(), e.what());
                allOk = false;
            }
        }
    }
    if (!rows.empty()) {
        if (writeResultsJs(rows, bo, opt.outJs)) std::printf("\nresults written to %s\n", opt.outJs.c_str());
        else std::fprintf(stderr, "warning: could not write %s (does its folder exist?)\n", opt.outJs.c_str());
    }
    std::printf("R/I = recursive / iterative time in ms ('skip' = tree too deep for recursion)\n");
    return allOk ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    if (!parseArgs(argc, argv, opt)) return 2;
    if (opt.help) {
        std::printf("%s", kUsage);
        return 0;
    }
    try {
        if (opt.selftest) return runSelfTest();
        if (opt.bench) return runBench(opt);

        if (!opt.cnfPath.empty()) {
            const Cnf cnf = readDimacs(opt.cnfPath);
            const Shape shape = (opt.shape == "chain") ? Shape::Chain : Shape::Balanced;
            std::printf("CNF file %s: %d variables, %zu clauses, %zu literals; bracketing: %s\n", opt.cnfPath.c_str(),
                        cnf.numVars, cnf.numClauses(), cnf.lits.size(), opt.shape.c_str());
            SymbolTable syms;
            internCnfAtoms(cnf, syms);
            return runTasks(cnfToInfix(cnf, shape), syms, opt);
        }

        std::string text = opt.formula;
        if (!opt.haveFormula) {
            std::printf("Enter a fully parenthesised formula (~ not, * and, + or, > implies), e.g. ((p + q) * ~r)\n> ");
            std::fflush(stdout);
            if (!std::getline(std::cin, text) || text.find_first_not_of(" \t\r") == std::string::npos) {
                text = "(~(p * q) > (r + ~p))";
                std::printf("(no input - using the demo formula %s)\n", text.c_str());
            }
        }
        std::printf("input: %s\n", text.c_str());
        return runTasks(text, SymbolTable(), opt);
    } catch (const ParseError& e) {
        std::fprintf(stderr, "syntax error: %s\n", e.what());
        return 3;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}
