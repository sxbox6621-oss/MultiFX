#pragma once
#include "Engine.h"
#include "LegacyABI.h"
#include <string>
#include <vector>
namespace ajav{
struct Plugin{
 legacy::Effect effect{};legacy::Dispatch host=nullptr;Engine engine;
 legacy::Rect rect{0,0,860,1280};void*editor=nullptr;std::vector<unsigned char>chunk;
 explicit Plugin(legacy::Dispatch);~Plugin();
 void begin(int p){if(host)host(&effect,43,p,0,nullptr,0);}
 void change(int p,float v){engine.params.set(p,v);if(host)host(&effect,0,p,0,nullptr,engine.params.get(p));}
 void end(int p){if(host)host(&effect,44,p,0,nullptr,0);}
 void uiSet(int p,float v){begin(p);change(p,v);end(p);}
 void load(int s,int k){if(s<0||s>=Slots||k<0||k>=KindCount)return;engine.params.load(s,k);notifySlot(s);}
 void notifySlot(int s){for(int j=0;j<Stride;j++)uiSet(typeParam(s)+j,engine.params.get(typeParam(s)+j));for(int j=0;j<ExtraStride;j++)uiSet(trimInParam(s)+j,engine.params.get(trimInParam(s)+j));}
 void move(int a,int b){engine.move(a,b);notifySlot(a);notifySlot(b);}
 void program(int n){engine.applyPreset(n);if(host)host(&effect,42,0,0,nullptr,0);}
 bool save();bool restore(const void*,size_t);
};
#if defined(_WIN32)
bool openEditor(Plugin&,void*);void closeEditor(Plugin&);void idleEditor(Plugin&);
#endif
}
