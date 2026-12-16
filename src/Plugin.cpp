#include "Plugin.h"
#if defined(_M_X64)||defined(__SSE__)
#include <xmmintrin.h>
#endif
using namespace legacy;
namespace ajav{
namespace {
struct PinProperties{char label[64];I32 flags,arrangement;char shortLabel[8],future[48];};
struct TimeInfo{double samplePos,sampleRate,nanoSeconds,ppqPos,tempo,barStartPos,cycleStartPos,cycleEndPos;I32 timeSigNumerator,timeSigDenominator,smpteOffset,smpteFrameRate,samplesToNextClock,flags;};
struct ScopedDenormalMode{
#if defined(_M_X64)||defined(__SSE__)
 unsigned old;ScopedDenormalMode():old(_mm_getcsr()){_mm_setcsr(old|0x8040u);}~ScopedDenormalMode(){_mm_setcsr(old);}
#else
 ScopedDenormalMode()=default;
#endif
};
Plugin& self(Effect*e){return *static_cast<Plugin*>(e->object);}
void str(void*p,const char*s,size_t n){if(p&&n){std::strncpy(static_cast<char*>(p),s,n-1);static_cast<char*>(p)[n-1]=0;}}
void BASS_CALL set(Effect*e,I32 i,float v){self(e).engine.params.set(i,v);}
float BASS_CALL get(Effect*e,I32 i){return self(e).engine.params.get(i);}
void BASS_CALL process(Effect*e,float**in,float**out,I32 n){ScopedDenormalMode scoped;auto&p=self(e);float bpm=0;if(p.host&&p.engine.params.get(Sync)>.5f){auto*t=reinterpret_cast<TimeInfo*>(p.host(e,7,0,1<<10,nullptr,0));if(t&&(t->flags&(1<<10))&&std::isfinite(t->tempo))bpm=float(t->tempo);}p.engine.render(in,out,n,bpm,true);}
void BASS_CALL accumulating(Effect*e,float**in,float**out,I32 n){ // legacy non-replacing compatibility in bounded stack chunks
 if(!out||!out[0]||!out[1])return;float l[256],r[256];float*tmp[]={l,r};for(int pos=0;pos<n;pos+=256){int count=std::min(256,n-pos);bool key=self(e).engine.params.get(ExternalKey)>.5f;float*src[]={in&&in[0]?in[0]+pos:nullptr,in&&in[1]?in[1]+pos:nullptr,key&&in&&in[2]?in[2]+pos:nullptr,key&&in&&in[3]?in[3]+pos:nullptr};process(e,src,tmp,count);for(int j=0;j<count;j++){out[0][pos+j]+=l[j];out[1][pos+j]+=r[j];}}
}
IP BASS_CALL dispatch(Effect*e,I32 op,I32 i,IP v,void*ptr,float opt){
 auto&p=self(e);char buf[64]{};
 switch(op){
 case Open:return 1;case Close:delete &p;return 1;
 case SetProgram:p.program(int(v));return 1;case GetProgram:return p.engine.preset.load();
 case GetProgramName:str(ptr,presets[p.engine.preset.load()],24);return 1;
 case GetProgramNameIndexed:if(i>=0&&i<Presets){str(ptr,presets[i],24);return 1;}return 0;
 case SetProgramName:return 0;
 case GetParamName:if(i<0||i>=Params)return 0;if(i<Globals){const char*n[]={"Input","Output","Mix","Recycle","Tempo","Sync","Bypass"};str(ptr,n[i],8);}
  else if(i>=LegacyParams){if(i==Route)str(ptr,"Route",8);else if(i==Balance)str(ptr,"Balance",8);else if(i==ExternalKey)str(ptr,"Ext Key",8);else{int s=(i-Extras)/ExtraStride,k=(i-Extras)%ExtraStride;std::snprintf(buf,sizeof(buf),"S%d %s",s+1,k==0?"In":k==1?"Out":"Detail");str(ptr,buf,8);}}
  else{int s=(i-Globals)/Stride,k=(i-Globals)%Stride;if(k==0)std::snprintf(buf,sizeof(buf),"S%d Type",s+1);else if(k==1)std::snprintf(buf,sizeof(buf),"S%d On",s+1);else std::snprintf(buf,sizeof(buf),"S%d P%d",s+1,k-1);str(ptr,buf,8);}return 1;
 case GetParamDisplay:if(i<0||i>=Params)return 0;{float x=p.engine.params.get(i);if(i==Input||i==Output)std::snprintf(buf,sizeof(buf),"%.1fdB",gainDB(x));else if(i==Tempo)std::snprintf(buf,sizeof(buf),"%.0f",40+200*x);else if(i==Sync||i==Bypass)str(buf,x>.5?"On":"Off",64);else if(i<Globals)std::snprintf(buf,sizeof(buf),"%.0f%%",100*x);
  else if(i==Route)str(buf,routeNames[routeMode(x)],64);else if(i==ExternalKey)str(buf,x>.5?"Ext":"Int",64);else if(i==Balance)std::snprintf(buf,sizeof(buf),"%.0f/%.0f",100*(1-x),100*x);else if(i>=Extras){int s=(i-Extras)/ExtraStride,k=(i-Extras)%ExtraStride;if(k==2)detailText(kind(p.engine.params.get(typeParam(s))),x,buf,sizeof(buf));else std::snprintf(buf,sizeof(buf),"%+.1fdB",bipolar(x,18));}
  else{int s=(i-Globals)/Stride,k=(i-Globals)%Stride,t=kind(p.engine.params.get(typeParam(s)));if(k==0)str(buf,units[t].shortName,64);else if(k==1)str(buf,x>.5?"On":"Off",64);else valueText(t,k-2,x,buf,sizeof(buf),p.engine.actualBpm.load(),p.engine.params.get(Sync)>.5f);}str(ptr,buf,8);return 1;}
 case GetParamLabel:str(ptr,"",8);return 1;
 case SetSampleRate:try{p.engine.prepare(opt);return 1;}catch(...){return 0;}
 case SetBlockSize:return 1;case MainsChanged:if(!v)p.engine.reset();return 1;
 case EditGetRect:
#if defined(_WIN32)
  if(ptr){*static_cast<Rect**>(ptr)=&p.rect;return 1;}
#endif
  return 0;
 case EditOpen:
#if defined(_WIN32)
  return openEditor(p,ptr)?1:0;
#else
  return 0;
#endif
 case EditClose:
#if defined(_WIN32)
  closeEditor(p);
#endif
  return 1;
 case EditIdle:
#if defined(_WIN32)
  idleEditor(p);
#endif
  return 1;
 case GetChunk:if(ptr&&p.save()){*static_cast<void**>(ptr)=p.chunk.data();return IP(p.chunk.size());}return 0;
 case SetChunk:return ptr&&v>0&&p.restore(ptr,size_t(v))?1:0;
 case CanBeAutomated:return i>=0&&i<Params&&(i<Globals||i>=LegacyParams||(i-Globals)%Stride!=0);
 case 33:case 34:{int limit=op==33?4:2;if(!ptr||i<0||i>=limit)return 0;auto*pin=static_cast<PinProperties*>(ptr);std::memset(pin,0,sizeof(*pin));const char* names[]={"Main L","Main R","Sidechain L","Sidechain R"};str(pin->label,op==33?names[i]:(i==0?"Output L":"Output R"),64);str(pin->shortLabel,op==33?(i<2?(i==0?"Main L":"Main R"):(i==2?"Key L":"Key R")):(i==0?"Out L":"Out R"),8);pin->flags=1|((i%2==0)?2:0);return 1;}
 case GetPlugCategory:return 1;case GetEffectName:case GetProductString:str(ptr,"AjavMFX",32);return 1;case GetVendorString:str(ptr,"Ajav",64);return 1;
 case GetVendorVersion:return 200;case GetVersion:return 2400;case GetTailSize:return int(p.engine.sr*30);
 case CanDo:if(ptr){const char*s=static_cast<const char*>(ptr);if(!std::strcmp(s,"2in2out")||!std::strcmp(s,"4in2out")||!std::strcmp(s,"receiveVstTimeInfo"))return 1;if(!std::strcmp(s,"sendVstMidiEvent")||!std::strcmp(s,"receiveVstMidiEvent"))return -1;}return 0;
 case 44:p.engine.params.set(Bypass,v?1.f:0.f);return 1; // bypass opcode
 default:return 0;}
}
}
Plugin::Plugin(Dispatch cb):host(cb){
 effect.magic=Magic;effect.dispatcher=dispatch;effect.process=accumulating;effect.setParameter=set;effect.getParameter=get;effect.numPrograms=Presets;effect.numParams=Params;effect.numInputs=4;effect.numOutputs=2;effect.initialDelay=RackLatency;effect.flags=CanReplacing|ProgramChunks;
#if defined(_WIN32)
 effect.flags|=HasEditor;
#endif
 effect.object=this;effect.uniqueID=Id;effect.version=200;effect.processReplacing=process;effect.ioRatio=1;
}
Plugin::~Plugin(){
#if defined(_WIN32)
 closeEditor(*this);
#endif
}
bool Plugin::save(){try{chunk.resize(12+sizeof(float)*Params);uint32_t h[3]={0x4d465841,2,uint32_t(engine.preset.load())};std::memcpy(chunk.data(),h,12);for(int i=0;i<Params;i++){float v=engine.params.get(i);std::memcpy(chunk.data()+12+4*i,&v,4);}return true;}catch(...){return false;}}
bool Plugin::restore(const void*data,size_t bytes){
 if(!data||bytes<12)return false;uint32_t h[3];std::memcpy(h,data,12);if(h[0]!=0x4d465841||h[2]>=Presets)return false;
 const int count=h[1]==1?LegacyParams:h[1]==2?Params:0;if(!count||bytes!=12+sizeof(float)*count||(h[1]==1&&h[2]>=12))return false;
 float a[Params]{};std::memcpy(a,static_cast<const unsigned char*>(data)+12,sizeof(float)*count);for(int i=0;i<count;i++)if(!std::isfinite(a[i])||a[i]<0||a[i]>1)return false;
 if(h[1]==1){a[Route]=0;a[Balance]=.5f;a[ExternalKey]=0;for(int s=0;s<Slots;s++){a[trimInParam(s)]=a[trimOutParam(s)]=.5f;a[detailParam(s)]=detailDefaults[kind(a[typeParam(s)])];}}
 for(int i=0;i<Params;i++)engine.params.set(i,a[i]);engine.preset.store(int(h[2]));return true;
}
}
BASS_EXPORT Effect* BASS_CALL VSTPluginMain(Dispatch cb){if(!cb||cb(nullptr,1,0,0,nullptr,0)==0)return nullptr;try{return &((new ajav::Plugin(cb))->effect);}catch(...){return nullptr;}}
