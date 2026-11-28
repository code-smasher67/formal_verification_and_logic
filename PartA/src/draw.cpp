/**
 * @file draw.cpp
 * @brief ASCII and SVG rendering of small parse trees.
 */
#include "draw.hpp"

#include <algorithm>
#include <functional>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace logic {

namespace {

/** Label shown in the ASCII dump (ASCII symbols, as typed by the user). */
std::string asciiLabel(const Node* n, const SymbolTable& syms) {
    return n->kind == NodeKind::Atom ? syms.name(n->atom) : std::string(1, opSymbol(n->kind));
}

/** Label shown in the SVG (logic symbols, UTF-8). */
std::string svgLabel(const Node* n, const SymbolTable& syms) {
    switch (n->kind) {
        case NodeKind::Atom:    return syms.name(n->atom);
        case NodeKind::Not:     return "\xC2\xAC";          // ¬
        case NodeKind::And:     return "\xE2\x88\xA7";     // ∧
        case NodeKind::Or:      return "\xE2\x88\xA8";        // ∨
        case NodeKind::Implies: return "\xE2\x86\x92";    // →
    }
    return "?";
}

std::string xmlEscape(const std::string& s) {
    std::string r;
    for (char c : s) {
        if (c == '<') r += "&lt;";
        else if (c == '>') r += "&gt;";
        else if (c == '&') r += "&amp;";
        else r.push_back(c);
    }
    return r;
}

struct TreeBox {
    std::vector<std::string> lines;
    int width = 0;
    int rootCol = 0;
};

TreeBox build2DBox(const Node* n, const SymbolTable& syms) {
    if (!n) return {};

    const std::string valStr = asciiLabel(n, syms);
    const int valLen = static_cast<int>(valStr.size());

    // 1. Leaf node
    if (!n->left && !n->right) {
        return {{valStr}, valLen, valLen / 2};
    }

    // 2. Unary negation (draws a '\' branch down-right to its child)
    if (n->left && !n->right) {
        TreeBox child = build2DBox(n->left, syms);
        const int R = std::max(0, child.rootCol - 2);
        const int s = R + 2 - child.rootCol;

        std::vector<std::string> lines;
        lines.push_back(std::string(R, ' ') + valStr);
        lines.push_back(std::string(R + 1, ' ') + "\\");

        for (const auto& cl : child.lines) {
            lines.push_back(std::string(s, ' ') + cl);
        }

        int maxW = 0;
        for (const auto& l : lines) {
            maxW = std::max(maxW, static_cast<int>(l.size()));
        }
        for (auto& l : lines) {
            if (static_cast<int>(l.size()) < maxW) {
                l.append(maxW - l.size(), ' ');
            }
        }
        return {lines, maxW, R};
    }

    // 3. Binary operator
    TreeBox left = build2DBox(n->left, syms);
    TreeBox right = build2DBox(n->right, syms);

    int s_r = std::max(left.width + 1, left.rootCol + 4 - right.rootCol);
    if ((s_r + right.rootCol - left.rootCol) % 2 != 0) {
        s_r++;
    }

    const int c_l = left.rootCol;
    const int c_r = s_r + right.rootCol;
    const int c_p = (c_l + c_r) / 2;

    const int totalW = std::max({s_r + right.width, c_r + 1, c_p + valLen});

    std::string line0(totalW, ' ');
    for (int i = 0; i < valLen && c_p + i < totalW; ++i) {
        line0[c_p + i] = valStr[i];
    }

    std::string line1(totalW, ' ');
    if (c_r - c_l == 4) {
        line1[c_p - 1] = '/';
        line1[c_p + 1] = '\\';
    } else {
        for (int col = c_l + 1; col <= c_p - 2; ++col) {
            line1[col] = '_';
        }
        line1[c_p - 1] = '/';
        line1[c_p + 1] = '\\';
        for (int col = c_p + 2; col <= c_r - 1; ++col) {
            line1[col] = '_';
        }
    }

    std::vector<std::string> lines;
    lines.push_back(line0);
    lines.push_back(line1);

    const std::size_t maxH = std::max(left.lines.size(), right.lines.size());
    for (std::size_t i = 0; i < maxH; ++i) {
        std::string l = (i < left.lines.size()) ? left.lines[i] : std::string(left.width, ' ');
        std::string r = (i < right.lines.size()) ? right.lines[i] : std::string(right.width, ' ');
        if (static_cast<int>(l.size()) < s_r) {
            l.append(s_r - l.size(), ' ');
        }
        lines.push_back(l + r);
    }

    int maxW = 0;
    for (const auto& l : lines) {
        maxW = std::max(maxW, static_cast<int>(l.size()));
    }
    for (auto& l : lines) {
        if (static_cast<int>(l.size()) < maxW) {
            l.append(maxW - l.size(), ' ');
        }
    }

    return {lines, maxW, c_p};
}

}  // namespace

std::string asciiTree2D(const ParseTree& tree) {
    if (!tree.root()) return "";
    TreeBox box = build2DBox(tree.root(), tree.symbols());
    std::string out;
    for (const auto& line : box.lines) {
        std::size_t end = line.find_last_not_of(" \t\r\n");
        if (end != std::string::npos) {
            out.append(line, 0, end + 1);
        }
        out += '\n';
    }
    return out;
}

