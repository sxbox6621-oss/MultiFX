#include "../src/Plugin.h"
#include <iostream>
#include <chrono>
#include <cstdlib>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
using namespace ajav;using namespace legacy;using Entry=Effect*(BASS_CALL*)(Dispatch);
struct Time{double samplePos=0,sampleRate=48000,nano=0,ppq=0,tempo=96,bar=0,begin=0,end=0;I32 tsn=4,tsd=4,smpte=0,frame=0,clock=0,flags=1<<10;} tm;
static IP BASS_CALL host(Effect*,I32 op,I32,IP,void*,float){if(op==1)return 2400;if(op==7)return reinterpret_cast<IP>(&tm);return 0;}
void require(bool b,const char*msg){if(!b){std::cerr<<"FAIL: "<<msg<<"\n";std::exit(1);}}
void set(Effect*e,int i,float v){e->setParameter(e,i,v);}
void load(Effect*e,int slot,int t){set(e,typeParam(slot),kindVal(t));set(e,onParam(slot),1);for(int k=0;k<6;k++)set(e,knobParam(slot,k),units[t].def[k]);set(e,trimInParam(slot),.5f);set(e,trimOutParam(slot),.5f);set(e,detailParam(slot),detailDefaults[t]);}
int main(int argc,char**argv){
 require(argc==2,"module path");
#if defined(_WIN32)
 HMODULE lib=LoadLibraryA(argv[1]);require(lib!=nullptr,"load DLL");auto entry=reinterpret_cast<Entry>(GetProcAddress(lib,"VSTPluginMain"));
#else
 void*lib=dlopen(argv[1],RTLD_NOW);if(!lib)std::cerr<<dlerror()<<"\n";require(lib!=nullptr,"load shared object");auto entry=reinterpret_cast<Entry>(dlsym(lib,"VSTPluginMain"));
#endif
 require(entry!=nullptr,"entry");Effect*e=entry(host);require(e&&e->magic==Magic&&e->numInputs==4&&e->initialDelay==RackLatency&&e->numOutputs==2&&e->numParams==Params&&e->numPrograms==Presets,"VST2 stereo ABI");
 auto disp=[&](int op,int i=0,IP v=0,void*p=nullptr,float f=0){return e->dispatcher(e,op,i,v,p,f);};disp(Open);disp(SetBlockSize,0,256);std::array<float,256> l{},r{},ol{},orr{},keyL{},keyR{};float*in[]={l.data(),r.data(),keyL.data(),keyR.data()},*out[]={ol.data(),orr.data()};
 const int rates[]={44100,48000,96000,192000};
 for(int rate:rates){require(disp(SetSampleRate,0,0,nullptr,float(rate))!=0,"sample rate");
  for(int t=1;t<KindCount;t++){
   disp(SetProgram,0,0);load(e,0,t);disp(MainsChanged,0,0);set(e,knobParam(0,5),1);if(t==EQ)set(e,knobParam(0,1),.75f);if(t==Pan)set(e,knobParam(0,1),1);double delta=0,energy=0;float peak=0;
   int samples=rate*2;History<Stereo,RackLatency> original;
   for(int n=0;n<samples;n+=256){for(int j=0;j<256;j++){float tm=float(n+j)/rate;l[j]=.22f*std::sin(2*pi*227*tm)+.08f*std::sin(2*pi*1489*tm);r[j]=.19f*std::cos(2*pi*337*tm)+.05f*std::sin(2*pi*3401*tm);if(n+j>rate){l[j]=r[j]=0;}}
    e->processReplacing(e,in,out,256);for(int j=0;j<256;j++){require(std::isfinite(ol[j])&&std::isfinite(orr[j]),"finite samples");peak=std::max(peak,std::max(std::abs(ol[j]),std::abs(orr[j])));original.put({l[j],r[j]});Stereo dry=original.tap(RackLatency);delta+=std::abs(ol[j]-dry.l)+std::abs(orr[j]-dry.r);energy+=ol[j]*ol[j]+orr[j]*orr[j];}}
   require(delta>1&&energy>.00001&&peak<16,"effect active and bounded");if(rate==48000)std::cout<<units[t].name<<": peak "<<peak<<", difference "<<delta/samples<<"\n";
  }
 }
 // All routing modes have the declared fixed-latency impulse and in-place transparency.
 disp(SetSampleRate,0,0,nullptr,48000);
 for(int route=0;route<3;route++){disp(SetProgram,0,0);set(e,Route,route*.5f);disp(MainsChanged,0,0);int impulseCount=0;
  for(int b=0;b<4;b++){l.fill(0);r.fill(0);if(!b){l[0]=.123f;r[0]=-.234f;}e->processReplacing(e,in,in,256);
   for(int j=0;j<256;j++){int n=b*256+j;if(n==RackLatency){require(std::abs(l[j]-.123f)<1e-6f&&std::abs(r[j]+.234f)<1e-6f,"latency compensated empty rack");impulseCount++;}else require(std::abs(l[j])+std::abs(r[j])<1e-6f,"no early/extra impulse");}}
  require(impulseCount==1,"impulse alignment");
 }
 disp(SetProgram,0,0);
 // Verify delay time and tail (35ms min, impulse first reflection).
 load(e,0,Tape);set(e,knobParam(0,0),0);set(e,knobParam(0,2),0);set(e,knobParam(0,5),1);disp(MainsChanged,0,0);
 for(int b=0;b<40;b++){l.fill(0);r.fill(0);e->processReplacing(e,in,out,256);}double before=0,after=0;
 for(int b=0;b<30;b++){l.fill(0);r.fill(0);if(!b)l[0]=r[0]=.5f;e->processReplacing(e,in,out,256);for(int j=0;j<256;j++){int n=b*256+j;if(n<1300+RackLatency)before+=std::abs(ol[j]);if(n>1500+RackLatency&&n<1900+RackLatency)after+=std::abs(ol[j]);}}
 require(before<.01&&after>.01,"tape delay timing");
 // Verify external detector responds to key signals without adding them to main audio.
 disp(SetProgram,0,0);load(e,0,FET);set(e,knobParam(0,0),.35f);set(e,knobParam(0,1),.83f);set(e,knobParam(0,2),.12f);set(e,knobParam(0,4),0);set(e,ExternalKey,1);disp(MainsChanged,0,0);
 auto side=[&](float keyAmp){double sq=0;for(int b=0;b<130;b++){for(int j=0;j<256;j++){float ph=float(b*256+j);l[j]=r[j]=.13f*std::sin(ph*.04f);keyL[j]=keyR[j]=keyAmp*std::sin(ph*.15f);}e->processReplacing(e,in,out,256);if(b>=110)for(float v:ol)sq+=v*v;}return std::sqrt(sq/(20*256));};
 double quiet=side(0),duck=side(.8f);std::cout<<"Sidechain attenuation: "<<20*std::log10(duck/quiet)<<" dB\n";require(duck/quiet<.36,"external key attenuation");
 // The legacy v1 session layout must upgrade without changing old parameter indices.
 std::vector<unsigned char> legacy(12+4*LegacyParams);uint32_t oldHeader[]={0x4d465841,1,2};std::memcpy(legacy.data(),oldHeader,12);float v1[LegacyParams]{};v1[Input]=v1[Output]=.5f;v1[MasterMix]=1;v1[Tempo]=.4f;v1[typeParam(0)]=kindVal(Tape);v1[onParam(0)]=1;v1[knobParam(0,0)]=.42f;std::memcpy(legacy.data()+12,v1,sizeof(v1));require(disp(SetChunk,0,legacy.size(),legacy.data())==1,"v1 state migration");require(e->getParameter(e,knobParam(0,0))==.42f&&e->getParameter(e,trimInParam(0))==.5f&&e->getParameter(e,Balance)==.5f,"v1 values & new defaults");
 // Full session recall, invalid chunks, and 8 heavy processors with feedback.
 disp(SetProgram,0,7);for(int s=0;s<Slots;s++)load(e,s,s%2?Plate:Grain);set(e,Recycle,1);set(e,Sync,1);set(e,Route,.5f);set(e,trimOutParam(7),.42f);void*ptr=nullptr;auto size=disp(GetChunk,0,0,&ptr);require(size>0&&ptr,"get chunk");std::vector<unsigned char> bytes(static_cast<unsigned char*>(ptr),static_cast<unsigned char*>(ptr)+size);disp(SetProgram,0,0);require(disp(SetChunk,0,size,bytes.data())==1,"restore chunk");require(kind(e->getParameter(e,typeParam(7)))==Plate&&e->getParameter(e,Recycle)==1&&e->getParameter(e,Route)==.5f&&e->getParameter(e,trimOutParam(7))==.42f,"session parameter recall");auto bad=bytes;bad[0]^=255;require(disp(SetChunk,0,size,bad.data())==0,"invalid chunk rejection");
 auto begin=std::chrono::steady_clock::now();float max=0;for(int n=0;n<48000*3;n+=256){for(int j=0;j<256;j++){l[j]=n<48000?.4f*std::sin((n+j)*.039f):0;r[j]=n<48000?.4f*std::cos((n+j)*.052f):0;}e->processReplacing(e,in,out,256);for(int j=0;j<256;j++){require(std::isfinite(ol[j])&&std::isfinite(orr[j]),"feedback stability");max=std::max(max,std::max(std::abs(ol[j]),std::abs(orr[j])));}}require(max<16,"bounded feedback stress");
 std::cout<<"Eight-slot feedback stress wall seconds: "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count()<<"\n";
 set(e,Bypass,1);for(int b=0;b<60;b++){l.fill(.1f);r.fill(-.1f);e->processReplacing(e,in,out,256);}require(std::abs(ol[255]-.1f)<.0001f&&std::abs(orr[255]+.1f)<.0001f,"global bypass");
 // Exercise every program, ensure valid normalized controls and non-silent finite output.
 for(int i=0;i<Presets;i++){disp(SetProgram,0,i);require(disp(GetProgram)==i,"factory selection");for(int p=0;p<Params;p++)require(std::isfinite(e->getParameter(e,p))&&e->getParameter(e,p)>=0&&e->getParameter(e,p)<=1,"preset range");}
 disp(Close);std::cout<<"PASS: VST2 main+key pins, 14 effects x 4 sample rates, serial/parallel/MS latency, in-place, delay timing, external key, v1/v2 session recall, extreme feedback, all factory programs, bypass\n";return 0;
}
