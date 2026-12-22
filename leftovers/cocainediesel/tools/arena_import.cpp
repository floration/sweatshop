// Standalone C++20 conversion front end. Run from the repository root.
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
namespace fs=std::filesystem;
using namespace std;
using V=array<double,3>;
struct Input {
 string bytes;
 uint32_t word(size_t pos) const {
  if(pos>bytes.size() || bytes.size()-pos<4) throw "Truncated BSP";
  uint32_t x=0;
  for(unsigned i=0;i<4;i++) x|=uint32_t(uint8_t(bytes[pos+i]))<<(8*i);
  return x;
 }
 double scalar(size_t pos) const {
  float f=bit_cast<float>(word(pos));
  if(!isfinite(f)||abs(f)>1000000) throw "Invalid plane";
  return f;
 }
 struct Table {
  size_t start,count,stride;
  size_t at(size_t i) const { if(i>=count) throw "Invalid lump index"; return start+i*stride; }
 };
 Table table(unsigned id,size_t stride) const {
  size_t pos=word(8+id*8),len=word(12+id*8);
  if(pos>bytes.size()||len>bytes.size()-pos||len%stride) throw "Invalid lump bounds";
  return {pos,len/stride,stride};
 }
};
V cross3(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
string worldBrushes(const Input& in) {
 if(in.bytes.size()<144 || !in.bytes.starts_with("IBSP") || in.word(4)!=46) throw "Only Quake III IBSP 46 is supported";
 auto shaders=in.table(1,72),planes=in.table(2,16),models=in.table(7,40),brushes=in.table(8,12),sides=in.table(9,8);
 auto model=models.at(0);
 size_t start=in.word(model+32),count=in.word(model+36),total=0,kept=0;
 if(count>32768) throw "Too many brushes";
 ostringstream out;out<<fixed<<setprecision(6);
 for(size_t i=0;i<count;i++){
  size_t br=brushes.at(start+i),first=in.word(br),n=in.word(br+4);
  if(!(in.word(shaders.at(in.word(br+8))+68)&1u))continue;
  if(n<4||n>128||(total+=n)>200000)throw "Unsupported brush complexity";
  kept++;out<<"{\n";
  for(size_t j=0;j<n;j++){
   size_t p=planes.at(in.word(sides.at(first+j)));
   V normal={in.scalar(p),in.scalar(p+4),in.scalar(p+8)};
   double d=in.scalar(p+12),len=hypot(normal[0],normal[1],normal[2]);
   if(abs(len-1)>0.001)throw "Non-unit plane";
   V u=cross3(normal,abs(normal[2])<0.8?V{0,0,1}:V{1,0,0}),v=cross3(u,normal);
   for(V offset:{V{},u,v}){
    out<<"( ";
    for(int k=0;k<3;k++)out<<normal[k]*d/(len*len)+offset[k]*128<<" ";
    out<<") ";
   }
   out<<"relaywall 0 0 0 1 1\n";
  }
  out<<"}\n";
 }
 if(!kept)throw "No solid world brushes";
 return out.str();
}
int main(int argc,char**argv)try{
 if(argc!=3){cerr<<"Usage: arena_import input.map|input.bsp newname\n";return 2;}
 string id=argv[2];
 if(id.empty()||id.size()>32||id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_")!=string::npos)throw "Use a lowercase map name";
 auto dst=fs::path("base/maps")/id;
 for(auto ext:{".map",".cdmap",".cdmap.zst"})if(fs::exists(dst.string()+ext))throw "Map already exists";
 fs::path path=argv[1];
 if(!fs::is_regular_file(path)||fs::file_size(path)>128*1024*1024)throw "Expected a regular file up to 128 MiB";
 Input in;in.bytes.resize(fs::file_size(path));
 if(!ifstream(path,ios::binary).read(in.bytes.data(),in.bytes.size()))throw "Cannot read map";
 string entities,geometry;
 if(path.extension()==".bsp"){
  geometry=worldBrushes(in);
  auto e=in.table(0,1);
  entities=in.bytes.substr(e.start,e.count);
 }else if(path.extension()==".map"){
  entities=in.bytes;
  if(entities.find('\0')!=string::npos)throw "Binary input";
 }else throw "Unsupported extension";
 vector<string> spawns;
 istringstream lines(entities);
 string line,kind,origin;int depth=0;bool world=false;
 while(getline(lines,line)){
  if(line.size()>8192)throw "Line too long";
  line=line.substr(0,line.find("//"));
  istringstream row(line);string key,val;if(!(row>>quoted(key)))continue;
  if(key=="{"){
   if(++depth==1){kind.clear();origin.clear();}
   else if(depth==2&&kind=="worldspawn"&&path.extension()==".map")geometry+="{\n";
   else throw "Unsupported nested brush or moving entity";
  }else if(key=="}"){
   if(depth==2)geometry+="}\n";
   if(depth==1&&kind=="worldspawn")world=true;
   if(depth==1&&(kind=="info_player_deathmatch"||kind=="info_player_start"||kind=="spawn_bomb_attacking"||kind=="spawn_bomb_defending"||kind=="team_CTF_redplayer"||kind=="team_CTF_blueplayer")){
    istringstream xyz(origin);double x,y,z;
    if(!(xyz>>x>>y>>z)||!(abs(x)<100000&&abs(y)<100000&&abs(z)<100000))throw "Invalid spawn";
    spawns.push_back(to_string(x)+" "+to_string(y)+" "+to_string(z));
   }
   if(--depth<0)throw "Unbalanced braces";
  }else if(depth==1){
   row>>quoted(val);if(key=="classname")kind=val;if(key=="origin")origin=val;
  }else if(depth==2){
   istringstream f(line);ostringstream face;face<<fixed<<setprecision(5);
   for(int j=0;j<3;j++){
    char l,r;double x,y,z;
    if(!(f>>l>>x>>y>>z>>r)||l!='('||r!=')'||!(abs(x)<100000&&abs(y)<100000&&abs(z)<100000))throw "Expected classic three-point planes";
    face<<"( "<<x<<" "<<y<<" "<<z<<" ) ";
   }
   geometry+=face.str()+"relaywall 0 0 0 1 1\n";
  }
 }
 if(depth||!world||geometry.empty()||spawns.size()<2)throw "Need world brushes and at least two player starts";
 auto tmp=dst.string()+".map";
 ofstream out(tmp,ios::binary);
 out<<"{\n\"classname\" \"worldspawn\"\n\"gametype\" \"powermatch\"\n"<<geometry<<"}\n";
 for(size_t i=0;i<spawns.size();i++)
  out<<"{\n\"classname\" \"spawn_bomb_"<<(i%2?"defending":"attacking")<<"\"\n\"origin\" \""<<spawns[i]<<"\"\n}\n";
 out.close();if(!out)throw "Write failed";
 cout<<"Converted static world only. Materials, patches, logic and lighting omitted. Review alternating spawns.\n";
#ifdef _WIN32
 string tool=".\\dieselmap.exe ";
#else
 string tool="./dieselmap ";
#endif
 if(system((tool+"base/maps/"+id+".map").c_str())!=0||!fs::exists(dst.string()+".cdmap"))throw "Map compile failed; inspect generated source";
 return 0;
}catch(const char*msg){cerr<<msg<<"\n";return 1;}catch(const exception&e){cerr<<e.what()<<"\n";return 1;}
