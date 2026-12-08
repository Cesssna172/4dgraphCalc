#include "matlib.h"
#include "matlib_complex.h"
#include <iostream>
#include <stdexcept>
int checks=0;
void near(Complex a,Complex b,double tolerance=1e-10) { ++checks;if(std::abs(a-b)>tolerance||!std::isfinite(a.real())||!std::isfinite(a.imag())) throw std::runtime_error("Expected "+std::to_string(b.real())+" + "+std::to_string(b.imag())+"i, got "+std::to_string(a.real())+" + "+std::to_string(a.imag())+"i"); }
template<class F> void rejects(F f) { ++checks;try { f(); } catch(const std::exception&) { return; }throw std::runtime_error("Invalid input was accepted"); }
int main() {
 try {
    MathExpressionParser r;ComplexMathParser c;
    r.setVariable("x",3);r.setVariable("y",4);r.setVariable("t",1);c.setVariableComplex("z",Complex(2,3));
    near(r.parse("2^3^2"),512);near(r.parse("-2^2"),-4);near(r.parse("2^-2"),0.25);near(r.parse("(-2)^2"),4);
    near(r.parse("1e-3 + 2E+2"),200.001);near(r.parse("2x+3(x+1)"),18);near(r.parse("xy"),12);near(r.parse("x(y+1)"),15);
    near(r.parse("\\sqrt{x^{2}+y^{2}}"),5);near(r.parse("\\frac{1}{\\frac{2}{3}}"),1.5);
    near(r.parse("\\sin{\\pi/2}"),1);near(r.parse("\\left(x+1\\right)\\cdot 2"),8);near(r.parse("$\\frac{x}{y}$"),0.75);
    near(r.parse("\\operatorname{abs}{-2}"),2);near(r.parse("\\log{100}"),2);near(r.parse("2e"),2*std::exp(1.0));
    near(r.parseShuntingYard("-2^2"),-4);near(c.parseComplexShuntingYard("2^3^2"),512);
    near(c.parseComplex("-z"),Complex(-2,-3));near(c.parseComplex("-(1+i)"),Complex(-1,-1));near(c.parseComplex("2+3i*2"),Complex(2,6));
    near(c.parseComplex("2-3i"),Complex(2,-3));near(c.parseComplex("2i^2"),-2);near(c.parseComplex("iz"),Complex(-3,2));
    near(c.parseComplex("\\frac{z}{1+z}"),Complex(2,3)/Complex(3,3));near(c.parseComplex("exp(i*pi)"),-1);
    near(c.parseComplex("sqrt(-1)"),Complex(0,1));near(c.parseComplex("0^0"),1);
    near(matlib::makeFunction("x^2")(5),25);near(matlib_complex::makeComplexFunction("z^2")(Complex(1,1)),Complex(0,2));
    std::function<double(double)> custom;
    { MathExpressionParser local;local.setVariable("a",7);local.setFunction("double",[](double x){return 2*x;});custom=local.createFunction("double(x)+a"); }
    near(custom(3),13);
    auto expression=r.compile("x^2+y");std::map<std::string,double> vars{{"x",2},{"y",5}};near(expression.evaluate(vars),9);vars["x"]=3;near(expression.evaluate(vars),14);
    near(c.parseComplex("G(1)"),1);near(c.parseComplex("G(0.5)"),std::sqrt(3.141592653589793),1e-12);near(c.parseComplex("G(-0.5)"),-2*std::sqrt(3.141592653589793),1e-11);
    near(c.parseComplex("Z(2)"),3.141592653589793*3.141592653589793/6,1e-12);near(c.parseComplex("Z(0)"),-0.5);near(c.parseComplex("Z(-1)"),-1.0/12,1e-12);near(c.parseComplex("Z(-2)"),0);
    near(c.parseComplex("Z(0.5)"),-1.4603545088095868,1e-12);near(c.parseComplex("Z(0.5+14.134725141734693i)"),0,1e-10);
    near(c.parseComplex("G2(1)"),-0.5772156649015329,1e-12);near(r.parse("G(5)"),24);near(r.parse("Z(2)"),1.6449340668482264,1e-12);
    for(auto s:{"","sin(","x+","foo(x)","1..2","1/0","\\frac{1}","\\sqrt{1","\\unknown{x}","(1+2","2 3","1e+","1,2"}) rejects([&]{r.parse(s);});
    rejects([&]{r.parse("sqrt(-1)");});rejects([&]{c.parseComplex("G(0)");});rejects([&]{c.parseComplex("Z(1)");});
    rejects([&]{r.parse(std::string(2050,'1'));});rejects([&]{r.parse(std::string(100,'(')+"1"+std::string(100,')'));});
    std::cout<<checks<<" math checks passed\n";return 0;
 } catch(const std::exception& e) { std::cerr<<"Check "<<checks<<": "<<e.what()<<'\n';return 1; }
}
