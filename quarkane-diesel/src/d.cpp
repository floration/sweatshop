#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"
#undef L
#undef R
#undef C
#include <vector>
#include <stdlib.h>
void dc(const unsigned char*p,int n,bool v,std::vector<float>&o){int c=0,r=0;size_t m=0;std::vector<float>t;if(v){short*s=0;int k=stb_vorbis_decode_memory(p,n,&c,&r,&s);if(k<=0||!s)return;m=k;t.resize(m);for(size_t i=0;i<m;i++){float a=0;for(int j=0;j<c;j++)a+=s[i*c+j];t[i]=a/(32768.f*c);}free(s);}else{drmp3_config g{};drmp3_uint64 k=0;float*s=drmp3_open_memory_and_read_pcm_frames_f32(p,n,&g,&k,0);if(!s)return;c=g.channels;r=g.sampleRate;m=(size_t)k;t.resize(m);for(size_t i=0;i<m;i++){float a=0;for(int j=0;j<c;j++)a+=s[i*c+j];t[i]=a/c;}drmp3_free(s,0);}
if(r==48000||!r||m<2){o.swap(t);return;}size_t q=size_t(double(m)*48000/r);o.resize(q);for(size_t i=0;i<q;i++){double x=double(i)*r/48000;size_t a=(size_t)x;float f=float(x-a),y0=t[a?a-1:0],y1=t[a<m?a:m-1],y2=t[a+1<m?a+1:m-1],y3=t[a+2<m?a+2:m-1];o[i]=y1+.5f*f*(y2-y0+f*(2*y0-5*y1+4*y2-y3+f*(3*(y1-y2)+y3-y0)));}}
