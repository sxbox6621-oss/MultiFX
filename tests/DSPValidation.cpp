#include "../src/Engine.h"
#include <iostream>
#include <complex>
#include <chrono>
#include <set>
#include <cstdlib>
#include <iomanip>
using namespace ajav;
void require(bool b,const char*s){if(!b){std::cerr<<"FAIL: "<<s<<"\n";std::exit(1);}}
double dB(double x){return 20*std::log10(std::max(x,1e-12));}
double amplitude(const std::vector<float>&x,int hz,int rate){std::complex<double> z{};for(size_t n=0;n<x.size();n++){double p=2.*pi*hz*double(n)/rate;z+=double(x[n])*std::complex<double>(std::cos(p),-std::sin(p));}return 2*std::abs(z)/x.size();}
int main(){
 constexpr int sr=48000,N=48000;
 OS4 os;float peak=0;int at=0;double sum=0;
 for(int i=0;i<180;i++){float y=os.tick(i==0?1.f:0.f,[](float x){return x;});sum+=y;if(std::abs(y)>peak){peak=std::abs(y);at=i;}}
 require(at==SlotLatency&&std::abs(sum-1)<.001,"oversampling impulse alignment and DC normalization");
 std::cout<<"4x oversampling identity impulse: "<<at<<" samples, DC gain "<<sum<<"\n";
 os.reset();std::vector<float> reference,oversampled;
 for(int i=0;i<N+200;i++){float x=.9f*std::sin(2*pi*11000*i/sr);float a=std::tanh(x*5),b=os.tick(x,[](float u){return std::tanh(u*5);});if(i>=200){reference.push_back(a);oversampled.push_back(b);}}
 double alias0=amplitude(reference,15000,sr),alias4=amplitude(oversampled,15000,sr),improvement=dB(alias0/alias4);
 std::cout<<"11 kHz nonlinear test: 15 kHz folded third-harmonic reduction "<<improvement<<" dB\n";require(improvement>20,"anti-alias improvement");
 Engine en;float l[256],r[256],ol[256],orr[256];float*in[]={l,r},*out[]={ol,orr};
 auto tone=[&](int hz){en.reset();double ss=0;int total=0;for(int n=0;n<sr*2;n+=256){for(int j=0;j<256;j++)l[j]=r[j]=.08f*std::sin(2*pi*hz*(n+j)/sr);en.render(in,out,256);if(n>=sr){for(int j=0;j<256;j++)ss+=ol[j]*ol[j];total+=256;}}return std::sqrt(ss/total);};
 en.applyPreset(0);auto base=tone(1000);en.params.load(0,EQ);en.params.set(knobParam(0,1),.7f);en.params.set(knobParam(0,2),std::log(1000.f/150)/std::log(6000.f/150));en.params.set(detailParam(0),0);double eq=dB(tone(1000)/base);std::cout<<"EQ commanded +6 dB at 1kHz, measured "<<eq<<" dB\n";require(std::abs(eq-6)<.25,"EQ center gain accuracy");
 en.applyPreset(0);en.params.load(0,Filter);en.params.set(knobParam(0,0),std::log(1000.f/35)/std::log(16000.f/35));en.params.set(knobParam(0,1),0);en.params.set(knobParam(0,3),0);en.params.set(detailParam(0),0);
 double low=tone(180),high=tone(8000);std::cout<<"Low-pass 8k vs 180Hz rejection "<<dB(low/high)<<" dB\n";require(low/high>20,"lowpass rejection");
 auto tail=[&](float decay){en.applyPreset(0);en.params.load(0,Plate);en.params.set(knobParam(0,0),decay);en.params.set(knobParam(0,5),1);en.reset();double energy=0;for(int n=0;n<sr*3;n+=256){for(int j=0;j<256;j++)l[j]=r[j]=n==0&&j==0?.5f:0;en.render(in,out,256);if(n>=sr)for(float a:ol)energy+=a*a;}return energy;};
 double shortTail=tail(.08f),longTail=tail(.78f);std::cout<<"Long/short late plate energy ratio "<<10*std::log10(longTail/std::max(shortTail,1e-20))<<" dB\n";require(longTail>shortTail*10&&longTail>1e-7,"plate decay control");
 // Each program is rendered with the same dynamic multitone / noise signal.
 // It is an objective bounded-output smoke test, not a subjective listening score.
 std::set<std::string> names;double maxPeak=0;int hottest=0,over=0;auto start=std::chrono::steady_clock::now();
 for(int pr=0;pr<Presets;pr++){require(names.insert(presets[pr]).second,"unique preset name");en.applyPreset(pr);en.reset();float peakPr=0;uint32_t rng=1234;
  for(int n=0;n<36000;n+=256){for(int j=0;j<256;j++){float t=float(n+j)/sr,env=std::exp(-2.0f*(t*4-std::floor(t*4)));rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;float noise=(float(rng&65535)/32768-1)*.025f;float src=env*(.12f*std::sin(2*pi*113*t)+.08f*std::sin(2*pi*931*t)+.04f*std::sin(2*pi*5237*t)+noise);l[j]=src;r[j]=src*.74f+.04f*std::sin(2*pi*173*t);}
    en.render(in,out,256);for(int j=0;j<256;j++){require(std::isfinite(ol[j])&&std::isfinite(orr[j]),"all preset output finite");peakPr=std::max(peakPr,std::max(std::abs(ol[j]),std::abs(orr[j])));}}
   if(peakPr>maxPeak){maxPeak=peakPr;hottest=pr;}if(peakPr>1)++over;require(peakPr<8,"factory gain bounded");
 }
 std::cout<<"Rendered "<<Presets<<" presets, hottest "<<presets[hottest]<<" "<<dB(maxPeak)<<" dBFS, above 0 dBFS "<<over<<", wall "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" s\n";
 // Measured peak is reported even if a high-gain creative program exceeds unity.
 std::cout<<"PASS: FIR delay, alias suppression, measured EQ and filter response, late reverb decay, "<<Presets<<" factory program renders\n";
}
