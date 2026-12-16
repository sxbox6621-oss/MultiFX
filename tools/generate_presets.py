"""Reproducibly generate factory recipes. Values are normalized; - means effect default.
Eight distinct named recipes in seven categories, four purposeful intensity/character variants.
No random values, no third-party presets.
"""
import pathlib
# type order: time/rate etc follows units in Engine.h. Optional '@' selects bank B (slot 5+).
groups = {
"Vocals": [
("Vocal Polish","Serial",0,.95,.5,"FET .58 .24 .27 .47 .18 .75; EQ .48 .57 .61 .58 .28 1; Valve .12 .47 .72 .10 .49 .22"),
("Slap Studio","Serial",0,.85,.5,"EQ .46 .52 .58 .55 .31 1; Tape .13 .13 .09 .62 .12 .28; Plate .26 .1 .5 .7 .74 .15"),
("Silk Plate","Serial",0,1,.5,"FET .61 .25 .32 .44 .19 .7; Plate .57 .24 .48 .87 .85 .32"),
("Air Double","Serial",0,.9,.5,"EQ .49 .53 .63 .61 .35 1; Double .32 .37 .85 .71 .45 .37; Plate .38 .18 .43 .76 .8 .18"),
("Vocal Duck","Parallel",1,.92,.24,"FET .55 .4 .16 .55 .21 .8; EQ .47 .54 .64 .57 .32 1; @Tape .42 .46 .2 .57 .16 .56; Plate .46 .21 .54 .7 .85 .5"),
("Telephone Line","Serial",0,.85,.5,"Filter .55 .20 .18 0 .34 1; Valve .34 .57 .4 .48 .43 .61; EQ .18 .66 .57 .17 .42 1"),
("Close Room","Serial",0,.95,.5,"FET .69 .17 .48 .35 .10 .58; Plate .13 .07 .64 .66 .57 .22; EQ .51 .49 .51 .54 .35 1"),
("Ghost Vocal","Serial",1,.85,.5,"Grain .46 .72 .58 .24 .56 .43; Tape .52 .42 .17 .49 .14 .31; Plate .72 .35 .57 .9 .9 .43"),
],
"Drums":[
("Drum Glue","Serial",0,1,.5,"FET .61 .20 .44 .45 .12 .68; EQ .56 .50 .48 .56 .28 1; Valve .11 .5 .66 .08 .48 .19"),
("Parallel Smash","Parallel",0,1,.32,"EQ .52 .52 .48 .52 .3 1; @FET .30 .83 .12 .32 .30 1; Valve .38 .57 .54 .20 .43 .71"),
("Kick Focus","Serial",0,1,.5,"EQ .59 .44 .24 .46 .45 1; FET .54 .35 .42 .32 .18 .75; Valve .14 .48 .53 .04 .47 .25"),
("Snare Plate","Serial",0,.93,.5,"FET .57 .33 .42 .29 .2 .6; EQ .47 .56 .46 .59 .38 1; Plate .47 .12 .55 .84 .74 .3"),
("Room Crunch","Parallel",0,.96,.34,"FET .65 .22 .4 .4 .12 .72; @Plate .35 .04 .65 .75 .7 1; Valve .49 .65 .42 .12 .39 .85"),
("Hat Motion","Serial",1,.9,.5,"EQ .43 .5 .58 .53 .3 1; Pan .67 .49 .3 .5 .5 .65; Flange .32 .24 .25 .55 .68 .22"),
("Perc Delay","Serial",1,.94,.5,"Tape .33 .37 .11 .61 .12 .34; Filter .52 .23 .47 .22 .05 .6; Plate .26 .06 .57 .79 .74 .23"),
("Break Dust","Serial",0,.88,.5,"LoFi .38 .39 .22 .55 .15 .68; FET .44 .46 .22 .31 .21 .7; EQ .57 .53 .41 .54 .34 1"),
],
"Bass":[
("Bass Warmth","Serial",0,1,.5,"Valve .19 .53 .48 .05 .47 .46; FET .56 .30 .38 .52 .14 .8; EQ .55 .52 .32 .46 .28 1"),
("Bass DI Polish","Serial",0,1,.5,"FET .67 .18 .48 .41 .1 .72; EQ .54 .53 .38 .54 .35 1"),
("Sub Anchor","MidSide",0,1,.37,"EQ .59 .47 .35 .45 .3 1; FET .58 .24 .38 .55 .12 .75; @Filter .36 .10 .12 0 .65 .83"),
("Bass Parallel","Parallel",0,1,.37,"FET .61 .26 .42 .44 .12 .70; @Valve .39 .59 .42 .11 .40 .85; EQ .42 .58 .43 .48 .42 1"),
("Bass Filter","Serial",1,.92,.5,"Filter .40 .48 .48 .48 .07 1; Valve .23 .53 .58 .10 .46 .40; FET .64 .25 .35 .44 .12 .6"),
("Bass Chorus","MidSide",0,1,.53,"FET .60 .23 .41 .42 .11 .64; @Chorus .24 .48 .35 .58 .78 .70; EQ .39 .52 .52 .57 .34 1"),
("Bass Pick Edge","Serial",0,1,.5,"EQ .52 .59 .48 .58 .36 1; Valve .22 .58 .72 .12 .45 .35; FET .57 .36 .50 .36 .13 .67"),
("Bass Octave","Parallel",1,1,.23,"FET .62 .24 .35 .44 .12 .65; @Grain .20 0 .27 .10 .52 .93; Filter .35 .15 .25 0 .05 .9"),
],
"Guitars":[
("Clean Chorus","Serial",0,.96,.5,"Chorus .24 .47 .36 .65 .73 .45; EQ .48 .53 .47 .55 .3 1; Plate .37 .14 .47 .81 .85 .22"),
("Valve Edge","Serial",0,1,.5,"Valve .35 .56 .64 .20 .43 .82; EQ .47 .55 .48 .49 .37 1; FET .65 .23 .45 .36 .12 .5"),
("Surf Trem","Serial",1,.95,.5,"Tremolo .48 .63 .41 .54 .15 .83; Tape .24 .23 .17 .60 .15 .22; Plate .55 .12 .5 .82 .7 .32"),
("Slow Phaser","Serial",0,.93,.5,"Phaser .18 .64 .46 .61 .67 .63; Valve .17 .5 .60 .16 .48 .3; Plate .26 .12 .49 .73 .81 .2"),
("Acoustic Shine","Serial",0,1,.5,"FET .7 .14 .49 .4 .08 .5; EQ .44 .54 .58 .58 .31 1; Plate .32 .17 .40 .75 .78 .17"),
("Wide Electric","Parallel",0,1,.46,"Valve .27 .55 .58 .18 .43 .75; EQ .5 .56 .49 .55 .38 1; @Double .33 .35 .9 .63 .4 .75; Chorus .22 .37 .39 .67 .79 .38"),
("Tape Lead","Serial",1,.95,.5,"Valve .27 .55 .58 .14 .44 .67; Tape .52 .46 .18 .55 .23 .38; Plate .47 .18 .53 .7 .83 .25"),
("Jet Rhythm","Serial",1,.94,.5,"Flange .48 .58 .26 .72 .65 .60; EQ .49 .54 .50 .52 .34 1; Tremolo .65 .38 .42 .46 .2 .42"),
],
"Keys":[
("Vintage Keys","Serial",0,.95,.5,"Valve .15 .53 .52 .08 .48 .37; Chorus .24 .56 .48 .55 .75 .45; Plate .42 .13 .52 .77 .83 .22"),
("Electric Piano","Serial",0,1,.5,"FET .68 .17 .48 .44 .12 .52; Phaser .24 .53 .46 .58 .65 .48; Plate .28 .14 .48 .78 .77 .17"),
("Velvet Pad","MidSide",0,1,.55,"EQ .54 .46 .47 .50 .28 1; Plate .48 .2 .62 .86 .46 .27; @Chorus .19 .50 .48 .63 .89 .68; Plate .73 .26 .58 .9 .95 .40"),
("Pluck Echo","Serial",1,.96,.5,"Tape .46 .43 .12 .65 .14 .36; Pan .49 .35 .26 .47 .5 .5; Plate .35 .12 .48 .78 .82 .20"),
("Organ Rotor","Serial",0,.97,.5,"Phaser .45 .52 .51 .57 .85 .40; Tremolo .58 .45 .28 .5 .73 .58; Chorus .45 .3 .28 .62 .70 .43"),
("Piano Space","Parallel",0,1,.27,"EQ .48 .53 .55 .55 .26 1; @Plate .62 .23 .47 .89 .92 .90; Tape .32 .20 .07 .69 .12 .34"),
("Synth Width","MidSide",0,.95,.56,"FET .72 .14 .46 .45 .09 .48; @Double .39 .44 .87 .65 .50 .62; Chorus .22 .61 .50 .61 .92 .43"),
("Keys Dust","Serial",0,.94,.5,"LoFi .57 .63 .17 .62 .12 .46; Valve .17 .54 .51 .10 .46 .28; Plate .41 .11 .61 .75 .74 .24"),
],
"Mastering":[
("Mix Glue","Serial",0,1,.5,"FET .76 .13 .55 .57 .06 .38; EQ .52 .51 .51 .53 .26 1; Valve .07 .5 .75 .05 .5 .12"),
("Master Air","Serial",0,1,.5,"EQ .5 .51 .61 .55 .25 1; FET .79 .11 .58 .51 .05 .30"),
("Low Control","MidSide",0,1,.5,"EQ .54 .48 .27 .50 .24 1; FET .72 .17 .51 .59 .06 .43; @EQ .43 .5 .44 .52 .27 1"),
("Side Detail","MidSide",0,1,.52,"EQ .51 .49 .43 .51 .25 1; @EQ .43 .53 .55 .56 .31 1"),
("Master Warm","Serial",0,1,.5,"Valve .10 .51 .61 .04 .49 .18; EQ .52 .50 .45 .52 .24 1"),
("Parallel Glue","Parallel",0,1,.21,"EQ .51 .5 .5 .52 .25 1; @FET .58 .3 .42 .54 .11 .69; Valve .13 .51 .65 .06 .48 .19"),
("Bright Control","Serial",0,1,.5,"EQ .50 .47 .62 .53 .31 1; FET .77 .15 .49 .51 .07 .41"),
("Mono Anchor","MidSide",0,1,.48,"FET .76 .13 .55 .49 .05 .38; EQ .52 .5 .48 .50 .26 1; @Filter .24 .09 .15 0 .60 .25; EQ .45 .5 .5 .53 .27 1"),
],
"Sound Design":[
("Grain Clouds","Serial",1,.87,.5,"Grain .42 .72 .65 .45 .52 .60; Plate .74 .25 .6 .92 .9 .53; Pan .17 .58 .32 .5 .5 .55"),
("Octave Descent","Serial",1,.94,.5,"Grain .28 0 .38 .45 .63 .67; Tape .52 .51 .17 .54 .15 .56; Plate .58 .18 .55 .85 .91 .4"),
("Broken Circuit","Serial",0,.90,.5,"LoFi .22 .31 .43 .44 .35 .83; Valve .42 .68 .46 .22 .39 .68; Flange .28 .7 .27 .76 .55 .6"),
("Wide Orbit","Parallel",1,.9,.65,"Pan .52 .83 .62 .55 .50 1; Chorus .21 .53 .42 .58 .9 .5; @Grain .38 .66 .7 .28 .62 .65; Plate .73 .27 .52 .88 .97 .75"),
("Dub Chamber","Serial",1,.94,.5,"Filter .47 .40 .25 .33 .05 .83; Tape .57 .73 .26 .38 .22 .55; Plate .62 .19 .67 .87 .81 .38"),
("Resonant Motion","Serial",1,.92,.5,"Filter .54 .65 .51 .64 .34 1; Phaser .42 .77 .47 .71 .8 .73; Pan .48 .7 .41 .5 .5 .65"),
("Metal Flange","Serial",0,.92,.5,"Flange .17 .86 .35 .91 .58 .75; Valve .28 .62 .44 .18 .44 .46; Plate .43 .08 .56 .79 .71 .22"),
("Frozen Night","Parallel",1,.94,.63,"Tape .44 .56 .17 .49 .21 .60; Plate .64 .22 .55 .87 .79 .46; @Grain .55 .74 .81 .59 .42 .85; Plate .87 .38 .72 .95 .98 .74"),
],
}
# Preserve the original 12 host program indices for v1 session compatibility.
legacy=["Blank Rack","Warm Console","Vocal Space","Guitar Motion","Dub Echo","Drum Punch","Wide Keys","Dream Field","Digital Motion","Parallel Crush","Moving Filter","Tape Atmosphere"]
variants=["Soft","Core","Bold","Color"]
def ff(x): return f"{float(x):.4f}f"
names=list(legacy)
categories=["Essentials"]*len(legacy)
recipes=[]
for category,items in groups.items():
    for name,route,sync,mix,balance,modules in items:
        slots=[None]*8
        i=0
        for val in modules.split(";"):
            bits=val.strip().split()
            typ=bits[0]
            if typ.startswith("@"): i=4;typ=typ[1:]
            assert i<8 and len(bits)==7
            slots[i]=(typ,[float(x) if x!="-" else -1 for x in bits[1:]])
            i+=1
        recipes.append((name,category,route,sync,mix,balance,slots))
        for var in variants:
            names.append(name+" / "+var)
            categories.append(category)
