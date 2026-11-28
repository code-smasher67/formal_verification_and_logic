/**
 * @file logic_expression.cpp
 * @brief Implementation of LogicExpression and the Tasks 1 & 2 parsing algorithms.
 */
#include "logic_expression.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace logic {

namespace {

bool isOperator(TokKind k) {
    return k == TokKind::Not || k == TokKind::And || k == TokKind::Or || k == TokKind::Implies;
}

/** Precedence: ~ binds tightest, > loosest. */
int precedence(TokKind k) {
    switch (k) {
        case TokKind::Not:     return 4;
        case TokKind::And:     return 3;
        case TokKind::Or:      return 2;
        case TokKind::Implies: return 1;
        default:               return 0;
    }
}

NodeKind toNodeKind(TokKind k) {
    switch (k) {
        case TokKind::Not:     return NodeKind::Not;
        case TokKind::And:     return NodeKind::And;
        case TokKind::Or:      return NodeKind::Or;
        case TokKind::Implies: return NodeKind::Implies;
        default:               return NodeKind::Atom;
    }
}

char tokSymbol(TokKind k) {
    switch (k) {
        case TokKind::Not:     return '~';
        case TokKind::And:     return '*';
        case TokKind::Or:      return '+';
        case TokKind::Implies: return '>';
        default:               return '?';
    }
}

}
//  Task 1: Tokenizer and Infix -> Prefix

std::vector<Token> tokenize(const std::string& text, SymbolTable& symbols) {
    std::vector<Token> out;
    out.reserve(text.size() / 2 + 1);
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (std::isspace(c)) {
            ++i;
            continue;
        }
        switch (c) {
            case '~': out.push_back({TokKind::Not, -1});     ++i; continue;
            case '*': out.push_back({TokKind::And, -1});     ++i; continue;
            case '+': out.push_back({TokKind::Or, -1});      ++i; continue;
            case '>': out.push_back({TokKind::Implies, -1}); ++i; continue;
            case '(': out.push_back({TokKind::LParen, -1});  ++i; continue;
            case ')': out.push_back({TokKind::RParen, -1});  ++i; continue;
            default: break;
        }
        if (std::isalpha(c) || c == '_') {
            std::size_t j = i + 1;
            while (j < text.size() && (std::isalnum(static_cast<unsigned char>(text[j])) || text[j] == '_')) {
                ++j;
            }
            out.push_back({TokKind::Atom, symbols.intern(text.substr(i, j - i))});
            i = j;
            continue;
        }
        throw ParseError(std::string("unexpected character '") + static_cast<char>(c) +
                         "' at position " + std::to_string(i));
    }
    return out;
}

std::vector<Token> infixToPrefix(const std::vector<Token>& infix) {
    std::vector<Token> out;
    std::vector<Token> stack;
    out.reserve(infix.size());

    for (std::size_t i = infix.size(); i-- > 0;) {
        const Token t = infix[i];
        switch (t.kind) {
            case TokKind::Atom:
                out.push_back(t);
                break;
            case TokKind::RParen:
                stack.push_back({TokKind::LParen, -1});
                break;
            case TokKind::LParen:
                while (!stack.empty() && stack.back().kind != TokKind::LParen) {
                    out.push_back(stack.back());
                    stack.pop_back();
                }
                if (stack.empty()) {
                    throw ParseError("unbalanced parentheses: '(' without ')'");
                }
                stack.pop_back();
                break;
            default: {
                while (!stack.empty() && isOperator(stack.back().kind)) {
                    const int top = precedence(stack.back().kind);
                    const int cur = precedence(t.kind);
                    const bool pop = top > cur || (top == cur && t.kind == TokKind::Implies);
                    if (!pop) break;
                    out.push_back(stack.back());
                    stack.pop_back();
                }
                stack.push_back(t);
                break;
            }
        }
    }
    while (!stack.empty()) {
        if (stack.back().kind == TokKind::LParen) {
            throw ParseError("unbalanced parentheses: ')' without '('");
        }
        out.push_back(stack.back());
        stack.pop_back();
    }
    std::reverse(out.begin(), out.end());
    return out;
}

std::string tokensToString(const std::vector<Token>& tokens, const SymbolTable& symbols, TokenStyle style) {
    std::string out;
    out.reserve(tokens.size() * 3);
    for (const Token& t : tokens) {
        if (style == TokenStyle::Prefix && !out.empty()) {
            out.push_back(' ');
        }
        switch (t.kind) {
            case TokKind::Atom:
                out += symbols.name(t.atom);
                break;
            case TokKind::Not:
                out.push_back('~');
                break;
            case TokKind::LParen:
                out.push_back('(');
                break;
            case TokKind::RParen:
                out.push_back(')');
                break;
            default:
                if (style == TokenStyle::Infix) {
                    out.push_back(' ');
                    out.push_back(tokSymbol(t.kind));
                    out.push_back(' ');
                } else {
                    out.push_back(tokSymbol(t.kind));
                }
                break;
        }
    }
    return out;
}
//  Task 2: Build ParseTree from Prefix

ParseTree buildParseTree(const std::vector<Token>& prefix, SymbolTable symbols) {
    ParseTree tree;
    tree.setSymbols(std::move(symbols));
    std::vector<Node*> stack;

    for (std::size_t i = prefix.size(); i-- > 0;) {
        const Token& t = prefix[i];
        switch (t.kind) {
            case TokKind::Atom:
                stack.push_back(tree.newNode(NodeKind::Atom, t.atom, nullptr, nullptr));
                break;
            case TokKind::Not: {
                if (stack.empty()) {
                    throw ParseError("'~' has no operand");
                }
                Node* operand = stack.back();
                stack.pop_back();
                stack.push_back(tree.newNode(NodeKind::Not, -1, operand, nullptr));
                break;
            }
            case TokKind::And:
            case TokKind::Or:
            case TokKind::Implies: {
                if (stack.size() < 2) {
                    throw ParseError(std::string("operator '") + tokSymbol(t.kind) + "' needs two operands");
                }
                Node* left = stack.back();
                stack.pop_back();
                Node* right = stack.back();
                stack.pop_back();
                stack.push_back(tree.newNode(toNodeKind(t.kind), -1, left, right));
                break;
            }
            default:
                throw ParseError("parenthesis found in a prefix expression");
        }
    }
    if (stack.empty()) {
        throw ParseError("empty formula");
    }
    if (stack.size() != 1) {
        throw ParseError("malformed formula: operands without an operator between them");
    }
    tree.setRoot(stack.back());
    return tree;
}

//  LogicExpression

LogicExpression::LogicExpression(const std::string& formula)
    : LogicExpression(formula, SymbolTable()) {}

LogicExpression::LogicExpression(const std::string& formula, SymbolTable symbols)
    : source_(formula) {
    infix_ = tokenize(source_, symbols);
    prefix_ = infixToPrefix(infix_);
    tree_ = buildParseTree(prefix_, std::move(symbols));
}

std::string LogicExpression::prefix() const {
    return tokensToString(prefix_, tree_.symbols(), TokenStyle::Prefix);
}

std::string LogicExpression::formattedInfix() const {
    return tokensToString(infix_, tree_.symbols(), TokenStyle::Infix);
}

}  // namespace logic
