/**
 * @file selftest.cpp
 * @brief Hand-written and randomised tests of Tasks 1-5 (run with `logic_tool --selftest`).
 *
 * The random tests generate fully parenthesised formulas and compare the library against an
 * independent recursive-descent evaluator that works directly on the infix tokens (no prefix
 * conversion, no tree), over *all* assignments.
 */
#include <cstdio>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "bench.hpp"
#include "logic_expression.hpp"
#include "parse_tree.hpp"
#include "symbol_table.hpp"
#include "truth_table_evaluator.hpp"

namespace logic {

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const std::string& what) {
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("  FAIL: %s\n", what.c_str());
    }
}

std::string strip(const std::string& s) {
    std::string r;
    for (char c : s)
        if (c != ' ') r.push_back(c);
    return r;
}

/** Result of the Task 1-2 pipeline for one formula. */
struct Parsed {
    std::vector<Token> infix, prefix;
    ParseTree tree;
};

Parsed parse(const std::string& text) {
    LogicExpression expr(text);
    Parsed p;
    p.infix = expr.infixTokens();
    p.prefix = expr.prefixTokens();
    p.tree = std::move(expr.tree());
    return p;
}

bool parses(const std::string& text) {
    try {
        parse(text);
        return true;
    } catch (const ParseError&) {
        return false;
    }
}

/** Independent evaluator for FULLY PARENTHESISED infix tokens (recursive descent). */
bool evalDirect(const std::vector<Token>& tk, std::size_t& pos, const Assignment& a) {
    const Token t = tk[pos++];
    switch (t.kind) {
        case TokKind::Atom: return a[static_cast<std::size_t>(t.atom)] != 0;
        case TokKind::Not:  return !evalDirect(tk, pos, a);
        case TokKind::LParen: {
            const bool l = evalDirect(tk, pos, a);
            const Token op = tk[pos++];
            const bool r = evalDirect(tk, pos, a);
            ++pos;  // the closing ')'
            if (op.kind == TokKind::And) return l && r;
            if (op.kind == TokKind::Or) return l || r;
            return !l || r;
        }
        default: return false;
    }
}

/** Random fully parenthesised formula over atoms with assorted multi-character names. */
std::string randomFormula(std::mt19937& rng, int depth, int numAtoms) {
    static const char* names[] = {"p", "q", "r1", "s_2", "tt", "x10"};
    const int r = static_cast<int>(rng() % 10);
    if (depth == 0 || r < 2) {
        std::string a = names[rng() % static_cast<unsigned>(numAtoms)];
        return (rng() % 3 == 0) ? "~" + a : a;
    }
    if (r < 3) return "~" + randomFormula(rng, depth - 1, numAtoms);
    const char op = "*+>"[rng() % 3];
    return "(" + randomFormula(rng, depth - 1, numAtoms) + " " + op + " " + randomFormula(rng, depth - 1, numAtoms) + ")";
}

// ---------------------------------------------------------------------------------------
void knownAnswers() {
    std::printf("[1] known answers (infix -> prefix, post-order, height)\n");
    struct Case { const char* infix; const char* prefix; const char* postfix; int height; };
    const Case cases[] = {
        {"p", "p", "p", 1},
        {"~p", "~ p", "p ~", 2},
        {"~~p", "~ ~ p", "p ~ ~", 3},
        {"(p + q)", "+ p q", "p q +", 2},
        {"((p + q) * ~r)", "* + p q ~ r", "p q + r ~ *", 3},
        {"(~(p * q) > (r + ~p))", "> ~ * p q + r ~ p", "p q * ~ r p ~ + >", 4},
        {"(p > (q > r))", "> p > q r", "p q r > >", 3},
        {"((p > q) > r)", "> > p q r", "p q > r >", 3},
        {"((p * q) + (r * s))", "+ * p q * r s", "p q * r s * +", 3},
        {"~(~p + q)", "~ + ~ p q", "p ~ q + ~", 4},
        {"(x12 + ~y_3)", "+ x12 ~ y_3", "x12 y_3 ~ +", 3},
    };
    for (const Case& c : cases) {
        const Parsed p = parse(c.infix);
        const std::string prefix = tokensToString(p.prefix, p.tree.symbols(), TokenStyle::Prefix);
        check(prefix == c.prefix, std::string("prefix of ") + c.infix + " = '" + prefix + "', expected '" + c.prefix + "'");
        check(preorderIterative(p.tree) == c.prefix, std::string("pre-order (iterative) of ") + c.infix);
        check(preorderRecursive(p.tree) == c.prefix, std::string("pre-order (recursive) of ") + c.infix);
        check(postorderIterative(p.tree) == c.postfix, std::string("post-order (iterative) of ") + c.infix);
        check(postorderRecursive(p.tree) == c.postfix, std::string("post-order (recursive) of ") + c.infix);
        check(strip(inorderIterative(p.tree)) == strip(c.infix), std::string("in-order (iterative) round trip of ") + c.infix);
        check(strip(inorderRecursive(p.tree)) == strip(c.infix), std::string("in-order (recursive) round trip of ") + c.infix);
        check(heightRecursive(p.tree) == c.height && heightIterativeBFS(p.tree) == c.height &&
                  heightIterativeDFS(p.tree) == c.height,
              std::string("height of ") + c.infix);
    }
}

