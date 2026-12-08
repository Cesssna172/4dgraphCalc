#include "math_preview.h"
#include <algorithm>
namespace mathpreview {
namespace {
HFONT font(int size) { return CreateFontW(-size,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Cambria Math"); }
Box text(HDC dc,const std::wstring& s,int size) {
    HFONT f=font(size);auto old=SelectObject(dc,f);SIZE extent{};TEXTMETRICW tm{};
    GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&extent);GetTextMetricsW(dc,&tm);SelectObject(dc,old);DeleteObject(f);
    Box b;b.width=extent.cx;b.height=tm.tmHeight;b.baseline=tm.tmAscent;b.glyphs.push_back({s,0,0,size});return b;
}
void append(Box& dst,const Box& src,int x,int y) {
    for(auto g:src.glyphs) { g.x+=x;g.y+=y;dst.glyphs.push_back(g); }
    for(auto l:src.lines) { l.x1+=x;l.x2+=x;l.y1+=y;l.y2+=y;dst.lines.push_back(l); }
}
Box join(const Box& a,const Box& b,int gap=0) {
    Box r;r.baseline=std::max(a.baseline,b.baseline);r.width=a.width+gap+b.width;
    r.height=r.baseline+std::max(a.height-a.baseline,b.height-b.baseline);
    append(r,a,0,r.baseline-a.baseline);append(r,b,a.width+gap,r.baseline-b.baseline);return r;
}
std::wstring label(const std::string& n) {
    if(n=="pi") return L"π";if(n=="phi") return L"φ";if(n=="G") return L"Γ";if(n=="Z") return L"ζ";
    return std::wstring(n.begin(),n.end());
}
template<class P> Box layout(HDC dc,P n,int size,int depth=0) {
    if(!n||depth>96) return text(dc,L"…",size);
    if(n->op=='n'||n->op=='v') return text(dc,label(n->name),size);
    auto a=layout(dc,n->left,size,depth+1);
    auto brackets=[&](Box b) { return join(join(text(dc,L"(",size),b),text(dc,L")",size)); };
    if(n->op=='~') {
        if(n->left->op=='+'||n->left->op=='-') a=brackets(a);
        return join(text(dc,L"−",size),a);
    }
    if(n->op=='f') {
        if(n->name=="sqrt") {
            auto r=join(text(dc,L"√",size),a,2);r.lines.push_back({r.width-a.width,1,r.width,1});return r;
        }
        return join(text(dc,label(n->name),size),brackets(a),2);
    }
    if(n->op=='^') {
        if(n->left->op!='n'&&n->left->op!='v'&&n->left->op!='f') a=brackets(a);
        auto b=layout(dc,n->right,std::max(11,size*7/10),depth+1);
        Box r;r.width=a.width+b.width+1;r.height=a.height+b.height/2;r.baseline=a.baseline+b.height/2;
        append(r,a,0,b.height/2);append(r,b,a.width+1,0);return r;
    }
    auto b=layout(dc,n->right,size,depth+1);
    if(n->op=='/') {
        Box r;r.width=std::max(a.width,b.width)+12;r.height=a.height+b.height+10;r.baseline=a.height+5+size/3;
        append(r,a,(r.width-a.width)/2,0);append(r,b,(r.width-b.width)/2,a.height+10);
        r.lines.push_back({1,a.height+5,r.width-1,a.height+5});return r;
    }
    if(n->op=='*') { if(n->left->op=='+'||n->left->op=='-') a=brackets(a);if(n->right->op=='+'||n->right->op=='-') b=brackets(b); }
    if(n->op=='-'&&(n->right->op=='+'||n->right->op=='-')) b=brackets(b);
    std::wstring op=n->op=='*'?L" · ":n->op=='-'?L" − ":L" + ";
    return join(join(a,text(dc,op,size)),b);
}
}
Box Layout(HDC dc,graphcalc::Expression<double>::Ptr root,int size) { return layout(dc,root,size); }
Box Layout(HDC dc,graphcalc::Expression<Complex>::Ptr root,int size) { return layout(dc,root,size); }
void Draw(HDC dc,const Box& b,int x,int y,COLORREF color) {
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
    for(const auto& g:b.glyphs) { HFONT f=font(g.size);auto old=SelectObject(dc,f);TextOutW(dc,x+g.x,y+g.y,g.text.c_str(),int(g.text.size()));SelectObject(dc,old);DeleteObject(f); }
    HPEN pen=CreatePen(PS_SOLID,1,color);auto old=SelectObject(dc,pen);
    for(auto l:b.lines) { MoveToEx(dc,x+l.x1,y+l.y1,nullptr);LineTo(dc,x+l.x2,y+l.y2); }
    SelectObject(dc,old);DeleteObject(pen);
}
}
