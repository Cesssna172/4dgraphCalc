#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gl/GL.h>
#include <gl/GLU.h>
#include "matlib.h"
#include "matlib_complex.h"
class Scene {
public:
    enum class Mode { RealSurface, ComplexSurface, ComplexSlice };
    struct Vertex { float x,y,z,color; bool valid; bool breakBefore=false; };
    struct GraphData {
        std::vector<Vertex> vertices;
        size_t invalidPoints=0;
        double buildMilliseconds=0;
        double parameter=0;
    };
    struct Camera { double yaw,pitch,distance; };
    using Cancel=std::function<bool()>;
    using Sampler=std::function<GraphData(double,const Cancel&)>;
    Scene();
    bool SetFormula(const std::string&,Mode,double,int,std::string&);
    static Mode ModeForFormula(const std::string&);
    void HandleMouseWheel(int delta);
    void SetParameter(double);
    void Rebuild();
    Sampler MakeSampler() const;
    void Publish(GraphData);
    const std::vector<Vertex>& Samples() const { return vertices; }
    void Render(int,int);
    void Rotate(float,float);
    void Zoom(float);
    bool AdvanceCamera(double seconds,double horizontal=0,double vertical=0,double zoom=0);
    Camera GetCamera() const { return {yaw,pitch,std::exp(logDistance)}; }
    void ResetCamera();
    void ReleaseGL();
    Mode mode=Mode::RealSurface;
    double parameter=0,domain=5;
    int resolution=97;
    bool wireframe=false;
    size_t invalidPoints=0;
    double buildMilliseconds=0;
    std::string formula;
private:
    struct SamplingInput {
        graphcalc::Expression<double> realExpression;
        graphcalc::Expression<Complex> complexExpression;
        std::map<std::string,double> realVars;
        std::map<std::string,Complex> complexVars;
        Mode mode;
        double domain;
        int resolution;
    };
    static GraphData SampleGraph(SamplingInput,double,const Cancel&);
    graphcalc::Expression<double> realExpression;
    graphcalc::Expression<Complex> complexExpression;
    std::map<std::string,double> realVars;
    std::map<std::string,Complex> complexVars;
    std::vector<Vertex> vertices;
    double yaw=35,pitch=28,logDistance=std::log(19.0);
    double targetYaw=35,targetPitch=28,targetLogDistance=std::log(19.0);
    bool dirty=true;
    GLuint geometry=0;
    void DrawGeometry();
    void DrawGrid();
};
