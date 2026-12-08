#include "scene.h"
#include <algorithm>
#include <chrono>
Scene::Scene() {
    MathExpressionParser real; ComplexMathParser complex;
    for(const char* n:{"x","y","z","t"}) { real.setVariable(n,0);complex.setVariableComplex(n,0); }
    for(const char* n:{"pi","e","phi","inf","nan","x","y","z","t"}) realVars[n]=real.getVariable(n);
    for(const char* n:{"pi","e","phi","i","j","inf","nan","x","y","z","t"}) complexVars[n]=complex.getVariableComplex(n);
}
Scene::Mode Scene::ModeForFormula(const std::string& input) {
    const std::string text=graphcalc::normalizeLatex(input);
    for(size_t p=0;p<text.size();) {
        if(!std::isalpha(static_cast<unsigned char>(text[p]))) { ++p;continue; }
        const size_t start=p++;
        while(p<text.size()&&(std::isalnum(static_cast<unsigned char>(text[p]))||text[p]=='_')) ++p;
        const std::string name=text.substr(start,p-start);
        if(name=="x"||name=="y") return Mode::RealSurface;
        // Adjacent coordinate variables, such as xy, follow the same grammar.
        if(name.find_first_not_of("xyztij")==std::string::npos&&name.find_first_of("xy")!=std::string::npos) return Mode::RealSurface;
    }
    return Mode::ComplexSlice;
}
void Scene::HandleMouseWheel(int delta) { SetParameter(parameter+delta/480.0); }
bool Scene::SetFormula(const std::string& input,Mode nextMode,double range,int samples,std::string& error) {
    try {
        if(!std::isfinite(range)||range<0.1||range>100) throw std::runtime_error("Domain must be between 0.1 and 100");
        if(samples<17||samples>(nextMode==Mode::ComplexSlice?4097:201)) throw std::runtime_error("Invalid sampling resolution");
        MathExpressionParser real;ComplexMathParser complex;
        for(const char* n:{"x","y","z","t"}) { real.setVariable(n,0);complex.setVariableComplex(n,0); }
        // Invalid syntax preserves the last valid graph.
        if(nextMode==Mode::RealSurface) realExpression=real.compile(input);
        else complexExpression=complex.compileComplex(input);
        formula=input;mode=nextMode;domain=range;resolution=samples;
        Rebuild();error.clear();return true;
    } catch(const std::exception& e) { error=e.what();return false; }
}
void Scene::SetParameter(double value) { if(parameter!=value) { parameter=value;Rebuild(); } }
Scene::Sampler Scene::MakeSampler() const {
    SamplingInput input{realExpression,complexExpression,realVars,complexVars,mode,domain,resolution};
    return [input=std::move(input)](double value,const Cancel& cancel) { return SampleGraph(input,value,cancel); };
}
void Scene::Publish(GraphData graph) {
    vertices=std::move(graph.vertices);
    invalidPoints=graph.invalidPoints;buildMilliseconds=graph.buildMilliseconds;dirty=true;
}
void Scene::Rebuild() { Publish(MakeSampler()(parameter,{})); }
Scene::GraphData Scene::SampleGraph(SamplingInput input,double value,const Cancel& cancel) {
    const auto start=std::chrono::steady_clock::now();
    GraphData graph;graph.parameter=value;
    const bool slice=input.mode==Mode::ComplexSlice;
    const int columns=slice?1:input.resolution;
    graph.vertices.reserve(input.resolution*columns);
    input.realVars["t"]=input.realVars["z"]=value;input.complexVars["t"]=value;
    size_t evaluations=0;
    auto sample=[&](double x,double y) {
        if((++evaluations%16)==0&&cancel&&cancel()) throw std::runtime_error("Sampling cancelled");
        Vertex vertex{float(x),0,float(y),0,false};
        try {
            if(input.mode==Mode::RealSurface) {
                input.realVars["x"]=x;input.realVars["y"]=y;
                double height=input.realExpression.evaluate(input.realVars);
                vertex.y=float(height);vertex.color=float(height/input.domain);
            } else {
                input.complexVars["z"]=Complex(x,y);input.complexVars["x"]=x;input.complexVars["y"]=y;
                const Complex result=input.complexExpression.evaluate(input.complexVars);
                vertex.y=float(result.real());vertex.z=slice?float(result.imag()):float(y);
                vertex.color=float(result.imag()/input.domain);
                if(!std::isfinite(result.imag())) throw std::domain_error("Non-finite sample");
            }
            vertex.valid=std::isfinite(vertex.y)&&std::isfinite(vertex.z)&&std::isfinite(vertex.color)
                &&std::abs(vertex.y)<input.domain*30&&std::abs(vertex.z)<input.domain*30;
        } catch(const std::exception&) { vertex.valid=false; }
        if(!vertex.valid) ++graph.invalidPoints;
        return vertex;
    };
    if(slice&&input.resolution>=257) {
        // Refine actual function samples, never a spline across poles or branch cuts.
        // The chord error is below a pixel at ordinary and close camera distances.
        const double tolerance=input.domain*0.00015;
        constexpr size_t budget=16384;
        auto refine=[&](auto&& self,const Vertex& a,Vertex b,int depth)->void {
            if(evaluations>=budget) { b.breakBefore=true;graph.vertices.push_back(b);return; }
            const Vertex middle=sample((double(a.x)+b.x)*0.5,value);
            if(!a.valid&&!b.valid&&!middle.valid) { b.breakBefore=true;graph.vertices.push_back(b);return; }
            const double dy=middle.y-(double(a.y)+b.y)*0.5,dz=middle.z-(double(a.z)+b.z)*0.5;
            const double length=std::hypot(double(a.y)-b.y,double(a.z)-b.z);
            const bool split=!a.valid||!b.valid||!middle.valid||std::hypot(dy,dz)>tolerance||length>input.domain*0.08;
            if(split&&depth<10) { self(self,a,middle,depth+1);self(self,middle,b,depth+1); }
            else { b.breakBefore=split;graph.vertices.push_back(b); }
        };
        Vertex previous=sample(-input.domain,value);graph.vertices.push_back(previous);
        for(int i=1;i<input.resolution;++i) {
            Vertex next=sample(input.domain*(2.0*i/(input.resolution-1)-1),value);
            refine(refine,previous,next,0);previous=next;
        }
    } else {
        for(int i=0;i<input.resolution;++i) for(int j=0;j<columns;++j) {
            const double x=input.domain*(2.0*i/(input.resolution-1)-1);
            const double y=slice?value:input.domain*(2.0*j/(input.resolution-1)-1);
            graph.vertices.push_back(sample(x,y));
        }
    }
    graph.buildMilliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    return graph;
}
void Scene::ResetCamera() { targetYaw=35;targetPitch=28;targetLogDistance=std::log(19.0); }
void Scene::Rotate(float dx,float dy) { targetYaw+=dx*0.3;targetPitch=std::clamp(targetPitch+dy*0.3,-85.0,85.0); }
void Scene::Zoom(float amount) { targetLogDistance=std::clamp(targetLogDistance-amount*0.12,std::log(3.0),std::log(90.0)); }
bool Scene::AdvanceCamera(double seconds,double horizontal,double vertical,double zoom) {
    if(seconds<=0) return false;
    seconds=std::min(seconds,0.1);
    constexpr double response=18.0;
    const double decay=std::exp(-response*seconds);
    auto advance=[&](double& current,double& target,double speed,double minimum,double maximum) {
        const double oldTarget=target;
        target=std::clamp(target+speed*seconds,minimum,maximum);
        const double velocity=(target-oldTarget)/seconds;
        const double before=current;
        // Exact first-order response to a moving target: independent of frame rate.
        current=target-velocity/response+(current-oldTarget+velocity/response)*decay;
        if(std::abs(current-target)<1e-7) current=target;
        return std::abs(current-before)>1e-9;
    };
    bool moving=advance(yaw,targetYaw,horizontal*75,-1e9,1e9);
    moving=advance(pitch,targetPitch,vertical*75,-85,85)||moving;
    moving=advance(logDistance,targetLogDistance,-zoom*1.1,std::log(3.0),std::log(90.0))||moving;
    if(std::abs(targetYaw)>3600) { const double turns=360*std::trunc(targetYaw/360);targetYaw-=turns;yaw-=turns; }
    return moving;
}
void Scene::ReleaseGL() { if(geometry) { glDeleteLists(geometry,1);geometry=0; } }
namespace {
void color(float,float light=1) { glColor3f(light,light,light); }
}
void Scene::DrawGeometry() {
    auto vertex=[&](const Vertex& v,float l) { color(v.color,l);glVertex3f(v.x,v.y,v.z); };
    if(mode==Mode::ComplexSlice) {
        glLineWidth(1.0f);
        bool strip=false;
        for(size_t i=0;i<vertices.size();++i) {
            const auto& v=vertices[i];
            bool gap=!v.valid||v.breakBefore;
            if(i&&std::hypot(double(v.y)-vertices[i-1].y,double(v.z)-vertices[i-1].z)>domain*2) gap=true;
            if(gap&&strip) { glEnd();strip=false; }
            if(!v.valid) continue;
            if(!strip) { glBegin(GL_LINE_STRIP);strip=true; }
            vertex(v,1);
        }
        if(strip) glEnd();
        return;
    }
    auto triangle=[&](const Vertex& a,const Vertex& b,const Vertex& c) {
        if(!a.valid||!b.valid||!c.valid) return;
        if(std::max({a.y,b.y,c.y})-std::min({a.y,b.y,c.y})>domain*2) return;
        float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
        float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx,len=std::sqrt(nx*nx+ny*ny+nz*nz);
        float light=len>0?0.45f+0.55f*std::abs((nx*0.3f+ny*0.8f+nz*0.5f)/len):1;
        vertex(a,light);vertex(b,light);vertex(c,light);
    };
    glBegin(GL_TRIANGLES);
    for(int i=0;i<resolution-1;++i) for(int j=0;j<resolution-1;++j) {
        int n=i*resolution+j;triangle(vertices[n],vertices[n+1],vertices[n+resolution]);triangle(vertices[n+1],vertices[n+resolution+1],vertices[n+resolution]);
    }
    glEnd();
}
void Scene::DrawGrid() {
    const float d=float(domain);
    glLineWidth(1);glColor3f(0.75f,0.75f,0.75f);glBegin(GL_LINES);
    for(int axis=0;axis<3;++axis) {
        float a[3]{},b[3]{};a[axis]=-1.5f*d;b[axis]=1.5f*d;
        glVertex3fv(a);glVertex3fv(b);
        for(int u:{-1,1}) for(int v:{-1,1}) {
            a[axis]=-d;b[axis]=d;
            a[(axis+1)%3]=b[(axis+1)%3]=u*d;
            a[(axis+2)%3]=b[(axis+2)%3]=v*d;
            glVertex3fv(a);glVertex3fv(b);
        }
    }
    glEnd();
}
void Scene::Render(int w,int h) {
    if(w<=0||h<=0) return;
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);glHint(GL_LINE_SMOOTH_HINT,GL_NICEST);
    glViewport(0,0,w,h);glClearColor(0.1f,0.1f,0.1f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(43,double(w)/h,0.05,1000);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();glTranslatef(0,0,float(-std::exp(logDistance)));glRotatef(float(pitch),1,0,0);glRotatef(float(yaw),0,1,0);
    float scale=float(5/domain);glScalef(scale,scale,scale);DrawGrid();
    if(!geometry) geometry=glGenLists(1);
    if(dirty&&geometry) { glNewList(geometry,GL_COMPILE);DrawGeometry();glEndList();dirty=false; }
    glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
    if(geometry) glCallList(geometry);else DrawGeometry();
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
}
