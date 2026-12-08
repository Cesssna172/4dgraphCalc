#pragma once
#include "scene.h"
namespace mathpreview {
struct Glyph { std::wstring text; int x,y,size; };
struct Line { int x1,y1,x2,y2; };
struct Box { int width=0,height=0,baseline=0; std::vector<Glyph> glyphs;std::vector<Line> lines; };
Box Layout(HDC dc,graphcalc::Expression<double>::Ptr root,int size);
Box Layout(HDC dc,graphcalc::Expression<Complex>::Ptr root,int size);
void Draw(HDC dc,const Box& box,int x,int y,COLORREF color);
}
