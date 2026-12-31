#pragma once
#include "x.h"
#include <shellapi.h>
inline void so(const char*f,...){char b[600];SYSTEMTIME t;GetLocalTime(&t);int n=snprintf(b,64,"%04d-%02d-%02d %02d:%02d:%02d ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);va_list a;va_start(a,f);vsnprintf(b+n,500,f,a);va_end(a);n=(int)strlen(b);b[n++]='\n';HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);DWORD w_;if(h&&h!=INVALID_HANDLE_VALUE&&WriteFile(h,b,n,&w_,0))return;static FILE*o=fopen("server.log","a");if(o)fwrite(b,1,n,o),fflush(o);}
inline std::atomic<bool>sq_{false};
inline BOOL WINAPI sct(DWORD){sq_=true;Sleep(3000);return TRUE;}
//--server [--port n] [--name s] [--bots n] [--mode n or name] [--map carfentanil|city] [--seed n]
inline int xsrv(const vc<st>&v){static const char*mm[mN]={"ffa","teams","bomb","gladiator","powermatch","crown","gunrace","zone","movement"};int po=PT,bots=11,md=0;bool cf=true;U fs=0;st nm="quarkane-diesel";
fr(i,1,v.size()){st k=v[i];if(i+1>=(int)v.size()){so("%s needs a value",k.c_str());return 2;}st x=v[++i];if(k=="--port")po=atoi(x.c_str());else if(k=="--name")nm=x.substr(0,40);else if(k=="--seed")fs=(U)atoi(x.c_str())&0x7fffffff;else if(k=="--bots")bots=ix(0,im(16,atoi(x.c_str())));else if(k=="--map"){if(x!="carfentanil"&&x!="city"){so("--map is carfentanil or city");return 2;}cf=x=="carfentanil";}else if(k=="--mode"){md=-1;fo(j,mN)if(x==mm[j]||x==std::to_string(j))md=j;if(md<0){so("--mode is ffa teams bomb gladiator powermatch crown gunrace zone movement");return 2;}}else{so("unknown option %s",k.c_str());return 2;}}
if(po<1||po>65535){so("bad port");return 2;}raw_=true;if(cf&&GetProcAddress(GetModuleHandleA("ntdll.dll"),"wine_get_version")){FILE*f=fopen("cf.raw","rb");if(!f){so("wine cannot unpack carfentanil: put cf.raw in this folder, see README");return 2;}fclose(f);}SetConsoleCtrlHandler(sct,TRUE);static Hs h;R r(U(nw()*1e6)^GetTickCount()^GetCurrentProcessId()*2654435761u);U sd=0;bool was[17]={};st who[17];bool id=false;
auto up_=[&]{h.nm=nm;if(!h.go(H(po),bots,(fs?fs:U(r.n(99989)+1))|(cf?0x80000000:0),md))return false;sd=0;return true;};
if(!up_()){so("port %d is taken",po);return 1;}so("\"%s\" on udp %d, %s, %s, %d bots, protocol %u",nm.c_str(),po,mm[md],cf?"carfentanil":"city",bots,PV);double lt=nw(),ls=nw();int tk=0;double bz=0;
while(!sq_){double a=nw();int n=0;fr(i,1,17)n+=h.c[i].on;
if(n){if(id){id=false;h.nx=nw();so("awake");}h.step();}else{h.poll();if(!id&&nw()-ls>2){id=true;so("empty, asleep");if(h.sv->t>6*3600*1000){h.end();if(!up_()){so("port lost");return 1;}so("fresh match");}}}
if(n)ls=nw();if(h.sv->sd!=sd)sd=h.sv->sd,so("map %08x checksum %08x",sd,w.ck);
fr(i,1,17)if(h.c[i].on!=was[i]){was[i]=h.c[i].on;n=0;fr(j,1,17)n+=h.c[j].on;if(was[i])who[i]=h.sv->q[i].nm;so("%s %s (%d playing)",who[i].c_str(),was[i]?"joined":"left",n);}
bz+=nw()-a;if(nw()-lt>300){if(!id)so("load %.0f%%, %d playing, %.0f ticks/s",bz/(nw()-lt)*100,n,(h.sv->tk-tk)/(nw()-lt));lt=nw();tk=h.sv->tk;bz=0;}Sleep(id?15:1);}
so("stopping");h.end();return 0;}
inline vc<st>arv(){int n=0;LPWSTR*a=CommandLineToArgvW(GetCommandLineW(),&n);vc<st>v;fr(i,1,n){char b[256];if(WideCharToMultiByte(CP_ACP,0,a[i],-1,b,256,0,0)<=0)b[0]=0;v.push_back(b);}LocalFree(a);return v;}
