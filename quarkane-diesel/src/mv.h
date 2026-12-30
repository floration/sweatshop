#pragma once
inline const char*mvn[]={"COCAINE DIESEL","QUAKE 3","CPM","QUAKEWORLD","WARSOW","WARFORK","QUARK"};
inline const char*mvh[][4]={
{"SHIFT DASHES","SHIFT IN THE AIR NEXT TO A WALL KICKS OFF IT","W STEERS IN THE AIR. A OR D ALONE GAINS SPEED","HOLD SPACE TO KEEP HOPPING"},
{"HOLD W WITH A OR D IN THE AIR AND TURN THAT WAY","NO STEERING IN THE AIR, NO DASH. SPEED COMES FROM JUMPS","TAP SPACE FOR EVERY JUMP",""},
{"A OR D ALONE TURNS HARD AND GAINS SPEED","W ALONE STEERS IN THE AIR","LAND ON A CRATE OR STAIRS AND JUMP AGAIN TO GO HIGHER","TAP SPACE FOR EVERY JUMP"},
{"A OR D ALONE AND TURN THAT WAY. LET GO OF W","NO SPEED LIMIT, SLIDES ON THE GROUND","TAP SPACE FOR EVERY JUMP",""},
{"SHIFT DASHES. SHIFT IN THE AIR AT A WALL WALL JUMPS","HOLDING W GAINS SPEED GOING STRAIGHT. A OR D TURNS","CLIPPING A CORNER RIGHT AFTER A JUMP COSTS NO SPEED","HOLD SPACE TO KEEP HOPPING"},
{"SHIFT DASHES. SHIFT IN THE AIR AT A WALL WALL JUMPS","HOLDING W GAINS SPEED AND STEERS, UP TO 925","A OR D ALONE TURNS HARDER","HOLD SPACE TO KEEP HOPPING"},
{"SHIFT DASHES, ALSO IN THE AIR. TWO CHARGES","SPACE DURING A GROUND DASH KEEPS THE DASH SPEED","DASH DOWN INTO THE FLOOR AND JUMP FOR A SUPER DASH","HOLD RIGHT MOUSE TO GRAPPLE. A OR D GAINS SPEED"}};
const F QU=35.56f;
inline void acx(V d,F w,F a){F s=w-dt(m.v,d);if(s>0)m.v+=d*mn(a*m.d*w,s);}
inline void fri(F c,F k){F s=lh(m.v);if(s<1){m.v.x=m.v.y=0;return;}m.v*=mx(0,s-mx(c,s)*k*m.d)/s;}
inline void atl(V w,F k){F z=m.v.z;m.v.z=0;F s=ln(m.v);if(s>0){V h=m.v/s;F q=dt(h,w);if(q>0)h=nz(h*s+w*(k*q*q*m.d));m.v=h*s;}m.v.z=z;}
inline void gmv(V w,F ws,F a){if(m.v.z>0)m.v.z=0;acx(w,ws,a);m.v.z=mn(0,m.v.z);if(m.v.x||m.v.y)ssl();}
inline void mqu(V w,F ws){P&p=*m.p;int k=p.pk;bool j=(m.c.b&bJ)!=0;p.ss=mx(0,p.ss-m.d);if(!j)p.h1=0;if(m.ge>=0&&j&&!p.h1){p.h1=1;if(m.gp.z>.99f)m.v.z=mn(0,m.v.z);jmp(k==pCP&&p.ss>0?370.f:270.f);if(k==pVQ)m.v.z=270;p.ss=.4f;}
if(m.ge>=0){F f=m.fr;if(k==pQW){V u=fl(m.v);F s=ln(u);if(s>1){V o=m.o+u*(16/s)+up(m.l.z+1);if(!tr(o,V(),V(),o-up(35),m.id,15,m.tm).h())f*=2;}}fri(100,f);gmv(w,ws,m.ga);}
else{if(k==pVQ)acx(w,ws,1);else if(k==pQW){F s=mn(30,ws)-dt(m.v,w);if(s>0)m.v+=w*mn(10*ws*m.d,s);}else{if(m.sp!=0&&m.fp==0)acx(w,mn(30,ws),70);else acx(w,ws,dt(m.v,w)<0?2.5f:1.f);if(m.sp==0&&ws>0)atl(w,4800);}m.v.z-=800*m.d;ssl();}
p.sn=k==pCP?c1(p.ss/.4f):c1(lh(m.v)/1000);}
inline void awa(V w){V h=fl(m.v);F s=n2(h);if(s<=320){m.v+=w*(320*m.d);return;}m.v+=h*(c1(50*(dt(h,w)-.98f))*320*320*320/(s*s)*m.d);}
inline void awf(V w,F ws){V c=fl(m.v);F s=ln(c);if(ws>s*1.01f)ws=mn(ws,s+320.0032f*m.d);else ws=mx(s,320)+.1593f*mx(0,(925-s)/605)*320*m.d;V a=w*ws-c;F l=ln(a),t=mn(1280*m.d,l);if(l<=0)return;a=a/l;c=nz(c);F q=dt(a,c);if(q<0)a+=c*(-.2f*q);m.v+=a*t;}
inline void mws(V w,F ws){P&p=*m.p;F*e=p.e;bool W=p.pk==pWS,j=(m.c.b&bJ)!=0,s=(m.c.b&bK)!=0,wj=false;fo(i,2)e[i]=mx(0,e[i]-m.d);if(!s)p.h2=0;if(m.ge>=0){if(e[0]<.95f)p.sm&=~4;p.sm&=~8;}if(e[1]<=0)p.sm&=~8;
if(m.ge>=0&&j){jmp(297.5f);p.sm=0;e[0]=e[1]=0;e[2]=.23f;}
if(m.ge>=0&&s&&!p.h2&&e[0]<=0){V d=fl(m.f*m.fp+m.r*m.sp);if(ln(d)<.01f)d=m.f,m.fp=450;p.h2=1;p.sm=4;e[0]=1;e[1]=0;e[2]=.23f;dsh(d,450,184.875f);}
if(m.ge<0&&s&&!p.h2&&!(p.sm&8)&&e[1]<=0&&!((p.sm&4)&&e[0]>.9f)){T t=mt_(m.o,m.o-up(18));V n;if((j||(lh(m.v)>450&&m.v.z>8)||!t.h()||(t.n.z<.7f&&!t.a))&&wal(false,n,W?20:12)){F z=m.v.z;m.v.z=0;F h=n2(m.v);m.v=nz(cv(m.v,n)+n*.3f)*mx(h,240);m.v.z=mx(z,350.625f);wj=true;p.h2=1;p.sm=8;e[0]=0;e[1]=1.3f;e[2]=.23f;pe(eWJ,H(int((atan2f(n.y,n.x)/pi*.5f+.5f)*65535)));}}
if(m.ge>=0){fri(12,m.fr);gmv(w,ws,m.ga);}
else{F v=dt(m.v,w);bool ih=wj||((p.sm&4)&&e[0]>=.8f);if(v>0&&!ih&&m.sp==0&&m.fp!=0){if(W)awa(w);else awf(w,ws);}else if(!ih&&m.sp!=0&&m.fp==0)acx(w,mn(30,ws),70);else acx(w,ws,wj?0.f:v<0?2.f:1.f);m.v.z-=GV*m.d;V q=m.v;ssl();if(W&&e[2]>0&&m.v!=q){if(q.z>=m.v.z)m.v=q;e[2]=mx(0,e[2]-m.d);}}
p.sn=1-c1(e[1]/1.3f);}
inline void qrf(P&p,int n){int a=2-(p.e[5]>0)-(p.e[6]>0);p.rg=B(ix(p.rg,im(n,a)));}inline void qst(P&p,int n){if(p.rg>n)p.rg=B(n);else qrf(p,n);}
inline void mqk(V w,F ws){P&p=*m.p;F*e=p.e,d=m.d;const F J=7.67f*QU;bool j=(m.c.b&bJ)!=0,s=(m.c.b&bK)!=0,hh=(m.c.b&b2)!=0,g=m.ge>=0,da=p.ss>0,hk=(p.sm&1)!=0,st_=false;if(j)p.sm&=~4;if(j&&!p.h1)p.jb=.1f;else if(!da)p.jb=mx(0,p.jb-d);p.h1=j;e[3]=mx(0,e[3]-d);e[4]=mx(0,e[4]-d);if(!da)e[0]=mx(0,e[0]-d);fr(i,5,7)e[i]=mx(0,e[i]-d);
bool tp_=!j&&p.jb>0;if(g&&(j||tp_)&&!da){m.v.z=J+mn(mx(0,e[8]-J)*.5f,8*QU);m.ge=-1;e[3]=.1f;if(tp_)p.jb=0;pe(eJU,0);}e[8]=0;
if(s&&p.rg>0&&e[0]<=0&&!da){V D=ws>0?w:m.f;F h=lh(m.v),kp=QU;if(p.sm&1)p.sm&=~3,e[4]=1,pe(eGR,0),hk=false;F u=-sinf(ra(n8(p.a.x)));p.hk=V(D.x,D.y,u*(u>0?.5f:.9f));if(g)e[3]=.1f;else kp=mx(kp,.35f*(32*QU-h));e[2]=h;e[1]=mn(32*QU,mx(11*QU,h+kp));e[7]=mx(24*QU,e[1]);p.ss=.12f;p.sm&=15;p.rg--;e[e[5]>0?6:5]=1.32f;st_=true;pe(eDA,fabsf(m.sp)>=fabsf(m.fp)&&m.sp!=0?(m.sp<0?1:2):m.fp<0?3:0);}
bool dn=p.ss>0;if(dn){bool dw=p.hk.z<=-.225f,wn=j||p.jb>0,gj=st_&&!g&&e[3]>0&&!dw,lj=!st_&&!g&&e[3]>0&&wn&&!dw;if((g&&wn)||gj||lj){F sp=e[7],vz=gj?m.v.z:J,lv=1;if(g&&dw){F ow=mn(32*QU,mx(11*QU,e[2]+QU)),u=mn(.9f,-p.hk.z);sp=mn(mx(ow,e[2]+5*QU),mx(36*QU,ow));vz=sp*u;lv=sqrtf(1-u*u);qst(p,1);}else{int z=e[6]>e[5]?6:5;e[z]=0;qrf(p,2);}m.v=V(p.hk.x*sp*lv,p.hk.y*sp*lv,vz);p.ss=p.jb=e[3]=0;dn=false;m.ge=-1;pe(eJU,0);}else if(g&&dw)p.sm|=4;}
if(dn){F h=sqrtf(mx(0,1-p.hk.z*p.hk.z));m.ge=-1;p.ss-=d;F sp=e[7];if(p.ss<.0005f)p.ss=0,sp=e[1];m.v=V(p.hk.x*sp*h,p.hk.y*sp*h,p.hk.z*sp);}if((da||st_)&&p.ss<=0)e[0]=.6f;
if(!hh)p.sm&=~3;if(hh&&!(p.sm&3)&&e[4]<=0&&!dn){V y=m.o+up(VH);T t=tp(y,y+fw(p.a)*(45*QU),m.id,5);if(t.h()&&!t.a&&t.k!=4){p.hk=t.e;p.sm|=3;pe(eGR,1);}}
if(p.sm&1){V o=p.hk-m.o-up(11);F l=ln(o);if(l<1.2f*QU)p.sm&=~1;else{F b=ln(m.v);m.v+=o*(38*QU*d/l);F c=ln(m.v),z=mx(24*QU,b);if(c>z)m.v*=z/c;m.ge=-1;}}if(hk&&!(p.sm&1))e[4]=1,pe(eGR,0);
if(m.ge>=0){bool ic=(p.sm&4)!=0;m.v.z=0;fri(2*QU,ic?m.fr*.08f:m.fr);gmv(w,ws,ic?m.ga*.2f:m.ga);if(ic&&lh(m.v)<=m.ms)p.sm&=~4;}
else{if(!dn){V z=fl(m.v);F h=n2(z),wc=mn(ws,2.3f*QU*(m.sp!=0?1.1f:1)),ad=wc-dt(m.v,w);if(ad>0&&ws>0){F a=22;if(m.sp!=0){a*=1.15f*(1+.1f*c1((h/QU-12.65f)/3.1625f));if(h>15*QU)a*=powf(h/(15*QU),.35f);}V q=w*mn(a*wc*d,ad);F tu=0;if(h>.04f){F pa=dt(q,z);if(pa<0)q-=z*(pa*.65f);else if(m.sp!=0){V x=q-z*pa;tu=.5f*ln(x)/h*(z.x*x.y-z.y*x.x>0?1:-1);}}m.v+=q;if(tu!=0){F c=cosf(tu),n=sinf(tu),x=m.v.x,y=m.v.y;m.v.x=x*c-y*n;m.v.y=x*n+y*c;}}
h=lh(m.v);if(ws>0&&m.sp==0&&h>.5f*QU){F k=mn(1,3.6f*mn(1,9.5f*QU/h)*d);V a=fl(m.v)/h;a=nz(a+(w-a)*k);if(a!=V())m.v.x=a.x*h,m.v.y=a.y*h;}m.v.z-=24*QU*d*(p.sm&1?.5f:1);}
if(dn){V u(p.hk.x,p.hk.y,0),q=fl(m.v)*d;T t=mt_(m.o,m.o+q),b=mt_(m.o+up(18),m.o+up(18)+q);if(t.h()&&!t.a&&b.h()&&fabsf(t.n.z)<.3f&&(p.sm>>4)<2){V n=nz(fl(t.n));F c=dt(u,n);if(c<-.7071f){u-=n*(2*c);p.hk.x=u.x;p.hk.y=u.y;p.sm+=16;qst(p,1);e[1]=e[2]=e[7]=16*QU;F h=16*QU*sqrtf(mx(0,1-p.hk.z*p.hk.z));m.v.x=u.x*h;m.v.y=u.y*h;pe(eWJ,H(int((atan2f(n.y,n.x)/pi*.5f+.5f)*65535)));}}}ssl();}
}
inline void mvx(){V w=fl(m.f*m.fp+m.r*m.sp);F ws=mn(ln(w),m.ms);w=nz(w);int k=m.p->pk;if(k==pQK)mqk(w,ws);else if(k==pWS||k==pWF)mws(w,ws);else mqu(w,ws);}
inline void mve(int og,F fv){P&p=*m.p;if(p.pk!=pQK)return;if(m.ge>=0&&p.ss<=0){if(og<0)p.e[8]=fv;qrf(p,m.c.b&bJ?1:2);}F q=mn(p.e[5]>0?p.e[5]:9.f,p.e[6]>0?p.e[6]:9.f),z=p.rg<2?.95f*(q>8?1:1-c1(q/1.32f)):0;p.sn=c1((p.rg+z)*.5f);}
inline bool hpt(int k){return k==pVQ||k==pCP||k==pQW;}
inline void hpj(const P&p,C&c){if(!hpt(p.pk))c.b|=bJ;else if(p.gr&&!p.h1)c.b|=bJ;else c.b&=~bJ;}
inline F stf(const P&p,F ty,int&sd,C&c){V h=fl(p.v);F s=ln(h),y=dg(atan2f(h.y,h.x)),e=n8(ty-y);c.r=0;c.f=127;if(s<pd[p.pk].mx*.8f)return ty;if(p.pk==pWF)return y+cl(-10,e,10);if(p.pk==pWS&&fabsf(e)<7)return y;if(e>6)sd=1;if(e<-6)sd=-1;F W=30,q=p.pk==pQW?25.6f:p.pk==pCD?14.4f:16.8f;bool z=p.pk==pVQ||(p.pk==pCP&&fabsf(e)<25);if(z)W=320,q=2.56f;if(p.pk==pQK)W=90,q=18.2f;F o=dg(acosf(c1((W-q)/s)));c.r=(signed char)(sd>0?-127:127);if(!z)c.f=0;return y+sd*(o-(z?45:90));}