void precedenceCases() {
    std::printf("[2] unbracketed input uses precedence ~ > * > + > and '>' is right-associative\n");
    const char* pairs[][2] = {
        {"p + q * r > s", "((p + (q * r)) > s)"}, {"p > q > r", "(p > (q > r))"},     {"~p * q", "(~p * q)"},
        {"~(p + q) * r", "(~(p + q) * r)"},       {"p * q + r", "((p * q) + r)"},     {"~~p > q", "(~~p > q)"},
        {"p * q * r", "((p * q) * r)"},           {"p + q + r", "((p + q) + r)"},
    };
    for (const auto& pr : pairs) {
        const Parsed p = parse(pr[0]);
        check(inorderIterative(p.tree) == pr[1], std::string("'") + pr[0] + "' should read as " + pr[1] + " but gave " + inorderIterative(p.tree));
    }
}

void truthTables() {
    std::printf("[3] truth tables\n");
    struct Case { const char* infix; unsigned long long trueRows, rows; };
    const Case cases[] = {
        {"((p > q) > (~q > ~p))", 4, 4},           // contraposition: tautology
        {"(p * ~p)", 0, 2},                        // contradiction
        {"((p + q) * ~r)", 3, 8},
        {"(p > q)", 3, 4},
        {"((p * q) > p)", 4, 4},
        {"(((a + b) * (~a + c)) > (b + c))", 8, 8},  // resolution rule
        {"(p + ~p)", 2, 2},
    };
    for (const Case& c : cases) {
        const Parsed p = parse(c.infix);
        const TruthTableResult t = truthTable(p.tree, nullptr, 20);
        check(t.computed && t.rows == c.rows && t.trueRows == c.trueRows,
              std::string("truth table of ") + c.infix + ": " + std::to_string(t.trueRows) + "/" + std::to_string(t.rows));
    }
    std::ostringstream os;
    truthTable(parse("(p > q)").tree, &os, 20);
    check(os.str() == "p  q  | result\n------+-------\nF  F  | T\nF  T  | T\nT  F  | F\nT  T  | T\n",
          "printed truth table of (p > q) has the expected layout");
    check(!truthTable(parse("((p + q) * ~r)").tree, nullptr, 2).computed, "truth table refused when atoms > maxAtoms");
}

void errorCases() {
    std::printf("[4] malformed input is rejected with ParseError\n");
    const char* bad[] = {"((p + q)", "(p + q))", "(p + )", "p q", "", "()", "p # q", "~", "(* p)", "(p +)", ")p("};
    for (const char* b : bad) check(!parses(b), std::string("'") + b + "' must be rejected");
}

