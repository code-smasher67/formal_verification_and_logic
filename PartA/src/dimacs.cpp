/**
 * @file dimacs.cpp
 * @brief Implementation of the DIMACS reader and the CNF -> infix converter.
 */
#include "dimacs.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace logic {

bool Cnf::eval(const std::vector<std::uint8_t>& valueOfVar) const {
    std::size_t begin = 0;
    for (std::size_t c = 0; c < ends.size(); ++c) {
        bool satisfied = false;
        for (std::size_t i = begin; i < ends[c] && !satisfied; ++i) {
            const int lit = lits[i];
            const bool v = valueOfVar[static_cast<std::size_t>(std::abs(lit))] != 0;
            satisfied = (lit > 0) ? v : !v;
        }
        if (!satisfied) return false;   // an empty clause also ends up here
        begin = ends[c];
    }
    return true;
}

Cnf readDimacs(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open file: " + path);

    Cnf cnf;
    int declaredVars = 0;
    int maxVar = 0;
    std::string line;
    bool pendingLits = false;                       // literals read since the last 0
    while (std::getline(in, line)) {
        std::size_t i = 0;
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r')) ++i;
        if (i == line.size()) continue;             // blank line
        const char c = line[i];
        if (c == 'c') continue;                     // comment
        if (c == '%') break;                        // SATLIB end-of-data marker
        if (c == 'p') {                             // header: p cnf <vars> <clauses>
            int v = 0, m = 0;
            if (std::sscanf(line.c_str() + i, "p cnf %d %d", &v, &m) >= 1) declaredVars = v;
            continue;
        }
        const char* s = line.c_str() + i;           // clause data: integers, 0 terminates a clause
        char* end = nullptr;
        for (;;) {
            const long v = std::strtol(s, &end, 10);
            if (end == s) break;                    // no more numbers on this line
            s = end;
            if (v == 0) {
                cnf.ends.push_back(cnf.lits.size());
                pendingLits = false;
            } else {
                cnf.lits.push_back(static_cast<int>(v));
                maxVar = std::max(maxVar, static_cast<int>(std::labs(v)));
                pendingLits = true;
            }
        }
    }
    if (pendingLits) cnf.ends.push_back(cnf.lits.size());   // last clause without a trailing 0
    if (cnf.ends.empty()) throw std::runtime_error("no clauses found in " + path);
    cnf.numVars = std::max(declaredVars, maxVar);
    return cnf;
}

namespace {

void appendLiteral(std::string& s, int lit) {
    if (lit < 0) s.push_back('~');
    s.push_back('x');
    s += std::to_string(std::abs(lit));
}

/** items [lo, hi) joined by `op`, bracketed as a left-nested chain: ((a op b) op c) */
template <class Item>
void emitChain(std::string& s, std::size_t lo, std::size_t hi, char op, Item&& item) {
    s.append(hi - lo - 1, '(');
    item(lo);
    for (std::size_t i = lo + 1; i < hi; ++i) {
        s.push_back(' ');
        s.push_back(op);
        s.push_back(' ');
        item(i);
        s.push_back(')');
    }
}

/** items [lo, hi) joined by `op`, bracketed by recursive halving (depth log2 n) */
template <class Item>
void emitBalanced(std::string& s, std::size_t lo, std::size_t hi, char op, Item& item) {
    if (hi - lo == 1) { item(lo); return; }
    const std::size_t mid = lo + (hi - lo) / 2;
    s.push_back('(');
    emitBalanced(s, lo, mid, op, item);
    s.push_back(' ');
    s.push_back(op);
    s.push_back(' ');
    emitBalanced(s, mid, hi, op, item);
    s.push_back(')');
}

template <class Item>
void emitJoined(std::string& s, std::size_t lo, std::size_t hi, char op, Shape shape, Item&& item) {
    if (shape == Shape::Chain) emitChain(s, lo, hi, op, item);
    else emitBalanced(s, lo, hi, op, item);
}

}  // namespace

std::string cnfToInfix(const Cnf& cnf, Shape shape) {
    if (cnf.ends.empty()) throw std::runtime_error("CNF has no clauses");
    std::string out;
    out.reserve(cnf.lits.size() * 14 + cnf.ends.size() * 8);

    auto clause = [&](std::size_t c) {
        const std::size_t b = (c == 0) ? 0 : cnf.ends[c - 1];
        const std::size_t e = cnf.ends[c];
        if (b == e) {                               // empty clause = false
            out += "(x1 * ~x1)";
            return;
        }
        emitJoined(out, b, e, '+', shape, [&](std::size_t i) { appendLiteral(out, cnf.lits[i]); });
    };
    emitJoined(out, 0, cnf.ends.size(), '*', shape, clause);
    return out;
}

void internCnfAtoms(const Cnf& cnf, SymbolTable& symbols) {
    std::vector<char> seen(static_cast<std::size_t>(cnf.numVars) + 1, 0);
    for (int lit : cnf.lits) seen[static_cast<std::size_t>(std::abs(lit))] = 1;
    for (int v = 1; v <= cnf.numVars; ++v)
        if (seen[static_cast<std::size_t>(v)]) symbols.intern("x" + std::to_string(v));
}

}  // namespace logic
