#include "matlib.h"
#include "matlib_complex.h"
#include <limits>

MathExpressionParser::MathExpressionParser() {
    variables["pi"] = 3.14159265358979323846;
    variables["phi"] = 1.618033988749895;
    variables["e"] = 2.71828182845904523536;
    variables["inf"] = std::numeric_limits<double>::infinity();
    variables["nan"] = std::numeric_limits<double>::quiet_NaN();

    functions["sin"] = [](double x) { return std::sin(x); };
    functions["cos"] = [](double x) { return std::cos(x); };
    functions["tan"] = [](double x) { return std::tan(x); };
    functions["arcsin"] = [](double x) { return std::asin(x); };
    functions["arccos"] = [](double x) { return std::acos(x); };
    functions["arctan"] = [](double x) { return std::atan(x); };

    functions["sqrt"] = [](double x) {
        if (x < 0) throw std::runtime_error("Square root of negative number");
        return std::sqrt(x);
        };
    functions["cbrt"] = [](double x) { return std::cbrt(x); };
    functions["exp"] = [](double x) { return std::exp(x); };
    functions["ln"] = [](double x) {
        if (x <= 0) throw std::runtime_error("Logarithm of non-positive number");
        return std::log(x);
        };
    functions["log10"] = [](double x) {
        if (x <= 0) throw std::runtime_error("Log10 of non-positive number");
        return std::log10(x);
        };

    functions["sinh"] = [](double x) { return std::sinh(x); };
    functions["cosh"] = [](double x) { return std::cosh(x); };
    functions["tanh"] = [](double x) { return std::tanh(x); };
    functions["log"] = functions["ln"];
    functions["abs"] = [](double x) { return std::abs(x); };
    functions["floor"] = [](double x) { return std::floor(x); };
    functions["ceil"] = [](double x) { return std::ceil(x); };
    functions["round"] = [](double x) { return std::round(x); };
    functions["G"] = [](double x) { return std::tgamma(x); };
    functions["Z"] = [](double x) {return ComplexMathParser::complexRiemannZeta(Complex(x)).real(); };
}

void MathExpressionParser::setVariable(const std::string& name, double value) {
    variables[name] = value;
}

double MathExpressionParser::getVariable(const std::string& name) const {
    auto it = variables.find(name);
    if (it != variables.end()) return it->second;
    throw std::runtime_error("Unknown variable: " + name);
}

bool MathExpressionParser::hasVariable(const std::string& name) const {
    return variables.find(name) != variables.end();
}

void MathExpressionParser::setFunction(const std::string& name, std::function<double(double)> func) {
    functions[name] = func;
}

bool MathExpressionParser::hasFunction(const std::string& name) const {
    return functions.find(name) != functions.end();
}

double MathExpressionParser::parse(const std::string& expression) {
    return compile(expression).evaluate(variables);
}

double MathExpressionParser::parseShuntingYard(const std::string& expression) {
    return parse(expression);
}

std::function<double(double)> MathExpressionParser::createFunction(const std::string& expression) {
    return createFunction(expression, "x");
}

std::function<double(double)> MathExpressionParser::createFunction(const std::string& expression, const std::string& variable) {
    return [snapshot = *this, expression, variable](double x) {
        MathExpressionParser tempParser = snapshot;
        tempParser.setVariable(variable, x);
        return tempParser.parse(expression);
        };
}

std::function<double(double)> MathExpressionParser::compose(const std::vector<std::function<double(double)>>& funcs) {
    if (funcs.empty()) return [](double x) { return x; };

    return [funcs](double x) {
        double result = x;
        for (const auto& f : funcs) {
            result = f(result);
        }
        return result;
        };
}

bool MathExpressionParser::validate(const std::string& expression) {
    try {
        parse(expression);
        return true;
    }
    catch (...) {
        return false;
    }
}

void MathExpressionParser::listVariables() const {
    std::cout << "Variables:" << std::endl;
    for (const auto& var : variables) {
        std::cout << "  " << var.first << " = " << var.second << std::endl;
    }
}

void MathExpressionParser::listFunctions() const {
    std::cout << "Functions:" << std::endl;
    for (const auto& func : functions) {
        std::cout << "  " << func.first << "(x)" << std::endl;
    }
}

FunctionComposer::FunctionComposer() {}

FunctionComposer& FunctionComposer::add(const std::function<double(double)>& func) {
    functions.push_back(func);
    return *this;
}

FunctionComposer& FunctionComposer::addMathFunction(const std::string& expression, MathExpressionParser& parser) {
    functions.push_back(parser.createFunction(expression));
    return *this;
}

FunctionComposer& FunctionComposer::addMathFunction(const std::string& expression, MathExpressionParser& parser, const std::string& variable) {
    functions.push_back(parser.createFunction(expression, variable));
    return *this;
}

double FunctionComposer::operator()(double x) const {
    double result = x;
    for (const auto& f : functions) {
        result = f(result);
    }
    return result;
}

size_t FunctionComposer::size() const {
    return functions.size();
}

void FunctionComposer::clear() {
    functions.clear();
}

namespace matlib {
    double evaluate(const std::string& expression) {
        MathExpressionParser parser;
        return parser.parse(expression);
    }

    std::function<double(double)> makeFunction(const std::string& expression) {
        MathExpressionParser parser;
        return parser.createFunction(expression);
    }

    std::function<double(double)> makeFunction(const std::string& expression, const std::string& variable) {
        MathExpressionParser parser;
        return parser.createFunction(expression, variable);
    }
}
graphcalc::Expression<double> MathExpressionParser::compile(const std::string& expression) const {
    return graphcalc::Expression<double>(expression, variables, functions);
}
