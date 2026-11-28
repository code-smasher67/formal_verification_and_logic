/**
 * @file logic_expression.hpp
 * @brief LogicExpression class coordinating tokenization, prefix conversion, and parse tree construction.
 */
#ifndef LOGIC_EXPRESSION_HPP
#define LOGIC_EXPRESSION_HPP

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "parse_tree.hpp"
#include "symbol_table.hpp"

namespace logic {

/** @brief Thrown when an input formula is syntactically invalid or malformed. */
struct ParseError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

/** @brief Kinds of lexical tokens recognized in propositional logic formulas. */
enum class TokKind : std::uint8_t { Atom, Not, And, Or, Implies, LParen, RParen };

/** @brief A lexical token (8 bytes). For atoms, atom contains the SymbolTable ID. */
struct Token {
    TokKind kind;  ///< What kind of token
    int atom;      ///< SymbolTable ID if kind == TokKind::Atom, else -1
};

/** @brief Formatting style for tokensToString(). */
enum class TokenStyle {
    Infix,   ///< Fully parenthesised infix, e.g. `((p + q) * ~r)`
    Prefix   ///< Space-separated prefix tokens, e.g. `* + p q ~ r`
};

//  Low-level parser functions (Tasks 1 & 2)

/**
 * @brief Split a formula string into a vector of lexical tokens.
 * @param text Infix formula text.
 * @param symbols Atoms found are interned here in order of appearance.
 * @return Token sequence.
 * @throws ParseError On unrecognized characters.
 */
std::vector<Token> tokenize(const std::string& text, SymbolTable& symbols);

/**
 * @brief Convert infix tokens into prefix (Polish) notation via reversed Shunting-Yard.
 * @param infix Infix tokens from tokenize().
 * @return Prefix token sequence without parentheses.
 * @throws ParseError On unbalanced parentheses.
 */
std::vector<Token> infixToPrefix(const std::vector<Token>& infix);

/**
 * @brief Render a sequence of tokens into formatted text.
 */
std::string tokensToString(const std::vector<Token>& tokens, const SymbolTable& symbols, TokenStyle style);

/**
 * @brief Build a rooted binary parse tree from a prefix token sequence.
 * @param prefix Output of infixToPrefix().
 * @param symbols Symbol table holding atom names (moved into the tree).
 * @return Constructed ParseTree.
 * @throws ParseError If operators lack operands or operands are surplus.
 */
ParseTree buildParseTree(const std::vector<Token>& prefix, SymbolTable symbols);

//  Class LogicExpression

/**
 * @brief Represents a propositional logic formula and encapsulates its parsing pipeline.
 *
 * Coordinates lexical analysis, infix-to-prefix conversion, and rooted binary
 * parse tree construction. Preserves the original formula string and exposes
 * structured representations and the resulting ParseTree without duplication.
 */
class LogicExpression {
public:
    /**
     * @brief Construct an expression from an infix formula string using a fresh SymbolTable.
     * @param formula Infix formula, e.g. `"((p + q) * ~r)"`.
     * @throws ParseError If the formula is malformed.
     */
    explicit LogicExpression(const std::string& formula);

    /**
     * @brief Construct an expression using a pre-populated SymbolTable (e.g. for ordered DIMACS variables).
     * @param formula Infix formula string.
     * @param symbols Initial symbol table.
     * @throws ParseError If the formula is malformed.
     */
    LogicExpression(const std::string& formula, SymbolTable symbols);

    /** @brief The original input formula string. */
    const std::string& source() const noexcept { return source_; }

    /** @brief Reference to the constructed ParseTree. */
    const ParseTree& tree() const noexcept { return tree_; }

    /** @brief Mutable reference to the constructed ParseTree. */
    ParseTree& tree() noexcept { return tree_; }

    /** @brief Infix tokens produced by tokenization. */
    const std::vector<Token>& infixTokens() const noexcept { return infix_; }

    /** @brief Prefix tokens produced by infixToPrefix conversion. */
    const std::vector<Token>& prefixTokens() const noexcept { return prefix_; }

    /** @brief Formatted prefix string representation (space-separated). */
    std::string prefix() const;

    /** @brief Formatted infix string representation. */
    std::string formattedInfix() const;

private:
    std::string source_;
    std::vector<Token> infix_;
    std::vector<Token> prefix_;
    ParseTree tree_;
};

}  // namespace logic

#endif  // LOGIC_EXPRESSION_HPP
