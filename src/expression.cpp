#include "expression.h"

namespace graphcalc {
namespace {
class Latex {
    const std::string& s;
    size_t p = 0;
    int depth = 0;
    void space() { while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p; }
    std::string group() {
        space();
        if (p == s.size() || s[p] != '{') throw std::runtime_error("LaTeX: expected {...}");
        ++p; return sequence(true);
    }
    std::string sequence(bool nested) {
        if (++depth > 64) throw std::runtime_error("LaTeX is nested too deeply");
        std::string out;
        while (p < s.size()) {
            char c = s[p++];
            if (c == '}') { if (!nested) throw std::runtime_error("Unexpected }"); --depth; return out; }
            if (c == '{') { out += "(" + sequence(true) + ")"; continue; }
            if (c != '\\') { if (c != '$') out += c; continue; }
            const size_t start = p;
            while (p < s.size() && std::isalpha(static_cast<unsigned char>(s[p]))) ++p;
            const std::string command = s.substr(start, p - start);
            if (command.empty()) {
                if (p < s.size() && (s[p] == ',' || s[p] == ';' || s[p] == '!' || s[p] == ' ')) { ++p; out += ' '; continue; }
                throw std::runtime_error("Unsupported LaTeX escape");
            }
            if (command == "left" || command == "right") continue;
            if (command == "cdot" || command == "times") { out += '*'; continue; }
            if (command == "div") { out += '/'; continue; }
            if (command == "frac" || command == "dfrac" || command == "tfrac") { auto a = group(); auto b = group(); out += "((" + a + ")/(" + b + "))"; continue; }
            if (command == "sqrt") { out += "sqrt(" + group() + ")"; continue; }
            if (command == "operatorname" || command == "mathrm") { out += group(); continue; }
            static const std::map<std::string, std::string> names = {
                {"pi","pi"},{"phi","phi"},{"Gamma","G"},{"zeta","Z"},
                {"sin","sin"},{"cos","cos"},{"tan","tan"},{"sinh","sinh"},
                {"cosh","cosh"},{"tanh","tanh"},{"arcsin","arcsin"},{"arccos","arccos"},
                {"arctan","arctan"},{"exp","exp"},{"ln","ln"},{"log","log10"}
            };
            auto it = names.find(command);
            if (it == names.end()) throw std::runtime_error("Unsupported LaTeX command: \\" + command);
            out += it->second;
            if (command == "pi" || command == "phi") out += ' ';
        }
        if (nested) throw std::runtime_error("LaTeX: missing }");
        --depth; return out;
    }
public:
    explicit Latex(const std::string& text) : s(text) {}
    std::string run() { return sequence(false); }
};
}
std::string normalizeLatex(const std::string& source) {
    if (source.size() > 2048) throw std::runtime_error("Formula exceeds 2048 characters");
    return Latex(source).run();
}
}
