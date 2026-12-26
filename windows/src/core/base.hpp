#pragma once
#ifdef _WIN32
// Keep Win32 GDI/user names separate from raylib's public API.
#define Rectangle Win32Rectangle
#define CloseWindow Win32CloseWindow
#define ShowCursor Win32ShowCursor
#define DrawText Win32DrawText
#define LoadImage Win32LoadImage
#define PlaySound Win32PlaySound
#define GetTime Win32GetTime
#include <windows.h>
#undef Rectangle
#undef CloseWindow
#undef ShowCursor
#undef DrawText
#undef LoadImage
#undef PlaySound
#undef GetTime
#undef DrawTextEx
#undef near
#undef far
#endif
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <btBulletDynamicsCommon.h>
#include <vector>
#include <array>
#include <algorithm>
#include <map>
#include <memory>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdio>
#include <stdexcept>
using namespace std;
using V=btVector3;
using Q=btQuaternion;
using T=btTransform;
using Body=btRigidBody;
using Str=string;
const V X(1,0,0),Y(0,1,0),Z(0,0,1),O(0,0,0),ONE(1,1,1);
T pos(V p=O,Q q=Q::getIdentity()){return T(q,p);}
Vector3 rv(V p){return {p.x(),p.y(),p.z()};}
V vec(Vector3 p){return {p.x,p.y,p.z};}
float sat(float v){return clamp(v,0.f,1.f);}
float approach(float x,float y,float s){return x+clamp(y-x,-s,s);}
Color rgb(int a,int alpha=255){return {(unsigned char)(a>>16),(unsigned char)(a>>8),(unsigned char)a,(unsigned char)alpha};}
Str str(float f,int places=1){char s[48];snprintf(s,sizeof(s),"%.*f",places,f);return s;}
Str num(int a){return to_string(a);}
