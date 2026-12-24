#include "a.h"
#include <compressapi.h>
#include "../../general/cocainediesel/libs/zstd/zstd.h"
struct Se{U o,n;};struct Hd{char m[8];Q v;Se s[13];};struct Br{V l,h;H f;B n,p;H s,q;};struct Pl{V n;F d;};struct Ms{Q m;U f,n;};struct Vt{V n;F u,v;};
int main(){FILE*f=fopen("../leftovers/cocainediesel/base/maps/carfentanil.cdmap.zst","rb");if(!f)return 1;fseek(f,0,2);vc<B>d(ftell(f));fseek(f,0,0);fread(d.data(),1,d.size(),f);fclose(f);vc<B>o(size_t(ZSTD_getFrameContentSize(d.data(),d.size())));ZSTD_decompress(o.data(),o.size(),d.data(),d.size());Hd*h=(Hd*)o.data();
Br*b=(Br*)&o[h->s[6].o];Pl*p=(Pl*)&o[h->s[8].o];U nb=h->s[6].n/sizeof(Br),nv=h->s[10].n/12,k=0,n0,n1;vc<B>r;auto w=[&](const void*x,size_t n){r.insert(r.end(),(B*)x,(B*)x+n);};fo(i,nb)k+=b[i].s!=0x7fff;w(&k,4);fo(i,nb)if(b[i].s!=0x7fff){B q[2]={b[i].n,B(b[i].s==7?1:b[i].s==0xb?4:b[i].s==3?8:24)};w(q,2);w(p+b[i].f,b[i].n*16);}
w(&nv,4);w(&o[h->s[10].o],nv*12);Vt*v=(Vt*)&o[h->s[11].o];fo(i,nv)fo(j,3){Z z=Z(v[i].n[j]*32767);w(&z,2);}
Ms*m=(Ms*)&o[h->s[9].o];int a=m[0].n>m[1].n?0:1;U*x=(U*)&o[h->s[12].o];n0=m[a].n;n1=m[1-a].n;w(&n0,4);w(&n1,4);w(x+m[a].f,n0*4);w(x+m[1-a].f,n1*4);
COMPRESSOR_HANDLE c;if(!CreateCompressor(COMPRESS_ALGORITHM_LZMS|COMPRESS_RAW,0,&c))return 1;DWORD bk=64<<20;SetCompressorInformation(c,COMPRESS_INFORMATION_CLASS_BLOCK_SIZE,&bk,4);vc<B>g(r.size()+(1<<20));SIZE_T z=0;if(!Compress(c,r.data(),r.size(),g.data(),g.size(),&z))return 1;f=fopen("src/cf.pak","wb");k=(U)r.size();fwrite(&k,1,4,f);fwrite(g.data(),1,z,f);fclose(f);printf("cf %d -> %d\n",(int)k,(int)z);return 0;}
