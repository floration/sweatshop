#pragma once
#include "a.h"
enum{wNO,wLE,wYO,wSW,wMA,wEC,wHA,wPI,wGL,wPR,wBO,wME,wSE,wSP,wBA,wTE,wLO,wOR,wVO,wLS,wMO,wFR,wBE,wJA,wNE,wAN,wCY,wLC,wHM,wKN,wBT,wSA,wKA,wSR,wSY,wKU,wSG,wSO,w9M,wBU,wXB,wSN,wSC,wBB,wLA,wLN,wST,wMG,wBZ,wAS,wFM,wPS,wSM,wRG,wMN,wRI,wRL,wBL,wCF,wDE,wCD,wWD,wRB,wDO,wBS,wRN,wN};const int wG0=wSG;
enum{gNO,gAX,gMR,gFL,gRO,gSH,gMK,gFZ,gBT,gTU,gPU,gN};
enum{pNO,pHO,pMI,pWH,pJE,pCO,pBA,pSD,pGH,pVA,pTI,pBK,pDE,pIL,pM,pCD=pM,pVQ,pCP,pQW,pWS,pWF,pQK,pN};enum{cNO,cBR,cAS,cSN,cME,cDE,cTA,cRU,cTR,cRE,cGA,cMC,cN};
enum{dVO=100,dCR,dTE,dSU};
enum{b1=1,b2=2,bJ=4,bK=8,bR=16,bG=32};
enum{eJU,eDA,eWJ,eAJ,eBL,eCJ,eJP,eSL,eFA,eFI,eRE,eNA,eWA,eWD,eZI,eZO,eSN,eMX,eGU,eDI,ePN,eBO,eDM,eHT,eBM,eFX,eOB,eRS,eTX,eSD,eXP,eGR,eCK,eCH,eRM,eBJ,ePO,eIL,eN};
enum{sDI,sDQ,sIN,sOU,sID,sFI,sSA,sRL,sST,sCK,sTH};
const F GV=850,VH=30;const int ZT=60,TK=8;const V b0(-16,-16,-24),b9(16,16,40);
struct D{const char*n;B c;int cl,rl,si,rf,rg;B sa;F dm,ss,kb,sr,nd,nk,sp,g,rs,sd,r0,r1,ry;int rc;B st;};
inline const D wd[wN]={{""},
{"leech",0,0,0,150,260,95,0,14,1,10,0,0,0,0,0,0,.17f,0,0,0,1500},
{"yoyo",0,0,0,150,550,400,1,20,1,35,0,0,0,1500,0,0,0,0,0,0,1500},
{"swapper",3,3,1700,300,600,2500,1,38,1,0,0,0,0,1900,0,0,0,165,135,10,1500},
{"magnet",3,3,2000,300,750,1100,1,28,1,0,0,0,0,0,0,0,0,110,90,10,1500},
{"echo",2,8,1700,350,280,5000,0,16,1,15,0,0,0,3200,0,0,0,143,117,15,1500},
{"haunt",2,4,2000,350,750,1900,0,34,1,30,0,0,0,1150,0,0,0,187,153,15,1500},
{"pinball",2,4,1900,350,520,7000,1,27,.5f,60,0,0,0,1000,.35f,1,0,198,162,15,1500},
{"glue",2,5,2000,350,500,5000,0,22,1,0,0,0,0,1200,1,0,0,176,144,15,1500},
{"prism",1,6,2000,350,700,5000,0,92,1,50,0,28,0,0,0,0,0,165,135,20,1500},
{"boomerang",3,1,2500,150,400,4000,1,40,1,40,0,0,0,1500,0,0,0,99,81,20,1500},
{"meteor",2,2,2100,500,800,4000,1,88,.7f,130,225,14,50,0,0,0,0,132,108,10,1500},
{"serpent",1,4,650,750,900,6000,0,56,.7f,100,140,10,50,1050,0,0,0,220,180,10,1500,1},
{"splitter",1,10,1900,350,330,1600,0,16,1,20,0,0,0,1900,0,0,0,132,108,20,1500},
{"balloon",3,3,2000,150,420,1500,1,32,1,0,0,0,0,1900,.15f,0,0,88,72,10,1500},
{"tesla",1,45,2200,350,100,760,0,4.2f,1,4,0,2.6f,0,0,0,0,0,13.2f,10.8f,14,1500},
{"longshot",1,4,2000,600,900,9001,0,100,1,80,0,18,0,0,0,0,0,286,234,5,1500},
{"orbit",1,6,1300,300,140,2000,0,40,1,30,0,16,0,2400,0,0,0,22,18,5,1500},
{"voodoo",3,2,2200,150,600,2000,1,32,1,5,0,0,0,2800,0,0,0,110,90,10,1500},
{"leash",2,2,2000,300,650,1500,1,28,1,0,0,0,0,2400,0,0,0,187,153,10,1500},
{"mousetrap",3,3,2600,150,450,30000,1,40,1,0,0,0,0,900,1,0,0,66,54,10,1500},
{"frog",3,2,2600,150,560,7000,1,38,.5f,110,125,10,50,700,1,0,0,77,63,10,1500},
{"bees",2,3,2300,350,800,4500,1,5.5f,1,6,0,0,0,650,0,.8f,.25f,121,99,15,1500},
{"jackpot",1,12,1800,350,300,5000,0,22,.5f,25,125,8,20,2800,0,0,0,143,117,25,1500},
{"needle",4,24,1500,350,85,2200,0,3.9f,0,4,0,0,0,1300,0,0,.035f,40,20,30,1000},
{"anvil",4,1,1300,500,300,6000,1,62,.3f,110,225,10,50,1050,1,0,0,110,90,20,500},
{"cyclone",4,1,2700,350,400,650,1,60,.5f,130,190,10,60,850,0,0,0,80,70,10,500},
{"lance",4,3,1900,550,350,9001,0,90,1,120,0,15,20,0,0,0,0,120,100,15,500},
{"hammer",4,0,0,350,800,170,0,40,1,110,0,15,0,0,0,0,0,0,0,0,500},
{"knife",0,0,0,100,340,70,0,24,1,10,0,95,0,0,0,0,0,0,0,0,500},
{"bat",0,0,0,200,700,90,0,34,1,280,0,0,0,0,0,0,0,0,0,0,500},
{"sawblade",0,0,0,250,72,78,0,7,1,0,0,0,0,0,0,0,0,0,0,0,500},
{"katana",0,0,0,150,620,105,0,33,1,25,0,0,0,0,0,0,0,0,0,0,500},
{"spear",0,0,0,200,820,175,0,38,1,70,0,0,0,0,0,.03f,0,0,0,0,500},
{"scythe",0,0,0,250,820,110,0,38,1,50,0,0,0,0,0,0,0,0,0,0,500},
{"knuckles",0,0,0,100,235,62,0,16,1,12,0,36,0,0,0,0,0,0,0,0,500},
{"shotgun",2,5,2100,300,850,9001,1,9.4f,1,17,0,0,0,0,0,0,.075f,198,162,20,1500},
{"sawn-off",2,2,1450,200,240,9001,1,9.5f,1,15,0,0,0,0,0,0,.115f,264,216,25,1500},
{"9mm",2,12,1300,150,150,9001,1,13,1,8,0,0,0,0,0,0,.008f,55,45,10,1500},
{"burst",1,8,1700,300,490,9001,1,12.4f,1,10,0,0,0,0,0,0,.014f,132,108,15,1500},
{"crossbow",1,1,1300,250,300,5000,1,80,1,45,0,0,0,3400,.15f,0,0,132,108,10,1500},
{"sniper",1,4,2500,650,1250,9001,1,80,1,70,0,0,0,0,0,0,0,264,216,5,1500},
{"scout",1,6,1800,250,620,9001,1,42,1,30,0,0,0,0,0,0,0,165,135,10,1500},
{"bubble",2,18,1700,250,135,2600,0,19,1,6,0,0,0,1250,-.03f,0,.06f,44,36,15,1500},
{"laser",1,60,1900,300,64,9001,0,4,1,1,0,0,0,0,0,0,0,6,4,3,1500},
{"launcher",2,4,2300,300,600,1500,1,72,.5f,100,180,10,50,1400,1,.5f,0,143,117,15,1500},
{"sticky",1,6,2200,350,400,9000,1,70,.5f,100,175,10,50,1450,1,0,0,110,90,15,1500},
{"minigun",1,90,3000,750,68,9001,0,7,1,5,0,0,0,0,0,0,.032f,24,16,20,1500},
{"bazooka",4,3,2100,450,850,6000,1,82,.5f,130,180,12,60,1650,0,0,0,220,180,15,500},
{"assault",1,24,2100,300,135,3000,0,14.5f,.5f,18,75,6,8,3000,0,0,.012f,38,30,18,1500},
{"flamer",1,70,2200,300,64,480,0,5.2f,1,1,0,0,0,1080,-.12f,0,.06f,8,6,6,1500},
{"pistol",1,10,1500,150,210,3000,1,20,1,15,0,0,0,2800,0,1,0,77,63,15,1500},
{"smg",1,32,1400,200,74,9001,0,7.4f,1,3,0,0,0,0,0,0,.028f,26,20,18,1500},
{"roadgun",1,7,1700,300,300,9001,1,23,1,12,0,0,0,0,0,0,.006f,110,90,15,1500},
{"mine",3,2,2600,150,500,40000,1,64,.5f,130,150,10,60,950,1,0,0,66,54,10,1500},
{"rifle",1,18,2000,350,190,3000,0,18,1,12,0,0,0,4200,0,0,.004f,66,54,12,1500},
{"rail",4,2,2300,650,1200,9001,1,68,1,90,0,0,0,0,0,0,0,242,198,10,500},
{"blaster",2,4,2000,300,780,900,1,8,1,14,0,0,0,2800,0,1,.075f,187,153,20,1500},
{"coffin",4,1,2000,750,450,2600,1,58,1,170,0,0,0,1250,.8f,0,0,220,180,15,500},
{"deagle",2,7,1700,250,420,9001,1,8,1,9,0,0,0,0,0,0,.01f,198,162,20,1500},
{"cards",1,8,1600,250,520,1800,0,13,1,5,0,0,0,2500,0,0,.045f,66,54,15,1500},
{"wand",1,9,1600,250,320,3000,0,25,1,10,0,0,0,3600,0,0,.004f,55,45,12,1500},
{"hat",2,4,2200,350,650,4500,1,32,1,60,0,0,0,700,1,.4f,.14f,99,81,15,1500},
{"doves",2,4,2100,350,800,3500,1,13,1,8,0,0,0,1050,0,0,.12f,66,54,15,1500},
{"box-saw",4,3,2200,450,900,5000,1,30,1,60,0,0,0,1700,0,1,0,165,135,15,500},
{"rings",1,6,1800,300,420,4000,1,25,1,15,0,0,0,2300,0,1,0,77,63,12,1500}};
enum{fHD=1,fPO=2,fBU=4,fPI=8,fST=32,fPX=64,fSP=128,fRO=256,fMK=512,fSL=1024,fFN=2048,fBK=4096,fDI=8192,fFO=16384};
struct Gx{B k,n;int f;F hm,hl;B nb;V c;F tw,sc,sn;const char*pj,*tr,*hf,*hs,*h;};
inline const Gx gx[wN-wG0]={
{1,10,fFO,1,0,0,V(1,.75f,.35f),1.6f,1,0,"longshot_beam","","","","TEN PELLETS. SHOVES HARD UP CLOSE"},
{1,14,fFO,1,0,0,V(1,.6f,.25f),1.6f,1,0,"longshot_beam","","","","TWO BARRELS. THROWS YOU BACKWARDS, SO USE IT TO JUMP"},
{1,1,fHD|fPO,1.6f,0,0,V(.5f,1,.2f),1.4f,1,0,"longshot_beam","","","","POISONED BULLETS. HEADSHOTS COUNT"},
{1,3,fHD|fBK,1.4f,0,0,V(1,.8f,.4f),1.8f,1,0,"longshot_beam","","","","THREE BULLETS AT ONCE. HALF AGAIN AS MUCH IN THE BACK"},
{2,1,fHD,3,0,0,V(1,1,1),3,1,0,"loadout/crossbow/projectile","loadout/crossbow/trail","loadout/crossbow/impale","loadout/crossbow/impale","ONE HEAVY BOLT. A HEADSHOT KILLS"},
{1,1,fHD,3,0,0,V(1,.75f,.3f),5,1,0,"longshot_beam","","loadout/longshot/hit","","RIGHT MOUSE ZOOMS. A HEADSHOT KILLS"},
{1,1,fHD|fMK,1.5f,0,0,V(1,.25f,.2f),3,1,0,"longshot_beam","","","","RIGHT MOUSE ZOOMS. WHOEVER YOU HIT TAKES 30% MORE FROM EVERYONE FOR 5 SECONDS"},
{2,1,0,1,3,0,V(.5f,.8f,1),0,.75f,0,"loadout/pinball/glow","","loadout/bubble/explosion","loadout/bubble/explode","SLOW BUBBLES. HEAL TEAMMATES THEY TOUCH AND YOU WHEN THEY HIT AN ENEMY"},
{1,1,0,1,1.5f,0,V(.3f,1,.45f),5,1,0,"longshot_beam","","","","A STEADY BEAM THAT HEALS YOU WHILE IT HURTS THEM"},
{2,1,fSP,1,0,99,V(1,.6f,.1f),6,1,700,"loadout/launcher/projectile","loadout/launcher/trail","loadout/_effects/explosion","loadout/rocket/explode","BOUNCES, THEN BREAKS INTO FOUR SMALLER BOMBS"},
{2,1,fST,1,0,0,V(1,.15f,.05f),5,1,500,"loadout/sticky/projectile","loadout/sticky/trail","loadout/sticky/explosion","loadout/sticky/explode","STICKS TO WALLS AND PEOPLE, EXPLODES AFTER A SECOND"},
{1,1,0,1,0,0,V(1,.8f,.35f),1.6f,1,0,"longshot_beam","","","","NINETY BULLETS, NO AIM"},
{2,1,0,1,0,0,V(1,.5f,.1f),10,1,400,"loadout/bazooka/rocket","loadout/bazooka/trail","loadout/_effects/explosion","loadout/rocket/explode","A BIG ROCKET. GOOD FOR JUMPING"},
{2,1,0,1,0,0,V(.35f,.6f,1),5,.55f,0,"loadout/pinball/glow","loadout/assault/trail","loadout/assault/explosion","loadout/assault/explode","EVERY SHOT IS A TINY EXPLOSION"},
{2,1,fBU,1,0,0,V(1,.35f,.04f),0,1,0,"loadout/pinball/glow","","","","SHORT RANGE. SETS PEOPLE ON FIRE"},
{2,1,fHD,1.4f,0,3,V(1,.9f,.3f),5,.35f,0,"loadout/pinball/glow","loadout/pistol/trail","loadout/pistol/bounce","loadout/_sounds/bullet_impact","BULLETS BOUNCE THREE TIMES, 10 MORE DAMAGE EACH TIME"},
{1,1,0,1,0,0,V(1,.8f,.4f),1.4f,1,0,"longshot_beam","","","","SPRAYS FAST. RELOADS FAST"},
{1,1,fSL,1,0,0,V(.7f,.85f,1),2.4f,1,0,"longshot_beam","","","","EVERY HIT SLOWS THEM FOR A SECOND"},
{2,1,fPX,1,0,0,V(1,.12f,.05f),4,1,300,"loadout/mine/projectile","","loadout/_effects/explosion","loadout/rocket/explode","STICKS ANYWHERE AND WAITS FOR SOMEONE TO COME CLOSE. 3 AT A TIME"},
{2,1,fHD,1.3f,3,0,V(.75f,1,.8f),4,1,0,"loadout/rifle/projectile","loadout/rifle/trail","loadout/needle/hit","loadout/_sounds/bullet_impact","EVERY HIT HEALS YOU 3"},
{1,1,fPI|fHD,1.3f,0,0,V(.6f,1,.75f),12,1,0,"longshot_beam","","","","GOES THROUGH EVERYBODY IN THE LINE"},
{2,9,0,1,0,1,V(1,.35f,.15f),4,.35f,0,"loadout/pinball/glow","loadout/blaster/trail","loadout/blaster/hit","loadout/_sounds/bullet_impact","NINE HOT PELLETS THAT BOUNCE ONCE"},
{2,1,fPI|fRO,1,0,255,V(.6f,.3f,1),14,1,0,"loadout/coffin/projectile","","loadout/haunt/hit","loadout/anvil/slam","A COFFIN. SLIDES THROUGH EVERYBODY AND NAILS THEM TO THE FLOOR FOR A SECOND"},
{1,1,fDI|fHD,1.3f,0,0,V(1,.8f,.2f),3,1,0,"longshot_beam","","","","ROLLS A DIE EVERY SHOT. EIGHT DAMAGE TIMES WHATEVER COMES UP"},
{2,5,fFN|fHD,1.5f,0,0,V(1,1,1),3,1,0,"loadout/cards/projectile","","loadout/splitter/hit","loadout/_sounds/bullet_impact","FIVE CARDS IN A FAN. HEADSHOTS COUNT"},
{2,1,0,1,0,0,V(1,1,1),5,.5f,0,"loadout/pinball/glow","loadout/pistol/trail","perks/illusion/spark","loadout/voodoo/hurt","A RANDOM SPELL EVERY SHOT. BURNS, POISONS, SLOWS, ROOTS OR MARKS THEM"},
{2,2,fFN,1,0,9,V(1,1,1),0,1,0,"loadout/hat/projectile","","loadout/doves/feathers","loadout/frog/ribbit","TWO RABBITS THAT HOP AFTER PEOPLE AND BITE"},
{2,3,fFN,1,0,0,V(1,1,1),0,1,0,"loadout/doves/projectile","","loadout/doves/feathers","loadout/_sounds/bullet_impact","THREE DOVES THAT FIND PEOPLE BY THEMSELVES"},
{2,1,fPI,1,0,2,V(.8f,.9f,1),5,1,1400,"loadout/box-saw/projectile","","loadout/splitter/hit","loadout/anvil/slam","SAWS THEM IN HALF. TAKES HALF THE HEALTH THEY HAVE LEFT, GOES THROUGH EVERYBODY"},
{2,1,fPI,1,0,3,V(1,.8f,.3f),4,1,900,"loadout/rings/projectile","","perks/illusion/spark","loadout/_sounds/bullet_impact","LINKS EVERYONE IT HITS FOR 6 SECONDS. HURT ONE AND THE OTHERS TAKE HALF OF IT"}};
inline V pel(H e,int j,F s){R r(e*31u+j*977u+1);return r.d2()*s;}inline bool zo(int w){return w==wLO||w==wSN||w==wSC;}
inline F rcg(int w){switch(w){case wFM:return 430;case wSG:return 750;case wSO:return 450;case wBB:return 1000;case wBL:return 800;case wCF:return 700;case wMN:return 350;case wTE:case wHM:return wd[w].rg;}return 1e9f;}
inline bool mel(int w){return w>0&&w<wN&&(!wd[w].c||w==wHM);}
struct GD{const char*n;int us,si,ut,ck,so;F dm,kb,nd,nk,sr;int to;F sp,ns,g,rs;};
inline const GD gd[gN]={{""},{"axe",2,150,50,700,450,60,100,30,0,0,5000,2500,2000,1,1},{"martyr",1},{"flash",2,150,50,1200,450,10,80,0,120,300,1500,1500,1000,1,.5f},{"rocket",2,0,200,0,100,10,100,10,50,120,10000,1400,1400,.25f,0},{"shuriken",4,0,150,0,250,25,60,0,0,0,5000,4000,4000,0,0},{"medkit",1,100,200,0,100},{"frost",2,150,50,900,450,8,0,0,0,240,2500,1700,1100,1,.4f},{"booster",3,50,120,0,50},{"turret",1,150,150,0,200,5,4,0,0,0,20000,650,650,1,.1f},{"pulse",2,50,120,0,50}};
struct PD{const char*n;F h;V s;F w,mx,ss,ga,aa,fr;};
inline const PD pd[pN]={{""},{"hooligan",100,V(1),1,400,400,24,.5f,16},{"midget",70,V(.8f,.8f,.75f),.6f,420,420,18,.5f,16},{"wheel",90,V(.9f),.9f,1000,1000,1.9f,.1f,2.5f},{"jetpack",80,V(1),1,300,300,6,.5f,4.5f},{"courier",75,V(1),.8f,440,440,26,.8f,14},{"bastion",140,V(1),1.8f,320,300,15,.35f,16},{"spider",85,V(1),.9f,420,420,22,.7f,15},{"ghost",80,V(1),.8f,420,420,24,.6f,16},{"vampire",85,V(1),1,415,415,24,.6f,16},{"chrono",90,V(1),1,410,410,24,.55f,16},{"berserk",110,V(1),1.2f,370,360,22,.5f,16},{"boomer",110,V(1),1.3f,365,355,20,.5f,16},{"illusion",85,V(1),.9f,420,420,22,.6f,15},{"diesel",100,V(1),1,400,400,24,.5f,16},{"quake3",100,V(1),1,320,320,10,1,6},{"cpm",100,V(1),1,320,320,15,1,8},{"quakeworld",100,V(1),1,320,320,10,10,4},{"warsow",100,V(1),1,320,320,12,1,8},{"warfork",100,V(1),1,320,320,12,1,8},{"quark",100,V(1),1,337.8f,337.8f,16,22,7}};struct Kc{const char*n,*h;B m[5],w[5],g[5],pk;};inline const Kc kc[cN]={{"NOBODY",""},{"BRUISER","MELEE HITS 30% HARDER",{wKU,wBT,wHM,wSA,wKA},{wSG,wTE,wLS,wMA,wSO},{gAX,gPU,gBT,gMK,gMR},pBK},{"ASSASSIN","A KILL REFILLS STAMINA AND GIVES 20 HEALTH",{wKN,wKA,wYO,wKU,wSR},{w9M,wXB,wNE,wVO,wBU},{gSH,gFL,gBT,gAX,gFZ},pGH},{"SNIPER","HEADSHOTS HIT 30% HARDER",{wSR,wKN,wYO,wBT,wLE},{wLO,wSN,wEC,wSC,wLC},{gFL,gTU,gSH,gFZ,gBT},pSD},{"MEDIC","YOU AND TEAMMATES CLOSE TO YOU HEAL",{wYO,wLE,wSY,wSA,wKN},{wBB,wPR,wBE,wLA,wBA},{gMK,gFL,gPU,gFZ,gTU},pCO},{"DEMOMAN","YOUR OWN EXPLOSIONS BARELY HURT YOU",{wBT,wHM,wKU,wSR,wSA},{wSE,wLN,wST,wME,wFR},{gRO,gMR,gBT,gTU,gAX},pDE},{"TANK","15 MORE HEALTH",{wSA,wHM,wSR,wBT,wSY},{wMG,wBZ,wFM,wAS,wAN},{gAX,gMK,gPU,gTU,gMR},pBA},{"RUNNER","RELOADS 40% FASTER",{wKA,wKN,wYO,wBT,wKU},{wSM,wPS,wOR,wPI,wBO},{gBT,gSH,gRO,gFL,gPU},pWH},{"TRAPPER","TRAPS, GLUE AND MINES LAST TWICE AS LONG",{wLE,wSR,wSY,wYO,wHM},{wRG,wMN,wGL,wMO,wCY},{gTU,gFZ,gRO,gAX,gMK},pTI},{"REAPER","EVERY KILL ADDS 10 MAX HEALTH, UP TO 50",{wSY,wLE,wKA,wSA,wKN},{wRI,wBL,wHA,wRL,wCF},{gAX,gSH,gMR,gMK,gFZ},pVA},{"GAMBLER","A RANDOM CLASS ABILITY EVERY LIFE, HITS 15% HARDER",{wKN,wKA,wLE,wHM,wKU},{wDE,wJA,wCD,wSW,wSP},{gSH,gRO,gMR,gMK,gPU},pHO},{"MAGICIAN","ONE HIT IN SEVEN TURNS INTO FEATHERS",{wYO,wKN,wSA,wLE,wKA},{wWD,wDO,wBS,wRB,wRN},{gFL,gFZ,gSH,gBT,gPU},pIL}};
inline int ixo(const B*a,int v){fo(i,5)if(a[i]==v)return i;return -1;}inline bool okl(const B*l,int c){if(c<1||c>=cN)return false;const Kc&k=kc[c];if(ixo(k.m,l[0])<0||ixo(k.g,l[6])<0||l[4])return false;fo(i,3){if(ixo(k.w,l[1+i])<0)return false;fo(j,i)if(l[1+i]==l[1+j])return false;}return true;}inline void dfl(B*l,int c){const Kc&k=kc[c];l[0]=k.m[0];fo(i,3)l[1+i]=k.w[i];l[4]=0;l[5]=k.pk;l[6]=k.g[0];l[8]=B(c);}
inline const char*ghl[gN]={"","TWO THROWING AXES. HOLD TO THROW HARDER","YOU EXPLODE AFTER TWO AND A HALF SECONDS","BLINDS WHOEVER LOOKS AT IT","TWO ROCKETS FROM YOUR HAND","FOUR FAST STARS","45 HEALTH FOR YOU, 25 FOR TEAMMATES NEAR YOU","FREEZES EVERYONE CLOSE TO HALF SPEED","THREE BIG JUMPS","SHOOTS PEOPLE BY ITSELF FOR 9 SECONDS","SHOVES EVERYONE AWAY AND WIPES OUT SHOTS IN THE AIR"};
inline const char*phl[pN]={"","DASH AND WALL JUMP","SMALL. CLIMBS WALLS","ROLLS FAST AND KEEPS ITS SPEED","FLIES","AIR JUMP AND BLINK","SHIELD AND GROUND SLAM","HOLD SHIFT TO SWING ON A WEB","SHIFT TURNS YOU INVISIBLE. HOLD JUMP TO GLIDE","SHIFT POUNCES. DAMAGE YOU DO HEALS YOU","SHIFT DROPS A BEACON, SHIFT AGAIN GOES BACK TO IT WITH YOUR OLD HEALTH","FASTER AND STRONGER WHEN HURT. HOLD SHIFT TO RAM","SHIFT BLASTS YOU INTO THE AIR. EXPLODES WHEN KILLED","SHIFT VANISHES YOU AND LEAVES A FAKE ONE. IT BLINDS WHOEVER HITS IT","DASH AND WALL JUMP","STRAFE JUMPS","AIR CONTROL AND DOUBLE JUMPS","BUNNY HOPS WITHOUT A LIMIT","DASH, WALL JUMP, SKIM CORNERS","DASH, WALL JUMP, STEER WITH W","TWO DASHES AND A GRAPPLE"};
inline const char*whl(int w){switch(w){case wLE:return"HEALS YOU A LITTLE ON EVERY HIT";case wYO:return"HOLD IT OUT AND STEER IT";case wKN:return"FAST. HUGE DAMAGE IN THE BACK. YOU RUN FASTER HOLDING IT";case wBT:return"SENDS PEOPLE FLYING";case wSA:return"HOLD TO GRIND. SLOWS WHOEVER IS IN IT";case wKA:return"EVERY SWING DASHES FORWARD";case wSR:return"LONG REACH. HEADSHOTS COUNT";case wSY:return"HITS EVERYONE AROUND YOU AND HEALS FOR EACH";case wKU:return"EVERY THIRD HIT IS AN UPPERCUT";case wHM:return"HITS HARD IN FRONT AND KNOCKS SHOTS BACK";case wSW:return"SWAPS PLACES WITH WHOEVER IT HITS";case wMA:return"YANKS PEOPLE TO YOU, OR YOU TO A WALL";case wEC:return"EVERY SHOT REPEATS ITSELF TWICE";case wHA:return"A GHOST THAT CHASES THEM THROUGH WALLS";case wPI:return"EVERY BOUNCE MAKES IT FASTER AND STRONGER";case wGL:return"LEAVES A PUDDLE NOBODY CAN RUN THROUGH";case wPR:return"A BEAM THAT BOUNCES OFF WALLS";case wBO:return"COMES BACK";case wME:return"DROPS A METEOR WHERE YOU POINT";case wSE:return"A ROCKET YOU STEER";case wSP:return"ONE SHOT TURNS INTO EIGHT";case wBA:return"FLOATS THEM INTO THE SKY";case wTE:return"LIGHTNING THAT JUMPS TO THE NEXT GUY";case wLO:return"RIGHT MOUSE ZOOMS. STRONGER THE FARTHER IT FLIES, GOES THROUGH WALLS";case wOR:return"HOLD TO CIRCLE BLADES AROUND YOU, LET GO TO THROW THEM";case wVO:return"WHAT HURTS YOU HURTS THEM";case wLS:return"TIES THEM TO A WALL";case wMO:return"SNAPS SHUT ON WHOEVER STEPS IN IT";case wFR:return"HOPS AFTER PEOPLE AND EXPLODES";case wBE:return"FIVE ANGRY BEES";case wJA:return"MIGHT BE COINS, BOMBS, HEALTH OR NOTHING";case wNE:return"SEVEN NEEDLES IN ONE GUY AND HE BURSTS";case wAN:return"AN ANVIL. HIGHER IS BETTER";case wCY:return"SUCKS EVERYONE IN, THEN BLOWS UP";case wLC:return"HOLD TO CHARGE. GOES THROUGH PEOPLE";}return w>=wG0&&w<wN?gx[w-wG0].h:"";}
struct C{U s=0,t=0;signed char f=0,r=0;H b=0,p=0;B ms=TK,w=0;F x=0,y=0;H e()const{return H(s*40503u>>4);}};
struct P{V o,v,a;F sn,ss,jb;Z nf,ns,zt,wt;B gr,h1,h2,sm;B w[5],am[5];B wp,pw,lw,gt,ga,ug,pg,ws,pk,on;Z fz,zz;V hk;B cl,rg,z1,z2;F e[9];};inline F rag(const P&p){return p.pk==pBK?p.rg/255.f:0;}inline bool hkd(const P&p){return p.pk==pQK?(p.sm&1)!=0:(p.pk==pSD||p.pk==pTI)&&p.sm==1;}inline bool hid(const P&p){return(p.pk==pGH||p.pk==pIL)&&p.sm==1;}
struct Bd{V o,mn,mx;B on=0,tm=0,e=0;};
struct Ev{int k=0,e=0;Q p=0;V o,a;st x;};
inline Bd*bd=0;inline std::function<void(int,Q)>pe;inline std::function<void(int,int,bool)>pu;
T wt(V a,V l,V h,V b,int k);
inline F cap(V a,V b,V p,F h0,F h1,F r,V&n){V d=b-a;F be=2;auto sp=[&](V c){V m=a-c;F A=l2(d),B_=dt(m,d),C_=l2(m)-r*r;if(C_<=0){be=0;n=nz(m);return;}F q=B_*B_-A*C_;if(q<0||A<=0)return;F t=(-B_-sqrtf(q))/A;if(t>=0&&t<=1&&t<be){be=t;n=nz(a+d*t-c);}};
V m=a-p;F A=d.x*d.x+d.y*d.y,B_=m.x*d.x+m.y*d.y,C_=m.x*m.x+m.y*m.y-r*r;if(A>1e-9f){F q=B_*B_-A*C_;if(q>=0){F t=(-B_-sqrtf(q))/A,z=m.z+d.z*t;if(t>=0&&t<=1&&z>=h0&&z<=h1){be=t;n=nz(fl(m+d*t));}}}if(C_<=0&&m.z>=h0&&m.z<=h1){n=nz(-d);return 0;}sp(p+up(h0));sp(p+up(h1));return be;}
inline F bx(V a,V d,V l,V h,V&n){F t0=-1,t1=1;int k=-1;bool in=true;fo(i,3){if(a[i]<=l[i]||a[i]>=h[i])in=false;if(fabsf(d[i])<1e-9f){if(a[i]<=l[i]||a[i]>=h[i])return 2;continue;}F u=(l[i]-a[i])/d[i],w=(h[i]-a[i])/d[i];if(u>w)std::swap(u,w);if(u>t0){t0=u;k=i;}t1=mn(t1,w);}if(in)return -1;if(t0>=t1||k<0||t0<-.0001f)return 2;n=V();n[k]=d[k]>0?-1.f:1.f;return mx(0,t0);}
inline T tr(V a,V l,V h,V b,int ig,int k,int tm=0,Bd*q=bd){T t;if(k&13)t=wt(a,l,h,b,k);else t.e=b;if((k&2)&&q){V d=b-a;bool pt=l==h;fo(i,16)if(q[i].on&&i+1!=ig&&(!tm||q[i].tm!=tm)){V n;F f;Bd&y=q[i];if(pt){F r=y.mx.x;f=cap(a,b,y.o,y.mn.z+r,y.mx.z-r,r,n);}else{f=bx(a,d,y.o+y.mn-h,y.o+y.mx-l,n);if(f<0)continue;}if(f<t.f){t.f=f;F L=ln(d);if(!pt&&L>0)t.f=mx(0,f-.03125f/L);t.n=n;t.i=i+1;t.a=0;t.e=a+d*t.f;}}}return t;}
inline T tp(V a,V b,int ig,int k,Bd*q=bd){return tr(a,V(),V(),b,ig,k,0,q);}
inline V cv(V v,V n){F d=dt(v,n);return v-n*(d<0?d*1.0001f:d/1.0001f);}
struct L{P*p;C c;V o,v,po,f,r,u,gp,l,h;F d,fp,sp,ms,ga,aa,fr;int ge,tm,id,la;F stp;};
inline L m;inline bool ldr=false;
inline T mt_(V a,V b){return tr(a,m.l,m.h,b,m.id,15,m.tm);}
inline F n2(V&v){F l=lh(v);if(l>0)v.x/=l,v.y/=l;return l;}
inline int sl(){V q[5];F rt=m.d;int bk=0,n=0;V lv=m.o;if(m.ge>=0&&m.gp.z==1&&m.v.z<0)m.v.z=0;fo(mv,4){T t=mt_(m.o,m.o+m.v*rt);if(t.a){m.o=lv;return 2;}if(t.f>0)m.o=lv=t.e;if(!t.h())break;bk|=1;if(t.n.z<.05f)bk|=4;rt-=t.f*rt;bool s=false;fo(i,n)if(dt(t.n,q[i])>.95f){m.v+=t.n;s=true;break;}if(s)continue;if(n>=5){m.v=V();return 2;}q[n++]=t.n;fo(i,n){if(dt(m.v,q[i])>=.05f)continue;m.v=cv(m.v,q[i]);fo(j,n){if(j==i||dt(m.v,q[j])>=.05f)continue;m.v=cv(m.v,q[j]);if(dt(m.v,q[i])>=.05f)continue;V d=nz(cx(q[i],q[j]));m.v=d*dt(d,m.v);fo(k,n){if(k==j||k==i||dt(m.v,q[k])>=.05f)continue;m.v=V();break;}}}}return bk;}
inline void ssl(){V io=m.o,iv_=m.v;int bk=sl();if(!bk)return;struct{V e,v,n;}q[5]={{m.o,m.v,V()}};int n=1;fo(i,4){F s=(i+1)/4.f*18;T u=mt_(io,io+up(s));if(!i&&u.f==0)break;m.o=u.e;m.v=iv_;sl();T d=mt_(m.o,m.o-up(s));if(!d.h()||d.n.z>=.7f)q[n++]={d.e,m.v,d.n};if(u.h())break;}int b=0;F bs=l2(q[0].e-io);fr(i,1,n){F d=l2(q[i].e-io);if(d>bs)bs=d,b=i;}m.o=q[b].e;m.v=q[b].v;if(!b)return;V N=q[b].n;if(bk&4)m.stp=m.o.z-m.po.z;F hs_=lh(iv_);if(hs_>0&&N.z>=.7f){if(N.z>=.95f)m.v=iv_;else{n2(m.v);m.v.x*=hs_;m.v.y*=hs_;}}m.v.z=q[0].v.z;}
inline void ac(V d,F w,F a){if(m.p->nf>0)return;F s=w-dt(m.v,d);if(s<=0)return;m.v+=d*mn(a*m.d*w,s);}
inline bool sA(F n){return m.p->sn>=n*m.d;}
inline void sU(F n){m.p->sn=mx(0,m.p->sn-n*m.d);}
inline void sR(F n){m.p->sn=mn(1,m.p->sn+n*m.d);}
inline void jmp(F s){if(m.la)return;m.ge=-1;if(m.gp.z>0&&m.v.z>0&&m.gp.x*m.v.x+m.gp.y*m.v.y>0)m.v=cv(m.v,m.gp);pe(eJU,0);m.v.z=mx(0,m.v.z)+s;}
inline void dsh(V d,F s,F us){m.ge=-1;if(m.gp.z>0&&m.v.z<0&&m.gp.x*m.v.x+m.gp.y*m.v.y>0)m.v=cv(m.v,m.gp);d.z=0;if(ln(d)==0){jmp(us);return;}d=nz(d);F uz=mx(0,m.v.z)+us,a=n2(m.v);m.v=d*mx(a,s);m.v.z=uz;pe(eDA,fabsf(m.sp)>=fabsf(m.fp)?(m.sp<0?1:2):(m.fp<0?3:0));}
inline bool wal(bool z,V&n,int N=12){V l=fl(m.l),h=fl(m.h);F bf=1;bool ok=false;fo(i,N){F t=2*pi*i/F(N);V d(m.h.x*cosf(t)+m.v.x*.015f,m.h.y*sinf(t)+m.v.y*.015f,z?m.h.z*cosf(t)+m.v.z*.015f:0);T q=tr(m.o,l,h,m.o+d,m.id,13);if(!q.h())continue;if(q.n==V())break;if(q.f<bf&&fabsf(q.n.z)<.3f){bf=q.f;n=q.n;ok=true;}}return ok;}
inline bool wjp(F ds,F us,F bn){T t=mt_(m.o,m.o-up(8.1f));F hs_=lh(m.v);if((hs_>ds&&m.v.z>8)||!t.h()||t.n.z<.7f){V n;if(!wal(false,n))return false;F oz=m.v.z;m.v.z=0;hs_=n2(m.v);m.v=cv(m.v,n)+n*bn;hs_=mx(hs_,m.ms);m.v=nz(m.v)*hs_;m.v.z=mx(oz,us);pe(eWJ,H(int((atan2f(n.y,n.x)/pi*.5f+.5f)*65535)));return true;}return false;}
inline bool shu(const P&p){return p.pk==pBA&&p.on&&p.sm==1&&p.sn>0;}
inline void ab1(bool k){P&p=*m.p;bool g=m.ge>=0||m.la;switch(p.pk){
case pCD:case pHO:if(p.sm==0)sR(1.5f);if(!g)return;p.sm=0;if(k)jmp(260);break;
case pMI:p.jb=mx(0,p.jb-m.d);if(m.ge>=0)p.sm=0;if(!k){p.h1=0;return;}if(m.ge<0){if(!p.h1&&sA(.15f)){if(wjp(550,371.875f,.4f)){p.jb=.05f;p.sm=1;p.sn=0;}p.h1=1;}}else{jmp(280);p.h1=1;}break;
case pWH:{if(k){if(p.ss>0&&!p.h1){jmp(500);p.ss=0;}p.h1=1;}else p.h1=0;p.ss=mx(0,p.ss-m.d);T t=mt_(m.o,m.o-up(18));if(m.ge<0&&p.sm==2&&t.n.z<.7f&&!m.la&&t.f>0){V n;if(!wal(true,n))return;V w=m.v;w.z=mx(0,w.z);F s=ln(w);m.v=cv(m.v,n);if(s>250)m.v+=n*(s*.4f);}}break;
case pJE:if(k){p.jb=mx(0,p.jb-m.d);if(!p.h1)p.jb=.06f;if(m.ge>=0&&p.jb!=0)jmp(230);p.h1=1;if(sA(.1f)&&!m.la&&p.sm!=3&&!p.h2){p.sm=1;sU(.1f);if(m.v.z<=82)m.v.z=mn(m.v.z+1550*m.d,82);else m.v.z+=GV*.7f*m.d;m.ge=-1;pe(eJP,0);}}else p.h1=0;if(p.sn<.01f)p.sm=2;if(m.ge>=0||m.la){if(p.sm==2)p.sm=3;else if(p.sm==1)p.sm=0;}break;
case pCO:{if(g)p.ss=1;if(!k){p.h1=0;return;}bool j=!p.h1;p.h1=1;if(g)jmp(260);else if(j&&p.ss>0){p.ss=0;V w=fl(m.f*m.fp+m.r*m.sp);if(ln(w)>.01f)m.v=nz(w)*mx(lh(m.v),m.ms*.8f);m.v.z=300;pe(eAJ,0);}}break;
case pBA:{if(p.ss>0){if(g){p.ss=0;pe(eSL,0);}else{m.v=up(-1300);m.fp=m.sp=0;}}if(!k){p.h1=0;return;}bool j=!p.h1;p.h1=1;if(g)jmp(250);else if(j&&p.ss==0&&p.sn>=.35f&&!mt_(m.o,m.o-up(20)).h()){p.sn-=.35f;p.ss=1;}}break;
case pGH:if(k){if(g)jmp(270);else m.v.z=mx(m.v.z,-110);}break;case pVA:if(g&&k)jmp(275);break;case pSD:if(g&&k&&p.sm!=1)jmp(260);break;case pTI:case pBK:case pDE:case pIL:if(g&&k)jmp(260);break;}}
inline void ab2(bool k){P&p=*m.p;bool g=m.ge>=0||m.la;switch(p.pk){
case pCD:case pHO:if(!k)p.h2=0;if(p.nf>0||!k)return;if(m.ge<0){if(p.sn>=.5f&&!p.h2&&wjp(625,371.875f,.4f)){p.sn-=.5f;p.h2=1;p.sm=2;}}else{V d=m.f*m.fp+m.r*m.sp;if(ln(d)<.01f){d=m.f;m.fp=625;}p.h2=1;dsh(d,625,150);}break;
case pMI:{if(p.sm==0&&!p.h2)sR(1);if(p.nf>0||m.la)return;bool q=false;if(k&&p.jb==0&&sA(.15f))fo(i,2){T t=mt_(m.o,m.o+m.f+m.r*(i?2.f:-2.f));if(t.h()&&t.n.z<.7f&&!t.a)q=true;}if(q){m.la=2;m.fr=5;V w=fl(m.f*m.fp+m.r*m.sp);p.sm=1;p.h2=1;if(w==V())sU(.15f);else{w=nz(w);sU(.3f);}if(m.fp>0)w.z=lp(-1,ul(15,p.a.x,-15),1);m.v=w*300;m.v.z-=30;m.ge=-1;}else p.h2=0;}break;
case pWH:if(g){p.sm=0;p.ss=.1f;}sR(p.sm==0?.65f:.2f);if(k){if(p.sn==1&&!p.h2){F s=350+ln(m.v)*.55f;p.sm=2;m.v=fw(p.a)*s;p.sn=0;pe(eJU,1);}p.h2=1;}else p.h2=0;break;
case pJE:if((p.sm==0||p.sm==3)&&!p.h2){sR(.8f);if(p.sn>=.1f)p.sm=0;}if(k&&sA(.4f)&&p.sm!=3){V f,r;av(p.a,&f,&r);V d=f*m.fp+r*m.sp;if(ln(d)<.01f){d=f;m.fp=558;}m.v+=nz(d)*(558*m.d);m.v.z+=930*m.d;m.ge=-1;p.h2=1;p.sm=1;sU(.4f);pe(eJP,1);}else p.h2=0;break;
case pCO:{p.sm=0;sR(.22f);if(!k){p.h2=0;return;}bool j=!p.h2;p.h2=1;if(!j||p.sn<.5f)return;V d=fl(m.f*m.fp+m.r*m.sp);d=ln(d)<.01f?m.f:nz(d);V s=m.o;T a=mt_(s,s+up(18)),b=mt_(a.e,a.e+d*320),c=mt_(b.e,b.e-up(a.e.z-s.z));F q=ln(c.e-s);if(q<16)return;p.sn-=.5f;m.o=c.e;m.v=d*mx(440,lh(m.v));m.ge=-1;pe(eBL,Q((atan2f(d.y,d.x)/pi*.5f+.5f)*65535)|Q(q)<<16);}break;
case pBA:{bool w=p.sm==1;if(!k)p.h2=0;bool cr=!p.h2&&p.sn>=.15f,u=k&&p.sn>0&&(w||cr);if(k)p.h2=1;if(u){p.sm=1;sU(.2f);p.ns=Z(ix(p.ns,100));m.ms*=.55f;m.fp*=.55f;m.sp*=.55f;}else{p.sm=0;sR(.25f);}}break;
case pSD:{bool j=k&&!p.h2;p.h2=k;if(j&&p.sn>=.25f){V e=m.o+up(VH);T t=tp(e,e+fw(p.a)*1700,m.id,5);if(t.h()&&!t.a&&t.k!=4){p.hk=t.e;p.sm=1;p.sn-=.2f;pe(eGR,1);}}if(p.sm==1&&(!k||p.sn<=0)){p.sm=0;pe(eGR,0);}if(p.sm!=1){p.sm=0;if(g)sR(.45f);else sR(.12f);break;}sU(.13f);V d=p.hk-m.o;F l=ln(d);m.ge=-1;m.v.z+=GV*.55f*m.d;if(l>60){d=d/l;F q=dt(m.v,d);if(q<950)m.v+=d*mn(950-q,2700*m.d);}else m.v*=mx(0,1-6*m.d);}break;
case pGH:{bool j=k&&!p.h2;p.h2=k;if(p.sm==1){sU(.28f);m.ms*=1.2f;m.fp*=1.2f;m.sp*=1.2f;if(j||p.sn<=0)p.sm=0,pe(eCK,0);}else{p.sm=0;sR(.16f);if(j&&p.sn>=.3f)p.sm=1,pe(eCK,1);}}break;
case pVA:{p.sm=0;sR(.3f);bool j=k&&!p.h2;p.h2=k;if(j&&p.sn>=.5f){p.sn-=.5f;V f=fw(p.a);m.v=f*mx(720,ln(m.v));m.v.z=mx(m.v.z,220);m.ge=-1;pe(ePO,0);}}break;
case pTI:{bool j=k&&!p.h2;p.h2=k;if(p.sm==1){p.ss-=m.d;if(j){if(!mt_(p.hk,p.hk).a){pe(eCH,1);m.o=p.hk;m.v=V();m.ge=-1;p.sm=0;p.sn=0;}}else if(p.ss<=0)p.sm=0,p.sn=0,pe(eCH,2);}else{p.sm=0;sR(.18f);if(j&&p.sn>=.6f){p.hk=m.o;p.sm=1;p.ss=7;pe(eCH,0);}}}break;
case pBK:{F q=1+.35f*rag(p);m.ms*=q;m.fp*=q;m.sp*=q;bool j=k&&!p.h2;p.h2=k;if(p.sm!=1&&j&&p.sn>=.4f)p.sm=1,pe(eRM,0);if(p.sm==1&&(!k||p.sn<=0))p.sm=0;if(p.sm!=1){p.sm=0;sR(.22f);break;}sU(.55f);F s=mn(740,lh(m.v)+4200*m.d);V f=fw(V(0,p.a.y,0));m.v.x=f.x*s;m.v.y=f.y*s;m.fp=m.ms=s;m.sp=0;m.fr=0;}break;
case pDE:{p.sm=0;sR(.3f);bool j=k&&!p.h2;p.h2=k;if(j&&p.sn>=.6f){p.sn-=.6f;V w=fl(m.f*m.fp+m.r*m.sp);if(ln(w)>.01f)m.v+=nz(w)*260;m.v.z=mx(0,m.v.z)+560;m.ge=-1;pe(eBJ,0);}}break;
case pIL:{sR(.17f);if(p.sm==1){p.ss-=m.d;if(p.ss<=0)p.sm=0;}else p.sm=0;bool j=k&&!p.h2;p.h2=k;if(!j||p.sn<.65f)return;V d=fl(m.f*m.fp+m.r*m.sp);d=ln(d)<.01f?-m.f:nz(d);V s=m.o;T a=mt_(s,s+up(18)),b=mt_(a.e,a.e+d*230),c=mt_(b.e,b.e-up(a.e.z-s.z));p.sn-=.65f;p.hk=s;p.sm=1;p.ss=1.1f;m.o=c.e;m.v=d*mx(420,lh(m.v));m.ge=-1;pe(eIL,Q((atan2f(d.y,d.x)/pi*.5f+.5f)*65535)|Q(ln(c.e-s))<<16);}break;}}
inline void cat(){if(m.v.z>180){m.p->gr=0;m.ge=-1;return;}auto gt_=[&]{return mt_(m.o,m.o-up(.25f));};T t=gt_();if(t.a){bool ok=false;fo(j,8){V o=m.o+V(j&1?-1.f:1.f,j&2?-1.f:1.f,j&4?-1.f:1.f);if(!mt_(o,o).a){m.o=o;t=gt_();ok=true;break;}}if(!ok)m.o=m.po;}m.gp=t.n;if(!t.h()||t.n.z<.7f){m.ge=-1;m.p->gr=0;}else{m.ge=t.i;m.p->gr=1;}}
#include "mv.h"
inline void pmv(P&p,const C&c,int id,int tm){m=L();m.p=&p;m.c=c;m.id=id;m.tm=tm;m.ge=-1;m.o=m.po=p.o;m.v=p.v;m.d=c.ms*.001f;m.fp=c.f/127.f;m.sp=c.r/127.f;F fv=mx(0,-m.v.z);const PD&d=pd[p.pk?p.pk:1];F kq=p.wp==wKN&&!p.ug&&p.pk<pM?1.12f:1;m.ms=d.mx*kq;m.fp*=d.mx*kq;m.sp*=d.ss*kq;m.ga=d.ga;m.aa=d.aa;m.fr=d.fr;if(!p.on)return;p.a=V(cl(-90,c.x,90),c.y,0);
p.ns=Z(ix(0,p.ns-c.ms));p.nf=Z(ix(0,p.nf-c.ms));m.l=b0*d.s;m.h=b9*d.s;av(p.a,&m.f,&m.r,&m.u);m.f=nz(fl(m.f));if(m.f==V())m.f=fw(V(0,p.a.y,0));cat();int og=m.ge;if(ldr){T q=mt_(m.o,m.o+m.f);if(q.h()&&(q.k&16))m.la=1;}if(p.pk>pCD&&!m.la)mvx();else{if(p.pk==pQK)p.ss=0,p.sm=0;ab1(c.b&bJ);ab2(c.b&bK);
F s=l2(m.v);if(s<1)m.v.x=m.v.y=0;else{s=sqrtf(s);F dr=0;if((m.ge>=0||m.la)&&p.nf<=0)dr=mx(16,s)*m.fr*m.d;m.v*=mx(0,s-dr)/s;}
V a=p.a;a.x=n8(a.x)/3;av(a,&m.f,&m.r,&m.u);m.f=nz(fl(m.f));V w=fl(m.f*m.fp+m.r*m.sp);if(m.la==1&&fabsf(m.v.z)<=300){w.x=cl(-25,w.x,25);w.y=cl(-25,w.y,25);w.z=c.b&bJ?300.f:m.fp>0?lp(-300,ul(15,p.a.x,-15),300):0;}F wz=w.z,ws=ln(w);w=nz(w);F zs=zo(p.wp)?.5f:1,ms=lp(m.ms,p.zt/F(ZT),m.ms*zs);ws=mn(ws,ms);
if(m.la){ac(w,ws,m.ga);F q=wz?0:GV*m.d;m.v.z=m.v.z>0?mx(0,m.v.z-q):mn(0,m.v.z+q);ssl();}else if(m.ge>=0){if(m.v.z>0)m.v.z=0;ac(w,ws,m.ga);m.v.z=mn(0,m.v.z);if(m.v.x||m.v.y)ssl();}else{F w2=ws,A=dt(m.v,w)<0&&p.nf<=0?1:m.aa;if(m.sp!=0&&m.fp==0&&p.nf<=0){ws=mn(ws,30);A=60;}ac(w,ws,A);if(p.nf<=0&&m.sp==0&&w2!=0){F z=m.v.z;m.v.z=0;F sp=ln(m.v);m.v=nz(m.v);F q=dt(m.v,w),k=4440*q*q*m.d;if(q>0)m.v=nz(m.v*sp+w*k);m.v*=sp;m.v.z=z;}m.v.z-=GV*m.d;ssl();}}
cat();if(p.pk>pCD)mve(og,fv);p.o=m.o;p.v=m.v;if(og<0&&m.ge>=0){F q=ul(200,fv-mx(0,-m.v.z),800);if(q>0)pe(eFA,Q(q*255));}}
inline int si(const P&p,int w){fo(i,5)if(w&&p.w[i]==w)return i;return -1;}
inline F lsd(F d){return lp(34,c1(d/1800),105);}
inline V spr(H e,F s){R r(e);return r.d2()*s;}
inline V fsp(int i,F s){F x=i*2.4f;return V(cosf(x),sinf(x),0)*(s*sqrtf(x));}
struct Ps{V s,d;T t;};
inline int prs(V s,V d,int ig,Ps*q,Bd*k=bd){int n=0;while(n<5){Ps&a=q[n++];a.s=s;a.d=d;a.t=tp(s,s+d*5000,ig,7,k);if(a.t.i||l2(a.t.n)<.5f)break;d=nz(d-a.t.n*(2*dt(d,a.t.n)));s=a.t.e+a.t.n*.5f;}return n;}
inline int jpt(H e){R r(e*777u+5);int k=r.n(100);return k<48?0:k<73?1:k<86?2:k<92?3:k<97?4:5;}
inline bool asw(P&p){if((p.pw&&p.pw!=p.wp)||(p.pg&&p.ga>0&&!p.ug)){pe(eWD,0);return true;}p.pw=0;p.pg=0;return false;}
inline void uw(P&p,C c){if(!p.on)return;p.wt=Z(im(32000,p.wt+c.ms));if(c.w&&si(p,c.w)>=0)p.pw=c.w;if(p.ns>0)c.b&=~(b1|b2|bG);if((c.b&bG)&&(c.p&bG))p.pg=1;
{int i=si(p,p.wp);bool a=i>=0&&(!wd[p.wp].cl||p.am[i]),z=zo(p.wp)&&!p.ug&&(p.ws==sID||(p.ws==sFI&&a));Z l=p.zt;if(z&&(c.b&b2)){p.zt=Z(im(p.zt+c.ms,ZT));if(!l)pe(eZI,p.wp);}else{p.zt=Z(ix(0,p.zt-c.ms));if(!p.zt&&l)pe(eZO,p.wp);}}
fo(gu,24){int o=p.ws,n=o,k=0;const D&d=wd[p.wp];const GD&g=gd[p.gt];int i=si(p,p.wp);B dm=0;B&am=i>=0?p.am[i]:dm;bool ha=!d.cl||am>0;
if(!p.wp&&!p.ug){if(o!=sDI&&o!=sDQ)n=sDI;else if(p.pw||p.pg){if(p.pg&&p.ga>0)p.ug=1;else p.wp=p.pw;if(p.pw||p.ug){if(o!=sDQ)pe(eWA,p.ug?1|p.gt<<1:p.wp<<1);n=sIN;}p.pw=0;p.pg=0;}}
else if(p.ug&&p.gt==gMR){if(o!=sFI)n=sFI;else{auto sg=[&](int s,int t){if(p.ga>=s||p.wt<t)return false;p.ga=B(s);return true;};if(sg(2,0))pe(eSN,1);int bi=768,b=bi;fr(q,3,23){if(sg(q,b))pe(eSN,2);bi=ix(64,int(bi/1.5f));b+=bi;}if(sg(100,2500))pe(eMX,0);}}
else if(p.ug)switch(o){case sIN:n=asw(p)?sOU:p.wt>=g.si?sCK:o;break;case sCK:if(!(c.b&bG)||!g.ck){pu(p.gt,p.wt,false);p.ga--;n=sTH;}else{p.wt=Z(im(g.ck,p.wt));if(asw(p))n=sOU;}break;case sTH:if(p.wt>=g.ut){p.ug=0;p.pw=p.lw;n=sDI;}break;case sOU:if(p.wt>=g.so){p.ug=0;n=sDI;}break;default:n=sIN;}
else{auto fi=[&](Q x){pe(eFI,Q(p.wp)|Q(c.e())<<16|Q(p.zt)<<32|x<<48);if(d.cl)am--;if(hid(p))p.sm=0,pe(eCK,0);if(p.wp==wKA&&lh(p.v)<680){V f=fw(V(0,p.a.y,0));p.v+=f*240;if(p.gr)p.v.z=mx(p.v.z,70);}};int rl_=p.cl==cRU?d.rl*3/5:d.rl;switch(o){case sIN:n=asw(p)?sOU:p.wt>=d.si?sID:o;break;case sOU:if(p.wt>=50){p.lw=p.wp;p.wp=0;n=sDI;}break;case sFI:if(p.wt>=d.rf)n=asw(p)?sOU:sID;break;
case sID:if(p.wp==wLC){if(ha&&(c.b&b1)){pe(eSN,3);n=sCK;}else if(!ha||((c.b&bR)&&am<d.cl))n=sRL;else if(asw(p))n=sOU;break;}if(c.b&b1){if(ha){fi(0);n=d.sa?sSA:sFI;break;}pe(eNA,p.wt);}if(!ha||((c.b&bR)&&d.cl&&am<d.cl))n=sRL;else if(asw(p))n=sOU;break;
case sCK:p.wt=Z(im(900,p.wt));if(!(c.b&b1)){fi(Q(p.wt)*255/900);n=sFI;}else if(asw(p))n=sOU;break;
case sSA:if(c.b&b1){p.wt=Z(im(d.rf,p.wt));if(p.wt>=d.rf&&asw(p))n=sOU;}else{n=sFI;k=1;}break;
case sRL:if(!p.wt)pe(eRE,p.wp);if(c.p&b1)pe(eNA,p.wt);if(p.wt<rl_){if(!d.st)am=0;if(asw(p))n=sOU;break;}if(d.st){p.wt=Z(rl_);n=sST;k=1;}else{am=B(d.cl);n=sID;}break;
case sST:if(!p.wt)pe(eRE,p.wp);if(p.wt<rl_){if(asw(p))n=sOU;break;}am++;if((c.b&b1)||am>=d.cl)n=sID;else k=2;break;
default:n=sIN;}}
if(n==o&&k!=2)return;p.ws=B(n);if(k!=1)p.wt=0;}}
inline V eye(const P&p){return p.o+up(VH*pd[p.pk?p.pk:1].s.z);}
inline void lod(P&p,const B*w,int pk,int gt){memset(p.w,0,5);fo(i,5){p.w[i]=w[i];p.am[i]=B(wd[w[i]].cl);}p.hk=V();p.rg=pk==pQK?2:0;memset(p.e,0,sizeof p.e);p.pk=B(pk);p.gt=B(gt);p.ga=B(gd[gt].us);p.sn=1;p.ss=0;p.sm=pk>pCD?0:2;p.wp=0;p.pw=w[1]?w[1]:w[0];p.lw=w[0];p.ws=sDQ;p.wt=0;p.zt=0;p.ug=p.pg=0;}
