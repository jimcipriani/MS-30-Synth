// SPDX-License-Identifier: AGPL-3.0-or-later
// Panel layout and starter sounds, shared by the processor and the editor.
// Positions are millimetres from the panel drawing: x -200..200, y -62.5..62.5 (up is positive).
#pragma once
#include "../engine/ms30_engine.h"

namespace ms30 {

enum Reading { R_WAVE1, R_WAVE2, R_OCT1, R_OCT2, R_TEN, R_SEMI, R_TUNE, R_TIME, R_DELAY, R_HZ, R_SHAPE };

struct KnobInfo { const char* id; float x, y; const char* label; const char* name; float def; int steps; int kind; Reading reading; float hzBase, hzOct; };

// kind: 0 small dark, 1 small grey, 2 large grey. Order matches ms30::Knob.
static const KnobInfo knobInfo[NUM_KNOBS] = {
    {"w1",-187.5f,50,"WAVE","Osc 1 wave",1.f/3,3,0,R_WAVE1,0,0},
    {"pw",-162.5f,50,"WIDTH","Osc 1 pulse width",0,0,0,R_TEN,0,0},
    {"o1",-137.5f,50,"OCTAVE","Osc 1 octave",2.f/3,3,0,R_OCT1,0,0},
    {"w2",-187.5f,25,"WAVE","Osc 2 wave",0,3,0,R_WAVE2,0,0},
    {"pt2",-162.5f,25,"PITCH","Osc 2 pitch",.5f,0,0,R_SEMI,0,0},
    {"o2",-137.5f,25,"OCTAVE","Osc 2 octave",1.f/3,3,0,R_OCT2,0,0},
    {"m1",-187.5f,0,"OSC 1","Osc 1 level",1,0,0,R_TEN,0,0},
    {"m2",-162.5f,0,"OSC 2","Osc 2 level",0,0,0,R_TEN,0,0},
    {"tune",-137.5f,0,"TUNE","Master tune",.5f,0,0,R_TUNE,0,0},
    {"glide",-187.5f,-25,"GLIDE","Glide",0,0,0,R_TEN,0,0},
    {"fmL",-162.5f,-25,"LFO","Pitch from LFO / MOD",0,0,0,R_TEN,0,0},
    {"fmE",-137.5f,-25,"ENV 1","Pitch from Env 1 / FM",0,0,0,R_TEN,0,0},
    {"hpL",-112.5f,0,"LFO","High pass from LFO / MOD",0,0,0,R_TEN,0,0},
    {"hpE",-112.5f,-25,"ENV 2","High pass from Env 2 / HI",0,0,0,R_TEN,0,0},
    {"lpL",-87.5f,0,"LFO","Low pass from LFO / MOD",0,0,0,R_TEN,0,0},
    {"lpE",-87.5f,-25,"ENV 2","Low pass from Env 2 / LO",0,0,0,R_TEN,0,0},
    {"shape",-12.5f,50,"SHAPE","LFO shape",.5f,0,0,R_SHAPE,0,0},
    {"rate",12.5f,50,"RATE","LFO rate",.7f,0,0,R_HZ,.08f,8.2f},
    {"e1d",-12.5f,25,"DELAY","Env 1 delay",0,0,0,R_DELAY,0,0},
    {"e1a",12.5f,25,"ATTACK","Env 1 attack",0,0,0,R_TIME,0,0},
    {"e1r",37.5f,25,"RELEASE","Env 1 release",.3f,0,0,R_TIME,0,0},
    {"e2h",-12.5f,0,"HOLD","Env 2 hold",0,0,0,R_DELAY,0,0},
    {"e2a",12.5f,0,"ATTACK","Env 2 attack",.1f,0,0,R_TIME,0,0},
    {"e2d",37.5f,0,"DECAY","Env 2 decay",.6f,0,0,R_TIME,0,0},
    {"e2s",-12.5f,-25,"SUSTAIN","Env 2 sustain",1,0,0,R_TEN,0,0},
    {"e2r",12.5f,-25,"RELEASE","Env 2 release",.35f,0,0,R_TIME,0,0},
    {"xLev",-112.5f,-50,"LEVEL","Ext input level",.35f,0,0,R_TEN,0,0},
    {"xLo",-87.5f,-50,"LOW CUT","Ext low cut",0,0,0,R_HZ,50,6},
    {"xHi",-62.5f,-50,"HIGH CUT","Ext high cut",.6f,0,0,R_HZ,100,6},
    {"xAdj",-37.5f,-50,"ADJUST","Pitch follower adjust",.5f,0,0,R_SEMI,0,0},
    {"xThr",-12.5f,-50,"THRESHOLD","Pulse threshold",.15f,0,0,R_TEN,0,0},
    {"hpQ",-112.5f,25,"PEAK","High pass peak",0,0,1,R_TEN,0,0},
    {"lpQ",-87.5f,25,"PEAK","Low pass peak",0,0,1,R_TEN,0,0},
    {"vol",37.5f,-50,"VOLUME","Volume",.72f,0,1,R_TEN,0,0},
    {"hp",-112.5f,46.8f,"CUTOFF","High pass cutoff",0,0,2,R_HZ,30,8.6f},
    {"lp",-87.5f,46.8f,"CUTOFF","Low pass cutoff",1,0,2,R_HZ,40,8.7f},
};

struct JackInfo { const char* id; float x, y; const char* label; bool input; int index; };

static const JackInfo jackInfo[NUM_IN + NUM_OUT] = {
    {"MOD",65,50,"MOD",true,I_MOD},{"FM",85,50,"FM",true,I_FM},{"HI",105,50,"HI PASS",true,I_HI},{"LO",125,50,"LO PASS",true,I_LO},{"GAIN",145,50,"GAIN",true,I_GAIN},{"EXT",165,50,"EXT",true,I_EXT},{"OUT",185,50,"OUT",false,O_OUT},
    {"CV12",65,25,"CV 1+2",true,I_CV12},{"CV2",85,25,"CV 2",true,I_CV2},{"TRIG",105,25,"TRIG",true,I_TRIG},{"TRIG1",125,25,"TRIG 1",true,I_TRIG1},{"NOTE",145,25,"NOTE",false,O_NOTE},{"GATE",165,25,"GATE",false,O_GATE},{"PHONES",185,25,"PHONES",false,O_PHONES},
    {"TRI",65,0,"TRI",false,O_TRI},{"SQUARE",85,0,"SQUARE",false,O_SQUARE},{"ENV1",105,0,"ENV 1",false,O_ENV1},{"INV1",125,0,"INV 1",false,O_INV1},{"INV2",145,0,"INV 2",false,O_INV2},{"PINK",165,0,"PINK",false,O_PINK},{"WHITE",185,0,"WHITE",false,O_WHITE},
    {"SHIN",65,-25,"S+H IN",true,I_SHIN},{"CLOCK",85,-25,"CLOCK",true,I_CLOCK},{"SHOUT",105,-25,"S+H OUT",false,O_SHOUT},{"VCAIN",125,-25,"VCA IN",true,I_VCAIN},{"VCACV",145,-25,"VCA CV",true,I_VCACV},{"VCAOUT",165,-25,"VCA OUT",false,O_VCAOUT},{"TOUCH",185,-25,"TOUCH",false,O_TOUCH},
    {"TAP",65,-50,"TAP",false,O_TAP},{"XIN",85,-50,"EXT IN",true,I_XIN},{"AMP",105,-50,"AMP",false,O_AMP},{"BAND",125,-50,"BAND",false,O_BAND},{"PITCH",145,-50,"PITCH",false,O_PITCH},{"FOLLOW",165,-50,"FOLLOW",false,O_FOLLOW},{"PULSE",185,-50,"PULSE",false,O_PULSE},
};

struct KV { int knob; float value; };
struct Cable { int in, out; };
struct Preset { const char* name; int nk; KV k[18]; int nc; Cable c[4]; };

static const Preset presets[] = {
    {"Scream lead",14,{{HPQ,.45f},{W1,1.f/3},{M2,.8f},{W2,0},{PT2,.504f},{O2,1.f/3},{GLIDE,.25f},{LP,.42f},{LPQ,.82f},{LPE,.75f},{E2A,.05f},{E2D,.62f},{E2S,.35f},{HP,.2f}},0,{}},
    {"Plain sawtooth",0,{},0,{}},
    {"Rubber bass",12,{{W1,2.f/3},{PW,.2f},{O1,1.f/3},{M2,.7f},{O2,0},{LP,.2f},{LPQ,.62f},{LPE,.82f},{E2A,0},{E2D,.52f},{E2S,.12f},{E2R,.3f}},0,{}},
    {"Random notes",12,{{W1,2.f/3},{PW,.3f},{M2,0},{LP,.45f},{LPQ,.7f},{LPE,.6f},{FME,.72f},{RATE,.72f},{E2D,.5f},{E2S,0},{E2R,.45f},{E2A,0}},4,{{I_SHIN,O_WHITE},{I_CLOCK,O_SQUARE},{I_FM,O_SHOUT},{I_TRIG,O_SQUARE}}},
    {"Slow vibrato flute",10,{{W1,0},{M2,0},{FML,.17f},{RATE,.72f},{E1D,.7f},{E1A,.75f},{E2A,.45f},{E2R,.45f},{LP,.6f},{HP,.25f}},2,{{I_VCAIN,O_TRI},{I_MOD,O_VCAOUT}}},
    {"Ring bell",12,{{M1,0},{W2,1},{M2,1},{PT2,.77f},{O1,2.f/3},{O2,2.f/3},{E2A,0},{E2D,.8f},{E2S,0},{E2R,.75f},{HP,.35f},{LP,.85f}},0,{}},
    {"Kick drum",12,{{W1,0},{O1,0},{M1,.3f},{M2,0},{LP,.1f},{LPQ,.97f},{LPE,.72f},{E2A,0},{E2D,.5f},{E2S,0},{E2R,.5f},{VOL,.95f}},0,{}},
    {"Wind",9,{{W1,1},{M2,0},{LP,.42f},{LPQ,.72f},{LPL,.45f},{RATE,.12f},{HP,.3f},{E2A,.75f},{E2R,.8f}},0,{}},
    {"Strip wah",8,{{W1,2.f/3},{PW,.35f},{M2,.8f},{PT2,.502f},{LP,.5f},{LPQ,.72f},{LPE,.72f},{E2S,1}},1,{{I_LO,O_TOUCH}}},
    {"Sidechain follower",11,{{W1,1.f/3},{M2,.6f},{LP,.35f},{LPQ,.6f},{LPE,.6f},{E2A,.05f},{E2D,.55f},{E2S,.4f},{XLEV,.42f},{XHI,.35f},{XTHR,.1f}},3,{{I_CV12,O_PITCH},{I_TRIG,O_PULSE},{I_GAIN,O_FOLLOW}}},
};
static const int numPresets = int(sizeof(presets) / sizeof(presets[0]));

} // namespace ms30
