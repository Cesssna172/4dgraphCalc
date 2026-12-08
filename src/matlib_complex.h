#pragma once
#ifndef MATLIB_COMPLEX_H
#define MATLIB_COMPLEX_H

#include <string>
#include <functional>
#include <map>
#include <vector>
#include <memory>
#include <stack>
#include <complex>
#include "expression.h"


using Complex = std::complex<double>;

class ComplexMathParser {
private:
    std::map<std::string, Complex> variables;
    std::map<std::string, std::function<Complex(Complex)>> functions;

public:
    ComplexMathParser();

    Complex gamma_complex(const Complex& z);

    void setVariableComplex(const std::string& name, Complex value);
    Complex getVariableComplex(const std::string& name) const;
    bool hasVariableComplex(const std::string& name) const;

    void setFunctionComplex(const std::string& name, std::function<Complex(Complex)> func);
    bool hasFunctionComplex(const std::string& name) const;

    Complex parseComplex(const std::string& expression);
    graphcalc::Expression<Complex> compileComplex(const std::string& expression) const;
    Complex parseComplexShuntingYard(const std::string& expression);

    std::function<Complex(Complex)> createComplexFunction(const std::string& expression);
    std::function<Complex(Complex)> createComplexFunction(const std::string& expression, const std::string& variable);

    std::function<Complex(Complex)> composeComplex(const std::vector<std::function<Complex(Complex)>>& functions);

    bool validateComplex(const std::string& expression);

    void listVariablesComplex() const;
    void listFunctionsComplex() const;

    static Complex complexGamma(Complex z);
    static Complex complexRiemannZeta(Complex z);
    static Complex complexBeta(Complex z, Complex w);
    static Complex complexDigamma(Complex z);

private:
    static Complex complexGammaApprox(Complex z);
    static Complex complexZetaApprox(Complex s);

};

class ComplexFunctionComposer {
private:
    std::vector<std::function<Complex(Complex)>> functions;

public:
    ComplexFunctionComposer();

    ComplexFunctionComposer& addComplex(const std::function<Complex(Complex)>& func);
    ComplexFunctionComposer& addComplexMathFunction(const std::string& expression, ComplexMathParser& parser);
    ComplexFunctionComposer& addComplexMathFunction(const std::string& expression, ComplexMathParser& parser, const std::string& variable);

    Complex operator()(Complex x) const;

    size_t sizeComplex() const;
    void clearComplex();
};

namespace matlib_complex {
    Complex evaluateComplex(const std::string& expression);
    std::function<Complex(Complex)> makeComplexFunction(const std::string& expression);
    std::function<Complex(Complex)> makeComplexFunction(const std::string& expression, const std::string& variable);

    double realPart(Complex z);
    double imagPart(Complex z);
    double complexAbs(Complex z);
    double complexArg(Complex z);
    Complex complexConj(Complex z);
    Complex complexPolar(double r, double theta);

    Complex gammaComplex(Complex z);
    Complex riemannZetaComplex(Complex z);
    Complex betaComplex(Complex z, Complex w);
    Complex digammaComplex(Complex z);

    Complex complexSin(Complex z);
    Complex complexCos(Complex z);
    Complex complexTan(Complex z);
    Complex complexExp(Complex z);
    Complex complexLog(Complex z);
    Complex complexSqrt(Complex z);
    Complex complexPow(Complex base, Complex exponent);
}

#endif