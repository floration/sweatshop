#include "a.h"
#include "qm.h"
static Qm q;
void qo_r(){q=Qm();}
int qo_m(float r,float g,float b,float e,int s){return q.ma(V(r,g,b),e,s);}
void qo_t(int m,const float*p){V a(p[0],p[1],p[2]),b(p[3],p[4],p[5]),c(p[6],p[7],p[8]);if(l2(cx(b-a,c-a))<.05f)return;q.tr(m,a,b,c);}
void qo_b(int k,const float*p,int n){Qb b;b.k=B(k);fo(i,n)b.p.push_back({V(p[i*4],p[i*4+1],p[i*4+2]),p[i*4+3]});if(Qm::vt(b.p).size()>3)q.b.push_back(b);}
void qo_l(const float*p,const float*c,float i){q.l.push_back({V(p[0],p[1],p[2]),V(c[0],c[1],c[2]),i});}
void qo_j(const float*p,const float*v,const float*t,float h){q.j.push_back({V(p[0],p[1],p[2]),V(v[0],v[1],v[2]),V(t[0],t[1],t[2]),V(h,h,h>0?56:0)});}
void qo_p(int k,const float*p){(k==0?q.at:k==1?q.df:q.si).push_back(V(p[0],p[1],p[2]));}
int qo_w(const char*n,float z,char*o){q.kz=z;vc<B>d;q.sv(d);Qm t;bool k=t.ld(d.data(),d.data()+d.size())&&t.b.size()==q.b.size();FILE*f=fopen(n,"wb");if(!f)return 0;fwrite(d.data(),1,d.size(),f);fclose(f);size_t c=0;fa(x,q.q)c+=x.p.size()/3;sprintf(o,"%s ok %d bytes %d tris %d brushes %d mats %d lights %d pads %d at %d df %d si %d",n,k,(int)d.size(),(int)c,(int)q.b.size(),(int)q.q.size(),(int)q.l.size(),(int)q.j.size(),(int)q.at.size(),(int)q.df.size(),(int)q.si.size());return k;}