void randomized() {
    std::printf("[5] 1500 random formulas, every assignment checked against an independent evaluator\n");
    std::mt19937 rng(2024);
    int allTrue = 0, allFalse = 0;
    for (int iter = 0; iter < 1500; ++iter) {
        const int numAtoms = 1 + static_cast<int>(rng() % 6);
        const std::string text = randomFormula(rng, 1 + static_cast<int>(rng() % 6), numAtoms);
        const Parsed p = parse(text);
        const std::string what = " [" + text + "]";

        check(strip(inorderIterative(p.tree)) == strip(text), "in-order iterative round trip" + what);
        check(inorderIterative(p.tree) == inorderRecursive(p.tree), "in-order rec == iter" + what);
        const std::string pre = tokensToString(p.prefix, p.tree.symbols(), TokenStyle::Prefix);
        check(preorderIterative(p.tree) == pre && preorderRecursive(p.tree) == pre, "pre-order == prefix" + what);
        check(postorderIterative(p.tree) == postorderRecursive(p.tree), "post-order rec == iter" + what);
        const int h = heightRecursive(p.tree);
        check(h == heightIterativeBFS(p.tree) && h == heightIterativeDFS(p.tree), "heights agree" + what);
        check(p.tree.nodeCount() == p.prefix.size(), "one node per prefix token" + what);

        const std::vector<int> used = p.tree.usedAtoms();
        const int k = static_cast<int>(used.size());
        const std::vector<const Node*> post = postorderNodes(p.tree);
        std::vector<std::uint8_t> scratch;
        Assignment a(p.tree.symbols().size(), 0);
        unsigned long long trues = 0;
        bool evalAgrees = true;
        for (unsigned long long row = 0; row < (1ull << k); ++row) {
            for (int j = 0; j < k; ++j) a[static_cast<std::size_t>(used[static_cast<std::size_t>(j)])] = static_cast<std::uint8_t>((row >> (k - 1 - j)) & 1u);
            std::size_t pos = 0;
            const bool direct = evalDirect(p.infix, pos, a);
            const bool viaIter = evalIterative(post, a, scratch);
            const bool viaRec = evalRecursive(p.tree.root(), a);
            evalAgrees = evalAgrees && direct == viaIter && direct == viaRec;
            if (direct) ++trues;
        }
        check(evalAgrees, "evaluation agrees with the independent evaluator" + what);
        const TruthTableResult t = truthTable(p.tree, nullptr, 20);
        check(t.computed && t.rows == (1ull << k) && t.trueRows == trues, "truth-table count" + what);
        if (trues == (1ull << k)) ++allTrue;
        if (trues == 0) ++allFalse;
    }
    std::printf("    (%d tautologies and %d contradictions were among the random formulas)\n", allTrue, allFalse);
}

void deepChain() {
    const std::size_t n = 200000;
    std::printf("[6] stress: a left-nested chain of %zu atoms (height %zu) - iterative code only\n", n, n);
    std::string text(n - 1, '(');
    text += "x0";
    for (std::size_t i = 1; i < n; ++i) text += " + x" + std::to_string(i) + ")";
    const Parsed p = parse(text);
    check(p.tree.nodeCount() == 2 * n - 1, "node count of the chain");
    check(heightIterativeBFS(p.tree) == static_cast<int>(n) && heightIterativeDFS(p.tree) == static_cast<int>(n), "chain height");
    check(strip(inorderIterative(p.tree)) == strip(text), "iterative in-order reproduces the chain");
    check(!preorderIterative(p.tree).empty() && !postorderIterative(p.tree).empty(), "iterative pre/post-order on the chain");
    const std::vector<const Node*> post = postorderNodes(p.tree);
    std::vector<std::uint8_t> scratch;
    Assignment a(p.tree.symbols().size(), 0);
    check(!evalIterative(post, a, scratch), "all-false chain is false");
    a[0] = 1;
    check(evalIterative(post, a, scratch), "chain with x0 true is true");
    // the tree is destroyed here: the pool-based destructor is not recursive, so this cannot overflow the stack
}

}  // namespace

int runSelfTest() {
    g_checks = g_failures = 0;
    knownAnswers();
    precedenceCases();
    truthTables();
    errorCases();
    randomized();
    deepChain();
    if (g_failures == 0) std::printf("\nSELFTEST PASSED  (%d checks)\n", g_checks);
    else std::printf("\nSELFTEST FAILED  (%d of %d checks failed)\n", g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}

}  // namespace logic
