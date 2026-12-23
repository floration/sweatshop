#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <functional>
#include <thread>
#include <atomic>
typedef uint8_t B;typedef uint16_t H;typedef uint32_t U;typedef uint64_t Q;typedef int16_t Z;typedef float F;
#define fo(i,n) for(int i=0;i<(int)(n);i++)
#define fr(i,a,b) for(int i=(a);i<(int)(b);i++)
#define fa(x,...) for(auto&x:__VA_ARGS__)
template<class A>using vc=std::vector<A>;using st=std::string;
const F pi=3.14159265f;
struct V{F x,y,z;V():x(0),y(0),z(0){}explicit V(F a):x(a),y(a),z(a){}V(F a,F b,F c):x(a),y(b),z(c){}F&operator[](int i){return(&x)[i];}F operator[](int i)const{return(&x)[i];}
V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}V operator-()const{return{-x,-y,-z};}V operator*(F s)const{return{x*s,y*s,z*s};}V operator*(V b)const{return{x*b.x,y*b.y,z*b.z};}V operator/(F s)const{return{x/s,y/s,z/s};}
V&operator+=(V b){return*this=*this+b;}V&operator-=(V b){return*this=*this-b;}V&operator*=(F s){return*this=*this*s;}bool operator==(V b)const{return x==b.x&&y==b.y&&z==b.z;}bool operator!=(V b)const{return!(*this==b);}};
inline V operator*(F s,V a){return a*s;}
inline F dt(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cx(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline F l2(V a){return dt(a,a);}inline F ln(V a){return sqrtf(l2(a));}inline F lh(V a){return sqrtf(a.x*a.x+a.y*a.y);}
inline V nz(V a){F l=ln(a);return l>0?a/l:V();}inline V fl(V a){a.z=0;return a;}inline V up(F z){return V(0,0,z);}
inline F cl(F a,F x,F b){return x<a?a:x>b?b:x;}inline F c1(F x){return cl(0,x,1);}inline F lp(F a,F t,F b){return a+(b-a)*t;}inline V lp(V a,F t,V b){return a+(b-a)*t;}inline F ul(F a,F x,F b){return c1((x-a)/(b-a));}
inline F mx(F a,F b){return a>b?a:b;}inline F mn(F a,F b){return a<b?a:b;}inline int im(int a,int b){return a<b?a:b;}inline int ix(int a,int b){return a>b?a:b;}
inline V vn(V a,V b){return{mn(a.x,b.x),mn(a.y,b.y),mn(a.z,b.z)};}inline V vx(V a,V b){return{mx(a.x,b.x),mx(a.y,b.y),mx(a.z,b.z)};}
inline F ra(F d){return d*pi/180;}inline F dg(F r){return r*180/pi;}
inline F n8(F a){a=fmodf(a,360);if(a<0)a+=360;return a>180?a-360:a;}
inline void av(V a,V*f,V*r=0,V*u=0){F p=ra(a.x),y=ra(a.y),l=ra(a.z),sp=sinf(p),cp=cosf(p),sy=sinf(y),cy=cosf(y),sr=sinf(l),cr=cosf(l);if(f)*f=V(cp*cy,cp*sy,-sp);if(r)*r=V(-sr*sp*cy+cr*sy,-sr*sp*sy-cr*cy,-sr*cp);if(u)*u=V(cr*sp*cy+sr*sy,cr*sp*sy-sr*cy,cr*cp);}
inline V fw(V a){V f;av(a,&f);return f;}
inline V va(V v){if(!v.x&&!v.y)return V(v.z>0?-90.f:v.z<0?90.f:0,0,0);F y=dg(atan2f(v.y,v.x));return V(-dg(atan2f(v.z,lh(v))),y<0?y+360:y,0);}
inline V la(V a,F t,V b){return V(a.x+n8(b.x-a.x)*t,a.y+n8(b.y-a.y)*t,a.z+n8(b.z-a.z)*t);}
inline void ob(V v,V&t,V&b){F s=v.z<0?-1.f:1.f,a=-1/(s+v.z),c=v.x*v.y*a;t=V(1+s*v.x*v.x*a,s*c,-s*v.x);b=V(c,s+v.y*v.y*a,-v.y);}
struct R{Q s;R(Q a=1):s(a*0x9E3779B97F4A7C15ull+0x1234567){}U u(){s+=0x9E3779B97F4A7C15ull;Q z=s;z=(z^z>>30)*0xBF58476D1CE4E5B9ull;z=(z^z>>27)*0x94D049BB133111EBull;return U(z^z>>31);}F f(){return(u()>>8)/16777216.f;}F g(){return f()*2-1;}F r(F a,F b){return a+(b-a)*f();}int n(int k){return k>0?u()%k:0;}V s3(){F z=g(),r=sqrtf(mx(0,1-z*z)),p=2*pi*f();return V(r*cosf(p),r*sinf(p),z);}V d2(){F t=2*pi*f(),r=sqrtf(f());return V(r*cosf(t),r*sinf(t),0);}};
constexpr U hs(const char*s,U h=2166136261u){return*s?hs(s+1,(h^(B)*s)*16777619u):h;}
inline U hs(const st&s){return hs(s.c_str());}
inline double nw(){static LARGE_INTEGER f,s;LARGE_INTEGER t;if(!f.QuadPart){QueryPerformanceFrequency(&f);QueryPerformanceCounter(&s);}QueryPerformanceCounter(&t);return double(t.QuadPart-s.QuadPart)/f.QuadPart;}
inline void lg(const char*f,...){static FILE*o=fopen("qd.log","w");va_list a;va_start(a,f);if(o){vfprintf(o,f,a);fputc('\n',o);fflush(o);}va_end(a);}
struct T{F f=1;V e,n;int i=-1;B a=0,k=0;bool h()const{return i>=0;}};typedef T TR;
struct M4{F m[4][4];V p(V v,F*w)const{V o;fo(i,3)o[i]=m[i][0]*v.x+m[i][1]*v.y+m[i][2]*v.z+m[i][3];*w=m[3][0]*v.x+m[3][1]*v.y+m[3][2]*v.z+m[3][3];return o;}};
struct M3{F m[3][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0}};V o()const{return V(m[0][3],m[1][3],m[2][3]);}V d(V v)const{V r;fo(i,3)r[i]=m[i][0]*v.x+m[i][1]*v.y+m[i][2]*v.z;return r;}V p(V v)const{return d(v)+o();}V c(int k)const{return V(m[0][k],m[1][k],m[2][k]);}void sc(int k,V v){fo(i,3)m[i][k]=v[i];}
M3 operator*(const M3&b)const{M3 r;fo(i,3)fo(j,4)r.m[i][j]=m[i][0]*b.m[0][j]+m[i][1]*b.m[1][j]+m[i][2]*b.m[2][j]+(j==3?m[i][3]:0);return r;}};
inline M3 mt(V o,V a=V(),V s=V(1)){V f,r,u;av(a,&f,&r,&u);M3 m;m.sc(0,f*s.x);m.sc(1,-r*s.y);m.sc(2,u*s.z);m.sc(3,o);return m;}
inline M3 iv(const M3&a){V x=a.c(0),y=a.c(1),z=a.c(2);F d=dt(x,cx(y,z));M3 r;V p=cx(y,z)/d,q=cx(z,x)/d,s=cx(x,y)/d,o=a.o();fo(j,3)r.m[0][j]=p[j],r.m[1][j]=q[j],r.m[2][j]=s[j];r.m[0][3]=-dt(p,o);r.m[1][3]=-dt(q,o);r.m[2][3]=-dt(s,o);return r;}
inline M4 ml(const M4&a,const M4&b){M4 r;fo(i,4)fo(j,4){F s=0;fo(k,4)s+=a.m[i][k]*b.m[k][j];r.m[i][j]=s;}return r;}
inline M4 m4(const M3&a){M4 r{};fo(i,3)fo(j,4)r.m[i][j]=a.m[i][j];r.m[3][3]=1;return r;}
