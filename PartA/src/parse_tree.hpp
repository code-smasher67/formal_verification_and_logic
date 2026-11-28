/**
 * @file parse_tree.hpp
 * @brief Representation and algorithms for the rooted binary parse tree of a logic formula.
 */
#ifndef LOGIC_PARSE_TREE_HPP
#define LOGIC_PARSE_TREE_HPP

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "symbol_table.hpp"

namespace logic {

/** @brief Node kinds of the binary parse tree. */
enum class NodeKind : std::uint8_t { Atom, Not, And, Or, Implies };

/** @brief Returns the ASCII character for an operator (`~`, `*`, `+`, `>`); `?` for atoms. */
char opSymbol(NodeKind kind);

/**
 * @brief A node in the rooted binary parse tree (24 bytes on 64-bit systems).
 *
 * For leaf atoms, atom holds the symbol table index; left and right are null.
 * For negation (~), left points to the operand and right is null.
 * For binary operators (*, +, >), left and right point to children.
 */
struct Node {
    NodeKind kind;  ///< Atom, Not, And, Or, Implies
    int atom;       ///< SymbolTable id for leaves, -1 for operators
    Node* left;     ///< Left operand (or sole operand of `~`)
    Node* right;    ///< Right operand (null for leaves and `~`)
};

/** @brief Node count statistics for a parse tree. */
struct TreeStats {
    std::size_t nodes = 0;      ///< Total nodes
    std::size_t atoms = 0;      ///< Leaf atoms
    std::size_t nots = 0;       ///< Unary negation nodes
    std::size_t binaries = 0;   ///< Binary operator nodes (*, +, >)
};

/**
 * @brief Parse tree managing node allocation and structure for a propositional formula.
 *
 * Nodes are allocated inside a std::deque pool to guarantee pointer stability without
 * per-node heap allocations. Because the deque destructor deallocates chunks directly,
 * destruction does not recurse down tree pointers and cannot overflow the stack for trees
 * of extreme depth (e.g., 200,000+ nodes).
 */
class ParseTree {
public:
    ParseTree() = default;
    ~ParseTree() = default;

    // Non-copyable to prevent pointer invalidation across duplicate node pools
    ParseTree(const ParseTree&) = delete;
    ParseTree& operator=(const ParseTree&) = delete;

    // Move-constructible and move-assignable
    ParseTree(ParseTree&&) noexcept = default;
    ParseTree& operator=(ParseTree&&) noexcept = default;

    /**
     * @brief Allocate and initialize a node in the internal pool.
     * @return Stable pointer to the new Node.
     */
    Node* newNode(NodeKind kind, int atom, Node* left, Node* right);

    /** @brief Get pointer to the root node (null if empty). */
    Node* root() const noexcept { return root_; }

    /** @brief Set the root node pointer. */
    void setRoot(Node* r) noexcept { root_ = r; }

    /** @brief Read-only access to the associated symbol table. */
    const SymbolTable& symbols() const noexcept { return symbols_; }

    /** @brief Mutable access to the associated symbol table. */
    SymbolTable& symbols() noexcept { return symbols_; }

    /** @brief Replace the symbol table via move. */
    void setSymbols(SymbolTable syms) noexcept { symbols_ = std::move(syms); }

    /** @brief Number of nodes allocated in the pool. */
    std::size_t nodeCount() const noexcept { return pool_.size(); }

    /** @brief Whether the tree is empty. */
    bool empty() const noexcept { return root_ == nullptr; }

    /** @brief Gather counts of total nodes, atoms, negations, and binary connectives. */
    TreeStats stats() const;

    /** @brief Gather sorted list of unique atom IDs actually appearing in the tree. */
    std::vector<int> usedAtoms() const;

        //  Task 3: Traversals
    
    /** @brief Recursive in-order traversal generating parenthesised infix text. */
    std::string inorderRecursive() const;

    /** @brief Iterative in-order traversal using an explicit stack with closing markers. */
    std::string inorderIterative() const;

    /** @brief Recursive pre-order traversal producing space-separated prefix tokens. */
    std::string preorderRecursive() const;

    /** @brief Iterative pre-order traversal using an explicit stack. */
    std::string preorderIterative() const;

    /** @brief Recursive post-order traversal producing space-separated postfix tokens. */
    std::string postorderRecursive() const;

    /** @brief Iterative post-order traversal using a stack and last-visited tracking. */
    std::string postorderIterative() const;

    /** @brief Return all nodes in post-order sequence (children before parents). */
    std::vector<const Node*> postorderNodes() const;

        //  Task 4: Height Algorithms
    
    /** @brief Height via recursion: 1 + max(h(left), h(right)). O(n) time, O(h) call stack. */
    int heightRecursive() const;

    /** @brief Height via iterative BFS queue (counting levels). O(n) time, O(width) memory. */
    int heightIterativeBFS() const;

    /** @brief Height via iterative DFS stack with depth tracking. O(n) time, O(h) memory. */
    int heightIterativeDFS() const;

private:
    Node* root_ = nullptr;
    SymbolTable symbols_;
    std::deque<Node> pool_;
};

//  Traversing helper template

/**
 * @brief Iterative post-order tree walk calling visit(const Node*) for every node.
 * @tparam Visitor Callable taking `const Node*`.
 */
template <class Visitor>
void postorderVisit(const Node* root, Visitor&& visit) {
    std::vector<const Node*> stack;
    const Node* cur = root;
    const Node* last = nullptr;
    while (cur != nullptr || !stack.empty()) {
        if (cur != nullptr) {
            stack.push_back(cur);
            cur = cur->left;
        } else {
            const Node* top = stack.back();
            if (top->right != nullptr && last != top->right) {
                cur = top->right;
            } else {
                visit(top);
                last = top;
                stack.pop_back();
            }
        }
    }
}

//  Free-function wrappers
inline std::string inorderRecursive(const ParseTree& tree) { return tree.inorderRecursive(); }
inline std::string inorderIterative(const ParseTree& tree) { return tree.inorderIterative(); }
inline std::string preorderRecursive(const ParseTree& tree) { return tree.preorderRecursive(); }
inline std::string preorderIterative(const ParseTree& tree) { return tree.preorderIterative(); }
inline std::string postorderRecursive(const ParseTree& tree) { return tree.postorderRecursive(); }
inline std::string postorderIterative(const ParseTree& tree) { return tree.postorderIterative(); }
inline std::vector<const Node*> postorderNodes(const ParseTree& tree) { return tree.postorderNodes(); }

inline int heightRecursive(const ParseTree& tree) { return tree.heightRecursive(); }
inline int heightIterativeBFS(const ParseTree& tree) { return tree.heightIterativeBFS(); }
inline int heightIterativeDFS(const ParseTree& tree) { return tree.heightIterativeDFS(); }

}  // namespace logic

#endif  // LOGIC_PARSE_TREE_HPP
