#pragma once
#include <gdiplus.h>
namespace ui {
UINT dpi=96;
int px(int n){return MulDiv(n,int(dpi),96);}
HFONT font{},small{},titleFont{},buttonFont{};
HICON logo{};
COLORREF ink=RGB(34,48,69),muted=RGB(96,112,134);
void fonts(){
    auto make=[](HFONT& f,int size,int weight){
        if(f)DeleteObject(f);
        f=CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
    };
    make(font,14,400);make(small,13,400);make(titleFont,27,600);make(buttonFont,16,500);
    if(logo)DestroyIcon(logo);
    logo=(HICON)LoadImageW(app,MAKEINTRESOURCEW(APPICON),IMAGE_ICON,px(76),px(76),LR_DEFAULTCOLOR);
}
void background(HDC dc,RECT r,COLORREF color){
    SetDCBrushColor(dc,color);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
void label(HDC dc,RECT r,const W& s,HFONT f,COLORREF c,UINT align=DT_CENTER){
    auto old=SelectObject(dc,f);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);
    DrawTextW(dc,s.c_str(),-1,&r,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    SelectObject(dc,old);
}
void rounded(HDC dc,RECT r,int radius,COLORREF bg,COLORREF edge){
    auto pen=SelectObject(dc,GetStockObject(DC_PEN));auto brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,edge);SetDCBrushColor(dc,bg);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius),px(radius));
    SelectObject(dc,pen);SelectObject(dc,brush);
}
void glyph(HDC dc,int action,int left,int top,int size,bool enabled){
    using namespace Gdiplus;
    Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.TranslateTransform(float(left),float(top));g.ScaleTransform(size/36.f,size/36.f);
    Color blue(28,111,218),light(182,223,255),gold(247,175,41),green(14,167,123),dark(26,75,145),white(255,255,255),red(227,81,91);
    auto shade=[&](Color c){if(!enabled&&c.GetValue()!=white.GetValue()){
        return c.GetValue()==light.GetValue()?Color(225,231,238):Color(169,181,196);}
        return c;};
    auto rect=[&](Color c,int x,int y,int w,int h){SolidBrush b(shade(c));g.FillRectangle(&b,x,y,w,h);};
    auto circle=[&](Color c,int x,int y,int diameter){SolidBrush b(shade(c));g.FillEllipse(&b,x,y,diameter,diameter);};
    auto line=[&](Color c,int x,int y,int x2,int y2,float width=2.6f){
        Pen p(shade(c),width);p.SetStartCap(LineCapRound);p.SetEndCap(LineCapRound);g.DrawLine(&p,x,y,x2,y2);
    };
    auto poly=[&](Color c,std::initializer_list<Point> pts){SolidBrush b(shade(c));g.FillPolygon(&b,pts.begin(),int(pts.size()));};
    switch(action){
        case OPENARC:
            poly(gold,{{2,7},{14,7},{18,11},{31,11},{31,30},{2,30}});
            rect(white,6,12,22,11);
            poly(blue,{{2,30},{7,15},{35,15},{30,30}});
            break;
        case NEWARC:
            rect(blue,6,5,24,27);rect(dark,5,4,26,6);
            for(int i=0;i<5;++i)rect(white,15+i%2*3,5+i*3,4,2);
            rect(gold,14,19,9,7);rect(dark,16,22,5,2);
            break;
        case EXTRACT:case SMART:
            rect(blue,4,22,28,9);rect(light,8,23,20,4);
            poly(action==SMART?gold:green,{{14,3},{22,3},{22,13},{29,13},{18,24},{7,13},{14,13}});
            if(action==SMART){line(blue,28,3,28,9,2);line(blue,25,6,31,6,2);}
            break;
        case ADDARC:case DELARC:
            poly(light,{{5,3},{21,3},{28,10},{28,31},{5,31}});
            poly(blue,{{20,3},{20,11},{28,11}});
            line(blue,10,15,20,15,2);line(blue,10,20,15,20,2);
            circle(action==ADDARC?green:red,16,16,19);
            line(white,21,25,30,25);
            if(action==ADDARC)line(white,25,21,25,30);
            break;
        case TESTARC:
            poly(green,{{18,2},{32,8},{30,22},{24,29},{18,33},{12,29},{6,22},{4,8}});
            line(white,11,17,16,22,3);line(white,16,22,25,12,3);
            break;
        case CODEPAGE:
            rect(blue,2,5,21,21);rect(green,15,12,19,19);
            line(white,6,20,11,10,2);line(white,11,10,15,20,2);line(white,8,17,13,17,2);
            line(white,20,18,30,18,2);line(white,25,16,25,18,2);line(white,28,19,21,27,2);line(white,21,20,29,27,2);
            break;
        case SHOWINFO:
            circle(blue,4,4,28);circle(white,16,9,4);line(white,18,17,18,25,3.3f);break;
        case UPBTN:
            line(dark,18,6,18,30,3);line(dark,7,17,18,6,3);line(dark,29,17,18,6,3);break;
    }
}
const wchar_t* captions[]={L"打开",L"解压",L"新建",L"添加",L"删除",L"测试",L"智能解压",L"编码"};
constexpr int toolbar[]={OPENARC,EXTRACT,NEWARC,ADDARC,DELARC,TESTARC,SMART,CODEPAGE,SHOWINFO};
void paintButton(const DRAWITEMSTRUCT& d){
    RECT r=d.rcItem;auto dc=d.hDC;
    int id=d.CtlID;
    bool enabled=!(d.itemState&ODS_DISABLED),hover=(d.itemState&(ODS_HOTLIGHT|ODS_SELECTED))||GetPropW(d.hwndItem,L"hover");
    background(dc,r,RGB(255,255,255));
    if(id==HOMEOPEN||id==HOMENEW){
        bool open=id==HOMEOPEN;
        COLORREF blue=hover?RGB(20,87,192):RGB(32,109,220);
        rounded(dc,r,12,open?blue:hover?RGB(237,245,255):RGB(255,255,255),open?blue:RGB(193,207,229));
        label(dc,r,open?L"打开压缩包":L"新建压缩包",buttonFont,open?RGB(255,255,255):RGB(23,86,173));
    }else{
        if(hover&&enabled)rounded(dc,r,10,RGB(231,242,255),RGB(208,228,253));
        if(id==UPBTN)glyph(dc,id,(r.right-px(20))/2,(r.bottom-px(20))/2,px(20),enabled);
        else{
            glyph(dc,id,(r.right-px(32))/2,px(5),px(32),enabled);
            r.top=px(38);
            label(dc,r,id==SHOWINFO?L"信息":captions[id-OPENARC],small,enabled?ink:RGB(150,161,175));
        }
    }
    if(d.itemState&ODS_FOCUS){RECT q=d.rcItem;InflateRect(&q,-3,-3);DrawFocusRect(dc,&q);}
}
LRESULT CALLBACK hoverBtn(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR){
    if(m==WM_MOUSEMOVE&&!GetPropW(h,L"hover")){
        TRACKMOUSEEVENT ev{sizeof(ev),TME_LEAVE,h,0};TrackMouseEvent(&ev);SetPropW(h,L"hover",(HANDLE)1);InvalidateRect(h,nullptr,FALSE);
    }
    if(m==WM_MOUSELEAVE){RemovePropW(h,L"hover");InvalidateRect(h,nullptr,FALSE);}
    return DefSubclassProc(h,m,w,l);
}
}
