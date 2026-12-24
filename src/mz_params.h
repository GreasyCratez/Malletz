// Written by tools/panel.py: do not edit. The order and the ids are permanent.
#pragma once
#include "mpc_plugin.h"
namespace mz {
enum Param { kvolume, kbara, kbarb, kmorph, khard, kstrike, kring, kmotor, kover, koring, kwarp, kdead, kweight, kstick, ktouch, kmlevel, kmtouch, kmkey, khuman, kptouch, kbow, kbswell, kbgrit, kbedge, ktube, kttune, ktring, kbuzz, kbpoint, kbtone, kbgrain, kbox, kbsize, krattle, krtone, kmspeed, kmsync, kfans, kroll, krstyle, krrate, krsync, krswell, krloose, krlevel, krpress, kflam, kripple, khdamp, krelease, kcurve, kdyn, kwheel, kbend, kweave, kwpat, kwrate, kwoct, kpartner, kpvoice, kpshift, kpdrift, kswing, kaccent, krests, klatch, kplevel, kphard, kstage, ktuning, kkey, ktrans, ktune, kage, kserial, kspread, kbaroct, khalo, khswell, khshade, khoct, kdrive, kbass, ktreble, ksqueeze, kcmix, kctype, kcrate, kcdepth, klofi, khcut, kwow, kdust, kbits, ksrate, ktape, khiss, kemix, ketime, kefb, ketone, krmix, krsize, krdamp, kair, kwidth, kpadx, kpady, kl00, kl01, kl02, kl03, kl04, kl05, kl06, kl07, kl08, kl09, kl10, kl11, kl12, kl13, kl14, kl15, kl16, kl17, kl18, kl19, Count };
constexpr int kSound = kpadx, kLights = 20, kLevels = 4, kNaturals = 12;
struct ScreenBar { float x0, x1, y0, y1; int semi; };
constexpr ScreenBar screenBar[kLights] = {
    {0.01235f, 0.08642f, 0.01887f, 0.50472f, 0},
    {0.09414f, 0.16821f, 0.02594f, 0.50472f, 2},
    {0.17593f, 0.25000f, 0.03538f, 0.50472f, 4},
    {0.25772f, 0.33179f, 0.04245f, 0.50472f, 5},
    {0.33951f, 0.41358f, 0.05189f, 0.50472f, 7},
    {0.42284f, 0.49691f, 0.05896f, 0.50472f, 9},
    {0.50463f, 0.57870f, 0.06840f, 0.50472f, 11},
    {0.58642f, 0.66049f, 0.07547f, 0.50472f, 12},
    {0.66821f, 0.74228f, 0.08491f, 0.50472f, 14},
    {0.75000f, 0.82407f, 0.09198f, 0.50472f, 16},
    {0.83333f, 0.90741f, 0.10142f, 0.50472f, 17},
    {0.91512f, 0.98920f, 0.10849f, 0.50472f, 19},
    {0.05556f, 0.12346f, 0.54245f, 0.97642f, 1},
    {0.13735f, 0.20525f, 0.54245f, 0.96934f, 3},
    {0.30247f, 0.37037f, 0.54245f, 0.95519f, 6},
    {0.38426f, 0.45216f, 0.54245f, 0.94811f, 8},
    {0.46605f, 0.53395f, 0.54245f, 0.94104f, 10},
    {0.63117f, 0.69907f, 0.54245f, 0.92925f, 13},
    {0.71296f, 0.78086f, 0.54245f, 0.92217f, 15},
    {0.87654f, 0.94444f, 0.54245f, 0.90802f, 18}
};
inline mpc::Param descriptor(int i) {
    switch (i) {
    case 0: return mpc::floatParam("volume","Volume",-40,6,-8,"",1);
    case 1: return mpc::choiceParam("bara","Bar A",{"Marimba","Xylophone","Balafon","Log Drum","Bamboo","Vibraphone","Glockenspiel","Celeste","Kalimba","Music Box","Steel Pan","Gong Chime","Tubular Bell","Glass","Stone"},0);
    case 2: return mpc::choiceParam("barb","Bar B",{"Marimba","Xylophone","Balafon","Log Drum","Bamboo","Vibraphone","Glockenspiel","Celeste","Kalimba","Music Box","Steel Pan","Gong Chime","Tubular Bell","Glass","Stone"},5);
    case 3: return mpc::floatParam("morph","Morph",0,100,0,"",0);
    case 4: return mpc::floatParam("hard","Mallet",0,100,42,"",0);
    case 5: return mpc::floatParam("strike","Strike Point",0,100,24,"",0);
    case 6: return mpc::floatParam("ring","Ring",-100,100,0,"",0);
    case 7: return mpc::floatParam("motor","Motor",0,100,0,"",0);
    case 8: return mpc::floatParam("over","Overtones",-100,100,0,"",0);
    case 9: return mpc::floatParam("oring","Overtone Ring",-100,100,0,"",0);
    case 10: return mpc::floatParam("warp","Overtone Tune",-100,100,0,"",0);
    case 11: return mpc::floatParam("dead","Dead Stroke",0,100,0,"",0);
    case 12: return mpc::floatParam("weight","Weight",0,100,40,"",0);
    case 13: return mpc::floatParam("stick","Stick",0,100,30,"",0);
    case 14: return mpc::floatParam("touch","Hard By Touch",0,100,55,"",0);
    case 15: return mpc::floatParam("mlevel","Mallet Level",0,100,100,"",0);
    case 16: return mpc::floatParam("mtouch","Morph By Touch",-100,100,0,"",0);
    case 17: return mpc::floatParam("mkey","Morph By Key",-100,100,0,"",0);
    case 18: return mpc::floatParam("human","Human",0,100,30,"",0);
    case 19: return mpc::floatParam("ptouch","Point By Touch",-100,100,0,"",0);
    case 20: return mpc::floatParam("bow","Bow",0,100,0,"",0);
    case 21: return mpc::floatParam("bswell","Bow Swell",0,100,45,"",0);
    case 22: return mpc::floatParam("bgrit","Bow Grit",0,100,25,"",0);
    case 23: return mpc::floatParam("bedge","Bow Edge",0,100,30,"",0);
    case 24: return mpc::floatParam("tube","Tubes",0,100,60,"",0);
    case 25: return mpc::floatParam("ttune","Tube Tune",-100,100,0,"",0);
    case 26: return mpc::floatParam("tring","Tube Ring",0,100,35,"",0);
    case 27: return mpc::floatParam("buzz","Buzz",0,100,0,"",0);
    case 28: return mpc::floatParam("bpoint","Buzz Point",0,100,35,"",0);
    case 29: return mpc::floatParam("btone","Buzz Tone",0,100,45,"",0);
    case 30: return mpc::floatParam("bgrain","Buzz Grain",0,100,35,"",0);
    case 31: return mpc::floatParam("box","Box",0,100,10,"",0);
    case 32: return mpc::floatParam("bsize","Box Size",0,100,50,"",0);
    case 33: return mpc::floatParam("rattle","Rattle",0,100,0,"",0);
    case 34: return mpc::floatParam("rtone","Rattle Tone",0,100,50,"",0);
    case 35: return mpc::logParam("mspeed","Motor Speed",0.3,12,4.2,"",2);
    case 36: return mpc::choiceParam("msync","Motor Sync",{"Free","1 Bar","1/2","1/4","1/8 D","1/8","1/8 T","1/16"},0);
    case 37: return mpc::floatParam("fans","Motor Fans",0,100,50,"",0);
    case 38: return mpc::choiceParam("roll","Roll",{"Off","Press","Hold"},1);
    case 39: return mpc::choiceParam("rstyle","Roll Style",{"Hands","Ripple","Together","Rain","Bounce"},0);
    case 40: return mpc::logParam("rrate","Roll Speed",2,24,11,"",1);
    case 41: return mpc::choiceParam("rsync","Roll Sync",{"Free","1/4","1/8","1/8 T","1/16","1/16 T","1/32","1/32 T"},0);
    case 42: return mpc::floatParam("rswell","Roll Swell",-100,100,0,"",0);
    case 43: return mpc::floatParam("rloose","Roll Loose",0,100,30,"",0);
    case 44: return mpc::floatParam("rlevel","Roll Level",0,100,72,"",0);
    case 45: return mpc::floatParam("rpress","Press Depth",0,100,60,"",0);
    case 46: return mpc::floatParam("flam","Flam",0,120,0,"",0);
    case 47: return mpc::floatParam("ripple","Ripple",0,90,0,"",0);
    case 48: return mpc::floatParam("hdamp","Hand Damp",0,100,0,"",0);
    case 49: return mpc::floatParam("release","Release",0,100,100,"",0);
    case 50: return mpc::floatParam("curve","Touch Curve",-100,100,0,"",0);
    case 51: return mpc::floatParam("dyn","Dynamics",0,100,70,"",0);
    case 52: return mpc::choiceParam("wheel","Mod Wheel",{"Motor","Morph","Mallet","Roll Speed","Bow","Off"},0);
    case 53: return mpc::intParam("bend","Bend",0,12,2,"");
    case 54: return mpc::choiceParam("weave","Weave",{"Off","On"},0);
    case 55: return mpc::choiceParam("wpat","Pattern",{"Up","Down","Up Down","Skip","Gyil","Kingdom","Eighteen","Tumbao","Cradle","Clap","Broken","Wander"},4);
    case 56: return mpc::choiceParam("wrate","Rate",{"1/4","1/8","1/8 T","1/16","1/16 T","1/32"},3);
    case 57: return mpc::intParam("woct","Octaves",1,3,1,"");
    case 58: return mpc::choiceParam("partner","Partner",{"Off","Gaps","Follow","Mirror"},1);
    case 59: return mpc::choiceParam("pvoice","Partner Voice",{"-1 Oct","Same","Next Note","+5th","+1 Oct"},4);
    case 60: return mpc::intParam("pshift","Partner Shift",0,15,0,"");
    case 61: return mpc::floatParam("pdrift","Partner Drift",0,4,0,"",2);
    case 62: return mpc::floatParam("swing","Swing",0,100,0,"",0);
    case 63: return mpc::floatParam("accent","Accent",0,100,40,"",0);
    case 64: return mpc::floatParam("rests","Rests",0,100,0,"",0);
    case 65: return mpc::choiceParam("latch","Latch",{"Off","On"},0);
    case 66: return mpc::floatParam("plevel","Partner Level",-18,6,0,"",1);
    case 67: return mpc::floatParam("phard","Partner Mallet",-100,100,0,"",0);
    case 68: return mpc::floatParam("stage","Stage",0,100,60,"",0);
    case 69: return mpc::choiceParam("tuning","Tuning",{"Equal","Just","Seven Equal","Slendro","Pelog","Mbira"},0);
    case 70: return mpc::choiceParam("key","Key",{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},0);
    case 71: return mpc::intParam("trans","Transpose",-24,24,0,"");
    case 72: return mpc::floatParam("tune","Fine Tune",-100,100,0,"",0);
    case 73: return mpc::floatParam("age","Age",0,100,12,"",0);
    case 74: return mpc::intParam("serial","Serial No.",1,99,7,"");
    case 75: return mpc::floatParam("spread","Key Spread",0,100,35,"",0);
    case 76: return mpc::intParam("baroct","Screen Octave",-3,3,0,"");
    case 77: return mpc::floatParam("halo","Halo",0,100,0,"",0);
    case 78: return mpc::floatParam("hswell","Halo Swell",0,100,45,"",0);
    case 79: return mpc::floatParam("hshade","Halo Shade",0,100,30,"",0);
    case 80: return mpc::choiceParam("hoct","Halo Octave",{"-1 Oct","Same","+1 Oct"},1);
    case 81: return mpc::floatParam("drive","Drive",0,100,0,"",0);
    case 82: return mpc::floatParam("bass","Bass",-12,12,0,"",1);
    case 83: return mpc::floatParam("treble","Treble",-12,12,0,"",1);
    case 84: return mpc::floatParam("squeeze","Squeeze",0,100,0,"",0);
    case 85: return mpc::floatParam("cmix","Chorus",0,100,0,"",0);
    case 86: return mpc::choiceParam("ctype","Chorus Type",{"Quad","Ensemble","Tri","Swarm","Vibrato"},0);
    case 87: return mpc::logParam("crate","Chorus Rate",0.05,8,0.5,"",2);
    case 88: return mpc::floatParam("cdepth","Chorus Depth",0,100,55,"",0);
    case 89: return mpc::floatParam("lofi","Lo-Fi",0,100,0,"",0);
    case 90: return mpc::logParam("hcut","High Cut",900,18000,5200,"",0);
    case 91: return mpc::floatParam("wow","Wow",0,100,40,"",0);
    case 92: return mpc::floatParam("dust","Dust",0,100,30,"",0);
    case 93: return mpc::floatParam("bits","Bit Crush",0,100,25,"",0);
    case 94: return mpc::floatParam("srate","Rate Crush",0,100,25,"",0);
    case 95: return mpc::floatParam("tape","Tape Drive",0,100,40,"",0);
    case 96: return mpc::floatParam("hiss","Hiss",0,100,22,"",0);
    case 97: return mpc::floatParam("emix","Echo",0,100,0,"",0);
    case 98: return mpc::choiceParam("etime","Echo Time",{"1/16","1/8 T","1/8","1/8 D","1/4","1/4 D","1/2","Slap","Tape"},3);
    case 99: return mpc::floatParam("efb","Echo Repeat",0,95,35,"",0);
    case 100: return mpc::floatParam("etone","Echo Tone",0,100,45,"",0);
    case 101: return mpc::floatParam("rmix","Room",0,100,18,"",0);
    case 102: return mpc::floatParam("rsize","Room Size",0,100,45,"",0);
    case 103: return mpc::floatParam("rdamp","Room Damp",0,100,45,"",0);
    case 104: return mpc::floatParam("air","Room Air",0,100,30,"",0);
    case 105: return mpc::floatParam("width","Width",0,200,100,"",0);
    case 106: return mpc::floatParam("padx","Finger X",0,1,0.5,"",4);
    case 107: return mpc::floatParam("pady","Finger Y",0,1,0,"",4);
    case 108: return mpc::floatParam("l00","Bar Light 1",0,1,0,"",0);
    case 109: return mpc::floatParam("l01","Bar Light 2",0,1,0,"",0);
    case 110: return mpc::floatParam("l02","Bar Light 3",0,1,0,"",0);
    case 111: return mpc::floatParam("l03","Bar Light 4",0,1,0,"",0);
    case 112: return mpc::floatParam("l04","Bar Light 5",0,1,0,"",0);
    case 113: return mpc::floatParam("l05","Bar Light 6",0,1,0,"",0);
    case 114: return mpc::floatParam("l06","Bar Light 7",0,1,0,"",0);
    case 115: return mpc::floatParam("l07","Bar Light 8",0,1,0,"",0);
    case 116: return mpc::floatParam("l08","Bar Light 9",0,1,0,"",0);
    case 117: return mpc::floatParam("l09","Bar Light 10",0,1,0,"",0);
    case 118: return mpc::floatParam("l10","Bar Light 11",0,1,0,"",0);
    case 119: return mpc::floatParam("l11","Bar Light 12",0,1,0,"",0);
    case 120: return mpc::floatParam("l12","Bar Light 13",0,1,0,"",0);
    case 121: return mpc::floatParam("l13","Bar Light 14",0,1,0,"",0);
    case 122: return mpc::floatParam("l14","Bar Light 15",0,1,0,"",0);
    case 123: return mpc::floatParam("l15","Bar Light 16",0,1,0,"",0);
    case 124: return mpc::floatParam("l16","Bar Light 17",0,1,0,"",0);
    case 125: return mpc::floatParam("l17","Bar Light 18",0,1,0,"",0);
    case 126: return mpc::floatParam("l18","Bar Light 19",0,1,0,"",0);
    case 127: return mpc::floatParam("l19","Bar Light 20",0,1,0,"",0);
    default: return {};
    }
}
constexpr const char* unitOf[] = {"dB","","","%","%","%","","%","","","","%","%","%","%","%","","","%","","%","%","%","%","%","ct","%","%","%","%","%","%","%","%","%","Hz","","%","","","Hz","","","%","%","%","ms","ms","%","%","","%","","st","","","","","","","steps","%","%","%","%","","dB","","%","","","st","ct","%","","%","","%","%","%","","%","dB","dB","%","%","","Hz","%","%","Hz","%","%","%","%","%","%","%","","%","%","%","%","%","%","%","","","","","","","","","","","","","","","","","","","","","",""};
}