assert len(recipes)==56 and len(names)==236 and len(set(names))==236
out=["// Generated by tools/generate_presets.py. Do not edit by hand.","#pragma once",
     "struct RecipeSlot{int type;float v[6];};","struct FactoryRecipe{int route;bool sync;float mix,balance;RecipeSlot slots[8];};",
     "inline constexpr FactoryRecipe recipes[]={"]
for name,category,route,sync,mix,balance,slots in recipes:
    cells=["{"+typ+",{"+",".join(ff(x) for x in p)+"}}" if pair else "{Empty,{0,0,0,0,0,0}}" for pair in slots for typ,p in ([pair] if pair else [("Empty",[0]*6)])]
    out.append(" {"+route+","+str(bool(sync)).lower()+","+ff(mix)+","+ff(balance)+",{"+",".join(cells)+"}}, // "+category+" / "+name)
out += ["};","inline constexpr const char* presets[]={"+",".join('"'+n+'"' for n in names)+"};",
        "inline constexpr const char* presetGroups[]={"+",".join('"'+n+'"' for n in categories)+"};",
        "inline constexpr const char* groupNames[]={"+",".join('"'+n+'"' for n in ["Essentials",*groups.keys()])+"};",
        "constexpr int Presets=sizeof(presets)/sizeof(*presets);"]
path=pathlib.Path(__file__).resolve().parents[1]/"src/FactoryPresets.h"
path.write_text("\n".join(out)+"\n",encoding="utf-8")
print(f"{len(names)} factory programs, {len(recipes)} distinct recipes")
