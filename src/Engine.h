#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include <cstdio>
#include <cstring>
#include "AudioQuality.h"
namespace ajav {
constexpr float pi=3.14159265358979323846f;
inline float clip(float x,float a=0,float b=1){return std::isfinite(x)?std::clamp(x,a,b):0.f;}
inline float db(float x){return std::pow(10.f,x*.05f);}
inline float expmap(float x,float a,float b){return a*std::pow(b/a,x);}
inline float mix(float a,float b,float x){return a+(b-a)*x;}
inline float safe(float x){return clip(x,-32.f,32.f);}
inline float soft(float x){return std::tanh(x);}
struct Stereo{float l=0,r=0; Stereo operator*(float a)const{return {l*a,r*a};} Stereo operator+(Stereo b)const{return {l+b.l,r+b.r};}};
enum Kind{Empty,Tape,Plate,Valve,FET,EQ,Filter,Chorus,Flange,Phaser,Tremolo,Double,LoFi,Pan,Grain,KindCount};
struct Unit{const char*name;const char*detail;const char*shortName;int skin;const char*labels[6];float def[6];};
inline constexpr Unit units[]={
 {"Empty","No module loaded","EMPTY",3,{"","","","","",""},{0,0,0,0,0,0}},
 {"Magnetic Echo","MODULATED TAPE DELAY","TAPE",1,{"TIME","FEEDBACK","WOW","TONE","DRIVE","MIX"},{.40f,.33f,.16f,.67f,.22f,.35f}},
 {"Steel Plate","DIFFUSE PLATE REVERBERATION","PLATE",0,{"DECAY","PREDELAY","DAMP","DIFFUSION","WIDTH","MIX"},{.45f,.15f,.40f,.75f,.8f,.28f}},
 {"Valve Stage","ASYMMETRIC HARMONIC DRIVE","VALVE",4,{"DRIVE","BIAS","TONE","LOW CUT","OUTPUT","MIX"},{.32f,.5f,.65f,.12f,.5f,1}},
 {"Fast Cell","FET-INSPIRED DYNAMICS","FET",3,{"THRESH","RATIO","ATTACK","RELEASE","MAKEUP","MIX"},{.6f,.28f,.27f,.45f,.31f,1}},
 {"Console EQ","THREE-BAND ACTIVE EQUALIZER","EQ",5,{"LOW","MID","MID FREQ","HIGH","Q","MIX"},{.5f,.5f,.45f,.5f,.32f,1}},
 {"Resonant Cell","STATE-VARIABLE FILTER","FILTER",2,{"CUTOFF","RESO","RATE","MOD DEPTH","MODE","MIX"},{.46f,.30f,.25f,.25f,0,1}},
 {"Bucket Chorus","ANALOG MODULATED DELAY","CHORUS",2,{"RATE","DEPTH","DELAY","TONE","WIDTH","MIX"},{.26f,.45f,.4f,.6f,.75f,.50f}},
 {"Jet Flanger","REGENERATIVE COMB MODULATOR","FLANGE",0,{"RATE","DEPTH","MANUAL","REGEN","TONE","MIX"},{.24f,.6f,.25f,.65f,.65f,.45f}},
 {"Phase Array","SIX-STAGE ALL-PASS NETWORK","PHASE",5,{"RATE","DEPTH","CENTER","REGEN","WIDTH","MIX"},{.27f,.65f,.45f,.6f,.7f,.55f}},
 {"Optical Trem","ASYMMETRIC AMPLITUDE MODULATION","TREM",1,{"RATE","DEPTH","SHAPE","SKEW","STEREO","MIX"},{.38f,.55f,.25f,.5f,.2f,1}},
 {"Studio Double","STEREO MICRO-PITCH SHIFT","DOUBLE",3,{"DETUNE","DELAY","WIDTH","TONE","FOCUS","MIX"},{.25f,.32f,.85f,.65f,.42f,.48f}},
 {"Digital Dust","SAMPLED RESOLUTION / HOLD","DUST",4,{"BITS","RATE","DITHER","TONE","DRIVE","MIX"},{.6f,.65f,.2f,.6f,.2f,.65f}},
 {"Orbit Pan","STEREO MOTION PROCESSOR","PAN",0,{"RATE","DEPTH","SHAPE","PHASE","CENTER","MIX"},{.36f,.8f,.3f,.5f,.5f,1}},
 {"Grain Memory","DUAL-HEAD PITCH / DELAY","GRAIN",5,{"TIME","SHIFT","GRAIN","FEEDBACK","TONE","MIX"},{.36f,.7f,.45f,.28f,.6f,.4f}}
};
constexpr int Slots=8,Globals=7,Stride=8,LegacyParams=Globals+Slots*Stride;
constexpr int Route=LegacyParams,Balance=Route+1,ExternalKey=Route+2,Extras=Route+3,ExtraStride=3,Params=Extras+Slots*ExtraStride;
enum Routing{Serial,Parallel,MidSide};
inline constexpr const char* routeNames[]={"SERIAL","PARALLEL","MID / SIDE"};
inline int routeMode(float x){return std::clamp(int(std::lround(x*2)),0,2);}
inline int trimInParam(int s){return Extras+s*ExtraStride;}
inline int trimOutParam(int s){return trimInParam(s)+1;}
inline int detailParam(int s){return trimInParam(s)+2;}
inline constexpr const char* detailNames[]={"DETAIL","MAGNET","MOTION","CIRCUIT","KEY HPF","CONSOLE","DRIVE","CLOCK","COLOR","STAGES","LAG","DRIFT","JITTER","WIDTH","SMEAR"};
inline constexpr float detailDefaults[]={0,.35f,.25f,.4f,0,0,.2f,.35f,.25f,1,.3f,.15f,.1f,.5f,.25f};
inline void detailText(int t,float v,char*b,int n){if(t==FET)std::snprintf(b,n,"%.0f Hz",20*std::pow(15.f,v));else if(t==Phaser)std::snprintf(b,n,"%d",2+2*int(v*2.999f));else std::snprintf(b,n,"%.0f%%",100*v);}

enum Global{Input,Output,MasterMix,Recycle,Tempo,Sync,Bypass};
inline int typeParam(int s){return Globals+s*Stride;}
inline int onParam(int s){return typeParam(s)+1;}
inline int knobParam(int s,int k){return typeParam(s)+2+k;}
inline int kind(float v){return std::clamp(int(std::lround(v*(KindCount-1))),0,int(KindCount)-1);}
inline float kindVal(int t){return float(t)/float(KindCount-1);}
inline float freeRate(float x){return expmap(x,.06f,12.f);}
inline float beat(float x){constexpr float d[]={.125f,.25f,.333333f,.5f,.666666f,.75f,1,1.5f,2,3,4,6,8};return d[std::clamp(int(x*12.999f),0,12)];}
inline float hzRate(float x,float bpm,bool sync){return sync?(bpm/60.f)/beat(x):freeRate(x);}
inline float delayMS(float x,float bpm,bool sync){return sync?60000.f/bpm*beat(x):expmap(x,35,1800);}
inline float bipolar(float x,float n){return (2*x-1)*n;}
inline float gainDB(float x){return bipolar(x,24);}
inline void valueText(int t,int k,float v,char*b,int n,float bpm=120,bool sync=false){
 auto pc=[&](){std::snprintf(b,n,"%.0f%%",v*100);};auto num=[&](float a,const char*u){std::snprintf(b,n,"%g%s",double(std::round(a*10)/10),u);};auto freq=[&](float a){if(a>=1000)num(a/1000,"kHz");else num(a,"Hz");};
 if(k==5){pc();return;}
 switch(t){
 case Tape:if(k==0)num(delayMS(v,bpm,sync),"ms");else if(k==3)freq(expmap(v,900,15000));else pc();break;
 case Plate:if(k==0)num(expmap(v,.25f,12),"s");else if(k==1)num(v*160,"ms");else pc();break;
 case Valve:if(k==0)num(v*30,"dB");else if(k==3)freq(expmap(v,15,400));else if(k==4)num(bipolar(v,18),"dB");else pc();break;
 case FET:if(k==0)num(-48+v*48,"dB");else if(k==1)num(expmap(v,1.5f,20),":1");else if(k==2)num(expmap(v,.1f,50),"ms");else if(k==3)num(expmap(v,20,1200),"ms");else num(v*18,"dB");break;
 case EQ:if(k==0||k==1||k==3)num(bipolar(v,15),"dB");else if(k==2)freq(expmap(v,150,6000));else num(expmap(v,.3f,5),"");break;
 case Filter:if(k==0)freq(expmap(v,35,16000));else if(k==2)num(hzRate(v,bpm,sync),"Hz");else if(k==4)std::snprintf(b,n,"%s",v<.25?"LOW":v<.5?"BAND":v<.75?"HIGH":"NOTCH");else pc();break;
 case Chorus:case Flange:case Phaser:case Tremolo:case Pan:if(k==0)num(hzRate(v,bpm,sync),"Hz");else if(t==Flange&&k==3)num(bipolar(v,85),"%");else if(t==Phaser&&k==2)freq(expmap(v,120,5500));else pc();break;
 case Double:if(k==0)num(v*20,"ct");else if(k==1)num(10+v*40,"ms");else pc();break;
 case LoFi:if(k==0)num(4+std::round(v*12),"bit");else if(k==1)freq(expmap(v,500,48000));else pc();break;
 case Grain:if(k==0)num(delayMS(v,bpm,sync),"ms");else if(k==1)num(std::round(bipolar(v,12)),"st");else if(k==2)num(25+v*175,"ms");else pc();break;
 default:pc();break;
 }
}
struct ParamStore {
 std::array<std::atomic<float>,Params> a{};
 ParamStore(){for(auto&x:a)x.store(0);set(Input,.5f);set(Output,.5f);set(MasterMix,1);set(Tempo,(120.f-40)/200);set(Balance,.5f);for(int s=0;s<Slots;s++){set(trimInParam(s),.5f);set(trimOutParam(s),.5f);}}
 float get(int p)const{return p>=0&&p<Params?a[p].load(std::memory_order_relaxed):0;}
 void set(int p,float v){if(p>=0&&p<Params)a[p].store(clip(v),std::memory_order_relaxed);}
 void load(int s,int t){set(onParam(s),1);for(int k=0;k<6;++k)set(knobParam(s,k),units[t].def[k]);set(trimInParam(s),.5f);set(trimOutParam(s),.5f);set(detailParam(s),detailDefaults[t]);set(typeParam(s),kindVal(t));}
};
struct Delay {
 std::vector<float> b;int pos=0,valid=0;
 void allocate(int n){b.assign(n,0);reset();}
 void reset(){pos=valid=0;}
 float read(float d)const{if(b.empty())return 0;d=clip(d,1,float(b.size()-2));int n=int(d);if(n>valid)return 0;int i=pos-n;if(i<0)i+=int(b.size());int j=i-1;if(j<0)j+=int(b.size());float mu=d-n,y1=b[i],y2=n+1<=valid?b[j]:0;if(n<2||n+2>valid)return mix(y1,y2,mu);int a=i+1;if(a>=int(b.size()))a=0;int k=j-1;if(k<0)k+=int(b.size());float y0=b[a],y3=b[k],c0=y1,c1=.5f*(y2-y0),c2=y0-2.5f*y1+2*y2-.5f*y3,c3=.5f*(y3-y0)+1.5f*(y1-y2);return safe(((c3*mu+c2)*mu+c1)*mu+c0);}
 void write(float x){b[pos]=safe(x);if(++pos>=int(b.size()))pos=0;valid=std::min(valid+1,int(b.size()));}
};
struct Biquad{
 float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
 void reset(){z1=z2=0;}
 float tick(float x){float y=b0*x+z1;z1=safe(b1*x-a1*y+z2);z2=safe(b2*x-a2*y);return safe(y);}
 void coeff(float sr,float f,float gain,float q,int type){float A=std::pow(10.f,gain/40),w=2*pi*clip(f,20,sr*.45f)/sr,c=std::cos(w),s=std::sin(w),alpha=s/(2*q),r=2*std::sqrt(A)*alpha,den;
  if(type==0){den=1+alpha/A;b0=(1+alpha*A)/den;b1=(-2*c)/den;b2=(1-alpha*A)/den;a1=b1;a2=(1-alpha/A)/den;}
  else if(type==1){den=(A+1)+(A-1)*c+r;b0=A*((A+1)-(A-1)*c+r)/den;b1=2*A*((A-1)-(A+1)*c)/den;b2=A*((A+1)-(A-1)*c-r)/den;a1=-2*((A-1)+(A+1)*c)/den;a2=((A+1)+(A-1)*c-r)/den;}
  else{den=(A+1)-(A-1)*c+r;b0=A*((A+1)+(A-1)*c+r)/den;b1=-2*A*((A-1)+(A+1)*c)/den;b2=A*((A+1)+(A-1)*c-r)/den;a1=2*((A-1)-(A+1)*c)/den;a2=((A+1)-(A-1)*c-r)/den;}
 }
};
struct DSP {
 float sr=48000,smoothingCoeff=.0014f;int type=Empty,osFactor=4;float phase=0,shiftPhase=0,holdPhase=0,env=0,gr=1;float enable=1,trimIn=1,trimOut=1,detail=0,detectorRMS=0,tremState[2]{},keyLP[2]{};std::array<float,6> p{};
 FixedDelay<Stereo,SlotLatency> dryAlign,wetAlign;FixedDelay<float,12> osPad2[2];FixedDelay<float,SlotLatency> osPad1[2];OS4 oversample[2];ValveCircuit valve[2];MagneticCore tapeCore[2];
 Delay dl,dr,preL,preR;std::array<Delay,8> tank;std::array<Delay,4> diffuser;
 float lp[2]{},hp[2]{},prev[2]{},prev2[2]{},osLP[2]{},fb[2]{},sv1[2]{},sv2[2]{},held[2]{},ap[2][6]{},damp[8]{};
 Biquad eq[2][3];uint32_t rng=0x9e3779b9;int count=0;
 void prepare(float fs){sr=fs;smoothingCoeff=1-std::exp(-1/(sr*.015f));osFactor=sr<=50000?4:sr<=100000?2:1;dl.allocate(int(sr*12)+8);dr.allocate(int(sr*12)+8);preL.allocate(int(sr*.18f)+8);preR.allocate(int(sr*.18f)+8);for(auto&d:tank)d.allocate(int(sr*.12f)+8);for(auto&d:diffuser)d.allocate(int(sr*.032f)+8);reset(Empty);}
 void reset(int t){type=t;phase=shiftPhase=holdPhase=env=0;gr=enable=trimIn=trimOut=1;detail=detailDefaults[t];detectorRMS=0;count=0;dryAlign.reset();wetAlign.reset();for(int k=0;k<2;k++){oversample[k].reset();osPad2[k].reset();osPad1[k].reset();valve[k].reset();tapeCore[k].reset();tremState[k]=keyLP[k]=0;}for(auto*d:{&dl,&dr,&preL,&preR})d->reset();for(auto&d:tank)d.reset();for(auto&d:diffuser)d.reset();
  for(auto* ar:{lp,hp,prev,prev2,osLP,fb,sv1,sv2,held,damp})std::fill(ar,ar+(ar==damp?8:2),0.f);
  for(auto&row:ap)for(auto&z:row)z=0;for(auto&row:eq)for(auto&z:row)z.reset();for(int k=0;k<6;k++)p[k]=units[t].def[k];}
 float noise(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng&0xffff)/32767.5f-1;}
 float low(float x,float &z,float f){z+= (1-std::exp(-2*pi*std::min(f,sr*.45f)/sr))*(x-z);return z;}
 float sine(float x){return std::sin(2*pi*x);}
 float lfo(float ph,float shape){float s=sine(ph),tr=1-4*std::abs(ph-std::floor(ph+.5f));return shape<.5f?mix(s,tr,shape*2):mix(tr,std::tanh(5*s),shape*2-1);}
 void advance(float f){phase+=f/sr;phase-=std::floor(phase);}
 float allpass(Delay&d,float x,float samples,float g){float v=d.read(samples),y=v-g*x;d.write(x+g*y);return y;}
 float shifter(Delay&d,float window,float base,float ph){float p2=ph+.5f;p2-=std::floor(p2);float w=.5f-.5f*std::cos(2*pi*ph);return d.read(base+window*ph)*w+d.read(base+window*p2)*(1-w);}
 Stereo tick(Stereo raw,const float*target,bool active,float bpm,bool sync,float inTrim,float outTrim,float character,Stereo key,bool external){
  Stereo dry=dryAlign.tick(raw);if(type==Empty)return dry;
  Stereo x=raw*trimIn;
  const float smoothing=smoothingCoeff;for(int k=0;k<6;k++)p[k]+=(target[k]-p[k])*smoothing;
  enable+=(float(active)-enable)*smoothing;trimIn+=(inTrim-trimIn)*smoothing;trimOut+=(outTrim-trimOut)*smoothing;detail+=(character-detail)*smoothing;Stereo y=x;float a=p[0],b=p[1],c=p[2],d=p[3],e=p[4];
  float L=x.l,R=x.r;
  switch(type){
  case Tape:{
    float time=clip(delayMS(a,bpm,sync)*.001f*sr,2,sr*11.8f);advance(.17f+c*.9f);float wow=sr*(.00015f+c*.003f)*(sine(phase)+.19f*sine(phase*7)+detail*.035f*sine(phase*19.37f));
    float rL=dl.read(time+wow),rR=dr.read(time*1.013f-wow);
    float cut=expmap(d,900,15000),reg=b*.92f;
    float il=tapeCore[0].tick(L+reg*(rL*.86f+rR*.14f),e,detail,sr),ir=tapeCore[1].tick(R+reg*(rR*.86f+rL*.14f),e,detail,sr);
    dl.write(low(il,lp[0],cut));dr.write(low(ir,lp[1],cut));y={rL,rR};break;}
  case Plate:{
    const float lengths[]={.0297f,.0371f,.0411f,.0437f,.0533f,.0613f,.0719f,.0833f};
    float pre=b*.16f*sr;float pl=pre<1?L:preL.read(pre),pr=pre<1?R:preR.read(pre);preL.write(L);preR.write(R);
    float in=.5f*(pl+pr),g=.18f+d*.58f;in=allpass(diffuser[0],in,sr*.0047f,g);in=allpass(diffuser[1],in,sr*.0099f,g);in=allpass(diffuser[2],in,sr*.0133f,g);in=allpass(diffuser[3],in,sr*.0177f,g);
    float q[8],sum=0,tl=0,tr=0,t60=expmap(a,.25f,12),cut=expmap(1-c,1400,16000);advance(.31f);
    for(int i=0;i<8;i++){q[i]=low(tank[i].read(lengths[i]*sr+sr*(.00004f+.00050f*detail)*sine(phase+i*.13f)),damp[i],cut);sum+=q[i];tl+=q[i]*(i%2?1:-1);tr+=q[i]*(i%4<2?1:-1);}
    for(int i=0;i<8;i++){float reg=std::pow(10.f,-3*lengths[i]/t60);tank[i].write(in*.26f+(i%2?pl-pr:pr-pl)*.05f+reg*(q[i]-.25f*sum));}
    float mid=(tl+tr)*.5f,side=(tl-tr)*.5f*e;y={(mid+side)*.56f,(mid-side)*.56f};break;}
  case Valve:{
    float bias=bipolar(b,.35f),cut=expmap(c,700,18000),lo=expmap(d,15,400);float xy[2]={L,R},z[2]{};ValveCoefficients q(a,bias,detail,sr*osFactor);
    for(int k=0;k<2;k++){float h=xy[k]-low(xy[k],hp[k],lo);auto shape=[&](float v){return valve[k].tick(v,q);};
      float out=osFactor==4?oversample[k].tick(h,shape):osFactor==2?osPad2[k].tick(oversample[k].tick2(h,shape)):osPad1[k].tick(shape(h));
      float toneOut=low(out,lp[k],cut);z[k]=(toneOut-low(toneOut,fb[k],10))*db(bipolar(e,18));}
    y={z[0],z[1]};break;}
  case FET:{
    float scFreq=expmap(detail,20,300);float kl=external?key.l:L,kr=external?key.r:R;
    kl-=low(kl,keyLP[0],scFreq);kr-=low(kr,keyLP[1],scFreq);
    float peak=std::max(std::abs(kl),std::abs(kr)),attack=expmap(c,.1f,50)*.001f,release=expmap(d,20,1200)*.001f;
    detectorRMS+=(.5f*(kl*kl+kr*kr)-detectorRMS)*(1-std::exp(-1/(sr*.018f)));
    float detected=.83f*peak+.17f*std::sqrt(std::max(detectorRMS,0.f));
    float rel=release*(1+std::min(2.f,(1-gr)*2.f));env+=(1-std::exp(-1/(sr*(detected>env?attack:rel))))*(detected-env);
    float level=20*std::log10(std::max(env,1e-7f)),threshold=-48+a*48,ratio=expmap(b,1.5f,20),over=level-threshold;
    float knee=6,reduction=over>knee*.5f?over:over< -knee*.5f?0:(over+knee*.5f)*(over+knee*.5f)/(2*knee);
    float want=db(-reduction*(1-1/ratio));gr+=(1-std::exp(-1/(sr*.0015f)))*(want-gr);float makeup=db(e*18);
    y={L*gr*makeup,R*gr*makeup};break;}
  case EQ:{
    if((count++&15)==0)for(int k=0;k<2;k++){eq[k][0].coeff(sr,120,bipolar(a,15),.707f,1);eq[k][1].coeff(sr,expmap(c,150,6000),bipolar(b,15),expmap(e,.3f,5),0);eq[k][2].coeff(sr,7000,bipolar(d,15),.707f,2);}
    y={eq[0][2].tick(eq[0][1].tick(eq[0][0].tick(L))),eq[1][2].tick(eq[1][1].tick(eq[1][0].tick(R)))};if(detail>.0001f){y.l=mix(y.l,tapeCore[0].tick(y.l,detail*.25f,detail*.3f,sr),detail*.4f);y.r=mix(y.r,tapeCore[1].tick(y.r,detail*.25f,detail*.3f,sr),detail*.4f);}break;}
  case Filter:{
    advance(hzRate(c,bpm,sync));float cutoff=clip(expmap(a,35,16000)*std::pow(2.f,3*d*sine(phase)),30,sr*.43f),g=std::tan(pi*cutoff/sr),r=1/(.55f+b*11),den=1/(1+g*(g+r));
    float ins[2]={L,R},out[2];for(int k=0;k<2;k++){float v3=mix(ins[k],soft(ins[k]*(1+detail*3)),detail)-sv2[k],v1=den*(sv1[k]+g*v3),v2=sv2[k]+g*v1;sv1[k]=safe(2*v1-sv1[k]);sv2[k]=safe(2*v2-sv2[k]);float high=ins[k]-r*v1-v2;out[k]=e<.25f?v2:e<.5f?v1:e<.75f?high:high+v2;}y={out[0],out[1]};break;}
  case Chorus:{
    advance(hzRate(a,bpm,sync));float time=(8+22*c)*.001f*sr,depth=b*.007f*sr,cut=expmap(d,2000,16000)*(1-.45f*detail);
    float rL=dl.read(time+depth*sine(phase)),rR=dr.read(time+depth*sine(phase+e*.5f));
    // BBD-inspired charge transfer compression and signal bandwidth loss.
    dl.write(low(mix(L,soft(L*1.8f)/1.8f,detail),lp[0],cut));dr.write(low(mix(R,soft(R*1.8f)/1.8f,detail),lp[1],cut));y={rL,rR};break;}
  case Flange:{
    advance(hzRate(a,bpm,sync));float base=(.7f+5*c)*.001f*sr,depth=(.1f+4*b)*.001f*sr,reg=bipolar(d,.85f);
    float rL=dl.read(base+depth*(.5f+.5f*sine(phase))),rR=dr.read(base+depth*(.5f+.5f*sine(phase+.25f)));
    dl.write(low(mix(L+reg*rL,soft(L+reg*rL),detail),lp[0],expmap(e,1600,16000)));dr.write(low(mix(R+reg*rR,soft(R+reg*rR),detail),lp[1],expmap(e,1600,16000)));y={rL,rR};break;}
  case Phaser:{
    advance(hzRate(a,bpm,sync));float in[2]={L,R},out[2];for(int k=0;k<2;k++){float center=clip(expmap(c,120,5500)*std::pow(2.f,2*b*sine(phase+k*e*.5f)),50,sr*.4f),g=std::tan(pi*center/sr),coef=(1-g)/(1+g),v=in[k]+bipolar(d,.72f)*fb[k];
      for(int stage=0;stage<2+2*int(detail*2.999f);stage++){float o=ap[k][stage]-coef*v;ap[k][stage]=v+coef*o;v=o;}fb[k]=safe(v);out[k]=v;}y={out[0],out[1]};break;}
  case Tremolo:{
    advance(hzRate(a,bpm,sync));float l=.5f+.5f*lfo(phase+(d-.5f)*.35f,c),r=.5f+.5f*lfo(phase+(d-.5f)*.35f+e*.5f,c);
    float q=1-std::exp(-1/(sr*(.0002f+detail*.018f)));tremState[0]+=(l-tremState[0])*q;tremState[1]+=(r-tremState[1])*q;y={L*(1-b*tremState[0]),R*(1-b*tremState[1])};break;}
  case Double:{
    float window=sr*.04f,base=sr*(.010f+.04f*b),ratio=std::pow(2.f,(a*20)/1200),speed=(ratio-1)/window;advance(.21f);shiftPhase+=speed*(1+detail*.30f*sine(phase));shiftPhase-=std::floor(shiftPhase);
    float mono=(L+R)*.5f,il=mix(L,mono,c),ir=mix(R,mono,c);float cut=expmap(d,1800,16000);dl.write(low(il,lp[0],cut));dr.write(low(ir,lp[1],cut));
    float f=expmap(e,70,1200);float yl=shifter(dl,window,base,1-shiftPhase),yr=shifter(dr,window,base,shiftPhase);y={yl-low(yl,hp[0],f),yr-low(yr,hp[1],f)};break;}
  case LoFi:{
    float bits=4+std::round(a*12),steps=std::pow(2.f,bits-1),rate=std::min(sr,expmap(b,500,48000));holdPhase+=clip(rate/sr*(1+detail*.1f*noise()),0,1);
    if(holdPhase>=1){holdPhase-=1;float ins[2]={L,R};for(int k=0;k<2;k++)held[k]=std::round((soft(ins[k]*(1+9*e))+(noise()+noise())*c/steps)*steps)/steps;}
    float cut=expmap(d,600,18000);y={low(held[0],lp[0],cut),low(held[1],lp[1],cut)};break;}
  case Pan:{
    advance(hzRate(a,bpm,sync));float z=clip(b*lfo(phase+d*.5f,c)+bipolar(e,1),-1,1);float mid=(L+R)*.5f,side=(L-R)*.5f;float gl=std::sqrt(1-z),gg=std::sqrt(1+z);y={(mid+side*(.5f+detail))*gl,(mid-side*(.5f+detail))*gg};break;}
  case Grain:{
    float base=clip(delayMS(a,bpm,sync)*.001f*sr,1,sr*11.5f),window=sr*(.025f+.175f*c)*(1+detail*.3f),ratio=std::pow(2.f,std::round(bipolar(b,12))/12);shiftPhase+=(1-ratio)/window;shiftPhase-=std::floor(shiftPhase);
    float rL=shifter(dl,window,base,shiftPhase),rR=shifter(dr,window,base,shiftPhase);
    float cut=expmap(e,1500,16000);dl.write(low(L+soft(rR)*d*.87f,lp[0],cut));dr.write(low(R+soft(rL)*d*.87f,lp[1],cut));y={rL,rR};break;}
  default:break;
  }
  Stereo delayed=type==Valve?y:wetAlign.tick(y);Stereo alignedInput=dry*trimIn;
  Stereo processed{mix(alignedInput.l,delayed.l,p[5])*trimOut,mix(alignedInput.r,delayed.r,p[5])*trimOut};
  return {safe(mix(dry.l,processed.l,enable)),safe(mix(dry.r,processed.r,enable))};
 }
};
#include "FactoryPresets.h"
struct Engine{
 ParamStore params;std::array<DSP,Slots> dsp;float sr=48000;Stereo feedback{};std::array<std::atomic<float>,4> meters{};std::array<std::atomic<float>,Slots> moduleMeter{},moduleAux{};std::atomic<float> actualBpm{120},displayRate{48000};float inGain=1,outGain=1,wet=1,recycle=0,bypass=0,balance=.5f;std::atomic<int> preset{1};
 FixedDelay<Stereo,RackLatency> rawAlign,trimAlign;FixedDelay<Stereo,RackLatency/2> branchPad;History<Stereo,RackLatency> keyHistory;int lastRoute=Serial;
 Engine(){prepare(48000);applyPreset(1);}
 void prepare(float rate){sr=clip(rate,8000,192000);if(sr<8000)sr=48000;displayRate.store(sr,std::memory_order_relaxed);for(auto&d:dsp)d.prepare(sr);reset();}
 void reset(){feedback={};rawAlign.reset();trimAlign.reset();branchPad.reset();keyHistory.reset();for(auto&d:dsp)d.reset(Empty);inGain=db(gainDB(params.get(Input)));outGain=db(gainDB(params.get(Output)));wet=params.get(MasterMix);recycle=params.get(Recycle)*.88f;bypass=params.get(Bypass);balance=params.get(Balance);lastRoute=routeMode(params.get(Route));}
 void applyPreset(int i){i=std::clamp(i,0,Presets-1);preset.store(i);for(int s=0;s<Slots;s++){params.load(s,Empty);}params.set(Input,.5f);params.set(Output,.5f);params.set(MasterMix,1);params.set(Recycle,0);params.set(Sync,0);params.set(Route,0);params.set(Balance,.5f);params.set(ExternalKey,0);
  if(i>=12){
   const auto&r=recipes[(i-12)/4];int variation=(i-12)%4;bool master=std::strcmp(presetGroups[i],"Mastering")==0;
   params.set(Route,float(r.route)*.5f);params.set(Sync,r.sync?1.f:0.f);params.set(MasterMix,r.mix);params.set(Balance,r.balance);
   for(int s=0;s<Slots;s++){int t=r.slots[s].type;if(!t)continue;params.load(s,t);float v[6];for(int k=0;k<6;k++)v[k]=r.slots[s].v[k]<0?units[t].def[k]:r.slots[s].v[k];
    // Variants are deliberate effect-dependent mix/drive/decay choices, not random presets.
    float intensity=variation==0?.72f:variation==1?1.f:variation==2?(master?1.13f:1.23f):1.04f;
    float color=variation==3?(master?.10f:.20f):0;
    if(t==EQ){for(int q:{0,1,3})v[q]=.5f+(v[q]-.5f)*intensity;v[2]=clip(v[2]+color*.18f);v[4]=clip(v[4]+color*.25f);}
    else if(t==FET){v[0]=clip(v[0]+(1-intensity)*.14f);v[1]=clip(v[1]*intensity);v[4]=clip(v[4]*intensity*.93f);}
    else if(t==Valve){v[0]=clip(v[0]*intensity+color*.10f);v[1]=clip(v[1]+color*.3f);v[4]=clip(v[4]-(intensity-1)*.08f);}
    else if(t==Tape){v[1]=clip(v[1]*intensity);v[2]=clip(v[2]+color*.55f);v[3]=clip(v[3]-color*.23f);}
    else if(t==Plate){v[0]=clip(v[0]+(intensity-1)*.16f+color*.18f);v[2]=clip(v[2]+color*.33f);v[4]=clip(v[4]+color*.12f);}
    else if(t==Grain){v[3]=clip(v[3]*intensity);v[2]=clip(v[2]+color*.55f);}
    else if(t==LoFi){v[0]=clip(v[0]+(1-intensity)*.35f-color*.25f);v[1]=clip(v[1]+(1-intensity)*.2f);}
    else{v[1]=clip(v[1]*intensity);v[0]=clip(v[0]+color*.18f);}
    v[5]=clip(v[5]*intensity);for(int k=0;k<6;k++)params.set(knobParam(s,k),clip(v[k]));
    params.set(detailParam(s),clip(detailDefaults[t]+color*.9f));if(t==FET&&(std::strcmp(presetGroups[i],"Drums")==0||std::strcmp(presetGroups[i],"Bass")==0))params.set(detailParam(s),.34f);
   }return;
  }
  constexpr int chains[12][4]={{0,0,0,0},{Valve,EQ,FET,0},{FET,EQ,Tape,Plate},{Chorus,Phaser,Plate,0},{Filter,Tape,Valve,0},{FET,Valve,EQ,0},{Double,Chorus,Plate,0},{Grain,Plate,Pan,Tape},{LoFi,Filter,Flange,Tremolo},{Valve,FET,EQ,0},{Filter,Phaser,Pan,0},{Tape,Plate,Chorus,0}};
  for(int s=0;s<4;s++)if(chains[i][s])params.load(s,chains[i][s]);if(i==1){params.set(Output,.46f);params.set(knobParam(0,0),.13f);params.set(knobParam(0,5),.35f);params.set(knobParam(2,0),.75f);}if(i==4){params.set(knobParam(1,1),.65f);params.set(Sync,1);}if(i==9)params.set(MasterMix,.45f);
 }
 void move(int a,int b){if(a<0||b<0||a>=Slots||b>=Slots)return;for(int k=0;k<ExtraStride;k++){float v=params.get(trimInParam(a)+k);params.set(trimInParam(a)+k,params.get(trimInParam(b)+k));params.set(trimInParam(b)+k,v);}float x[Stride],y[Stride];for(int i=0;i<Stride;i++){x[i]=params.get(typeParam(a)+i);y[i]=params.get(typeParam(b)+i);}for(int i=Stride-1;i>=0;i--){params.set(typeParam(a)+i,y[i]);params.set(typeParam(b)+i,x[i]);}}
 void render(float**ins,float**outs,int n,float hostTempo=0,bool sidePins=false){
  if(!outs||!outs[0]||!outs[1]||n<=0)return;
  bool sync=params.get(Sync)>.5f;float bpm=sync&&hostTempo>=40&&hostTempo<=300?hostTempo:40+200*params.get(Tempo);actualBpm.store(bpm,std::memory_order_relaxed);
  int route=routeMode(params.get(Route));bool external=sidePins&&params.get(ExternalKey)>.5f;
  if(route!=lastRoute){branchPad.reset();feedback={};lastRoute=route;}
  float t[Slots][6],inTrim[Slots],outTrim[Slots],character[Slots];bool active[Slots];for(int s=0;s<Slots;s++){int k=kind(params.get(typeParam(s)));if(dsp[s].type!=k)dsp[s].reset(k);active[s]=params.get(onParam(s))>.5f;for(int j=0;j<6;j++)t[s][j]=params.get(knobParam(s,j));inTrim[s]=db(bipolar(params.get(trimInParam(s)),18));outTrim[s]=db(bipolar(params.get(trimOutParam(s)),18));character[s]=params.get(detailParam(s));}
  float iTarget=db(gainDB(params.get(Input))),oTarget=db(gainDB(params.get(Output))),wTarget=params.get(MasterMix),rTarget=params.get(Recycle)*.88f,bTarget=params.get(Bypass),balTarget=params.get(Balance),smooth=1-std::exp(-1/(sr*.012f));float peaks[4]{},mp[Slots]{};
  auto bank=[&](Stereo x,int first,int end){for(int s=first;s<end;s++){Stereo key=keyHistory.tap((route==Serial?s:s%4)*SlotLatency);x=dsp[s].tick(x,t[s],active[s],bpm,sync,inTrim[s],outTrim[s],character[s],key,external);mp[s]=std::max(mp[s],std::max(std::abs(x.l),std::abs(x.r)));}return x;};
  for(int j=0;j<n;j++){
   Stereo dry{ins&&ins[0]?safe(ins[0][j]):0,ins&&ins[1]?safe(ins[1][j]):0};Stereo key{external&&ins&&ins[2]?safe(ins[2][j]):0,external&&ins&&ins[3]?safe(ins[3][j]):0};keyHistory.put(key);
   inGain+=(iTarget-inGain)*smooth;outGain+=(oTarget-outGain)*smooth;wet+=(wTarget-wet)*smooth;recycle+=(rTarget-recycle)*smooth;bypass+=(bTarget-bypass)*smooth;balance+=(balTarget-balance)*smooth;
   Stereo trimmed=dry*inGain,alignedDry=rawAlign.tick(dry),alignedTrim=trimAlign.tick(trimmed);Stereo x=trimmed+feedback*recycle;peaks[0]=std::max(peaks[0],std::abs(trimmed.l));peaks[1]=std::max(peaks[1],std::abs(trimmed.r));
   if(route==Serial)x=bank(x,0,8);
   else if(route==Parallel){Stereo A=bank(x,0,4),B=bank(x,4,8);x=branchPad.tick(A*(1-balance)+B*balance);}
   else{float m=.5f*(x.l+x.r),s=.5f*(x.l-x.r);Stereo M=bank({m,m},0,4),S=bank({s,s},4,8);float mm=.5f*(M.l+M.r)*std::sqrt(2*(1-balance)),ss=.5f*(S.l+S.r)*std::sqrt(2*balance);x=branchPad.tick({mm+ss,mm-ss});}
   feedback={soft(x.l)*.94f,soft(x.r)*.94f};Stereo o{mix(alignedTrim.l,x.l,wet)*outGain,mix(alignedTrim.r,x.r,wet)*outGain};o={safe(mix(o.l,alignedDry.l,bypass)),safe(mix(o.r,alignedDry.r,bypass))};
   outs[0][j]=o.l;outs[1][j]=o.r;peaks[2]=std::max(peaks[2],std::abs(o.l));peaks[3]=std::max(peaks[3],std::abs(o.r));
  }
  float decay=std::exp(-float(n)/(sr*.28f));for(int j=0;j<4;j++)meters[j].store(std::max(peaks[j],meters[j].load(std::memory_order_relaxed)*decay),std::memory_order_relaxed);for(int s=0;s<Slots;s++){moduleMeter[s].store(std::max(mp[s],moduleMeter[s].load(std::memory_order_relaxed)*decay),std::memory_order_relaxed);moduleAux[s].store(dsp[s].type==FET?-20*std::log10(std::max(dsp[s].gr,1e-7f)):dsp[s].phase,std::memory_order_relaxed);}
 }
};
}
