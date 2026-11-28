/**
 * @file draw.hpp
 * @brief Small helpers that draw a (small) parse tree as ASCII art or as an SVG picture.
 *
 * Both functions are meant for demonstrations and for the HTML report; they use recursion and are
 * therefore only intended for trees with at most a few hundred nodes.
 */
#ifndef DRAW_HPP
#define DRAW_HPP

#include <string>

#include "parse_tree.hpp"

namespace logic {

/**
 * @brief 2D branching ASCII tree:
 * @code
 *       *
 *      / \
 *     +   ~
 *    / \   \
 *   p   q   r
 * @endcode
 */
std::string asciiTree2D(const ParseTree& tree);

/**
 * @brief Classic vertical hierarchy dump, one node per line:
 * @code
 * *
 * |-- +
 * |   |-- p
 * |   `-- q
 * `-- ~
 *     `-- r
 * @endcode
 */
std::string asciiTreeVertical(const ParseTree& tree);

/**
 * @brief Default ASCII tree output. Uses 2D branching (asciiTree2D) if width <= maxCols,
 * otherwise falls back to vertical hierarchy (asciiTreeVertical).
 */
std::string asciiTree(const ParseTree& tree, int maxCols = 120);

/**
 * @brief Standalone SVG drawing of the tree (leaves evenly spaced, parents centred above their children).
 *
 * Operators are shown with logic symbols (and = `∧`, or = `∨`, implies = `→`, not = `¬`).
 * @return the complete SVG document as UTF-8 text
 */
std::string svgTree(const ParseTree& tree);

}  // namespace logic

#endif  // DRAW_HPP
