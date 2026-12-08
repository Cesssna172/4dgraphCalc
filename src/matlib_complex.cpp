#include "matlib_complex.h"
#include <iostream>
#include <cctype>
#include <stdexcept>
#include <cmath>
#include <stack>
#include <sstream>
#include <algorithm>
#include <complex>


using Complex = std::complex<double>;


ComplexMathParser::ComplexMathParser() {
    variables["pi"] = Complex(3.14159265358979323846);
    variables["e"] = Complex(2.71828182845904523536);
    variables["i"] = Complex(0.0, 1.0);
    variables["j"] = Complex(0.0, 1.0);  
    variables["inf"] = Complex(std::numeric_limits<double>::infinity());
    variables["nan"] = Complex(std::numeric_limits<double>::quiet_NaN());
    variables["phi"] = Complex(1.618033988749895); 

    functions["sin"] = [](Complex x) { return std::sin(x); };
    functions["cos"] = [](Complex x) { return std::cos(x); };
    functions["tan"] = [](Complex x) { return std::tan(x); };
    functions["exp"] = [](Complex x) { return std::exp(x); };
    functions["ln"] = [](Complex x) { return std::log(x); };
    functions["sqrt"] = [](Complex x) { return std::sqrt(x); };
    functions["abs"] = [](Complex x) { return Complex(std::abs(x)); };

    functions["arcsin"] = [](Complex x) { return std::asin(x); };
    functions["arccos"] = [](Complex x) { return std::acos(x); };
    functions["arctan"] = [](Complex x) { return std::atan(x); };

    functions["sinh"] = [](Complex x) { return std::sinh(x); };
    functions["cosh"] = [](Complex x) { return std::cosh(x); };
    functions["tanh"] = [](Complex x) { return std::tanh(x); };

    functions["real"] = [](Complex x) { return Complex(std::real(x)); };
    functions["imag"] = [](Complex x) { return Complex(std::imag(x)); };
    functions["arg"] = [](Complex x) { return Complex(std::arg(x)); };
    functions["conj"] = [](Complex x) { return std::conj(x); };

    functions["log10"] = [](Complex x) { return std::log(x) / std::log(10.0); };
    functions["log"] = functions["ln"];
    // Спец функции
    functions["G"] = [](Complex x) { return complexGamma(x); };
    functions["Z"] = [](Complex x) { return complexRiemannZeta(x); };
    functions["G2"] = [](Complex x) { return complexDigamma(x); };
}

Complex ComplexMathParser::gamma_complex(const Complex& z) {
    return complexGamma(z);
}

void ComplexMathParser::setVariableComplex(const std::string& name, Complex value) {
    variables[name] = value;
}

Complex ComplexMathParser::getVariableComplex(const std::string& name) const {
    auto it = variables.find(name);
    if (it != variables.end()) return it->second;
    throw std::runtime_error("Unknown variable: " + name);
}

bool ComplexMathParser::hasVariableComplex(const std::string& name) const {
    return variables.find(name) != variables.end();
}

void ComplexMathParser::setFunctionComplex(const std::string& name, std::function<Complex(Complex)> func) {
    functions[name] = func;
}

bool ComplexMathParser::hasFunctionComplex(const std::string& name) const {
    return functions.find(name) != functions.end();
}

Complex ComplexMathParser::parseComplex(const std::string& expression) {
    return compileComplex(expression).evaluate(variables);
}

Complex ComplexMathParser::parseComplexShuntingYard(const std::string& expression) {
    return parseComplex(expression);
}

std::function<Complex(Complex)> ComplexMathParser::createComplexFunction(const std::string& expression) {
    return createComplexFunction(expression, "z");
}

std::function<Complex(Complex)> ComplexMathParser::createComplexFunction(const std::string& expression, const std::string& variable) {
    return [snapshot = *this, expression, variable](Complex z) {
        ComplexMathParser tempParser = snapshot;
        tempParser.setVariableComplex(variable, z);
        return tempParser.parseComplex(expression);
        };
}

std::function<Complex(Complex)> ComplexMathParser::composeComplex(const std::vector<std::function<Complex(Complex)>>& funcs) {
    if (funcs.empty()) return [](Complex z) { return z; };

    return [funcs](Complex z) {
        Complex result = z;
        for (const auto& f : funcs) {
            result = f(result);
        }
        return result;
        };
}

