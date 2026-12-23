#include "x.h"
#include "i.h"
LRESULT CALLBACK wp_(HWND h,UINT m,WPARAM a,LPARAM b){switch(m){
case WM_DESTROY:case WM_CLOSE:ui.q=true;return 0;
case WM_INPUT:{RAWINPUT r;UINT n=sizeof r;if(GetRawInputData((HRAWINPUT)b,RID_INPUT,&r,&n,sizeof(RAWINPUTHEADER))!=(UINT)-1&&r.header.dwType==RIM_TYPEMOUSE&&!(r.data.mouse.usFlags&1)&&ui.cp)ui.dx+=r.data.mouse.lLastX,ui.dy+=r.data.mouse.lLastY;break;}
case WM_MOUSEMOVE:ui.mx_=(short)LOWORD(b);ui.my_=(short)HIWORD(b);return 0;
case WM_LBUTTONDOWN:SetCapture(h);ui.ck=ui.dn=true;if(ui.ig)ui.k[VK_LBUTTON]=true;return 0;case WM_LBUTTONUP:ReleaseCapture();ui.dn=ui.k[VK_LBUTTON]=false;return 0;
case WM_RBUTTONDOWN:if(ui.ig)ui.k[VK_RBUTTON]=true;return 0;case WM_RBUTTONUP:ui.k[VK_RBUTTON]=false;return 0;
case WM_MOUSEWHEEL:ui.wh+=(short)HIWORD(a)>0?1:-1;return 0;
case WM_KEYDOWN:case WM_SYSKEYDOWN:ui.key((int)a,true,(b>>30&1)!=0);if(m==WM_SYSKEYDOWN&&a==VK_F4)ui.q=true;return 0;case WM_KEYUP:case WM_SYSKEYUP:ui.key((int)a,false,false);return 0;
case WM_CHAR:ui.chr((int)a);return 0;
case WM_KILLFOCUS:memset(ui.k,0,sizeof ui.k);ui.dn=false;ui.cap(false);return 0;
case WM_SETCURSOR:if(LOWORD(b)==HTCLIENT){SetCursor(ui.cp?0:LoadCursor(0,IDC_ARROW));return 1;}break;
case WM_ERASEBKGND:return 1;}return DefWindowProcA(h,m,a,b);}
HWND win(bool t){SetProcessDPIAware();WNDCLASSA c{};c.lpfnWndProc=wp_;c.hInstance=GetModuleHandleA(0);c.lpszClassName="qd";c.hCursor=LoadCursor(0,IDC_ARROW);RegisterClassA(&c);if(t)return CreateWindowA("qd","qd",WS_POPUP,0,0,1280,720,0,0,c.hInstance,0);RECT r{0,0,1600,900};int W=GetSystemMetrics(SM_CXSCREEN),H_=GetSystemMetrics(SM_CYSCREEN);if(W<1700||H_<1000)r.right=W*3/4,r.bottom=H_*3/4;AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,0);int a=r.right-r.left,b=r.bottom-r.top;return CreateWindowA("qd","quarkane-diesel",WS_OVERLAPPEDWINDOW,(W-a)/2,(H_-b)/2,a,b,0,0,c.hInstance,0);}
void ini(HWND h,bool t){ui.w=h;ui.tst=t;vk.vs=!t&&gv.cf.vy;double a=nw();vk.go(h);lg("vk %.2f",nw()-a);rn.go();lg("rn %.2f",nw()-a);au.vol=gv.cf.vl;au.go(!t);lg("au %.2f",nw()-a);gv.ini();gv.mch(4);lg("up %.2f",nw()-a);}
void svs(const char*n){char b[64];snprintf(b,64,"obj/shot_%s.png",n);rn.sav(b);}
void sht(const char*n){rn.sh_=true;ui.fra();svs(n);}
int xplay(int md,int bots,int secs,int thm){hl=true;gv.cf=Cf();gv.cf.md=md;gv.cf.bots=bots;gv.cf.nm="tester";ini(win(true),true);FILE*f=xf(md?"team":"play");char b[64];if(!md){fo(i,30)ui.fra();sht("menu");static const char*n[]={"","host","join","load","set"};fr(i,1,5){ui.mp=i;fo(j,3)ui.fra();sht(n[i]);}ui.mp=0;}
U sd=thm;gv.h.go(PT+9,bots,sd,md);ui.go("127.0.0.1:27986");ui.ig=true;ui.tc_=[]{int i=gv.c.id;C q;if(!i||!gv.h.sv)return q;q=gv.h.sv->bot(i);gv.vg.x=n8(q.x);gv.vg.y=n8(q.y);C o;o.f=q.f;o.r=q.r;o.b=q.b;o.w=q.w;o.x=gv.vg.x;o.y=gv.vg.y;return o;};
double t0=nw(),lm=t0,ns=t0+4;int fn=0,k=0,al=0;vc<F>ft;double am=0;F pk=0;double rms=0;size_t an=0;double at=t0;static F y[960];int mv=0;size_t mp=0,mb=0,ml=0,mu=0;while(nw()-t0<secs&&gv.c.ph){double a=nw();bool s=a>ns&&k<14;if(s){rn.sh_=true;ns+=(secs-6)/14.;}bool on=gv.c.p.on;ui.fra();if(s){snprintf(b,64,"%s%d",md?"t":"p",k++);svs(b);}else if(gv.c.ph==2&&gv.c.q.size())ft.push_back(F(nw()-a)*1000);fn++;al+=on;mp=std::max(mp,rn.pt[0].size()+rn.pt[1].size());mb=std::max(mb,gv.pb.size());ml=std::max(ml,rn.li.size());mu=std::max(mu,rn.ux.size());while(nw()>at){at+=.01;double q=nw();int c=0;fa(x,au.v)c+=x.on;mv=ix(mv,c);au.mix(y,480);am+=nw()-q;an++;fa(x,y){pk=mx(pk,fabsf(x));rms+=x*x;}}}
if(ft.empty())ft.push_back(0);std::sort(ft.begin(),ft.end());double sm=0;fa(x,ft)sm+=x;fprintf(f,"ph %d er %s frames %d avg %.2fms p50 %.2f p99 %.2f max %.2f alive %.2f | snd voices %d blk %.3fms peak %.2f rms %.4f | part %d beams %d lights %d ui %d | misp %d rep %d cmds %u kf %d score %d\n",gv.c.ph,gv.c.er.c_str(),fn,sm/ft.size(),ft[ft.size()/2],ft[ft.size()*99/100],ft.back(),al/F(fn),mv,am/mx(1,F(an))*1000,pk,sqrt(rms/mx(1,F(an)*960)),(int)mp,(int)mb,(int)ml,(int)mu,gv.c.misp,gv.c.rep,gv.c.sq,(int)gv.kf.size(),gv.h.sv?gv.h.sv->q[gv.c.id].sc:0);
if(!md){ui.ig=false;ui.mp=0;fo(j,3)ui.fra();sht("esc");ui.ig=true;ui.k[VK_TAB]=true;fo(j,3)ui.fra();sht("tab");}ui.lv();fo(j,3)ui.fra();vkDeviceWaitIdle(vk.d);fprintf(f,"ok\n");fclose(f);au.end();return 0;}
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR l,int){WSADATA d;WSAStartup(0x202,&d);timeBeginPeriod(1);st a=l;if(a.substr(0,2)=="--"){SetErrorMode(3);std::thread([]{Sleep(200000);TerminateProcess(GetCurrentProcess(),99);}).detach();}if(a=="--sim")return xsim();if(a=="--net")return xnet();if(a=="--play")_exit(xplay(0,11,40,7));if(a=="--team")_exit(xplay(1,15,30,13));
gv.cf.ld();HWND h=win(false);GetWindowRect(h,&ui.rc);ini(h,false);ShowWindow(h,SW_SHOW);SetForegroundWindow(h);if(gv.cf.fs)ui.ful(true);RAWINPUTDEVICE r{1,2,0,h};RegisterRawInputDevices(&r,1,sizeof r);
while(!ui.q){MSG m_;while(PeekMessageA(&m_,0,0,0,PM_REMOVE)){TranslateMessage(&m_);DispatchMessageA(&m_);}ui.fra();}
gv.cf.sv();ui.cap(false);gv.c.bye();gv.h.end();ShowWindow(h,SW_HIDE);au.end();vkDeviceWaitIdle(vk.d);_exit(0);}
