/**
 * @file parse_tree.cpp
 * @brief Implementation of ParseTree node management, traversals, and height algorithms.
 */
#include "parse_tree.hpp"

#include <algorithm>
#include <deque>
#include <string>
#include <utility>
#include <vector>

namespace logic {

char opSymbol(NodeKind kind) {
    switch (kind) {
        case NodeKind::Not:     return '~';
        case NodeKind::And:     return '*';
        case NodeKind::Or:      return '+';
        case NodeKind::Implies: return '>';
        default:                return '?';
    }
}

namespace {

/** Append the label of a node (atom name or operator symbol), separated by a space if needed. */
void appendLabel(std::string& out, const Node* n, const SymbolTable& syms) {
    if (!out.empty()) out.push_back(' ');
    if (n->kind == NodeKind::Atom) {
        out += syms.name(n->atom);
    } else {
        out.push_back(opSymbol(n->kind));
    }
}

void inRec(const Node* n, const SymbolTable& syms, std::string& out) {
    switch (n->kind) {
        case NodeKind::Atom:
            out += syms.name(n->atom);
            break;
        case NodeKind::Not:
            out.push_back('~');
            inRec(n->left, syms, out);
            break;
        default:
            out.push_back('(');
            inRec(n->left, syms, out);
            out.push_back(' ');
            out.push_back(opSymbol(n->kind));
            out.push_back(' ');
            inRec(n->right, syms, out);
            out.push_back(')');
            break;
    }
}

void preRec(const Node* n, const SymbolTable& syms, std::string& out) {
    appendLabel(out, n, syms);
    if (n->left) preRec(n->left, syms, out);
    if (n->right) preRec(n->right, syms, out);
}

void postRec(const Node* n, const SymbolTable& syms, std::string& out) {
    if (n->left) postRec(n->left, syms, out);
    if (n->right) postRec(n->right, syms, out);
    appendLabel(out, n, syms);
}

int heightRec(const Node* n) {
    if (n == nullptr) return 0;
    return 1 + std::max(heightRec(n->left), heightRec(n->right));
}

}  // namespace

Node* ParseTree::newNode(NodeKind kind, int atom, Node* left, Node* right) {
    pool_.push_back(Node{kind, atom, left, right});
    return &pool_.back();
}

TreeStats ParseTree::stats() const {
    TreeStats s;
    s.nodes = pool_.size();
    for (const Node& n : pool_) {
        if (n.kind == NodeKind::Atom) ++s.atoms;
        else if (n.kind == NodeKind::Not) ++s.nots;
        else ++s.binaries;
    }
    return s;
}

std::vector<int> ParseTree::usedAtoms() const {
    std::vector<char> seen(symbols_.size(), 0);
    for (const Node& n : pool_) {
        if (n.kind == NodeKind::Atom) {
            seen[static_cast<std::size_t>(n.atom)] = 1;
        }
    }
    std::vector<int> ids;
    for (std::size_t i = 0; i < seen.size(); ++i) {
        if (seen[i]) {
            ids.push_back(static_cast<int>(i));
        }
    }
    return ids;
}

//  Task 3: Traversals

std::string ParseTree::inorderRecursive() const {
    std::string out;
    if (root_) inRec(root_, symbols_, out);
    return out;
}

std::string ParseTree::inorderIterative() const {
    // Explicit stack: a null node pointer indicates the closing bracket marker ')'
    struct Frame { const Node* node; };
    std::string out;
    std::vector<Frame> stack;
    const Node* cur = root_;
    while (cur != nullptr || !stack.empty()) {
        while (cur != nullptr) {
            if (cur->kind == NodeKind::Atom) {
                out += symbols_.name(cur->atom);
                cur = nullptr;
            } else if (cur->kind == NodeKind::Not) {
                out.push_back('~');
                cur = cur->left;
            } else {
                out.push_back('(');
                stack.push_back({cur});
                cur = cur->left;
            }
        }
        if (stack.empty()) break;
        const Frame f = stack.back();
        stack.pop_back();
        if (f.node == nullptr) {
            out.push_back(')');
            continue;
        }
        out.push_back(' ');
        out.push_back(opSymbol(f.node->kind));
        out.push_back(' ');
        stack.push_back({nullptr});  // marker to emit ')' after right sub-tree
        cur = f.node->right;
    }
    return out;
}

std::string ParseTree::preorderRecursive() const {
    std::string out;
    if (root_) preRec(root_, symbols_, out);
    return out;
}

std::string ParseTree::preorderIterative() const {
    std::string out;
    if (!root_) return out;
    std::vector<const Node*> stack{root_};
    while (!stack.empty()) {
        const Node* n = stack.back();
        stack.pop_back();
        appendLabel(out, n, symbols_);
        if (n->right) stack.push_back(n->right);
        if (n->left) stack.push_back(n->left);
    }
    return out;
}

std::string ParseTree::postorderRecursive() const {
    std::string out;
    if (root_) postRec(root_, symbols_, out);
    return out;
}

std::string ParseTree::postorderIterative() const {
    std::string out;
    postorderVisit(root_, [&](const Node* n) { appendLabel(out, n, symbols_); });
    return out;
}

std::vector<const Node*> ParseTree::postorderNodes() const {
    std::vector<const Node*> nodes;
    nodes.reserve(nodeCount());
    postorderVisit(root_, [&](const Node* n) { nodes.push_back(n); });
    return nodes;
}

//  Task 4: Height Algorithms

int ParseTree::heightRecursive() const {
    return heightRec(root_);
}

int ParseTree::heightIterativeBFS() const {
    if (!root_) return 0;
    int levels = 0;
    std::deque<const Node*> queue{root_};
    while (!queue.empty()) {
        ++levels;
        for (std::size_t k = queue.size(); k > 0; --k) {
            const Node* n = queue.front();
            queue.pop_front();
            if (n->left) queue.push_back(n->left);
            if (n->right) queue.push_back(n->right);
        }
    }
    return levels;
}

int ParseTree::heightIterativeDFS() const {
    if (!root_) return 0;
    int best = 0;
    std::vector<std::pair<const Node*, int>> stack{{root_, 1}};
    while (!stack.empty()) {
        const auto [n, depth] = stack.back();
        stack.pop_back();
        best = std::max(best, depth);
        if (n->left) stack.push_back({n->left, depth + 1});
        if (n->right) stack.push_back({n->right, depth + 1});
    }
    return best;
}

}  // namespace logic
