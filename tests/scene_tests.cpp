#include "scene.h"
#include "graph_worker.h"
#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>
void check(bool value,const char* message) { if(!value)throw std::runtime_error(message); }
int main() {
 try {
    Scene s;std::string error;
    check(Scene::ModeForFormula("Z(G(z))")==Scene::Mode::ComplexSlice,"Original formula lost complex mode");
    check(Scene::ModeForFormula("\\Gamma{z}+\\zeta{z}")==Scene::Mode::ComplexSlice,"LaTeX special functions lost complex mode");
    check(Scene::ModeForFormula("exp(z)")==Scene::Mode::ComplexSlice,"Function name mistaken for x coordinate");
    check(Scene::ModeForFormula("x+y+z")==Scene::Mode::RealSurface,"Real surface not detected");
    check(Scene::ModeForFormula("\\frac{xy}{1+z}")==Scene::Mode::RealSurface,"Adjacent coordinates not detected");
    check(s.SetFormula("x+y+t",Scene::Mode::RealSurface,5,49,error),"Real graph failed");check(s.invalidPoints==0,"Origin was removed");
    s.SetParameter(2);check(s.invalidPoints==0,"Parameter broke real graph");
    check(!s.SetFormula("sin(",Scene::Mode::RealSurface,5,49,error),"Invalid syntax accepted");check(s.formula=="x+y+t","Last valid graph changed");
    check(!s.SetFormula("x",Scene::Mode::RealSurface,0,49,error),"Invalid domain accepted");
    check(s.SetFormula("1/x",Scene::Mode::RealSurface,5,49,error),"Pole graph failed");check(s.invalidPoints==49,"Poles must be skipped");
    check(s.SetFormula("sqrt(-1)",Scene::Mode::RealSurface,5,49,error),"Domain graph failed");check(s.invalidPoints==49*49,"Domain failures not marked");
    check(s.SetFormula("z^2",Scene::Mode::ComplexSurface,5,49,error),"Complex graph failed");check(s.invalidPoints==0,"Complex graph invalid");
    check(s.SetFormula("1/z",Scene::Mode::ComplexSlice,5,49,error),"Slice graph failed");s.SetParameter(0);check(s.invalidPoints==1,"Slice pole not skipped");s.SetParameter(1);check(s.invalidPoints==0,"Slice did not update");
    s.SetParameter(0);s.HandleMouseWheel(120);
    check(s.parameter==0.25,"Wheel must change the slice by 0.25");check(s.invalidPoints==0,"Wheel did not rebuild complex slice");
    s.HandleMouseWheel(-120);check(s.parameter==0&&s.invalidPoints==1,"Reverse wheel did not restore slice");
    check(s.SetFormula("1/(x+z)",Scene::Mode::RealSurface,5,49,error),"Real z slice failed");check(s.invalidPoints==49,"Real z pole not found");
    s.HandleMouseWheel(120);check(s.parameter==0.25&&s.invalidPoints==0,"Wheel did not rebuild real z slice");
    check(s.SetFormula("Z(G(z))",Scene::Mode::ComplexSlice,10,201,error),"Original composed special functions failed");
    s.SetParameter(-0.2);check(s.invalidPoints<201,"Original startup slice contains no valid points");
    Scene at60,at144;
    const auto initial=at60.GetCamera();at60.Rotate(100,0);
    check(at60.GetCamera().yaw==initial.yaw,"Mouse rotation must not jump the camera");
    at144.Rotate(100,0);
    for(int i=0;i<60;++i)at60.AdvanceCamera(1.0/60,1,-0.1,0.2);
    for(int i=0;i<144;++i)at144.AdvanceCamera(1.0/144,1,-0.1,0.2);
    const auto a=at60.GetCamera(),b=at144.GetCamera();
    check(std::abs(a.yaw-b.yaw)<1e-7&&std::abs(a.pitch-b.pitch)<1e-7&&std::abs(a.distance-b.distance)<1e-7,"Camera speed depends on frame rate");
    at60.Zoom(10000);for(int i=0;i<120;++i)at60.AdvanceCamera(1.0/60);
    check(at60.GetCamera().distance>=3,"Zoom crossed its near bound");
    s.SetParameter(0);
    check(s.SetFormula("sin(20*z)",Scene::Mode::ComplexSlice,5,513,error),"Adaptive curve failed");
    check(s.Samples().size()>513,"Curved spans were not refined");
    size_t segments=0;
    for(size_t i=1;i<s.Samples().size();++i) {
        const auto p=s.Samples()[i-1],q=s.Samples()[i];
        if(!p.valid||!q.valid||q.breakBefore)continue;
        const double midpoint=(double(p.x)+q.x)*0.5;
        check(std::abs(std::sin(20*midpoint)-(double(p.y)+q.y)*0.5)<5*0.00015+2e-6,"Visible curve exceeds chord error tolerance");++segments;
    }
    check(segments>1000,"Smooth test curve lost too many segments");
    check(s.SetFormula("1/(z-0.12345)",Scene::Mode::ComplexSlice,5,513,error),"Adaptive pole failed");
    for(size_t i=1;i<s.Samples().size();++i) {
        const auto p=s.Samples()[i-1],q=s.Samples()[i];
        if(p.valid&&q.valid&&!q.breakBefore)check(!(p.x<0.12345&&q.x>0.12345),"A visible segment bridges a pole");
    }
    check(s.SetFormula("Z(G(z))",Scene::Mode::ComplexSlice,10,513,error),"Detailed special-function curve failed");
    s.SetParameter(-0.2);
    std::cout<<"Adaptive Gamma/Zeta: "<<s.Samples().size()<<" vertices, "<<s.buildMilliseconds<<" ms\n";
    // Resetting the formula while a job is running must discard that old result.
    GraphWorker worker;
    std::promise<void> entered,release;
    auto released=release.get_future().share();
    worker.Reset([&](double value,const Scene::Cancel&) {
        entered.set_value();released.wait();Scene::GraphData graph;graph.parameter=value;return graph;
    });
    worker.Request(1);
    check(entered.get_future().wait_for(std::chrono::seconds(2))==std::future_status::ready,"Worker did not start");
    worker.Request(2);worker.Request(3);
    worker.Reset(s.MakeSampler());worker.Request(-0.25);release.set_value();
    std::optional<Scene::GraphData> completed;
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(!completed&&std::chrono::steady_clock::now()<deadline) { completed=worker.Poll();std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
    check(completed.has_value()&&completed->parameter==-0.25,"Obsolete work replaced the new graph");
    check(!completed->vertices.empty(),"Background sampler returned no geometry");
    std::cout<<"Scene checks passed\n";return 0;
 } catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; }
}
