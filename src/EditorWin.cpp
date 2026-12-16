#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <fstream>
#include <filesystem>
#include <memory>
#include "Plugin.h"
using namespace Gdiplus;
namespace ajav {
namespace {
constexpr int W=1280,H=860,RY=169,RH=164,LIBY=196,LIBH=44;
Color ink(255,224,222,210),muted(255,156,165,165),gold(255,225,177,91),green(255,108,210,157),dark(255,12,15,17),line(255,66,76,79);
Color C(int r,int g,int b){return Color(255,BYTE(r),BYTE(g),BYTE(b));}
void fill(Graphics&g,int x,int y,int w,int h,Color c){SolidBrush b(c);g.FillRectangle(&b,x,y,w,h);}
void stroke(Graphics&g,int x,int y,int w,int h,Color c){Pen p(c,1);g.DrawRectangle(&p,x,y,w,h);}
void seg(Graphics&g,float x,float y,float x2,float y2,Color c,float w=1){Pen p(c,w);g.DrawLine(&p,x,y,x2,y2);}
void ellipse(Graphics&g,float x,float y,float w,float h,Color c){SolidBrush b(c);g.FillEllipse(&b,x,y,w,h);}
void grad(Graphics&g,int x,int y,int w,int h,Color a,Color b){LinearGradientBrush br(Rect(x,y,w,h),a,b,LinearGradientModeVertical);g.FillRectangle(&br,x,y,w,h);}
std::wstring wide(const char*s){if(!s)return {};return std::wstring(s,s+std::strlen(s));}
void tx(Graphics&g,const char*s,int x,int y,int w,int h,int px=12,Color c=ink,bool bold=false,bool center=false,const wchar_t*family=L"Segoe UI"){
 Font font(family,REAL(px),bold?FontStyleBold:FontStyleRegular,UnitPixel);SolidBrush brush(c);StringFormat fmt;fmt.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);fmt.SetTrimming(StringTrimmingEllipsisCharacter);auto str=wide(s);g.DrawString(str.c_str(),-1,&font,RectF(float(x),float(y),float(w),float(h)),&fmt,&brush);
}
void screw(Graphics&g,int x,int y){ellipse(g,float(x-5),float(y-5),10,10,C(9,11,12));ellipse(g,float(x-4),float(y-4),8,8,C(95,99,96));ellipse(g,float(x-3),float(y-3),6,6,C(47,53,52));seg(g,float(x-2),float(y+2),float(x+2),float(y-2),C(9,10,10),1.6f);}
void light(Graphics&g,int x,int y,bool on){ellipse(g,float(x-5),float(y-5),10,10,C(7,13,12));ellipse(g,float(x-3),float(y-3),6,6,on?green:C(70,75,71));if(on)ellipse(g,float(x-2),float(y-3),3,3,C(179,255,209));}
void button(Graphics&g,const char*s,int x,int y,int w,int h,bool on=false){grad(g,x,y,w,h,on?C(62,80,69):C(49,55,56),on?C(29,48,40):C(20,25,27));stroke(g,x,y,w,h,on?C(91,128,105):C(82,89,89));seg(g,float(x+2),float(y+1),float(x+w-2),float(y+1),C(91,98,98));tx(g,s,x,y,w,h,11,on?green:ink,true,true);}
void meter(Graphics&g,int x,int y,int w,int h,float level,bool vertical=false){
 if(vertical){fill(g,x,y,w,h,C(8,14,13));stroke(g,x-1,y-1,w+2,h+2,C(76,82,81));int n=14,active=int(clip((20*std::log10(std::max(level,1e-6f))+48)/48)*n+.5f);int step=h/n;for(int i=0;i<n;i++){Color co=i>=12?C(225,90,62):i>=9?gold:green;fill(g,x+2,y+h-(i+1)*step+1,w-4,step-2,i<active?co:C(24,38,32));}}
 else {fill(g,x,y,w,h,C(9,15,14));int n=16,active=int(clip((20*std::log10(std::max(level,1e-6f))+48)/48)*n+.5f);int step=w/n;for(int i=0;i<n;i++)fill(g,x+i*step+1,y+1,step-2,h-2,i<active?(i>=14?C(235,98,61):i>=11?gold:green):C(29,42,37));}
}
struct Art {std::unique_ptr<Image> image;IStream*stream=nullptr;~Art(){image.reset();if(stream)stream->Release();}
 bool load(HMODULE mod,int id){HRSRC r=FindResourceW(mod,MAKEINTRESOURCEW(id),RT_RCDATA);if(!r)return false;HGLOBAL data=LoadResource(mod,r);DWORD n=SizeofResource(mod,r);HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,n);if(!mem)return false;void*dst=GlobalLock(mem);std::memcpy(dst,LockResource(data),n);GlobalUnlock(mem);if(CreateStreamOnHGlobal(mem,TRUE,&stream)!=S_OK){GlobalFree(mem);return false;}image.reset(Image::FromStream(stream));return image&&image->GetLastStatus()==Ok;}
};
struct Editor{
 Plugin&p;HWND win=nullptr;ULONG_PTR gdiplus=0;std::array<std::unique_ptr<Art>,10> art;int page=0,selected=0,dragParam=-1,dragY=0,dragType=0,dragSlot=-1,dragX=0,mouseX=0,mouseY=0;float dragStart=0;ULONGLONG lastTap=0;bool moved=false;
 explicit Editor(Plugin&q):p(q){}
 ~Editor(){for(auto&x:art)x.reset();if(gdiplus)GdiplusShutdown(gdiplus);}
 bool setup(){GdiplusStartupInput in;if(GdiplusStartup(&gdiplus,&in,nullptr)!=Ok)return false;HMODULE m=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&openEditor),&m);for(int i=0;i<10;i++){art[i]=std::make_unique<Art>();if(!art[i]->load(m,101+i))return false;}return true;}
 void surface(Graphics&g,int skin,int x,int y,int w,int h){if(art[skin]&&art[skin]->image)g.DrawImage(art[skin]->image.get(),Rect(x,y,w,h));else fill(g,x,y,w,h,C(37,40,42));stroke(g,x,y,w,h,C(12,14,15));seg(g,float(x+1),float(y+1),float(x+w-1),float(y+1),C(91,91,91));seg(g,float(x+2),float(y+h-1),float(x+w-1),float(y+h-1),C(5,8,9),2);}
 void knob(Graphics&g,int x,int y,int radius,float v,const char*label,const char*value,bool compact=false,int style=6,int ticks=20){
   const float st=135*pi/180,arc=270*pi/180;float r=float(radius);for(int i=0;i<=ticks;i++){float a=st+arc*i/ticks;float inner=r+5,outer=r+(i%5==0?10:8);seg(g,x+std::cos(a)*inner,y+std::sin(a)*inner,x+std::cos(a)*outer,y+std::sin(a)*outer,i<=v*ticks?gold:C(133,137,130),i%5==0?1.5f:1);}
   ellipse(g,x-r-2,y-r+1,2*r+4,2*r+4,Color(180,0,0,0));if(art[style]&&art[style]->image)g.DrawImage(art[style]->image.get(),Rect(x-radius,y-radius,2*radius,2*radius));else ellipse(g,x-r,y-r,2*r,2*r,C(77,83,82));
   float a=st+arc*v;seg(g,x+std::cos(a)*r*.37f,y+std::sin(a)*r*.37f,x+std::cos(a)*r*.80f,y+std::sin(a)*r*.80f,style==8?C(59,43,24):C(242,227,184),2.6f);
   if(compact){tx(g,label,x-49,y-radius-24,98,18,10,ink,true,true);tx(g,value,x-49,y+radius+9,98,15,10,gold,false,true,L"Consolas");}
   else{tx(g,label,x-52,y-radius-29,104,18,12,ink,true,true);fill(g,x-39,y+radius+12,78,21,C(13,18,18));stroke(g,x-39,y+radius+12,78,21,C(87,88,77));tx(g,value,x-39,y+radius+12,78,21,12,gold,true,true,L"Consolas");}
 }

 void mini(Graphics&g,int x,int y,int w,const char*label,const char*value,float v,int style){
   fill(g,x,y,w,32,C(13,19,19));stroke(g,x,y,w,32,C(83,90,83));
   int cx=x+11,cy=y+19;g.DrawImage(art[style]->image.get(),Rect(cx-8,cy-8,16,16));float a=(135+270*v)*pi/180;seg(g,cx+std::cos(a)*3,cy+std::sin(a)*3,cx+std::cos(a)*7,cy+std::sin(a)*7,style==8?C(59,43,24):gold,1.5f);
   tx(g,label,x+2,y+1,w-4,11,9,muted,true,true);tx(g,value,x+21,y+11,w-23,19,10,gold,true,true,L"Consolas");
 }
 int styleFor(int type,int k){switch(type){case Valve:return k<2?8:7;case FET:return k==4?6:7;case Tape:return k==0?6:7;case Plate:return k==0?6:9;case EQ:return k==2?8:6;case Filter:return k==4?8:9;case Chorus:case Flange:return k<2?8:9;case Phaser:return 7;case Tremolo:return 8;case Double:return 9;case LoFi:return 7;case Pan:return 6;case Grain:return 9;default:return 6;}}
 int radiusFor(int type,int k){if((type==Valve||type==Tape||type==Plate)&&k==0)return 31;if((type==EQ||type==FET)&&k==2)return 23;if(type==Filter&&k==4)return 23;if((type==Chorus||type==Flange||type==Phaser||type==Tremolo||type==Pan)&&k==0)return 30;if(k==5)return 24;return 26;}
 void instrument(Graphics&g,int s,int t,int x,int y){
   // Dedicated hardware-inspired instruments. Every display derives from real
   // current settings or engine measurements, not preprinted fake readings.
   float v[6];for(int k=0;k<6;k++)v[k]=p.engine.params.get(knobParam(s,k));
   float level=p.engine.moduleMeter[s].load(),aux=p.engine.moduleAux[s].load(),rate=p.engine.displayRate.load(),bpm=p.engine.actualBpm.load();
   bool sync=p.engine.params.get(Sync)>.5f;int w=174,h=45;
   fill(g,x,y,w,h,C(9,15,15));stroke(g,x,y,w,h,C(101,105,96));seg(g,x+1.f,y+1.f,x+w-1.f,y+1.f,C(6,9,9));
   if(t==FET||t==Valve){
    // Moving-coil style peak/gain-reduction readout. Value is a digital
    // sample-peak measurement (not an IEC-calibrated VU ballistic).
    fill(g,x+2,y+2,w-4,h-4,C(191,178,141));tx(g,t==FET?"GAIN REDUCTION":"OUTPUT PEAK",x+7,y+3,110,12,9,C(40,38,29),true);char reading[20];std::snprintf(reading,sizeof(reading),"%.1f dB",t==FET?aux:20*std::log10(std::max(level,1e-6f)));tx(g,reading,x+114,y+3,54,12,9,C(40,38,29),true,true,L"Consolas");
    float amount=t==FET?clip(aux/24):clip((20*std::log10(std::max(level,1e-6f))+36)/36);
    for(int i=0;i<=10;i++){float angle=(215.f+110.f*i/10)*pi/180,xx=x+87,yy=y+57;seg(g,xx+std::cos(angle)*34,yy+std::sin(angle)*34,xx+std::cos(angle)*41,yy+std::sin(angle)*41,C(75,58,38),i%5==0?1.7f:1);}
    float angle=(215+110*amount)*pi/180;seg(g,x+87.f,y+44.f,x+87+std::cos(angle)*37,y+57+std::sin(angle)*37,C(122,43,27),1.8f);
    tx(g,t==FET?"0":"-36",x+12,y+27,28,13,9,C(45,44,35),true,true,L"Consolas");tx(g,t==FET?"24":"0",x+w-40,y+27,28,13,9,C(45,44,35),true,true,L"Consolas");
   }else if(t==EQ||t==Filter){
    tx(g,t==EQ?"FREQUENCY RESPONSE":"FILTER RESPONSE",x+7,y+1,w-14,12,9,muted,true);
    for(int i=0;i<4;i++)seg(g,x+11.f+i*50,y+15.f,x+11.f+i*50,y+37.f,C(40,63,56));
    seg(g,x+6.f,y+26.f,x+w-6.f,y+26.f,C(44,73,64));float prevX=0,prevY=0;
    Biquad bi[3];if(t==EQ){bi[0].coeff(rate,120,bipolar(v[0],15),.707f,1);bi[1].coeff(rate,expmap(v[2],150,6000),bipolar(v[1],15),expmap(v[4],.3f,5),0);bi[2].coeff(rate,7000,bipolar(v[3],15),.707f,2);}
    for(int i=0;i<=78;i++){float f=expmap(float(i)/78,25,std::min(19000.f,rate*.43f)),mag=1;
      if(t==EQ){float a=2*pi*f/rate,co=std::cos(a),si=std::sin(a),c2=std::cos(2*a),s2=std::sin(2*a);for(auto&q:bi){float nr=q.b0+q.b1*co+q.b2*c2,ni=-q.b1*si-q.b2*s2,dr=1+q.a1*co+q.a2*c2,di=-q.a1*si-q.a2*s2;mag*=std::sqrt((nr*nr+ni*ni)/std::max(1e-12f,dr*dr+di*di));}}
      else{float z=f/expmap(v[0],35,16000),r=1/(.55f+v[1]*11),den=std::sqrt((1-z*z)*(1-z*z)+r*r*z*z);mag=(v[4]<.25?1:v[4]<.5?z:v[4]<.75?z*z:std::abs(1-z*z))/std::max(.001f,den);}
      float xx=x+7+i*2.f,yy=y+27-clip(20*std::log10(std::max(mag,.001f)),-20,20)*.52f;if(i)seg(g,prevX,prevY,xx,yy,green,1.6f);prevX=xx;prevY=yy;}
   }else if(t==Tape||t==Plate||t==Grain||t==LoFi||t==Double){
     char value[32];const char*label=t==Tape?"DELAY TIME":t==Plate?"DECAY TIME":t==Grain?"PITCH SHIFT":t==LoFi?"RESOLUTION":"DETUNE";
     valueText(t,t==Grain?1:0,v[t==Grain?1:0],value,sizeof(value),bpm,sync);
     tx(g,label,x+7,y+2,w-14,13,9,muted,true);tx(g,value,x+7,y+13,w-14,22,18,green,true,false,L"Consolas");meter(g,x+7,y+37,w-14,5,level);
   }else{
     tx(g,"MODULATION",x+7,y+1,w-14,12,9,muted,true);float lastX=0,lastY=0;
     for(int i=0;i<=78;i++){float ph=float(i)/78;float wave=std::sin(2*pi*ph);if(t==Tremolo||t==Pan){float tr=1-4*std::abs(ph-std::floor(ph+.5f));wave=v[2]<.5f?mix(wave,tr,v[2]*2):mix(tr,std::tanh(5*wave),2*v[2]-1);}
      float xx=x+7+i*2.f,yy=y+26-9*wave*(.4f+.6f*v[1]);if(i)seg(g,lastX,lastY,xx,yy,green,1.5f);lastX=xx;lastY=yy;}
     float cursor=x+7+156*clip(aux);seg(g,cursor,y+13.f,cursor,y+38.f,gold,1.5f);
   }
 }
 void draw(HDC dc){
   Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetInterpolationMode(InterpolationModeHighQualityBicubic);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
   fill(g,0,0,W,H,C(12,16,18));grad(g,0,0,W,55,C(38,46,48),C(19,24,27));seg(g,0,54,W,54,C(81,91,89));
   tx(g,"AjavMFX",20,5,180,43,31,ink,true);tx(g,"MULTI-EFFECTS RACK",168,15,190,25,11,muted,true);
   button(g,"<",400,13,32,28);button(g,presets[p.engine.preset.load()],437,13,197,28);button(g,">",639,13,32,28);
   button(g,"SAVE",690,13,58,28);button(g,"LOAD",753,13,58,28);button(g,"CLEAR",824,13,65,28);
   tx(g,presetGroups[p.engine.preset.load()],920,9,179,36,13,muted,true,true);button(g,"1-4",1102,13,49,28,page==0);button(g,"5-8",1157,13,49,28,page==1);button(g,"BYPASS",1210,13,64,28,p.engine.params.get(Bypass)>.5f);
   surface(g,3,14,63,1252,95);screw(g,25,74);screw(g,1255,74);screw(g,25,145);screw(g,1255,145);
   tx(g,"MASTER",43,75,87,20,13,ink,true);tx(g,"IN",44,97,27,18,10,muted,true);tx(g,"OUT",44,123,37,18,10,muted,true);
   meter(g,82,98,160,8,p.engine.meters[0].load());meter(g,82,109,160,8,p.engine.meters[1].load());meter(g,82,124,160,8,p.engine.meters[2].load());meter(g,82,135,160,8,p.engine.meters[3].load());
   seg(g,258,77,258,145,C(68,76,74));
   const char* labels[]={"INPUT","OUTPUT","DRY / WET","RECYCLE"};for(int k=0;k<4;k++){char b[32];float v=p.engine.params.get(k);if(k<2)std::snprintf(b,sizeof(b),"%+.1f dB",gainDB(v));else std::snprintf(b,sizeof(b),"%.0f%%",100*v);knob(g,315+k*112,110,19,v,labels[k],b,true);}
   seg(g,704,77,704,145,C(68,76,74));tx(g,"CLOCK",723,72,100,19,11,muted,true);char bpm[32];std::snprintf(bpm,sizeof(bpm),"%05.1f",p.engine.actualBpm.load());fill(g,725,93,118,40,C(8,20,19));stroke(g,725,93,118,40,C(70,91,86));tx(g,bpm,725,93,118,40,27,green,true,true,L"Consolas");tx(g,"BPM",850,106,35,20,10,muted,true);
   button(g,"TAP",896,84,64,26);button(g,"SYNC",966,84,74,26,p.engine.params.get(Sync)>.5f);button(g,"-",896,116,31,25);button(g,"+",932,116,31,25);
   tx(g,"SIGNAL ROUTING",1068,68,174,14,10,muted,true);
   int route=routeMode(p.engine.params.get(Route));button(g,"SERIAL",1068,84,55,24,route==Serial);button(g,"A / B",1127,84,55,24,route==Parallel);button(g,"M / S",1186,84,55,24,route==MidSide);
   button(g,p.engine.params.get(ExternalKey)>.5f?"EXT KEY":"INT KEY",1068,115,78,27,p.engine.params.get(ExternalKey)>.5f);
   float bal=p.engine.params.get(Balance);char bbal[20];std::snprintf(bbal,sizeof(bbal),"%02d : %02d",int(100*(1-bal)+.5f),int(100*bal+.5f));fill(g,1151,115,90,27,C(9,16,16));stroke(g,1151,115,90,27,C(78,93,86));tx(g,bbal,1152,115,88,17,11,green,true,true,L"Consolas");fill(g,1155,135,82,3,C(40,61,56));fill(g,1155,135,int(82*bal),3,gold);
   // library deliberately distinct: left utility drawer, rack to right.
   grad(g,14,169,218,657,C(28,35,37),C(18,24,27));stroke(g,14,169,218,657,C(64,76,79));tx(g,"EFFECT LIBRARY",26,173,194,22,13,ink,true);
   for(int k=1;k<KindCount;k++){int yy=LIBY+(k-1)*LIBH;surface(g,units[k].skin,23,yy,200,LIBH-4);fill(g,24,yy+1,4,LIBH-6,gold);tx(g,units[k].name,34,yy+2,150,20,13,ink,true);tx(g,units[k].shortName,34,yy+22,140,13,9,muted,true,L"Consolas");button(g,"+",189,yy+9,25,23,dragType==k);}
   // dark powdercoated rails and rack screws
   fill(g,240,169,1026,657,C(7,10,11));grad(g,240,169,18,657,C(40,44,45),C(21,25,26));grad(g,1248,169,18,657,C(40,44,45),C(21,25,26));
   for(int i=0;i<4;i++){
      int s=page*4+i,y=RY+i*RH;int t=kind(p.engine.params.get(typeParam(s)));bool on=p.engine.params.get(onParam(s))>.5f;
      for(int j=0;j<4;j++){screw(g,248,y+14+j*45);screw(g,1257,y+14+j*45);}
      surface(g,t?units[t].skin:3,259,y+3,988,RH-9);
      if(selected==s)stroke(g,260,y+4,986,RH-11,gold);
      if(t==Empty){tx(g,"EMPTY SLOT",278,y+25,240,27,15,muted,true);char slot[32];std::snprintf(slot,sizeof(slot),"CHANNEL %02d",s+1);tx(g,slot,278,y+56,220,18,11,muted,true,L"Consolas");tx(g,"Select an effect from the library or drag it here",502,y+57,540,34,14,muted,false,true);continue;}
      char slot[40];std::snprintf(slot,sizeof(slot),"%02d   %s",s+1,route==Serial?"SERIAL":route==Parallel?(page==0?"BUS A":"BUS B"):(page==0?"MID":"SIDE"));tx(g,slot,272,y+8,170,16,11,gold,true,false,L"Consolas");
      tx(g,units[t].name,271,y+25,199,28,21,ink,true);tx(g,units[t].detail,272,y+53,198,16,10,muted,true);
      instrument(g,s,t,272,y+72);
      char iText[24],oText[24],dText[24];float in=p.engine.params.get(trimInParam(s)),out=p.engine.params.get(trimOutParam(s)),detail=p.engine.params.get(detailParam(s));std::snprintf(iText,sizeof(iText),"%+.0f",bipolar(in,18));std::snprintf(oText,sizeof(oText),"%+.0f",bipolar(out,18));detailText(t,detail,dText,sizeof(dText));
      mini(g,272,y+120,48,"IN dB",iText,in,styleFor(t,0));mini(g,323,y+120,48,"OUT dB",oText,out,styleFor(t,0));mini(g,374,y+120,72,detailNames[t],dText,detail,styleFor(t,2));seg(g,459,y+14,459,y+145,C(77,81,76));
      for(int k=0;k<6;k++){char b[32];float v=p.engine.params.get(knobParam(s,k));valueText(t,k,v,b,sizeof(b),p.engine.actualBpm.load(),p.engine.params.get(Sync)>.5f);knob(g,508+k*109,y+77,radiusFor(t,k),v,units[t].labels[k],b,false,styleFor(t,k),(t==Filter&&k==4)?3:20);}
      seg(g,1150,y+14,1150,y+145,C(76,81,76));
      light(g,1172,y+28,on);button(g,"ON",1184,y+16,50,24,on);
      button(g,"UP",1162,y+51,72,25);button(g,"DOWN",1162,y+81,72,25);button(g,"EJECT",1162,y+114,72,25);
   }
   fill(g,0,831,W,29,C(22,28,29));seg(g,0,831,W,831,C(56,69,70));tx(g,"Drag modules to load or reorder  |  Drag knobs vertically  |  Double-click to reset",20,833,920,24,11,muted);
   tx(g,"STEREO  /  VST2    |    AjavMFX 2.0",985,833,277,24,11,muted,true,true);
   if((dragType||dragSlot>=0)&&moved){int s=slotAt(mouseX,mouseY);if(s>=0){int y=RY+(s%4)*RH;Pen pen(gold,3);g.DrawRectangle(&pen,260,y+4,984,RH-12);}const char*name=dragType?units[dragType].name:"Move module";fill(g,mouseX+12,mouseY+8,165,27,C(24,31,32));stroke(g,mouseX+12,mouseY+8,165,27,gold);tx(g,name,mouseX+19,mouseY+8,151,27,12,ink,true);}
 }
 int slotAt(int x,int y)const{if(x<259||x>1248||y<RY||y>=RY+4*RH)return -1;return page*4+(y-RY)/RH;}
 int paramAt(int x,int y){if(y>=72&&y<=154){for(int k=0;k<4;k++)if(std::abs(x-(315+k*112))<45)return k;if(x>=725&&x<=843)return Tempo;if(x>=1151&&x<=1241&&y>=115&&y<=142)return Balance;}int s=slotAt(x,y);if(s>=0&&kind(p.engine.params.get(typeParam(s)))){int rel=(y-RY)%RH;if(rel>=120&&rel<=152&&x>=272&&x<=446){if(x<=320)return trimInParam(s);if(x<=371)return trimOutParam(s);return detailParam(s);}if(rel>23&&rel<146)for(int k=0;k<6;k++)if(std::abs(x-(508+k*109))<47)return knobParam(s,k);}return -1;}
 float defaultParam(int id){if(id==Input||id==Output||id==Balance)return .5f;if(id>=Extras){int s=(id-Extras)/ExtraStride,k=(id-Extras)%ExtraStride;return k==2?detailDefaults[kind(p.engine.params.get(typeParam(s)))]:.5f;}if(id==MasterMix)return 1;if(id==Tempo)return .4f;if(id<Globals||id>=LegacyParams)return 0;int s=(id-Globals)/Stride,k=(id-Globals)%Stride-2;return k>=0?units[kind(p.engine.params.get(typeParam(s)))].def[k]:0;}
 void selectPreset(){HMENU menu=CreatePopupMenu();for(auto group:groupNames){HMENU sub=CreatePopupMenu();for(int i=0;i<Presets;i++)if(std::strcmp(group,presetGroups[i])==0)AppendMenuA(sub,MF_STRING|(i==p.engine.preset.load()?MF_CHECKED:0),100+i,presets[i]);AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(sub),group);}POINT pt{436,42};ClientToScreen(win,&pt);int n=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,win,nullptr);DestroyMenu(menu);if(n>=100&&n<100+Presets){p.program(n-100);page=0;}}
 void file(bool write){wchar_t path[MAX_PATH]=L"";OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=win;of.lpstrFilter=L"AjavMFX presets (*.ajavmfx)\0*.ajavmfx\0\0";of.lpstrFile=path;of.nMaxFile=MAX_PATH;of.lpstrDefExt=L"ajavmfx";of.Flags=OFN_PATHMUSTEXIST|(write?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
   if(write?GetSaveFileNameW(&of):GetOpenFileNameW(&of)){try{if(write){if(!p.save())throw 1;std::ofstream f(std::filesystem::path(path),std::ios::binary);f.write(reinterpret_cast<const char*>(p.chunk.data()),std::streamsize(p.chunk.size()));if(!f)throw 1;}else{std::ifstream f(std::filesystem::path(path),std::ios::binary|std::ios::ate);auto size=f.tellg();if(size!=std::streamoff(12+4*Params)&&size!=std::streamoff(12+4*LegacyParams))throw 1;std::vector<char> b(static_cast<size_t>(size));f.seekg(0);f.read(b.data(),size);if(!f||!p.restore(b.data(),b.size()))throw 1;}}
     catch(...){MessageBoxW(win,L"Unable to read or write this preset.",L"AjavMFX",MB_OK|MB_ICONERROR);}}
 }
 void down(int x,int y){mouseX=dragX=x;mouseY=dragY=y;moved=false;
   int id=paramAt(x,y);if(id>=0){dragParam=id;dragStart=p.engine.params.get(id);p.begin(id);SetCapture(win);return;}
   if(y>=10&&y<=45){if(x>=400&&x<435)p.program((p.engine.preset.load()+Presets-1)%Presets);else if(x>=437&&x<=634)selectPreset();else if(x>=639&&x<=671)p.program((p.engine.preset.load()+1)%Presets);else if(x>=690&&x<=748)file(true);else if(x>=753&&x<=811)file(false);else if(x>=824&&x<=889)p.program(0);else if(x>=1102&&x<=1152)page=0;else if(x>=1157&&x<=1206)page=1;else if(x>=1210)p.uiSet(Bypass,1-p.engine.params.get(Bypass));InvalidateRect(win,nullptr,FALSE);return;}
   if(y>=84&&y<=143){if(x>=1068&&x<=1241&&y<=108){p.uiSet(Route,x<1125?0.f:x<1184?.5f:1.f);}else if(x>=1068&&x<=1146&&y>=115){p.uiSet(ExternalKey,1-p.engine.params.get(ExternalKey));}else if(x>=896&&x<=960&&y<=110){auto now=GetTickCount64();if(lastTap&&now-lastTap>=200&&now-lastTap<=1500){float tempo=60000.f/float(now-lastTap);p.uiSet(Tempo,(tempo-40)/200);p.uiSet(Sync,0);}lastTap=now;}else if(x>=966&&x<=1040&&y<=110)p.uiSet(Sync,1-p.engine.params.get(Sync));else if(y>=116&&x>=896&&x<=963)p.uiSet(Tempo,p.engine.params.get(Tempo)+(x<929?-1.f:1.f)/200);InvalidateRect(win,nullptr,FALSE);return;}
   if(x>=23&&x<=223&&y>=LIBY&&y<LIBY+(KindCount-1)*LIBH){dragType=(y-LIBY)/LIBH+1;SetCapture(win);InvalidateRect(win,nullptr,FALSE);return;}
   int s=slotAt(x,y);if(s>=0){selected=s;int yy=(y-RY)%RH;if(x>=1160&&kind(p.engine.params.get(typeParam(s)))){if(yy>=16&&yy<=40)p.uiSet(onParam(s),1-p.engine.params.get(onParam(s)));else if(yy>=51&&yy<=76&&s>0)p.move(s,s-1);else if(yy>=81&&yy<=106&&s<Slots-1)p.move(s,s+1);else if(yy>=114&&yy<=139)p.load(s,Empty);}
    else if(x<459&&kind(p.engine.params.get(typeParam(s)))){dragSlot=s;SetCapture(win);}InvalidateRect(win,nullptr,FALSE);}
 }
 void motion(int x,int y){mouseX=x;mouseY=y;if(std::abs(x-dragX)+std::abs(y-dragY)>5)moved=true;if(dragParam>=0){float scale=(GetKeyState(VK_SHIFT)&0x8000)?650.f:170.f;p.change(dragParam,dragStart+(dragY-y)/scale);}if(dragParam>=0||dragType||dragSlot>=0)InvalidateRect(win,nullptr,FALSE);}
 void up(int x,int y){if(dragParam>=0){p.end(dragParam);dragParam=-1;}else if(dragType){int s=slotAt(x,y);if(s<0&&!moved){s=selected;if(kind(p.engine.params.get(typeParam(s)))){for(int j=0;j<Slots;j++)if(!kind(p.engine.params.get(typeParam(j)))){s=j;break;}}}if(s>=0){p.load(s,dragType);selected=s;page=s/4;}dragType=0;}
  else if(dragSlot>=0){int s=slotAt(x,y);if(moved&&s>=0&&s!=dragSlot){p.move(dragSlot,s);selected=s;}dragSlot=-1;}if(GetCapture()==win)ReleaseCapture();InvalidateRect(win,nullptr,FALSE);}
};
LRESULT CALLBACK wnd(HWND h,UINT msg,WPARAM wp,LPARAM lp){Editor*e=reinterpret_cast<Editor*>(GetWindowLongPtrW(h,GWLP_USERDATA));if(msg==WM_NCCREATE){e=static_cast<Editor*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(e));e->win=h;}if(!e)return DefWindowProcW(h,msg,wp,lp);
 switch(msg){case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);HDC mem=CreateCompatibleDC(dc);HBITMAP b=CreateCompatibleBitmap(dc,W,H);auto old=SelectObject(mem,b);e->draw(mem);BitBlt(dc,0,0,W,H,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(b);DeleteDC(mem);EndPaint(h,&ps);return 0;}
 case WM_PRINTCLIENT:e->draw(reinterpret_cast<HDC>(wp));return 0;
 case WM_ERASEBKGND:return 1;
 case WM_TIMER:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_LBUTTONDOWN:e->down(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;
 case WM_LBUTTONUP:e->up(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;
 case WM_MOUSEMOVE:e->motion(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;
 case WM_LBUTTONDBLCLK:{int id=e->paramAt(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));if(id>=0)e->p.uiSet(id,e->defaultParam(id));InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_MOUSEWHEEL:{POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(h,&pt);int id=e->paramAt(pt.x,pt.y);if(id>=0)e->p.uiSet(id,e->p.engine.params.get(id)+GET_WHEEL_DELTA_WPARAM(wp)/120.f*.025f);else {e->page=GET_WHEEL_DELTA_WPARAM(wp)>0?0:1;}InvalidateRect(h,nullptr,FALSE);return 0;}
 case WM_CAPTURECHANGED:if(e->dragParam>=0){e->p.end(e->dragParam);e->dragParam=-1;}e->dragType=0;e->dragSlot=-1;return 0;
 case WM_DESTROY:KillTimer(h,1);return 0;
 default:return DefWindowProcW(h,msg,wp,lp);}
}
}
bool openEditor(Plugin&p,void*parent){if(p.editor)return true;if(!parent)return false;auto e=std::make_unique<Editor>(p);if(!e->setup())return false;HMODULE m=nullptr;GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&openEditor),&m);WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=wnd;wc.hInstance=m;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"AjavMFXRackEditor";RegisterClassW(&wc);HWND h=CreateWindowExW(0,wc.lpszClassName,L"AjavMFX",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,0,0,W,H,static_cast<HWND>(parent),nullptr,m,e.get());if(!h)return false;SetTimer(h,1,80,nullptr);p.editor=e.release();return true;}
void closeEditor(Plugin&p){auto*e=static_cast<Editor*>(p.editor);if(e){p.editor=nullptr;if(IsWindow(e->win))DestroyWindow(e->win);delete e;}}
void idleEditor(Plugin&p){auto*e=static_cast<Editor*>(p.editor);if(e)InvalidateRect(e->win,nullptr,FALSE);}
}
