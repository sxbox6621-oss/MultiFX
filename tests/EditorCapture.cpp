#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <filesystem>
#include "../src/Plugin.h"
using namespace legacy;using namespace ajav;using Entry=Effect*(BASS_CALL*)(Dispatch);
static IP BASS_CALL host(Effect*,I32 op,I32,IP,void*,float){return op==1?2400:0;}
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"Screenshot failed: %s\n",s);std::exit(1);}}
int main(int argc,char**argv){
 check(argc==3,"arguments");std::filesystem::path out(argv[2]);std::filesystem::create_directories(out);
 Gdiplus::GdiplusStartupInput input;ULONG_PTR token=0;check(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"GDI+");
 HMODULE lib=LoadLibraryW(std::filesystem::absolute(argv[1]).c_str());check(lib!=nullptr,"DLL");auto entry=reinterpret_cast<Entry>(GetProcAddress(lib,"VSTPluginMain"));check(entry!=nullptr,"entry");Effect*e=entry(host);check(e!=nullptr,"instance");
 HWND parent=CreateWindowExW(0,L"STATIC",L"AjavMFX capture",WS_OVERLAPPEDWINDOW,0,0,1310,910,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);check(parent!=nullptr,"parent");
 legacy::Rect*rect=nullptr;check(e->dispatcher(e,EditGetRect,0,0,&rect,0)==1&&rect&&rect->right==1280&&rect->bottom==860,"native size");check(e->dispatcher(e,EditOpen,0,0,parent,0)==1,"open native editor");HWND ed=GetWindow(parent,GW_CHILD);check(ed!=nullptr,"child");
 HDC screen=GetDC(ed),dc=CreateCompatibleDC(screen);HBITMAP bmp=CreateCompatibleBitmap(screen,1280,860);check(dc&&bmp,"bitmap");auto old=SelectObject(dc,bmp);CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
 auto paint=[&](){SendMessageW(ed,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);};
 auto click=[&](int x,int y){SendMessageW(ed,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessageW(ed,WM_LBUTTONUP,0,MAKELPARAM(x,y));paint();};
 auto drag=[&](int x,int y,int tx,int ty){SendMessageW(ed,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessageW(ed,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(tx,ty));SendMessageW(ed,WM_LBUTTONUP,0,MAKELPARAM(tx,ty));paint();};
 auto audio=[&](){float L[256],R[256],l[256],r[256],kL[256],kR[256];float*in[]={L,R,kL,kR},*out[]={l,r};for(int n=0;n<48000;n+=256){for(int j=0;j<256;j++){L[j]=.24f*std::sin(float(n+j)*.031f)+.15f*std::sin(float(n+j)*.14f);R[j]=.2f*std::cos(float(n+j)*.041f);kL[j]=kR[j]=.4f*std::sin(float(n+j)*.065f);}e->processReplacing(e,in,out,256);}};
 auto save=[&](const wchar_t*name){audio();paint();SelectObject(dc,old);{Gdiplus::Bitmap im(bmp,nullptr);check(im.Save((out/name).c_str(),&png,nullptr)==Gdiplus::Ok,"save PNG");}SelectObject(dc,bmp);};
 auto preset=[&](int n){e->dispatcher(e,SetProgram,0,n,nullptr,0);};
 preset(2);save(L"01-vocal-space.png");preset(4);save(L"02-dub-echo.png");preset(7);save(L"03-dream-field.png");preset(8);save(L"04-digital-motion.png");preset(6);save(L"07-wide-keys.png");preset(3);save(L"08-guitar-motion.png");
 preset(0);drag(90,196+0*44+12,350,200);check(kind(e->getParameter(e,typeParam(0)))==Tape,"library drag load");
 drag(90,196+1*44+12,350,370);check(kind(e->getParameter(e,typeParam(1)))==Plate,"second module loaded");
 drag(350,200,350,370);check(kind(e->getParameter(e,typeParam(0)))==Plate&&kind(e->getParameter(e,typeParam(1)))==Tape,"drag reorder");
 float before=e->getParameter(e,knobParam(0,0));drag(508,247,508,216);check(e->getParameter(e,knobParam(0,0))>before,"knob drag");
 click(1200,169+28);check(e->getParameter(e,onParam(0))==0,"module bypass");click(1200,169+28);
 click(1200,169+126);check(kind(e->getParameter(e,typeParam(0)))==Empty,"eject");
 preset(0);for(int s=0;s<Slots;s++){int t=s+1;e->setParameter(e,typeParam(s),kindVal(t));e->setParameter(e,onParam(s),1);for(int k=0;k<6;k++)e->setParameter(e,knobParam(s,k),units[t].def[k]);}save(L"05-full-rack-bank-a.png");click(1182,26);save(L"06-full-rack-bank-b.png");
 // The new mini hardware controls and signal-routing switches are interactive.
 click(1120,26);preset(0);drag(90,196+3*44+12,350,200);check(kind(e->getParameter(e,typeParam(0)))==FET,"load compressor");
 float trimBefore=e->getParameter(e,trimInParam(0));drag(300,169+137,300,169+112);check(e->getParameter(e,trimInParam(0))>trimBefore,"slot input trim changes");
 float charBefore=e->getParameter(e,detailParam(0));drag(410,169+137,410,169+111);check(e->getParameter(e,detailParam(0))>charBefore,"module detail changes");
 click(1152,95);check(e->getParameter(e,Route)==.5f,"parallel routing button");click(1095,127);check(e->getParameter(e,ExternalKey)==1,"external key switch");
 int parallel=0,ms=0;for(int i=12;i<Presets;i++){if(std::strcmp(presets[i],"Parallel Smash / Core")==0)parallel=i;if(std::strcmp(presets[i],"Low Control / Core")==0)ms=i;}check(parallel&&ms,"new factory programs");
 preset(parallel);click(1095,127);save(L"09-parallel-drums-a.png");click(1182,26);save(L"10-parallel-drums-b.png");click(1120,26);
 preset(ms);save(L"11-mid-side-a.png");click(1182,26);save(L"12-mid-side-b.png");click(1205,95);check(e->getParameter(e,Route)==1,"mid-side button");click(1242,26);check(e->getParameter(e,Bypass)>.5f,"global bypass");
 SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);ReleaseDC(ed,screen);e->dispatcher(e,EditClose,0,0,nullptr,0);DestroyWindow(parent);e->dispatcher(e,Close,0,0,nullptr,0);FreeLibrary(lib);Gdiplus::GdiplusShutdown(token);std::puts("PASS: twelve native screenshots and library drag, reorder, knob drag, bypass, eject, rack bank switch, trims, character, routings and key input");}