bool ComplexMathParser::validateComplex(const std::string& expression) {
    try {
        parseComplex(expression);
        return true;
    }
    catch (...) {
        return false;
    }
}

void ComplexMathParser::listVariablesComplex() const {
    std::cout << "Complex Variables:" << std::endl;
    for (const auto& var : variables) {
        std::cout << "  " << var.first << " = " << var.second << std::endl;
    }
}

void ComplexMathParser::listFunctionsComplex() const {
    std::cout << "Complex Functions:" << std::endl;
    for (const auto& func : functions) {
        std::cout << "  " << func.first << "(z)" << std::endl;
    }
}


Complex ComplexMathParser::complexGamma(Complex z) {
    return complexGammaApprox(z);
}

Complex ComplexMathParser::complexRiemannZeta(Complex s) {
    return complexZetaApprox(s);
}

Complex ComplexMathParser::complexBeta(Complex z, Complex w) {
    Complex gamma_z = complexGamma(z);
    Complex gamma_w = complexGamma(w);
    Complex gamma_zw = complexGamma(z + w);

    if (gamma_zw == Complex(0.0)) {
        if (gamma_z * gamma_w == Complex(0.0)) {
            return Complex(std::numeric_limits<double>::quiet_NaN());
        }
        return Complex(std::numeric_limits<double>::infinity());
    }

    return (gamma_z * gamma_w) / gamma_zw;
}

Complex ComplexMathParser::complexDigamma(Complex z) {

    if (std::real(z) < 0.5) {

        Complex pi(3.14159265358979323846);
        Complex reflection = complexDigamma(Complex(1.0) - z);
        Complex tan_term = std::tan(pi * z);


        if (tan_term == Complex(0.0)) {
            return Complex(std::numeric_limits<double>::infinity());
        }

        return reflection - pi / tan_term;
    }

    Complex correction{};
    while (std::abs(z) < 12.0) { correction -= 1.0 / z; z += 1.0; }
    // Разложение асимптотического ряда
    Complex result = std::log(z) - Complex(1.0) / (Complex(2.0) * z);
    Complex z_sq = z * z;
    Complex term = Complex(1.0) / z_sq;

    // Бернуллиевы числа B_{2n} / (2n)
    double bernoulli[] = {
        1.0 / 12.0, -1.0 / 120.0, 1.0 / 252.0, -1.0 / 240.0,
        1.0 / 132.0, -691.0 / 32760.0, 1.0 / 12.0, -3617.0 / 8160.0
    };

    for (int n = 1; n <= 8; ++n) {
        result -= bernoulli[n - 1] * term;
        term /= z_sq;
    }

    return result + correction;
}


Complex ComplexMathParser::complexGammaApprox(Complex z) {
    constexpr double pi = 3.14159265358979323846;
    if (z.imag() == 0 && z.real() <= 0 && z.real() == std::floor(z.real()))
        throw std::domain_error("Gamma pole");
    if (z.real() < 0.5) return pi / (std::sin(pi*z) * complexGammaApprox(Complex(1)-z));
    const double coefficients[] = {676.5203681218851,-1259.1392167224028,771.32342877765313,
        -176.61502916214059,12.507343278686905,-0.13857109526572012,9.9843695780195716e-6,1.5056327351493116e-7};
    z -= 1.0;
    Complex sum(0.99999999999980993);
    for (int k=0;k<8;++k) sum += coefficients[k]/(z+double(k+1));
    const Complex t=z+7.5;
    return std::sqrt(2*pi)*std::pow(t,z+0.5)*std::exp(-t)*sum;
}

