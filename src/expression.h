#pragma once
#include <cmath>
#include <complex>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <cctype>
#include <type_traits>

namespace graphcalc {
// Small, deliberately bounded LaTeX math dialect; never executes TeX or shell code.
std::string normalizeLatex(const std::string& source);

template<class T> class Expression {
public:
    using Variables = std::map<std::string, T>;
    using Functions = std::map<std::string, std::function<T(T)>>;
    struct Node {
        char op = 'n';
        T value{};
        std::string name;
        std::function<T(T)> function;
        std::shared_ptr<Node> left, right;
        T evaluate(const Variables& vars) const {
            switch (op) {
            case 'n': return value;
            case 'v': return vars.at(name);
            case 'f': return function(left->evaluate(vars));
            case '~': {
                T result = -left->evaluate(vars);
                // Keep a real negative argument on the principal branch, rather than
                // accidentally selecting the lower cut through an arithmetic -0i.
                if constexpr (std::is_same_v<T, std::complex<double>>) {
                    if (result.imag() == 0) result.imag(0.0);
                }
                return result;
            }
            case '+': return left->evaluate(vars) + right->evaluate(vars);
            case '-': return left->evaluate(vars) - right->evaluate(vars);
            case '*': return left->evaluate(vars) * right->evaluate(vars);
            case '/': { T b = right->evaluate(vars); if (b == T{}) throw std::domain_error("Division by zero"); return left->evaluate(vars) / b; }
            case '^': { const T a = left->evaluate(vars), b = right->evaluate(vars); return b == T{} ? T(1) : std::pow(a, b); }
            default: throw std::logic_error("Invalid expression node");
            }
        }
    };
    using Ptr = std::shared_ptr<Node>;
    Expression() = default;
    Expression(const std::string& input, const Variables& vars, const Functions& funcs)
        : text_(normalizeLatex(input)), vars_(vars), funcs_(funcs) {
        if (input.size() > 2048) throw std::runtime_error("Formula exceeds 2048 characters");
        root_ = sum(); space();
        if (pos_ != text_.size()) fail("Unexpected character");
    }
    T evaluate(const Variables& vars) const { if (!root_) throw std::logic_error("No formula"); return root_->evaluate(vars); }
    Ptr root() const { return root_; }
    const std::string& normalized() const { return text_; }
private:
    std::string text_;
    Variables vars_;
    Functions funcs_;
    size_t pos_ = 0;
    int depth_ = 0;
    Ptr root_;
    [[noreturn]] void fail(const std::string& why) const { throw std::runtime_error(why + " (position " + std::to_string(pos_ + 1) + ")"); }
    void space() { while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_; }
    bool take(char c) { space(); if (pos_ < text_.size() && text_[pos_] == c) { ++pos_; return true; } return false; }
    Ptr node(char op, Ptr a = {}, Ptr b = {}) { auto n = std::make_shared<Node>(); n->op = op; n->left = a; n->right = b; return n; }
    Ptr sum() { auto a = term(); for (;;) { if (take('+')) a = node('+', a, term()); else if (take('-')) a = node('-', a, term()); else return a; } }
    Ptr term() {
        auto a = unary();
        for (;;) {
            if (take('*')) a = node('*', a, unary());
            else if (take('/')) a = node('/', a, unary());
            else {
                space();
                if (pos_ < text_.size() && (text_[pos_] == '(' || std::isalpha(static_cast<unsigned char>(text_[pos_])))) a = node('*', a, unary());
                else return a;
            }
        }
    }
    Ptr unary() {
        if (++depth_ > 96) fail("Formula is nested too deeply");
        Ptr a;
        if (take('+')) a = unary();
        else if (take('-')) a = node('~', unary());
        else { a = primary(); if (take('^')) a = node('^', a, unary()); }
        --depth_; return a;
    }
    Ptr primary() {
        space();
        if (take('(')) { auto a = sum(); if (!take(')')) fail("Expected closing parenthesis"); return a; }
        if (pos_ == text_.size()) fail("Expected a number, variable or function");
        const char c = text_[pos_];
        if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
            const size_t start = pos_;
            bool digit = false;
            while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) { digit = true; ++pos_; }
            if (pos_ < text_.size() && text_[pos_] == '.') { ++pos_; while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) { digit = true; ++pos_; } }
            if (!digit) fail("Invalid number");
            if (pos_ < text_.size() && (text_[pos_] == 'e' || text_[pos_] == 'E')) {
                const size_t exponent = pos_++;
                if (pos_ < text_.size() && (text_[pos_] == '+' || text_[pos_] == '-')) ++pos_;
                const size_t digits = pos_;
                while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) ++pos_;
                if (pos_ == digits) pos_ = exponent; // 2e means 2 * Euler's constant.
            }
            auto a = node('n'); a->name = text_.substr(start, pos_ - start);
            a->value = T(std::stod(a->name)); return a;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            const size_t start = pos_++;
            while (pos_ < text_.size() && (std::isalnum(static_cast<unsigned char>(text_[pos_])) || text_[pos_] == '_')) ++pos_;
            std::string name = text_.substr(start, pos_ - start);
            auto f = funcs_.find(name);
            if (f != funcs_.end()) {
                if (!take('(')) fail("Expected parentheses after " + name);
                auto a = node('f', sum()); a->name = name; a->function = f->second;
                if (!take(')')) fail("Expected closing parenthesis after " + name);
                return a;
            }
            if (!vars_.count(name)) {
                // Conventional adjacent single-letter variables: xy, iz, xyz.
                bool adjacent = name.size() > 1;
                for (char letter : name) adjacent = adjacent && vars_.count(std::string(1, letter));
                if (adjacent) { pos_ = start + 1; name = text_.substr(start, 1); }
                else fail("Unknown variable or function: " + name);
            }
            auto a = node('v'); a->name = name; return a;
        }
        fail("Unexpected character");
    }
};
}
