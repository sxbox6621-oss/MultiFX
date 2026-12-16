#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace ajav {
// Two cascaded 2x linear-phase 49-tap Blackman-windowed half-band stages.
// The even branch is exactly a delayed sample, the odd branch is FIR. No
// allocations or coefficient changes in the audio callback. Round trip = 36
// base-rate samples (12+6+6+12), aligned with the rack's dry and bypass paths.
constexpr int SlotLatency=36, RackLatency=8*SlotLatency;
struct Halfband49 {
 static constexpr int N=49,M=24;
 std::array<float,N> h{};
 std::array<float,50> upHist{};
 std::array<float,2*N> downHist{};
 int upPos=0,downPos=0;
 Halfband49(){constexpr double p=3.14159265358979323846;double sum=0;for(int i=0;i<N;i++){int d=i-M;if(!d)h[i]=.5f;else if(d%2){double w=.42+.5*std::cos(p*d/M)+.08*std::cos(2*p*d/M);h[i]=float(std::sin(p*.5*d)/(p*d)*w);sum+=h[i];}}for(int i=1;i<N;i+=2)h[i]*=float(.5/sum);}
 void reset(){upHist.fill(0);downHist.fill(0);upPos=downPos=0;}
 float uh(int n)const{return upHist[upPos+25-n];}
 void up(float x,float& a,float&b){upHist[upPos]=upHist[upPos+25]=x;a=uh(12);float v=0;for(int i=0;i<12;i++)v+=h[2*i+1]*(uh(i)+uh(23-i));b=2*v;if(++upPos==25)upPos=0;}
 void put(float x){downHist[downPos]=downHist[downPos+N]=x;if(++downPos==N)downPos=0;}
 float dh(int n)const{return downHist[downPos+N-1-n];}
 float down(float a,float b){put(a);float v=.5f*dh(M);for(int i=1;i<M;i+=2)v+=h[i]*(dh(i)+dh(N-1-i));put(b);return v;}
};
struct OS4 {
 Halfband49 a,b;
 void reset(){a.reset();b.reset();}
 template<class F> float tick2(float x,F shape){float p,q;a.up(x,p,q);float p1=shape(p),q1=shape(q);return a.down(p1,q1);}
 template<class F> float tick(float x,F shape){float p,q,r,s,t,u;a.up(x,p,q);b.up(p,r,s);float r1=shape(r),s1=shape(s);float y=b.down(r1,s1);b.up(q,t,u);float t1=shape(t),u1=shape(u);float z=b.down(t1,u1);return a.down(y,z);}
};
template<class T,int N> struct FixedDelay {
 std::array<T,N> b{};int pos=0;
 T tick(T x){T o=b[pos];b[pos]=x;if(++pos==N)pos=0;return o;}
 void reset(){b.fill(T{});pos=0;}
};
template<class T,int N> struct History {
 std::array<T,N+1> b{};int pos=0;
 void put(T x){b[pos]=x;if(++pos>N)pos=0;}
 T tap(int n)const{int i=pos-1-n;if(i<0)i+=N+1;return b[i];}
 void reset(){b.fill(T{});pos=0;}
};
// Approximate soft magnetization with a bounded moving minor-loop memory.
// This is a phenomenological model, not fitted to a specific transformer or tape.
struct MagneticCore {
 float magnet=0,previous=0;
 void reset(){magnet=previous=0;}
 float tick(float x,float drive,float memory,float rate){
  float field=x*(1+drive*3);float change=field-previous;previous=field;
  float target=std::tanh(field+memory*.42f*magnet);
  float alpha=1-std::exp(-1.f/(rate*(.00008f+memory*.00052f)));
  magnet+=std::clamp(alpha+std::abs(change)*.12f,.001f,.8f)*(target-magnet);
  return (target*(1-memory*.18f)+magnet*memory*.18f)/(1+drive*1.4f);
 }
};
struct ValveCoefficients {
 float driveGain,bias,character,base,cathode,attack,release,plate,magAlpha,magDrive,magMemory,magNorm;
 ValveCoefficients(float drive,float b,float c,float fs):driveGain(std::pow(10.f,drive*1.5f)),bias(b),character(c),base(std::tanh(.23f+c*.12f+b)),cathode(1-std::exp(-1/(fs*.025f))),attack(1-std::exp(-1/(fs*.008f))),release(1-std::exp(-1/(fs*.16f))),plate(1-std::exp(-2*3.14159265f*std::min(28000.f,fs*.43f)/fs)),magDrive(.13f+c*.17f),magMemory(c*.55f){
  magAlpha=1-std::exp(-1.f/(fs*(.00008f+magMemory*.00052f)));magNorm=1/(1+magDrive*1.4f);
 }
};
struct ValveCircuit {
 MagneticCore transformer;
 float cathode=0,plate=0,charge=0;
 void reset(){transformer.reset();cathode=plate=charge=0;}
 float tick(float x,const ValveCoefficients&q){
  // Behavioral triode: asymmetrical grid conduction, cathode self-bias,
  // supply sag, soft plate limiting, transformer magnetization.
  float tri=x*q.driveGain+q.bias-cathode*.15f-q.character*charge*.10f;
  float grid=tri>0?tri/(1+tri*.15f):tri;
  float a=std::tanh(grid+.23f+q.character*.12f)-q.base;
  float absA=std::abs(a);cathode+=(absA*(.3f+.4f*q.character)-cathode)*q.cathode;
  charge+=(absA-charge)*(absA>charge?q.attack:q.release);
  float sag=1/(1+.22f*q.character*charge);plate+=(a*sag-plate)*q.plate;
  float field=plate*(1+q.magDrive*3),change=field-transformer.previous;transformer.previous=field;
  float target=std::tanh(field+q.magMemory*.42f*transformer.magnet);
  transformer.magnet+=std::clamp(q.magAlpha+std::abs(change)*.12f,.001f,.8f)*(target-transformer.magnet);
  return (target*(1-q.magMemory*.18f)+transformer.magnet*q.magMemory*.18f)*q.magNorm;
 }
};
}