std::string asciiTreeVertical(const ParseTree& tree) {
    std::string out;
    if (!tree.root()) return out;
    std::function<void(const Node*, const std::string&, bool, bool)> go =
        [&](const Node* n, const std::string& prefix, bool last, bool isRoot) {
            out += prefix;
            if (!isRoot) out += last ? "`-- " : "|-- ";
            out += asciiLabel(n, tree.symbols());
            out += '\n';
            const std::string childPrefix = prefix + (isRoot ? "" : (last ? "    " : "|   "));
            if (n->kind == NodeKind::Not) {
                go(n->left, childPrefix, true, false);
            } else if (n->left && n->right) {
                go(n->left, childPrefix, false, false);
                go(n->right, childPrefix, true, false);
            }
        };
    go(tree.root(), "", true, true);
    return out;
}

std::string asciiTree(const ParseTree& tree, int maxCols) {
    if (!tree.root()) return "";
    TreeBox box = build2DBox(tree.root(), tree.symbols());
    if (box.width <= maxCols) {
        std::string out;
        for (const auto& line : box.lines) {
            std::size_t end = line.find_last_not_of(" \t\r\n");
            if (end != std::string::npos) {
                out.append(line, 0, end + 1);
            }
            out += '\n';
        }
        return out;
    }
    return asciiTreeVertical(tree);
}

std::string svgTree(const ParseTree& tree) {
    if (!tree.root()) return "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"10\" height=\"10\"/>";

    struct Place { double x; int depth; };
    std::unordered_map<const Node*, Place> place;
    double nextLeaf = 0;
    int maxDepth = 0;
    std::size_t longestLabel = 1;

    // Leaves get consecutive slots; a binary node sits midway between its children; ~ sits above its child.
    std::function<double(const Node*, int)> layout = [&](const Node* n, int depth) -> double {
        maxDepth = std::max(maxDepth, depth);
        double x;
        if (n->kind == NodeKind::Atom) {
            x = nextLeaf++;
            longestLabel = std::max(longestLabel, tree.symbols().name(n->atom).size());
        } else if (n->kind == NodeKind::Not) {
            x = layout(n->left, depth + 1);
        } else {
            const double a = layout(n->left, depth + 1);
            const double b = layout(n->right, depth + 1);
            x = (a + b) / 2.0;
        }
        place[n] = {x, depth};
        return x;
    };
    layout(tree.root(), 0);

    const double pad = 28, dy = 66, nodeH = 30;
    const double dx = std::max(54.0, 9.0 * static_cast<double>(longestLabel) + 30.0);
    const double width = pad * 2 + (nextLeaf > 1 ? (nextLeaf - 1) * dx : 0) + 30;
    const double height = pad * 2 + maxDepth * dy + nodeH;
    auto px = [&](const Place& p) { return pad + 15 + p.x * dx; };
    auto py = [&](const Place& p) { return pad + nodeH / 2 + p.depth * dy; };

    std::ostringstream o;
    o << std::fixed << std::setprecision(1);
    o << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " << width << ' ' << height
      << "\" width=\"" << width << "\" height=\"" << height << "\" role=\"img\" aria-label=\"Parse tree\""
      << " font-family=\"STIX Two Text, Cambria Math, Times New Roman, serif\" font-size=\"17\">\n";

    for (const auto& kv : place) {                           // edges first, so nodes paint over them
        const Node* n = kv.first;
        const Place& p = kv.second;
        for (const Node* child : {n->left, n->right}) {
            if (!child) continue;
            const Place& q = place.at(child);
            o << "<line x1=\"" << px(p) << "\" y1=\"" << py(p) << "\" x2=\"" << px(q) << "\" y2=\"" << py(q)
              << "\" stroke=\"#8a94a8\" stroke-width=\"1.6\"/>\n";
        }
    }
    for (const auto& kv : place) {                           // nodes
        const Node* n = kv.first;
        const Place& p = kv.second;
        const std::string label = svgLabel(n, tree.symbols());
        const bool isAtom = n->kind == NodeKind::Atom;
        const double w = isAtom ? std::max(32.0, 9.5 * static_cast<double>(tree.symbols().name(n->atom).size()) + 18) : 34.0;
        const char* fill = isAtom ? "#eef1f7" : (n->kind == NodeKind::Not ? "#b7791f" : "#2457d6");
        const char* stroke = isAtom ? "#8a94a8" : "none";
        const char* ink = isAtom ? "#1b2433" : "#ffffff";
        o << "<rect x=\"" << px(p) - w / 2 << "\" y=\"" << py(p) - nodeH / 2 << "\" width=\"" << w << "\" height=\"" << nodeH
          << "\" rx=\"" << nodeH / 2 << "\" fill=\"" << fill << "\" stroke=\"" << stroke << "\" stroke-width=\"1.4\"/>\n";
        o << "<text x=\"" << px(p) << "\" y=\"" << py(p) + 6 << "\" text-anchor=\"middle\" fill=\"" << ink
          << "\"" << (isAtom ? " font-style=\"italic\"" : "") << ">" << xmlEscape(label) << "</text>\n";
    }
    o << "</svg>\n";
    return o.str();
}

}  // namespace logic
