#pragma once
#include <atomic>
#include <cmath>
#include <algorithm>
#include <cstdio>
using namespace std;
enum {NS,CLICK,GATE,HP,BASS,MUD,MID,PRES,AIR,ESS,THR,RATIO,ATT,REL,GAIN,LIMIT,AUTO,BYP,N};
const int countMax=48000*20;
constexpr int XN=13;
constexpr int hz10[]={31,63,125,250,500,1000,2000,4000,8000,16000};
struct Bus {
 atomic<bool> nativeEq{false},cleanup{false};
 atomic<int> extra[XN]{};
 atomic<int> v[N]{},mute{0},pos{-1},ticks{0},rate{0};
 atomic<float> in{0},out{0},reduction{0},bands[5]{};
 atomic<unsigned> rd{0},wr{0};atomic<bool> listen{false};short monitor[32768]{};
 short raw[countMax],wet[countMax];
};
extern "C" Bus *studio_bus();
inline float db(float a){return 20*log10f(max(a,1e-6f));}
inline float amp(float a){return powf(10,a*.05f);}
constexpr int profiles[][N]={
{18,55,-48,85,1,-2,0,2,0,3,-20,3,10,150,3,-2,0,0},
{12,35,-52,75,2,-2,0,2,1,4,-21,3,12,160,3,-2,0,0},
{24,85,-43,100,0,-2,1,1,-1,4,-19,2,8,130,2,-2,0,0},
{17,60,-53,90,1,-3,1,2,0,3,-24,3,9,170,4,-2,0,0},
{13,40,-56,80,1,-1,0,2,0,3,-26,3,6,200,5,-2,1,0},
{0,0,-80,0,0,0,0,0,0,0,0,1,10,100,0,0,0,1}};
constexpr int low[N]={0,0,-80,0,-9,-9,-9,-9,-9,0,-48,1,1,35,-12,-9,0,0};
constexpr int high[N]={36,100,-20,170,9,9,9,9,9,10,0,8,50,500,18,0,1,1};