Complex ComplexMathParser::complexZetaApprox(Complex s) {
    constexpr double pi = 3.14159265358979323846;
    if (std::abs(s-Complex(1)) < 1e-14) throw std::domain_error("Zeta pole at 1");
    if (s == Complex(0)) return -0.5;
    if (s.imag()==0 && s.real()<0 && std::fmod(s.real(),2.0)==0) return 0.0;
    if (s.real() < 0) return std::pow(2.0,s)*std::pow(pi,s-1.0)*std::sin(pi*s/2.0)
        *complexGamma(1.0-s)*complexZetaApprox(1.0-s);
    // Euler-Maclaurin continuation avoids the artificial poles of eta/(1-2^(1-s)).
    const int n = 48 + static_cast<int>((std::min)(512.0,std::abs(s.imag())));
    Complex sum{};
    for(int k=1;k<n;++k) sum+=std::pow(double(k),-s);
    sum+=std::pow(double(n),1.0-s)/(s-1.0)+0.5*std::pow(double(n),-s);
    const double b[]={1.0/12,-1.0/720,1.0/30240,-1.0/1209600,1.0/47900160,-691.0/1307674368000.0,1.0/74724249600.0,-3617.0/10670622842880000.0};
    Complex rising=s;
    for(int k=0;k<8;++k) {
        sum+=b[k]*rising*std::pow(double(n),-s-double(2*k+1));
        rising*=(s+double(2*k+1))*(s+double(2*k+2));
    }
    return sum;
}


ComplexFunctionComposer::ComplexFunctionComposer() {}

ComplexFunctionComposer& ComplexFunctionComposer::addComplex(const std::function<Complex(Complex)>& func) {
    functions.push_back(func);
    return *this;
}

ComplexFunctionComposer& ComplexFunctionComposer::addComplexMathFunction(const std::string& expression, ComplexMathParser& parser) {
    functions.push_back(parser.createComplexFunction(expression));
    return *this;
}

ComplexFunctionComposer& ComplexFunctionComposer::addComplexMathFunction(const std::string& expression, ComplexMathParser& parser, const std::string& variable) {
    functions.push_back(parser.createComplexFunction(expression, variable));
    return *this;
}

Complex ComplexFunctionComposer::operator()(Complex z) const {
    Complex result = z;
    for (const auto& f : functions) {
        result = f(result);
    }
    return result;
}

size_t ComplexFunctionComposer::sizeComplex() const {
    return functions.size();
}

void ComplexFunctionComposer::clearComplex() {
    functions.clear();
}



namespace matlib_complex {
    Complex evaluateComplex(const std::string& expression) {
        ComplexMathParser parser;
        return parser.parseComplex(expression);
    }

    std::function<Complex(Complex)> makeComplexFunction(const std::string& expression) {
        ComplexMathParser parser;
        return parser.createComplexFunction(expression);
    }

    std::function<Complex(Complex)> makeComplexFunction(const std::string& expression, const std::string& variable) {
        ComplexMathParser parser;
        return parser.createComplexFunction(expression, variable);
    }


    double realPart(Complex z) {
        return std::real(z);
    }

    double imagPart(Complex z) {
        return std::imag(z);
    }

    double complexAbs(Complex z) {
        return std::abs(z);
    }

    double complexArg(Complex z) {
        return std::arg(z);
    }

    Complex complexConj(Complex z) {
        return std::conj(z);
    }

    Complex complexPolar(double r, double theta) {
        return std::polar(r, theta);
    }


    Complex gammaComplex(Complex z) {
        return ComplexMathParser::complexGamma(z);
    }

    Complex riemannZetaComplex(Complex z) {
        return ComplexMathParser::complexRiemannZeta(z);
    }

    Complex betaComplex(Complex z, Complex w) {
        return ComplexMathParser::complexBeta(z, w);
    }

    Complex digammaComplex(Complex z) {
        return ComplexMathParser::complexDigamma(z);
    }

    Complex complexSin(Complex z) {
        return std::sin(z);
    }

    Complex complexCos(Complex z) {
        return std::cos(z);
    }

    Complex complexTan(Complex z) {
        return std::tan(z);
    }

    Complex complexExp(Complex z) {
        return std::exp(z);
    }

    Complex complexLog(Complex z) {
        return std::log(z);
    }

    Complex complexSqrt(Complex z) {
        return std::sqrt(z);
    }

    Complex complexPow(Complex base, Complex exponent) {
        return std::pow(base, exponent);
    }
}
graphcalc::Expression<Complex> ComplexMathParser::compileComplex(const std::string& expression) const {
    return graphcalc::Expression<Complex>(expression, variables, functions);
}
