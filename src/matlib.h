#ifndef MATLIB_H
#define MATLIB_H

#include <string>
#include <functional>
#include <map>
#include <vector>
#include <memory>
#include <stack>

#include <iostream>
#include <cctype>
#include <stdexcept>
#include <cmath>
#include <sstream>
#include <optional>
#include <algorithm>
#include "expression.h"


class MathExpressionParser {
private:
    std::map<std::string, double> variables;
    std::map<std::string, std::function<double(double)>> functions;

public:
    MathExpressionParser();

    void setVariable(const std::string& name, double value);
    double getVariable(const std::string& name) const;
    bool hasVariable(const std::string& name) const;

    void setFunction(const std::string& name, std::function<double(double)> func);
    bool hasFunction(const std::string& name) const;

    double parse(const std::string& expression);
    graphcalc::Expression<double> compile(const std::string& expression) const;
    double parseShuntingYard(const std::string& expression);

    std::function<double(double)> createFunction(const std::string& expression);
    std::function<double(double)> createFunction(const std::string& expression, const std::string& variable);

    std::function<double(double)> compose(const std::vector<std::function<double(double)>>& functions);

    bool validate(const std::string& expression);

    void listVariables() const;
    void listFunctions() const;

private:
};

class FunctionComposer {
private:
    std::vector<std::function<double(double)>> functions;

public:
    FunctionComposer();

    FunctionComposer& add(const std::function<double(double)>& func);
    FunctionComposer& addMathFunction(const std::string& expression, MathExpressionParser& parser);
    FunctionComposer& addMathFunction(const std::string& expression, MathExpressionParser& parser, const std::string& variable);

    double operator()(double x) const;

    size_t size() const;
    void clear();
};

namespace matlib {
    double evaluate(const std::string& expression);
    std::function<double(double)> makeFunction(const std::string& expression);
    std::function<double(double)> makeFunction(const std::string& expression, const std::string& variable);



}

#endif  