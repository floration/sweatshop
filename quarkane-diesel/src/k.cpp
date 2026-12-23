#include "ubx/host/config.h"
#include "ubx/core/sky.h"
#include "ubx/config.cpp"
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <atomic>
#include <thread>
#include <vector>
#include <algorithm>
#include <functional>
using namespace ubx;
static uint16_t hf(float x){if(!(x==x))x=0;x=x>65000?65000:x<0?0:x;uint32_t f;memcpy(&f,&x,4);int e=int(f>>23)-112;uint32_t m=f&0x7fffff;if(e<=0){if(e<-10)return 0;m|=0x800000;return uint16_t(m>>(14-e));}return uint16_t(e<<10|m>>13);}
static vec3 cd(int f,float s,float t){vec3 d;switch(f){case 0:d=vec3(1,-t,-s);break;case 1:d=vec3(-1,-t,s);break;case 2:d=vec3(s,1,t);break;case 3:d=vec3(s,-1,-t);break;case 4:d=vec3(s,-t,1);break;default:d=vec3(-s,-t,-1);}d=normalize(d);return vec3(d.x,d.z,-d.y);}
static Config cg(unsigned s,float el,float az,int n){Config c;c.seed=s;c.altitude_m=300;c.sun_elevation_deg=el;c.sun_azimuth_deg=az;c.star_limiting_mag=9.6;c.galaxy_steps=72;c.gal_center_altitude_deg=38;c.gal_center_azimuth_deg=az+150;c.gal_plane_tilt_deg=58;return c;}
static void rn(int n,int th,const std::function<void(int,int)>&g){std::atomic<int>k{0};std::vector<std::thread>p;for(int i=0;i<th;i++)p.emplace_back([&]{for(int r=k++;r<6*n;r=k++)g(r/n,r%n);});for(auto&x:p)x.join();}
void kn(unsigned s,float el,float az,int n,int th,uint16_t*o,float*hz){UbxParams P=pack_params(cg(s,el,az,n),2./n);std::vector<float>v(size_t(n)*n*24);rn(n,th,[&](int f,int y){for(int x=0;x<n;x++){vec3 d=cd(f,2*(x+.5f)/n-1,2*(y+.5f)/n-1);if(d.y<.002f)d=normalize(vec3(d.x,.002f,d.z));UbxAtmoResult a=ubx_atmosphere(P,vec3(0,P.observer.y+P.observer.x,0),d);float*q=&v[((size_t(f)*n+y)*n+x)*4];q[0]=a.radiance.x;q[1]=a.radiance.y;q[2]=a.radiance.z;q[3]=(a.transmittance.x+a.transmittance.y+a.transmittance.z)/3;}});
std::vector<float>l;for(size_t i=0;i<v.size();i+=4)l.push_back(v[i]*.2126f+v[i+1]*.7152f+v[i+2]*.0722f);size_t k=l.size()*985/1000;std::nth_element(l.begin(),l.begin()+k,l.end());float e=.5f/(l[k]>1e-12f?l[k]:1e-12f);for(size_t i=0;i<v.size();i++)o[i]=hf(i%4==3?v[i]:v[i]*e);*hz=e;}
void kf(unsigned s,float az,int n,int th,uint16_t*o,std::atomic<int>*rw){UbxParams P=pack_params(cg(s,-10,az,n),2./n);rn(n,th,[&](int f,int y){for(int x=0;x<n;x++){vec3 d=cd(f,2*(x+.5f)/n-1,2*(y+.5f)/n-1);uint16_t*q=o+((size_t(f)*n+y)*n+x)*4;if(d.y<-.02f){q[0]=q[1]=q[2]=q[3]=0;continue;}vec3 g=ubx_to_galactic(P,d),c=ubx_galaxy_radiance(P,g)*170.f+ubx_stars_radiance(P,g)*150.f;float m=fmaxf(c.x,fmaxf(c.y,c.z));if(m>2)c=c*(2/m);q[0]=hf(c.x);q[1]=hf(c.y);q[2]=hf(c.z);q[3]=0;}(*rw)++;});}
