/**
 * @file truth_table_evaluator.cpp
 * @brief Implementation of TruthTableEvaluator methods.
 */
#include "truth_table_evaluator.hpp"

#include <algorithm>
#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

namespace logic {

namespace {

bool evalRec(const Node* n, const Assignment& v) {
    switch (n->kind) {
        case NodeKind::Atom:
            return v[static_cast<std::size_t>(n->atom)] != 0;
        case NodeKind::Not:
            return !evalRec(n->left, v);
        case NodeKind::And: {
            const bool l = evalRec(n->left, v);
            const bool r = evalRec(n->right, v);
            return l && r;
        }
        case NodeKind::Or: {
            const bool l = evalRec(n->left, v);
            const bool r = evalRec(n->right, v);
            return l || r;
        }
        case NodeKind::Implies: {
            const bool l = evalRec(n->left, v);
            const bool r = evalRec(n->right, v);
            return !l || r;
        }
    }
    return false;
}

}  // namespace

TruthTableEvaluator::TruthTableEvaluator(const ParseTree& tree) noexcept
    : tree_(tree) {}

bool TruthTableEvaluator::evalRecursive(const Node* root, const Assignment& values) {
    return root != nullptr && evalRec(root, values);
}

bool TruthTableEvaluator::evalIterative(const std::vector<const Node*>& postorder,
                                       const Assignment& values,
                                       std::vector<std::uint8_t>& scratch) {
    if (postorder.empty()) return false;
    if (scratch.size() < postorder.size() + 1) {
        scratch.resize(postorder.size() + 1);
    }
    std::uint8_t* s = scratch.data();
    std::size_t sp = 0;
    for (const Node* n : postorder) {
        switch (n->kind) {
            case NodeKind::Atom:
                s[sp++] = values[static_cast<std::size_t>(n->atom)] ? 1 : 0;
                break;
            case NodeKind::Not:
                s[sp - 1] ^= 1;
                break;
            case NodeKind::And:
                --sp;
                s[sp - 1] &= s[sp];
                break;
            case NodeKind::Or:
                --sp;
                s[sp - 1] |= s[sp];
                break;
            case NodeKind::Implies:
                --sp;
                s[sp - 1] = static_cast<std::uint8_t>((s[sp - 1] ^ 1) | s[sp]);
                break;
        }
    }
    return s[0] != 0;
}

bool TruthTableEvaluator::evaluateRecursive(const Assignment& assignment) const {
    return evalRecursive(tree_.root(), assignment);
}

bool TruthTableEvaluator::evaluateIterative(const Assignment& assignment) const {
    std::vector<std::uint8_t> scratch;
    return evaluateIterative(assignment, scratch);
}

bool TruthTableEvaluator::evaluateIterative(const Assignment& assignment,
                                           std::vector<std::uint8_t>& scratch) const {
    return evalIterative(tree_.postorderNodes(), assignment, scratch);
}

TruthTableResult TruthTableEvaluator::generateTruthTable(std::ostream* out, int maxAtoms,
                                                        std::uint64_t rowLimit) const {
    TruthTableResult res;
    res.atoms = tree_.usedAtoms();
    const int k = static_cast<int>(res.atoms.size());
    if (k == 0 || k > maxAtoms || k > 40) return res;
    res.computed = true;
    res.rows = std::uint64_t{1} << k;

    const std::vector<const Node*> post = tree_.postorderNodes();
    Assignment values(tree_.symbols().size(), 0);
    std::vector<std::uint8_t> scratch;

    std::vector<std::size_t> width(static_cast<std::size_t>(k));
    auto pad = [](const std::string& s, std::size_t w) {
        return s + std::string(w > s.size() ? w - s.size() : 0, ' ');
    };

    if (out) {
        for (int j = 0; j < k; ++j) {
            const std::string& name = tree_.symbols().name(res.atoms[static_cast<std::size_t>(j)]);
            width[static_cast<std::size_t>(j)] = std::max<std::size_t>(1, name.size());
            *out << pad(name, width[static_cast<std::size_t>(j)]) << "  ";
        }
        *out << "| result\n";
        for (int j = 0; j < k; ++j) {
            *out << std::string(width[static_cast<std::size_t>(j)], '-') << "--";
        }
        *out << "+-------\n";
    }

    for (std::uint64_t row = 0; row < res.rows; ++row) {
        for (int j = 0; j < k; ++j) {
            values[static_cast<std::size_t>(res.atoms[static_cast<std::size_t>(j)])] =
                static_cast<std::uint8_t>((row >> (k - 1 - j)) & 1u);
        }
        const bool v = evalIterative(post, values, scratch);
        if (v) ++res.trueRows;

        if (out && (rowLimit == 0 || row < rowLimit)) {
            for (int j = 0; j < k; ++j) {
                *out << pad(values[static_cast<std::size_t>(res.atoms[static_cast<std::size_t>(j)])] ? "T" : "F",
                            width[static_cast<std::size_t>(j)]) << "  ";
            }
            *out << "| " << (v ? 'T' : 'F') << '\n';
        }
    }

    if (out && rowLimit != 0 && res.rows > rowLimit) {
        *out << "... (" << (res.rows - rowLimit) << " more rows not shown)\n";
    }

    return res;
}

}  // namespace logic
