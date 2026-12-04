#include "blossom.hpp"
#include "spring.hpp"
#include "data.hpp"
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#endif
using J=nlohmann::ordered_json;
namespace blossom {
namespace {
ImVec2 V(float x,float y){return {x,y};} ImVec2 add(ImVec2 a,ImVec2 b){return {a.x+b.x,a.y+b.y};} ImVec2 sub(ImVec2 a,ImVec2 b){return {a.x-b.x,a.y-b.y};}
struct Rect{float x,y,w,h;ImVec2 a()const{return V(x,y);}ImVec2 b()const{return V(x+w,y+h);}bool has(ImVec2 p)const{return p.x>=x&&p.y>=y&&p.x<x+w&&p.y<y+h;}};
Rect intersect(Rect a,Rect b){float x=std::max(a.x,b.x),y=std::max(a.y,b.y);return {x,y,std::max(0.f,std::min(a.x+a.w,b.x+b.w)-x),std::max(0.f,std::min(a.y+a.h,b.y+b.h)-y)};}
using Color=std::array<float,4>;
Color rgb(const J& a){return {a[0].get<float>()/255,a[1].get<float>()/255,a[2].get<float>()/255,1};}
Color mix(Color a,Color b,float t){for(int i=0;i<4;i++)a[i]+=(b[i]-a[i])*t;return a;}
ImU32 pack(Color c,float a=1){return ImGui::ColorConvertFloat4ToU32(ImVec4(c[0],c[1],c[2],std::clamp(c[3]*a,0.f,1.f)));}
Color hsv(float h,float s,float v){float r,g,b;ImGui::ColorConvertHSVtoRGB(h,s,v,r,g,b);return {r,g,b,1};}
std::string lower(std::string s){for(char& c:s)c=(char)std::tolower((unsigned char)c);return s;}
std::string str(const J& o,const char* k,const std::string& d=""){auto i=o.find(k);return i!=o.end()&&i->is_string()?i->get<std::string>():d;}
std::string trim(std::string s){auto a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos)return {};return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);}
std::map<std::string,ImFont*> fonts;
struct MoltoIcon { const char* name; int shard; ImWchar cp; };
static const MoltoIcon moltoIcons[]={
 {"logo",7,58636}, // Solar moon-bold, solar-5
 {"target",2,59631}, // target-fill
 {"bullet",5,60102}, // crosshair-simple-fill
 {"smile",4,59599}, // smiley-fill
 {"globe",5,60264}, // globe-hemisphere-west-fill
 {"bomb",2,59897}, // bomb-fill
 {"file",6,60127}, // file-text-fill
 {"gear",3,60297}, // gear-six-fill
 {"robot",3,59558}, // robot-fill
 {"wrench",6,60713}, // wrench-fill
 {"cube",3,59187}, // cube-fill
 {"search",2,60300}, // magnifying-glass-bold
 {"user",2,60660}, // user-fill
 {"key",1,59290}, // key-fill
 {"grip",5,60138}, // dots-six-vertical-fill
 {"check",5,60039}, // check-bold
 {"layout",1,60681}, // squares-four-fill
 {"reset",4,59864}, // arrow-counter-clockwise-bold
 {"close",5,60766}, // x-bold
};
static ImFont* moltoFonts[8]{};
static const ImWchar moltoRange7[]={58636,58636,0};
static const ImWchar moltoRange1[]={59290,59290,60681,60681,0};
static const ImWchar moltoRange2[]={59631,59631,59897,59897,60300,60300,60660,60660,0};
static const ImWchar moltoRange3[]={60297,60297,59558,59558,59187,59187,0};
static const ImWchar moltoRange4[]={59599,59599,59864,59864,0};
static const ImWchar moltoRange5[]={60102,60102,60264,60264,60138,60138,60039,60039,60766,60766,0};
static const ImWchar moltoRange6[]={60127,60127,60713,60713,0};
static const ImWchar* moltoRanges[]={nullptr,moltoRange1,moltoRange2,moltoRange3,moltoRange4,moltoRange5,moltoRange6,moltoRange7};
static bool iconGlyph(const std::string& name,ImFont*& font,ImWchar& cp){
 for(const auto& item:moltoIcons)if(name==item.name){font=moltoFonts[item.shard];cp=item.cp;return font&&font->FindGlyphNoFallback(cp);}
 return false;
}
ImFont* pickFont(std::string family,std::string weight){auto i=fonts.find(family+"/"+weight);if(i!=fonts.end())return i->second;i=fonts.find(family+"/SemiBold");if(i!=fonts.end())return i->second;i=fonts.find("Inter/"+weight);if(i!=fonts.end())return i->second;return ImGui::GetFont();}
ImGuiKey parseKey(const std::string& k){if(k=="RightShift")return ImGuiKey_RightShift;if(k=="LeftShift")return ImGuiKey_LeftShift;if(k=="RightControl")return ImGuiKey_RightCtrl;if(k=="LeftControl")return ImGuiKey_LeftCtrl;if(k=="RightAlt")return ImGuiKey_RightAlt;if(k=="LeftAlt")return ImGuiKey_LeftAlt;for(int n=ImGuiKey_NamedKey_BEGIN;n<ImGuiKey_NamedKey_END;n++)if(k==ImGui::GetKeyName((ImGuiKey)n))return (ImGuiKey)n;return ImGuiKey_None;}
std::string keyName(ImGuiKey k){switch(k){case ImGuiKey_None:return "-";case ImGuiKey_RightShift:return "RS";case ImGuiKey_LeftShift:return "LS";case ImGuiKey_RightCtrl:return "RC";case ImGuiKey_LeftCtrl:return "LC";case ImGuiKey_RightAlt:return "RA";case ImGuiKey_LeftAlt:return "LA";case ImGuiKey_MouseRight:return "M2";case ImGuiKey_MouseMiddle:return "M3";default:return ImGui::GetKeyName(k);}}
struct Item{J spec;std::string id,name,kind,section,tab,theme,mode="Toggle",animation="None";J val;ImGuiKey key=ImGuiKey_None;bool bind=false,color=false,held=false;float h=0,s=0,v=1,alpha=0;Color rgba{1,1,1,1};Spring toggle,low,high,hover;std::array<char,256> input{};};
struct Section{std::string id,name,icon,desc,tab;int side;std::vector<std::string> items;};
struct Entry{std::string id,name,tab,section,kind;};
struct Note{std::string text;double until;Spring x,y,alpha;};
}
void LoadFonts(){
 auto& io=ImGui::GetIO();fonts.clear();for(auto& font:moltoFonts)font=nullptr;
 const char* families[]={"Inter","Builder Sans","Roboto","Montserrat","Source Sans Pro","Ubuntu","Nunito","Arimo"};
 const char* weights[]={"Regular","Medium","SemiBold","Bold"};
 static const ImWchar ranges[]={0x0020,0x024F,0x0400,0x052F,0x2000,0x206F,0x2190,0x2199,0};
 auto cfg=[](){ImFontConfig c;c.OversampleH=2;c.OversampleV=2;c.PixelSnapH=false;return c;};
 auto load=[&](const std::string& family,const std::string& weight,const std::filesystem::path& path){std::error_code ec;if(!std::filesystem::exists(path,ec))return;auto p=path.string();auto c=cfg();if(auto* font=io.Fonts->AddFontFromFileTTF(p.c_str(),13,&c,ranges))fonts[family+"/"+weight]=font;};
 std::filesystem::path base=std::filesystem::current_path();
#ifdef _WIN32
 wchar_t exePath[32768]{};DWORD len=GetModuleFileNameW(nullptr,exePath,32768);if(len>0&&len<32768)base=std::filesystem::path(exePath).parent_path();
 for(int fi=0;fi<8;++fi)for(int wi=0;wi<4;++wi){HRSRC resource=FindResourceW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1000+fi*4+wi),MAKEINTRESOURCEW(10));if(!resource)continue;HGLOBAL data=LoadResource(GetModuleHandleW(nullptr),resource);auto* p=LockResource(data);DWORD bytes=SizeofResource(GetModuleHandleW(nullptr),resource);if(p&&bytes){auto c=cfg();c.FontDataOwnedByAtlas=false;if(auto* font=io.Fonts->AddFontFromMemoryTTF(p,static_cast<int>(bytes),13,&c,ranges))fonts[std::string(families[fi])+"/"+weights[wi]]=font;}}
#endif
 for(auto family:families)for(auto weight:weights)if(!fonts.count(std::string(family)+"/"+weight))load(family,weight,base/"fonts"/(std::string(family)+"-"+weight+".ttf"));
#ifdef _WIN32
 const char* win=std::getenv("WINDIR");auto dir=std::filesystem::path(win?win:"C:/Windows")/"Fonts";if(!fonts.count("Inter/Regular"))load("Inter","Regular",dir/"segoeui.ttf");if(!fonts.count("Inter/Medium"))load("Inter","Medium",dir/"segoeui.ttf");if(!fonts.count("Inter/SemiBold"))load("Inter","SemiBold",dir/"seguisb.ttf");if(!fonts.count("Inter/Bold"))load("Inter","Bold",dir/"segoeuib.ttf");
#endif
 #ifdef _WIN32
 // Molto's own Phosphor font shards, subset at build time.
 for(int shard=1;shard<=7;++shard){
 HRSRC res=FindResourceW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(2000+shard),MAKEINTRESOURCEW(10));
 if(!res)continue;HGLOBAL loaded=LoadResource(GetModuleHandleW(nullptr),res);void* bytes=LockResource(loaded);
 DWORD length=SizeofResource(GetModuleHandleW(nullptr),res);
 if(bytes&&length){auto config=cfg();config.FontDataOwnedByAtlas=false;moltoFonts[shard]=io.Fonts->AddFontFromMemoryTTF(bytes,static_cast<int>(length),24,&config,moltoRanges[shard]);}
 }
 #endif
 if(fonts.empty())io.Fonts->AddFontDefault();else if(fonts.count("Inter/SemiBold"))io.FontDefault=fonts.at("Inter/SemiBold");else io.FontDefault=fonts.begin()->second;
}
struct Interface::Impl{
 J data=J::parse(kBlossomData),configs=J::object();std::map<std::string,Item> items;std::map<std::string,Section> sections;std::map<std::string,std::array<std::vector<std::string>,2>> order;std::vector<Entry> index;std::map<std::string,Color> theme,targetTheme;std::map<std::string,std::array<Spring,4>> themeAnim;std::map<std::string,Spring> anim;std::map<std::string,float> scrollGoal;std::map<std::string,float> sectionY,elementY;std::map<std::string,Rect> sectionBounds,sectionTargets;std::vector<SurfaceRegion> regions;std::vector<Note> notes;std::string tab="Rage",themeName="Blossom",family="Inter",weight="SemiBold",casing="Normal",selectedConfig,autoloadName;bool autoload=false,shown=true,init=false,wmMoved=false,hkMoved=false;Spring wx,wy,ww,wh,windowAlpha,scale,pageAlpha,pageOffset,tabY,searchAlpha,searchOffset,waterAlpha,hotAlpha;float gx=0,gy=0,gw=586,gh=466;ImVec2 wm{},hk{};ImVec2 mouse{};Rect clip{};ImDrawList* dl=nullptr;float dt=0,alpha=1;bool consumed=false,overlayPass=false;std::string listening,editId,dragId,dragSection,dragMode,dragOverlay,searchJump;int dragEndpoint=0;ImVec2 dragStart{},dragOrigin{},sectionGrab{}; Spring dragSectionX,dragSectionY; float dragSectionW=0;Spring ghostX,ghostY,ghostAlpha;float startW=0,startH=0;std::string popupId,popupKind;Rect popupAnchor{},popupBox{};Spring popupA,popupY;bool popupOpen=false,popupRendering=false,popupAnchorSeen=false;double popupStarted=0;float dropdownScroll=0,searchScroll=0;bool searchOpen=false,focusSearch=false;std::array<char,256> query{},numInput{};std::string highlight;double highlightUntil=0;bool focusNum=false;std::string pendingTab;double now=0;float stageW=0,stageH=0;
 Impl(){for(auto& t:data["tabs"].items()){auto tabName=t.key();for(auto& source:t.value()){Section sec{str(source,"id"),str(source,"Name"),str(source,"Icon"),str(source,"Description"),tabName,source.value("Side",1)-1,{}};index.push_back({sec.id,sec.name,tabName,sec.id,"Section"});for(auto& spec:source["items"]){Item it;it.spec=spec;it.id=str(spec,"id");it.name=str(spec,"Name",str(spec,"Placeholder"));it.kind=str(spec,"kind");it.section=sec.id;it.tab=tabName;it.theme=str(spec,"ThemeKey");it.val=spec.contains("Default")?spec["Default"]:J();if(it.kind=="Toggle"&&!it.val.is_boolean())it.val=false;if(it.kind=="Textbox"){auto s=it.val.is_string()?it.val.get<std::string>():std::string();std::snprintf(it.input.data(),it.input.size(),"%s",s.c_str());it.val=s;}if(it.kind=="Dropdown"&&spec.value("Multi",false)&&!it.val.is_array())it.val=J::array();if(it.kind=="Slider"&&!it.val.is_number())it.val=spec.value("Min",0.f);if(it.kind=="RangeSlider"&&!it.val.is_array())it.val=J::array({spec.value("Min",0.f),spec.value("Max",100.f)});it.bind=spec.contains("Keybind")||it.kind=="Keybind";if(it.bind)it.key=parseKey(str(spec,"Keybind",str(spec,"Default")));it.color=spec.contains("Color");if(it.color){it.rgba=rgb(spec["Color"]);it.alpha=spec.value("ColorAlpha",0.f);ImGui::ColorConvertRGBtoHSV(it.rgba[0],it.rgba[1],it.rgba[2],it.h,it.s,it.v);}sec.items.push_back(it.id);if(!it.name.empty()&&it.kind!="Divider")index.push_back({it.id,it.name,tabName,sec.id,it.kind});items.emplace(it.id,std::move(it));}order[tabName][std::clamp(sec.side,0,1)].push_back(sec.id);sections.emplace(sec.id,std::move(sec));}}for(auto& p:data["themes"]["Blossom"].items())theme[p.key()]=targetTheme[p.key()]=rgb(p.value());loadStore();}
 Item* setting(const std::string& name){for(auto& [id,it]:items)if(it.tab=="Settings"&&it.name==name)return &it;return nullptr;}
 bool flag(const std::string& name,bool def=true){auto p=setting(name);return p&&p->val.is_boolean()?p->val.get<bool>():def;}
 std::string caseText(std::string s){if(casing=="Lower Case")return lower(s);if(casing=="Upper Case")for(char& c:s)c=(char)std::toupper((unsigned char)c);return s;}
 Color col(const std::string& k){auto i=theme.find(k);return i==theme.end()?Color{1,1,1,1}:i->second;}
 ImU32 C(const std::string& k,float a=1){return pack(col(k),alpha*a);}float A(const std::string& k,float v,Preset p=Smooth){return anim[k].step(v,dt,p);}
 void fill(Rect r,Color c,float rad=0,float a=1){dl->AddRectFilled(r.a(),r.b(),pack(c,alpha*a),rad);}
 void fill(Rect r,const char* k,float rad=0,float a=1){fill(r,col(k),rad,a);}
 void markRegion(Rect r,float margin=0){
 int x=static_cast<int>(std::floor(std::max(0.f,r.x-margin))),y=static_cast<int>(std::floor(std::max(0.f,r.y-margin)));
 int right=static_cast<int>(std::ceil(std::min(stageW,r.x+r.w+margin))),bottom=static_cast<int>(std::ceil(std::min(stageH,r.y+r.h+margin)));
 if(right>x&&bottom>y)regions.push_back({x,y,right-x,bottom-y});
 }
 void shadow(Rect r,float radius,float opacity=.30f){
 // Nested translucent rounded outlines approximate the original 10px soft blur
 // without the opaque rectangular band visible in the old host.
 for(int i=10;i>=1;--i){float f=float(i),a=opacity*.17f*std::exp(-f*f/40.f);Rect ring{r.x-f,r.y-f,r.w+2*f,r.h+2*f};dl->AddRect(ring.a(),ring.b(),C("Shadow",a),radius+f,0,1.3f);}
 }
 void gradient(Rect r,Color color,float rad=0,float a=1){
 if(r.w<=0||r.h<=0)return;int begin=dl->VtxBuffer.Size;fill(r,color,rad,a);auto bottom=col("Gradient");
 for(int i=begin;i<dl->VtxBuffer.Size;++i){auto& v=dl->VtxBuffer[i];float t=std::clamp((v.pos.y-r.y)/r.h,0.f,1.f);ImU32 old=v.col;
 auto channel=[&](int shift,int idx){return ImU32(std::clamp(float((old>>shift)&255)*(1-t+t*bottom[idx]),0.f,255.f)+.5f)<<shift;};
 v.col=(old&IM_COL32_A_MASK)|channel(IM_COL32_R_SHIFT,0)|channel(IM_COL32_G_SHIFT,1)|channel(IM_COL32_B_SHIFT,2);
 }}
 void gradient(Rect r,const char* key,float rad=0,float a=1){gradient(r,col(key),rad,a);}
 void border(Rect r,const char* k="Outline",float rad=0,float a=1){dl->AddRect(r.a(),r.b(),C(k,a),rad,0,1);}
 void line(ImVec2 a,ImVec2 b,const char* k,float thick=1){dl->AddLine(a,b,C(k),thick);}
 void label(Rect r,std::string s,const char* color="Text",float sz=12,bool center=false,bool bold=false){s=caseText(s);auto f=pickFont(family,bold||casing=="Bold Case"?"Bold":weight);auto size=f->CalcTextSizeA(sz,10000,0,s.c_str());float x=center?r.x+(r.w-size.x)/2:r.x;float y=r.y+(r.h-size.y)/2;dl->PushClipRect(r.a(),r.b(),true);dl->AddText(f,sz,V(std::round(x),std::round(y)),C(color),s.c_str());dl->PopClipRect();}
 void icon(std::string name,float x,float y,float size,const char* fg="InactiveText",const char* bg="Background"){
 ImFont* font=nullptr;ImWchar cp=0;
 if(iconGlyph(name,font,cp)){
   auto* glyph=font->FindGlyphNoFallback(cp);
   const float scale=size/font->FontSize;
   // Center actual glyph ink rather than font advances/baselines.
   const float px=std::round(x+(size-(glyph->X1-glyph->X0)*scale)*.5f-glyph->X0*scale);
   const float py=std::round(y+(size-(glyph->Y1-glyph->Y0)*scale)*.5f-glyph->Y0*scale);
   char utf8[4]={static_cast<char>(0xE0|(cp>>12)),static_cast<char>(0x80|((cp>>6)&63)),static_cast<char>(0x80|(cp&63)),0};
   dl->AddText(font,size,V(px,py),C(fg),utf8);
   return;
 }
 // Resource-free development builds use legacy drawing. The released UI embeds Solar moon-bold.
 if(name=="logo"){dl->AddCircleFilled(V(x+size*.46f,y+size*.53f),size*.43f,C(fg));dl->AddCircleFilled(V(x+size*.69f,y+size*.31f),size*.37f,C(bg));return;}if(name=="search"){dl->AddCircle(V(x+size*.41f,y+size*.41f),size*.28f,C(fg),0,1.5f);line(V(x+size*.61f,y+size*.61f),V(x+size*.92f,y+size*.92f),fg,1.6f);return;}auto& icons=data["icons"];if(!icons.contains(name))return;float z=size/16;for(auto& a:icons[name]){if(!a.is_array()||a.size()<6)continue;const char* k=a[0]=="h"?bg:fg;float px=a[1].get<float>()*z+x,py=a[2].get<float>()*z+y,w=a[3].get<float>()*z,h=a[4].get<float>()*z,rad=std::min({a[5].get<float>()*z,w/2,h/2});if(a.size()<7||a[6]==0){fill({px,py,w,h},k,rad);continue;}float angle=a[6].get<float>()*3.14159265f/180;ImVec2 pts[4];float cx=px+w/2,cy=py+h/2;for(int j=0;j<4;j++){float xx=(j==0||j==3?-1:1)*w/2,yy=(j<2?-1:1)*h/2;pts[j]=V(cx+xx*std::cos(angle)-yy*std::sin(angle),cy+xx*std::sin(angle)+yy*std::cos(angle));}dl->AddConvexPolyFilled(pts,4,C(k));}}
 bool hover(Rect r){return (!popupRendering||popupOpen)&&(overlayPass||(!searchOpen&&!popupOpen))&&clip.has(mouse)&&r.has(mouse)&&shown&&dragMode!="section"&&dragMode!="section_settle";}
 bool hit(Rect r,int btn=0){if(!consumed&&hover(r)&&ImGui::IsMouseClicked(btn)){consumed=true;return true;}return false;}
 bool button(Rect r,const std::string& id,const std::string& text,bool center=true){bool h=hover(r);float a=A(id+"/hover",h?1:0,Fast);Color bg=mix(col("Element"),col("HoveredElement"),std::clamp(a,0.f,1.f));if(h&&ImGui::IsMouseDown(0))bg=mix(bg,col("Inline"),.5f);gradient(r,bg,3);border(r,"Outline",3);label({r.x+5,r.y,r.w-10,r.h},text,"Text",12,center);return hit(r);}
 void notify(std::string msg){Note n{std::move(msg),now+3};n.x.snap(-36);n.alpha.snap(0);notes.push_back(std::move(n));if(notes.size()>6)notes.front().until=now;}
 void closePopup(){if(!popupOpen)return;popupOpen=false;dragOverlay.clear();}
 void openPopup(Item& it,const char* kind,Rect a){
 if(popupOpen&&popupId==it.id&&popupKind==kind){closePopup();return;}
 bool same=popupId==it.id&&popupKind==kind;popupId=it.id;popupKind=kind;popupAnchor=a;popupAnchorSeen=true;popupOpen=true;popupStarted=now;dragOverlay.clear();
 if(!same||popupA.x<.01f){popupA.snap(0);popupY.snap(std::string(kind)=="dropdown"?0:-6);}
 dropdownScroll=0;
 if(popupKind=="dropdown"){
   auto opts=options(it);float height=std::min(std::max(24.f,std::min(float(opts.size()),float(it.spec.value("MaxRows",10)))*24),std::max(24.f,stageH-16));
   if(!it.spec.value("Multi",false)&&it.val.is_string()){auto sel=std::find(opts.begin(),opts.end(),it.val.get<std::string>());if(sel!=opts.end())dropdownScroll=std::clamp(float(sel-opts.begin())*24-(height-24)/2,0.f,std::max(0.f,float(opts.size())*24-height));}
   anim[it.id+"/dropdownScroll"].snap(dropdownScroll);for(size_t i=0;i<opts.size();++i)anim[it.id+"/optionOffset/"+std::to_string(i)].snap(6);
 }
 }
 void followAnchor(Item& it,Rect a,const char* kind){if(popupOpen&&popupId==it.id&&(popupKind==kind||(std::string(kind)=="color"&&popupKind=="animation"))){popupAnchor=a;popupAnchorSeen=clip.has(V(a.x+a.w*.5f,a.y+a.h*.5f));}}
 void dismissOutside(){
 if(!popupOpen)return;
 if(ImGui::IsMouseClicked(0)||ImGui::IsMouseClicked(1)){
   if(popupAnchor.has(mouse)){closePopup();consumed=true;}
   else if(!popupBox.has(mouse)){closePopup();}
 }
 }
 void selectTab(std::string n){if(n==tab)return;tab=std::move(n);closePopup();pageAlpha.snap(.45f);pageOffset.snap(10);}
 void applyTheme(std::string n){if(!data["themes"].contains(n))return;themeName=n;for(auto& e:data["themes"][n].items())targetTheme[e.key()]=rgb(e.value());for(auto& [id,it]:items)if(it.color&&!it.theme.empty()){it.rgba=targetTheme[it.theme];ImGui::ColorConvertRGBtoHSV(it.rgba[0],it.rgba[1],it.rgba[2],it.h,it.s,it.v);}notify("Applied \""+n+"\" theme.");}
 void setColor(Item& it){it.rgba=hsv(it.h,it.s,it.v);if(!it.theme.empty())targetTheme[it.theme]=it.rgba;}
 void setDrop(Item& it,J value){it.val=std::move(value);if(it.tab!="Settings"||!it.val.is_string())return;auto s=it.val.get<std::string>();if(it.name=="Theme")applyTheme(s);else if(it.name=="Casing"){casing=s;notify("Set casing to \""+s+"\".");}else if(it.name=="Font"){if(fonts.count(s+"/Regular")||fonts.count(s+"/SemiBold")){family=s;}else{notify(s+" is unavailable. Using Inter.");family="Inter";it.val="Inter";}}else if(it.name=="Text Weight")weight=s;else if(it.name=="Config"){autoloadName=s;saveStore();}}
 std::vector<std::string> options(Item& it){std::vector<std::string> v;if(it.tab=="Settings"&&it.name=="Config"){for(auto& e:configs.items())v.push_back(e.key());}else if(it.spec.contains("Options"))for(auto& e:it.spec["Options"])if(e.is_string())v.push_back(e.get<std::string>());return v;}
 std::string caption(Item& it){if(it.val.is_array()){std::string s;for(auto& x:it.val){if(!x.is_string())continue;if(!s.empty())s+=", ";s+=x.get<std::string>();}return s.empty()?"None":s;}return it.val.is_string()?it.val.get<std::string>():str(it.spec,"Empty","None");}
 void setToggle(Item& it,bool b){it.val=b;if(it.tab=="Settings"&&it.name=="Load on start"){autoload=b;saveStore();}}
 J snapshot(){J j=J::object();for(auto& [id,it]:items){if(it.tab=="Settings"||it.spec.value("NoSave",false))continue;J s=J::object();if(it.kind=="Toggle"||it.kind=="Slider"||it.kind=="RangeSlider"||it.kind=="Dropdown"||it.kind=="Textbox")s["value"]=it.val;if(it.bind){s["key"]=it.key==ImGuiKey_None?"":ImGui::GetKeyName(it.key);s["mode"]=it.mode;}if(it.color){s["hsv"]={it.h,it.s,it.v,it.alpha};s["animation"]=it.animation;}if(!s.empty())j[id]=s;}return j;}
 void restore(const J& j){if(!j.is_object())return;for(auto& e:j.items()){auto i=items.find(e.key());if(i==items.end()||!e.value().is_object())continue;auto& it=i->second;auto& v=e.value();if(v.contains("value")){const auto& value=v["value"];if(it.kind=="RangeSlider"&&value.is_array()&&value.size()==2&&value[0].is_number()&&value[1].is_number()){it.val=J::array({it.spec.value("Min",0.f),it.spec.value("Max",100.f)});setNumber(it,0,std::min(value[0].get<float>(),value[1].get<float>()));setNumber(it,1,std::max(value[0].get<float>(),value[1].get<float>()));}else if(it.kind=="Slider"&&value.is_number())setNumber(it,0,value.get<float>());else if(it.kind!="RangeSlider"&&it.kind!="Slider"&&(value.type()==it.val.type()||(it.kind=="Dropdown"&&value.is_string())))it.val=value;}if(it.kind=="Textbox"&&it.val.is_string())std::snprintf(it.input.data(),it.input.size(),"%s",it.val.get<std::string>().c_str());if(it.bind){it.key=parseKey(str(v,"key"));it.mode=str(v,"mode","Toggle");}if(it.color&&v.contains("hsv")&&v["hsv"].is_array()&&v["hsv"].size()==4){auto& a=v["hsv"];if(std::all_of(a.begin(),a.end(),[](auto& x){return x.is_number();})){it.h=std::clamp(a[0].get<float>(),0.f,1.f);it.s=std::clamp(a[1].get<float>(),0.f,1.f);it.v=std::clamp(a[2].get<float>(),0.f,1.f);it.alpha=std::clamp(a[3].get<float>(),0.f,1.f);setColor(it);it.animation=str(v,"animation","None");}}}}
 std::filesystem::path storePath(){return "blossom_configs.json";}
 void saveStore(){try{std::ofstream f(storePath());if(f)f<<J{{"configs",configs},{"autoload",autoload},{"name",autoloadName}}.dump(2);}catch(...) {}}
 void loadStore(){try{std::ifstream f(storePath());if(!f)return;J v;f>>v;if(v.contains("configs")&&v["configs"].is_object())configs=v["configs"];autoload=v.value("autoload",false);autoloadName=str(v,"name");if(auto* it=setting("Load on start"))it->val=autoload;if(auto* it=setting("Config"))if(!autoloadName.empty())it->val=autoloadName;if(autoload&&configs.contains(autoloadName))restore(configs[autoloadName]);}catch(...) {}}
 void configAction(std::string action){auto* p=setting("Config name");auto name=p?trim(p->input.data()):"";if(action=="Create"){if(name.empty()){notify("Enter a config name first.");return;}configs[name]=snapshot();selectedConfig=name;saveStore();notify("Created \""+name+"\".");}else if(!selectedConfig.empty()&&configs.contains(selectedConfig)){if(action=="Load"){restore(configs[selectedConfig]);notify("Loaded \""+selectedConfig+"\".");}else if(action=="Delete"){auto k=selectedConfig;configs.erase(k);selectedConfig.clear();if(autoloadName==k){autoloadName.clear();if(auto* q=setting("Config"))q->val=nullptr;}saveStore();notify("Deleted \""+k+"\".");}else if(action=="Overwrite"){configs[selectedConfig]=snapshot();saveStore();notify("Overwrote \""+selectedConfig+"\".");}}}
 float itemH(Item& i){if(i.kind=="Divider")return 9;if(i.kind=="Slider"||i.kind=="RangeSlider")return 33;if(i.kind=="Dropdown")return 47;if(i.kind=="Button")return 28;if(i.kind=="Textbox")return 26;if(i.kind=="Listbox")return i.spec.value("Height",177.f);return 16;}
 float sectionH(Section& s){float h=24+(s.desc.empty()?0:16)+20;for(auto& id:s.items)h+=itemH(items.at(id))+6;return h-6;}
 void startDrag(std::string mode,ImVec2 origin){dragMode=mode;dragStart=mouse;dragOrigin=origin;startW=gw;startH=gh;closePopup();}
 void keyChip(Item& it,Rect r){bool h=hover(r);fill(r,mix(col("Element"),col("HoveredElement"),A(it.id+"/keyhover",h?1:0,Fast)),3);border(r,listening==it.id?"Accent":"Outline",3);label(r,listening==it.id?"...":keyName(it.key),listening==it.id?"Accent":"InactiveText",11,true);if(hit(r)){listening=it.id;closePopup();}else if(hit(r,1))openPopup(it,"key",r);followAnchor(it,r,"key");}
 void swatch(Item& it,Rect r){fill(r,"Element",3);Color c=it.rgba;c[3]=1-it.alpha;fill(r,c,3);border(r,hover(r)?"Accent":"Outline",3);if(hit(r))openPopup(it,"color",r);followAnchor(it,r,"color");}
 float number(Item& it,int ep=0){if(it.val.is_array()&&it.val.size()>static_cast<size_t>(ep)&&it.val[ep].is_number())return it.val[ep].get<float>();return it.val.is_number()?it.val.get<float>():0;}
 void setNumber(Item& it,int ep,float x){float lo=it.spec.value("Min",0.f),hi=it.spec.value("Max",100.f),factor=std::pow(10.f,it.spec.value("Decimals",0));x=std::clamp(std::round(x*factor)/factor,lo,hi);if(it.kind=="RangeSlider"){if(!it.val.is_array()||it.val.size()!=2)it.val=J::array({lo,hi});it.val[ep]=std::clamp(x,ep?number(it,0):lo,ep?hi:number(it,1));}else it.val=x;}
 std::string format(Item& it,int ep){char b[80];std::snprintf(b,sizeof(b),"%.*f%s",std::clamp(it.spec.value("Decimals",0),0,6),number(it,ep),str(it.spec,"Suffix").c_str());return b;}
 void inputStyle(float height=24){
 auto raw=[&](const char* k){return ImGui::ColorConvertU32ToFloat4(pack(col(k)));};
 ImGui::PushStyleVar(ImGuiStyleVar_Alpha,std::clamp(alpha,0.f,1.f));
 ImGui::PushStyleColor(ImGuiCol_FrameBg,raw("Element"));ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,raw("HoveredElement"));ImGui::PushStyleColor(ImGuiCol_Text,raw("Text"));ImGui::PushStyleColor(ImGuiCol_TextDisabled,raw("InactiveText"));ImGui::PushStyleColor(ImGuiCol_Border,raw("Outline"));ImGui::PushStyleColor(ImGuiCol_TextSelectedBg,raw("Accent"));
 ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,3.f);ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,V(6,std::max(1.f,(height-ImGui::GetFontSize())*.5f)));
 }
 void endInputStyle(){ImGui::PopStyleVar(4);ImGui::PopStyleColor(6);}
 void numChip(Item& it,int ep,Rect r){std::string id=it.id+"/num"+std::to_string(ep);if(editId==id&&shown&&alpha>.98f&&dragMode.empty()&&clip.has(r.a())&&clip.has(V(r.x+r.w-1,r.y+r.h-1))){ImGui::SetCursorScreenPos(r.a());ImGui::SetNextItemWidth(r.w);inputStyle(17);if(focusNum){ImGui::SetKeyboardFocusHere();focusNum=false;}bool enter=ImGui::InputText(("##"+id).c_str(),numInput.data(),numInput.size(),ImGuiInputTextFlags_EnterReturnsTrue|ImGuiInputTextFlags_AutoSelectAll|ImGuiInputTextFlags_CharsScientific);if(enter||ImGui::IsItemDeactivatedAfterEdit()){char* end=nullptr;float v=std::strtof(numInput.data(),&end);if(end!=numInput.data()&&std::isfinite(v))setNumber(it,ep,v);editId.clear();}else if(ImGui::IsKeyPressed(ImGuiKey_Escape)||ImGui::IsItemDeactivated())editId.clear();if(ImGui::IsItemHovered()&&ImGui::IsMouseClicked(0))consumed=true;endInputStyle();return;}gradient(r,"Element",3);border(r,"Outline",3);label(r,format(it,ep),"InactiveText",11,true);if(hit(r)){editId=id;std::snprintf(numInput.data(),numInput.size(),"%.*f",it.spec.value("Decimals",0),number(it,ep));focusNum=true;}}
 void drawItem(Item& it,Rect r){elementY[it.id]=r.y;if(highlight==it.id&&now<highlightUntil)fill({r.x-3,r.y-2,r.w+6,r.h+4},"Accent",4,.24f*float(std::min(1.0,highlightUntil-now)));if(it.kind=="Divider"){line(V(r.x,r.y+4),V(r.x+r.w,r.y+4),"Outline");return;}
 if(it.kind=="Toggle"||it.kind=="Colorpicker"||it.kind=="Keybind"||it.kind=="Label"){float right=r.x+r.w;bool toggle=it.kind=="Toggle",on=toggle&&it.val.is_boolean()&&it.val.get<bool>();if(toggle){Rect tr{right-26,r.y+1,26,14};float v=std::clamp(it.toggle.step(on?1:0,dt,Knob),0.f,1.f);gradient(tr,mix(col("Element"),col("Accent"),std::clamp(v,0.f,1.f)),7);border(tr,"Outline",7);dl->AddCircleFilled(V(tr.x+6+13*v,tr.y+7),5,pack(mix(col("InactiveText"),col("Text"),std::clamp(v,0.f,1.f)),alpha));right-=30;}if(it.bind){float w=std::max(16.f,ImGui::GetFont()->CalcTextSizeA(11,1000,0,keyName(it.key).c_str()).x+8);keyChip(it,{right-w,r.y,w,15});right-=w+6;}if(it.color){swatch(it,{right-12,r.y+2,12,12});right-=16;}label({r.x,r.y,std::max(0.f,right-r.x),16},it.name,toggle&&!on&&!hover(r)?"InactiveText":"Text");if(toggle&&hit(r))setToggle(it,!on);return;}
 if(it.kind=="Slider"||it.kind=="RangeSlider"){bool range=it.kind=="RangeSlider";float lo=it.spec.value("Min",0.f),hi=it.spec.value("Max",100.f);float denom=std::max(.0001f,hi-lo);float rw=std::max(22.f,ImGui::GetFont()->CalcTextSizeA(11,1000,0,format(it,0).c_str()).x+8),rw2=range?std::max(22.f,ImGui::GetFont()->CalcTextSizeA(11,1000,0,format(it,1).c_str()).x+8):0;float right=r.x+r.w;if(range){numChip(it,1,{right-rw2,r.y,rw2,15});right-=rw2+2;}numChip(it,0,{right-rw,r.y,rw,15});label({r.x,r.y,std::max(0.f,right-rw-r.x-4),17},it.name);Rect tr{r.x+1,r.y+25,r.w-2,7};gradient(tr,"Element",3.5f);border(tr,"Outline",3.5f);float a=it.low.step((number(it)-lo)/denom,dt,Knob),b=range?it.high.step((number(it,1)-lo)/denom,dt,Knob):a;a=std::clamp(a,0.f,1.f);b=std::clamp(b,0.f,1.f);float x=tr.x+5+a*(tr.w-10),y=tr.y+3.5f,x2=tr.x+5+b*(tr.w-10);gradient({range?x:tr.x,tr.y,std::max(0.f,range?x2-x:x-tr.x),7},"Accent",3.5f);dl->AddCircleFilled(V(x,y),5.5f,C("Text"));if(range)dl->AddCircleFilled(V(x2,y),5.5f,C("Text"));if(hit({tr.x,tr.y-5,tr.w,tr.h+10})){dragId=it.id;dragEndpoint=range&&std::abs(mouse.x-x2)<std::abs(mouse.x-x)?1:0;}if(dragId==it.id&&ImGui::IsMouseDown(0))setNumber(it,dragEndpoint,lo+std::clamp((mouse.x-tr.x-5)/(tr.w-10),0.f,1.f)*denom);return;}
 if(it.kind=="Dropdown"){label({r.x,r.y,r.w,16},it.name);Rect b{r.x+1,r.y+22,r.w-2,24};gradient(b,"Element",3);float emphasis=A(it.id+"/dropBorder",popupOpen&&popupId==it.id?1:0,Fast);dl->AddRect(b.a(),b.b(),pack(mix(col("Outline"),col("Accent"),std::clamp(emphasis,0.f,1.f)),alpha),3,0,1);label({b.x+6,b.y,b.w-30,b.h},caption(it),"InactiveText",13);icon("layout",b.x+b.w-20,b.y+5,14,"InactiveText","Element");if(hit(b))openPopup(it,"dropdown",b);followAnchor(it,b,"dropdown");return;}
 if(it.kind=="Button"){if(button({r.x+1,r.y+1,r.w-2,26},it.id,it.name))configAction(it.name);return;}
 if(it.kind=="Textbox"){Rect b{r.x+1,r.y+1,r.w-2,24};if(shown&&alpha>.98f&&!searchOpen&&!popupOpen&&dragMode!="section"&&dragMode!="section_settle"&&clip.has(b.a())&&clip.has(V(b.x+b.w-1,b.y+b.h-1))){ImGui::SetCursorScreenPos(b.a());ImGui::SetNextItemWidth(b.w);inputStyle();if(ImGui::InputTextWithHint(("##"+it.id).c_str(),str(it.spec,"Placeholder",it.name).c_str(),it.input.data(),it.input.size()))it.val=it.input.data();if(ImGui::IsItemHovered()&&ImGui::IsMouseClicked(0))consumed=true;endInputStyle();}else{gradient(b,"Element",3);border(b,"Outline",3);label({b.x+6,b.y,b.w-12,b.h},it.input[0]?it.input.data():str(it.spec,"Placeholder",it.name),"InactiveText",13);}return;}
 if(it.kind=="Listbox"){fill(r,"Element",3);border(r,"Outline",3);Rect saved=clip;clip=intersect(clip,r);dl->PushClipRect(clip.a(),clip.b(),true);if(configs.empty())label(r,str(it.spec,"Empty","No configs yet"),"InactiveText",12,true);else{auto& sg=scrollGoal[it.id];if(hover(r))sg=std::clamp(sg-ImGui::GetIO().MouseWheel*30,0.f,std::max(0.f,float(configs.size())*24-r.h));float y=r.y-A(it.id+"/scroll",sg,Follow);for(auto& e:configs.items()){Rect b{r.x+1,y,r.w-2,24};if(selectedConfig==e.key())fill({b.x+5,b.y+6,3,12},"Accent",1);label({b.x+(selectedConfig==e.key()?14:7),b.y,b.w-18,b.h},e.key(),selectedConfig==e.key()?"Text":"InactiveText");if(hit(b))selectedConfig=e.key();y+=24;}}dl->PopClipRect();clip=saved;return;}
 }
 void drawSection(Section& s,Rect r,bool ghost=false,bool floating=false){if(!floating){sectionBounds[s.id]=r;sectionY[s.id]=r.y;}if(ghost)return;if(highlight==s.id&&now<highlightUntil)fill({r.x-2,r.y-2,r.w+4,20},"Accent",4,.24f*float(std::min(1.0,highlightUntil-now)));Rect title{r.x,r.y,r.w,s.desc.empty()?16.f:32.f};const char* titleColor=hover(title)?"Text":"InactiveText";icon(s.icon,r.x,r.y,16,titleColor,"Tab");label({r.x+27,r.y,r.w-27,16},s.name,titleColor);if(!floating&&hit(title)){dragSection=s.id;dragStart=mouse;sectionGrab=sub(mouse,r.a());dragSectionX.snap(r.x);dragSectionY.snap(r.y);dragSectionW=r.w;ghostX.snap(r.x);ghostY.snap(r.y);ghostAlpha.snap(0);dragMode="section_pending";closePopup();}float y=r.y+24;if(!s.desc.empty()){label({r.x,r.y+18,r.w,14},s.desc,"InactiveText",11);y+=16;}Rect card{r.x+1,y+1,r.w-2,r.y+r.h-y-2};fill(card,"Inline",4);border(card,floating&&dragMode=="section"?"Accent":"Outline",4);y+=10;for(auto& id:s.items){auto& it=items.at(id);Rect row{r.x+10,y,r.w-20,itemH(it)};if(row.y+row.h>=clip.y&&row.y<clip.y+clip.h)drawItem(it,row);else elementY[id]=y;y+=row.h+6;}}
 void drawColumns(Rect area){float width=(area.w-10)/2;float oldAlpha=alpha;alpha*=std::clamp(pageAlpha.step(1,dt,Soft),0.f,1.f);float off=pageOffset.step(0,dt,Soft);for(int side=0;side<2;side++){Rect colr{area.x+side*(width+10),area.y,width,area.h};auto& ids=order[tab][side];float total=0;for(auto& id:ids)total+=sectionH(sections.at(id))+10;total=std::max(0.f,total-10);std::string sk=tab+"/"+std::to_string(side);auto& goal=scrollGoal[sk];float maxScroll=std::max(0.f,total-area.h);if(!searchOpen&&shown&&colr.has(mouse)&&dragMode!="section"&&dragMode!="section_settle"&&ImGui::GetIO().MouseWheel!=0&&(!popupOpen||!popupBox.has(mouse))){if(popupOpen)closePopup();goal-=ImGui::GetIO().MouseWheel*42;}goal=std::clamp(goal,0.f,maxScroll);float scroll=A(sk+"/scroll",goal,Follow);Rect saved=clip;clip=intersect(saved,colr);dl->PushClipRect(clip.a(),clip.b(),true);float y=0;for(auto& id:ids){auto& s=sections.at(id);float h=sectionH(s);bool ghost=(dragMode=="section"||dragMode=="section_settle")&&dragSection==id;sectionTargets[id]={colr.x,area.y-scroll+off+y,width,h};float local=ghost?y:A(id+"/layout-v2",y,Settle);float pos=area.y-scroll+off+local;drawSection(s,{colr.x,pos,width,h},ghost);y+=h+10;}if(!searchJump.empty()){auto it=elementY.find(searchJump),sec=sectionY.find(searchJump);bool belongs=std::find(ids.begin(),ids.end(),searchJump)!=ids.end();if(items.count(searchJump))belongs=std::find(ids.begin(),ids.end(),items.at(searchJump).section)!=ids.end();if(belongs&&(it!=elementY.end()||sec!=sectionY.end())){float pos=it!=elementY.end()?it->second:sec->second;goal=std::clamp(scroll+pos-area.y-40,0.f,maxScroll);highlight=searchJump;highlightUntil=now+1.6;searchJump.clear();}}dl->PopClipRect();clip=saved;Color c=col("Tab"),clear=c;clear[3]=0;if(scroll>1)dl->AddRectFilledMultiColor(colr.a(),V(colr.x+width,colr.y+14),pack(c,alpha),pack(c,alpha),pack(clear,alpha),pack(clear,alpha));if(scroll<maxScroll-1)dl->AddRectFilledMultiColor(V(colr.x,colr.y+colr.h-14),colr.b(),pack(clear,alpha),pack(clear,alpha),pack(c,alpha),pack(c,alpha));}alpha=oldAlpha;}
 struct NavPosition{std::string name,icon;float y;bool category;};
 std::vector<NavPosition> navPositions(){std::vector<NavPosition> out;float y=56;bool hadTab=false,afterCategory=false;
 for(auto& n:data["nav"]){if(n.contains("category")){if(hadTab)y+=25;out.push_back({str(n,"category"),"",y-6,true});afterCategory=true;}
 else{y+=afterCategory?25:32;out.push_back({str(n,"Name"),str(n,"Icon"),y-14,false});hadTab=true;afterCategory=false;}}
 return out;}
 float minWindowHeight(){float bottom=0;for(auto& n:navPositions())bottom=std::max(bottom,n.y+(n.category?12:28));return std::max(380.f,std::ceil((bottom+6+28+10)/2)*2);}
 void drawWindow(){float a=windowAlpha.step(shown?1:0,dt,shown?Smooth:Fast);scale.step(shown?1:.97f,dt,shown?Smooth:Fast);if(a<.003f&&!shown)return;alpha=std::clamp(a,0.f,1.f);float x=wx.step(gx,dt,Follow),y=wy.step(gy,dt,Follow),w=ww.step(gw,dt,Follow),h=wh.step(gh,dt,Follow);float sc=scale.x;x+=(1-sc)*w/2;y+=(1-sc)*h/2;w*=sc;h*=sc;Rect win{x,y,w,h};markRegion(win,11);shadow(win,6);fill(win,"Background",6);border(win,"Outline",6);fill({x+142,y,w-142,h},"Tab",6);line(V(x+141,y),V(x+141,y+h),"Outline");icon("logo",x+20,y+15,20,"Accent");label({x+51,y+11,87,28},"MOON","Text",16,false,true);
 auto nav=navPositions();float dest=67;for(auto& n:nav)if(!n.category&&n.name==tab)dest=n.y+1;
 float ay=y+tabY.step(dest,dt,Soft);
 Rect oldClip=clip;clip=intersect(clip,{x,y+49,141,std::max(0.f,h-93)});dl->PushClipRect(clip.a(),clip.b(),true);
 fill({x+11,ay,119,26},"Inline",5);border({x+11,ay,119,26},"Outline",5);
 for(auto& n:nav){float ty=y+n.y;if(n.category){label({x+10,ty,121,12},n.name,"InactiveText",9);continue;}
 Rect r{x+10,ty,121,28};bool active=n.name==tab;icon(n.icon,x+16,ty+6,16,active||hover(r)?"Text":"InactiveText",active?"Inline":"Background");label({x+43,ty,88,28},n.name,active||hover(r)?"Text":"InactiveText",13);if(hit(r))selectTab(n.name);}
 dl->PopClipRect();clip=oldClip;
 Rect sb{x+11,y+h-37,119,26};fill(sb,"Inline",5);border(sb,"Outline",5);icon("search",sb.x+6,sb.y+6,14,"InactiveText","Inline");label({sb.x+30,sb.y,sb.w-34,sb.h},query[0]?query.data():"Search...","InactiveText",13);if(hit(sb)){closePopup();searchOpen=true;focusSearch=true;searchAlpha.snap(0);searchOffset.snap(10);searchScroll=0;}
 Rect area{x+152,y+10,w-162,h-20};sectionBounds.clear();sectionTargets.clear();sectionY.clear();elementY.clear();drawColumns(area);if((dragMode=="section"||dragMode=="section_settle")&&!dragSection.empty()){auto& sec=sections.at(dragSection);bool settle=dragMode=="section_settle";auto slot=sectionBounds.find(dragSection);float tx=mouse.x-sectionGrab.x,ty=mouse.y-sectionGrab.y;if(slot!=sectionBounds.end()){
 float g=std::clamp(ghostAlpha.step(settle?0.f:1.f,dt,Fast),0.f,1.f);
 Rect placeholder{ghostX.step(slot->second.x,dt,Smooth),ghostY.step(slot->second.y,dt,Smooth),slot->second.w,slot->second.h};
 if(g>.003f){Rect ghostClip=intersect(clip,area);dl->PushClipRect(ghostClip.a(),ghostClip.b(),true);fill(placeholder,"Accent",4,.08f*g);border(placeholder,"Accent",4,g);dl->PopClipRect();}
 if(settle){tx=slot->second.x;ty=slot->second.y;}
 }Rect r{dragSectionX.step(tx,dt,settle?Smooth:Follow),dragSectionY.step(ty,dt,settle?Smooth:Follow),dragSectionW,sectionH(sec)};markRegion(r,2);drawSection(sec,r,false,true);if(settle&&std::abs(r.x-tx)<.3f&&std::abs(r.y-ty)<.3f&&ghostAlpha.x<.01f){if(slot!=sectionBounds.end()){float local=slot->second.y-area.y+A(tab+"/"+std::to_string(sec.side)+"/scroll",scrollGoal[tab+"/"+std::to_string(sec.side)],Follow)-pageOffset.x;anim[sec.id+"/layout-v2"].snap(local);}dragMode.clear();dragSection.clear();}}
 Rect corner{x+w-12,y+h-12,12,12};line(V(x+w-9,y+h-2),V(x+w-2,y+h-9),"Outline");line(V(x+w-6,y+h-2),V(x+w-2,y+h-6),"Outline");if(hover(corner)){ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);}if(hit(corner))startDrag("resize",V(gx,gy));else if(hit({x+w-4,y+10,5,h-22}))startDrag("resizeX",V(gx,gy));else if(hit({x+145,y+h-4,w-158,5}))startDrag("resizeY",V(gx,gy));else if(hit(win))startDrag("window",V(gx,gy));alpha=1;}
 void drawPopup(){
 if(popupKind.empty()||!items.count(popupId))return;
 if(popupOpen&&!popupAnchorSeen)closePopup();
 auto& it=items.at(popupId);std::string kind=popupKind;auto opts=options(it);bool dropdown=kind=="dropdown";
 float w=dropdown?popupAnchor.w:(kind=="color"||kind=="animation")?216.f:202.f;
 float h=dropdown?std::max(24.f,std::min(float(opts.size()),float(it.spec.value("MaxRows",10)))*24):(kind=="color"||kind=="animation")?268.f:72.f;
 w=std::min(w,std::max(1.f,stageW-16));h=std::min(h,std::max(1.f,stageH-16));
 float x=std::clamp(popupAnchor.x-(dropdown||kind=="key"?0.f:8.f),dropdown?4.f:8.f,std::max(dropdown?4.f:8.f,stageW-w-(dropdown?4.f:8.f)));
 float y=popupAnchor.y+popupAnchor.h+6;
 if(dropdown&&y+h>stageH-8&&popupAnchor.y-6-h>8)y=popupAnchor.y-h-6;
 y=std::clamp(y,8.f,std::max(8.f,stageH-h-8));
 float a=popupA.step(popupOpen?1:0,dt,dropdown?Fast:Smooth);
 if(!popupOpen&&a<.003f){popupKind.clear();popupId.clear();return;}
 if(!dropdown)y+=popupY.step(popupOpen?0:-4,dt,Settle);
 popupBox={x,y,w,h};float prev=alpha;alpha=std::clamp(a,0.f,1.f);popupRendering=true;overlayPass=popupOpen;
 markRegion(popupBox,dropdown?2:11);if(!dropdown)shadow(popupBox,5);fill(popupBox,"Background",dropdown?3:5);border(popupBox,"Outline",dropdown?3:5);
 if(dropdown){
 Rect saved=clip;clip=intersect(clip,popupBox);dl->PushClipRect(clip.a(),clip.b(),true);
 if(hover(popupBox))dropdownScroll=std::clamp(dropdownScroll-ImGui::GetIO().MouseWheel*30,0.f,std::max(0.f,float(opts.size())*24-h));
 float yy=y-A(it.id+"/dropdownScroll",dropdownScroll,Follow);size_t index=0;
 for(auto& option:opts){
 float offset=now-popupStarted>=std::min(index+1,size_t(10))*.012?A(it.id+"/optionOffset/"+std::to_string(index),0,Smooth):6;
 Rect r{x+1,yy+offset,w-2,24};bool multi=it.spec.value("Multi",false);bool selected=multi&&it.val.is_array()?std::find(it.val.begin(),it.val.end(),J(option))!=it.val.end():it.val==option;
 float k=std::clamp(A(it.id+"/option/"+option,selected?1:0,Fast),0.f,1.f),hovered=std::clamp(A(it.id+"/optionHover/"+option,hover(r)?1:0,Fast),0.f,1.f);
 if(std::max(k,hovered)>.001f)fill(r,mix(col("Tab"),col("Inline"),hovered),index==0||index+1==opts.size()?3:0,std::max(k,hovered));
 if(k>.01f)fill({r.x+6,r.y+6,2,12},"Accent",1,k);
 label({r.x+8+9*k,r.y,r.w-22,r.h},option,selected?"Text":"InactiveText",13);
 if(hit(r)){if(multi){J v=it.val;if(!v.is_array())v=J::array();auto p=std::find(v.begin(),v.end(),J(option));if(p==v.end())v.push_back(option);else v.erase(p);setDrop(it,std::move(v));}else{setDrop(it,option);closePopup();overlayPass=false;}}
 yy+=24;++index;
 }
 if(opts.empty())label(popupBox,str(it.spec,"Empty","None"),"InactiveText",12,true);dl->PopClipRect();clip=saved;
 }
 else if(kind=="key"){Rect tr{x+10,y+9,w-20,25};fill(tr,"Element",4);border(tr,"Outline",4);float p=A(it.id+"/mode",it.mode=="Hold"?1:0,Knob);fill({tr.x+2+p*(tr.w/2-1),tr.y+2,tr.w/2-3,21},"Accent",4);label({tr.x,tr.y,tr.w/2,tr.h},"On Toggle","Text",12,true);label({tr.x+tr.w/2,tr.y,tr.w/2,tr.h},"On Hold","Text",12,true);if(hit({tr.x,tr.y,tr.w/2,tr.h}))it.mode="Toggle";if(hit({tr.x+tr.w/2,tr.y,tr.w/2,tr.h}))it.mode="Hold";if(button({x+10,y+42,w-20,23},it.id+"/reset","Reset")){it.key=ImGuiKey_None;closePopup();}}
 else if(kind=="color"||kind=="animation"){Rect sv{x+11,y+11,172,166},hr{x+195,y+11,10,166},ar{x+11,y+189,194,10};Color white{1,1,1,1},black{0,0,0,1},transBlack{0,0,0,0},pure=hsv(it.h,1,1);dl->AddRectFilledMultiColor(sv.a(),sv.b(),pack(white,alpha),pack(pure,alpha),pack(pure,alpha),pack(white,alpha));dl->AddRectFilledMultiColor(sv.a(),sv.b(),pack(transBlack,alpha),pack(transBlack,alpha),pack(black,alpha),pack(black,alpha));for(int i=0;i<6;i++){Rect rr{hr.x,hr.y+hr.h*i/6,hr.w,hr.h/6};auto c=hsv(i/6.f,1,1),d=hsv((i+1)/6.f,1,1);dl->AddRectFilledMultiColor(rr.a(),rr.b(),pack(c,alpha),pack(c,alpha),pack(d,alpha),pack(d,alpha));}for(int i=0;i<33;i++)for(int j=0;j<2;j++)fill({ar.x+i*6,ar.y+j*5,std::min(6.f,ar.w-i*6),5},((i+j)%2)?Color{.34f,.34f,.34f,1}:Color{.65f,.65f,.65f,1});Color clear=it.rgba;clear[3]=0;dl->AddRectFilledMultiColor(ar.a(),ar.b(),pack(it.rgba,alpha),pack(clear,alpha),pack(clear,alpha),pack(it.rgba,alpha));auto ring=[&](ImVec2 p,Color c){dl->AddCircleFilled(p,5,pack(c,alpha));dl->AddCircle(p,5,C("Text"),0,1.5f);};ring(V(sv.x+6+A(it.id+"/s",it.s,Knob)*(sv.w-12),sv.y+6+(1-A(it.id+"/v",it.v,Knob))*(sv.h-12)),it.rgba);ring(V(hr.x+5,hr.y+6+A(it.id+"/h",it.h,Knob)*(hr.h-12)),pure);ring(V(ar.x+6+A(it.id+"/a",it.alpha,Knob)*(ar.w-12),ar.y+5),it.rgba);if(kind=="color"){if(hit(sv))dragOverlay="sv";if(hit({hr.x-5,hr.y,20,hr.h}))dragOverlay="hue";if(hit({ar.x,ar.y-5,ar.w,20}))dragOverlay="alpha";}if(ImGui::IsMouseDown(0)){if(dragOverlay=="sv"){it.s=std::clamp((mouse.x-sv.x-6)/(sv.w-12),0.f,1.f);it.v=1-std::clamp((mouse.y-sv.y-6)/(sv.h-12),0.f,1.f);setColor(it);}else if(dragOverlay=="hue"){it.h=std::clamp((mouse.y-hr.y-6)/(hr.h-12),0.f,.99999f);setColor(it);}else if(dragOverlay=="alpha")it.alpha=std::clamp((mouse.x-ar.x-6)/(ar.w-12),0.f,1.f);}else dragOverlay.clear();label({x+10,y+210,w-20,16},"Animations");Rect b{x+11,y+232,w-22,26};if(button(b,it.id+"/animation",it.animation,false))popupKind=kind=="animation"?"color":"animation";icon("layout",b.x+b.w-20,b.y+6,14,"InactiveText","Element");if(kind=="animation"){Rect p{x+11,y+158,w-22,72};fill(p,"Background",3);border(p,"Outline",3);int k=0;for(auto s:{"None","Rainbow","Pulse"}){Rect r{p.x,p.y+24*k++,p.w,24};if(it.animation==s)fill({r.x+6,r.y+6,3,12},"Accent",1);label({r.x+14,r.y,r.w-20,r.h},s,it.animation==s?"Text":"InactiveText");if(hit(r)){it.animation=s;popupKind="color";}}}}
 alpha=prev;overlayPass=false;popupRendering=false;}
 void searchGo(const Entry& e){selectTab(e.tab);searchJump=e.id;searchOpen=false;}
 void drawSearch(){float a=searchAlpha.step(searchOpen?1:0,dt,searchOpen?Smooth:Fast);if(a<.003f&&!searchOpen)return;alpha=std::clamp(a,0.f,1.f);overlayPass=true;Rect window{wx.x,wy.x,ww.x,wh.x};fill(window,Color{0,0,0,.55f},6);float w=std::min(420.f,window.w-20),h=std::min(340.f,window.h-20);Rect m{window.x+(window.w-w)/2,window.y+(window.h-h)/2+searchOffset.step(searchOpen?0:7,dt,Smooth),w,h};fill(m,"Background",6);border(m,"Outline",6);label({m.x+20,m.y+10,w-60,24},query[0]?query.data():"Search","Text",14);if(button({m.x+w-42,m.y+10,26,24},"search/close",""))searchOpen=false;icon("close",m.x+w-36,m.y+15,14,"Text","Element");if(!consumed&&ImGui::IsMouseClicked(0)&&window.has(mouse)&&!m.has(mouse)){searchOpen=false;consumed=true;}if(searchOpen){ImGui::SetCursorScreenPos(V(m.x+21,m.y+43));ImGui::SetNextItemWidth(w-42);inputStyle(34);if(focusSearch){ImGui::SetKeyboardFocusHere();focusSearch=false;}bool enter=ImGui::InputTextWithHint("##BlossomSearch","Type to search...",query.data(),query.size(),ImGuiInputTextFlags_EnterReturnsTrue);if(ImGui::IsItemEdited())searchScroll=0;endInputStyle();std::string q=lower(query.data());std::vector<const Entry*> matches;if(!q.empty())for(auto& e:index)if(lower(e.name).find(q)!=std::string::npos&&matches.size()<30)matches.push_back(&e);if(enter&&!matches.empty())searchGo(*matches.front());Rect r{m.x+20,m.y+88,m.w-40,m.h-98};if(hover(r))searchScroll=std::clamp(searchScroll-ImGui::GetIO().MouseWheel*42,0.f,std::max(0.f,float(matches.size())*48-r.h));Rect saved=clip;clip=intersect(clip,r);dl->PushClipRect(clip.a(),clip.b(),true);float y=r.y-A("search/scroll",searchScroll,Follow);for(auto e:matches){Rect b{r.x,y,r.w,44};if(hover(b))fill(b,"HoveredElement",4,.3f);fill({b.x+4,b.y+8,3,28},"Accent",1);label({b.x+14,b.y+5,b.w-18,18},e->name,"Text",13);label({b.x+14,b.y+22,b.w-18,16},e->tab+" / "+sections.at(e->section).name+" - "+e->kind,"InactiveText",11);if(hit(b)){searchGo(*e);break;}y+=48;}if(matches.empty()&&!q.empty())label(r,"No results","InactiveText",12,true);dl->PopClipRect();clip=saved;}overlayPass=false;alpha=1;}
 void drawOverlays(){
 overlayPass=true;bool saveShown=shown;shown=true;
 auto textW=[&](const std::string& str,float sz=12.f){auto* f=pickFont(family,casing=="Bold Case"?"Bold":weight);return f->CalcTextSizeA(sz,10000,0,caseText(str).c_str()).x;};
 float wa=waterAlpha.step(flag("Watermark")?1:0,dt,Smooth),ha=hotAlpha.step(flag("Hotkey List")?1:0,dt,Smooth);
 const std::string w1="MOON",w2="operation one",w3="Preview (@local)";
 float wmW=8+16+8+textW(w1)+8+1+8+textW(w2)+8+1+8+13+8+textW(w3)+10;
 if(!wmMoved)wm=V((stageW-wmW)/2,stageH-44);if(!hkMoved)hk=V(14,stageH/2-150);
 auto plate=[&](Rect r){markRegion(r,2);fill(r,"Background",6);border(r,"Outline",6);};
 if(wa>.003f){alpha=std::clamp(wa,0.f,1.f);Rect r{A("wm/x",wm.x,Follow),A("wm/y",wm.y,Follow),wmW,28};plate(r);
 float x=r.x+8;icon("logo",x,r.y+6,16,"Accent");x+=24;label({x,r.y,textW(w1)+1,28},w1);x+=textW(w1)+8;line(V(x,r.y+7),V(x,r.y+21),"Outline");x+=9;
 label({x,r.y,textW(w2)+1,28},w2);x+=textW(w2)+8;line(V(x,r.y+7),V(x,r.y+21),"Outline");x+=9;icon("user",x,r.y+7.5f,13,"Text");x+=21;label({x,r.y,textW(w3)+1,28},w3);
 if(!searchOpen&&!popupOpen&&hit(r)){wmMoved=true;startDrag("wm",wm);}}
 if(ha>.003f&&stageW>600){alpha=std::clamp(ha,0.f,1.f);Rect r{A("hk/x",hk.x,Follow),A("hk/y",hk.y,Follow),41+std::ceil(textW("Hotkeys")),25};plate(r);icon("key",r.x+10,r.y+5.5f,14,"Accent");label({r.x+32,r.y,textW("Hotkeys")+1,r.h},"Hotkeys");if(!searchOpen&&!popupOpen&&hit(r)){hkMoved=true;startDrag("hk",hk);}
 float yy=r.y+34;for(auto& entry:index){auto found=items.find(entry.id);if(found==items.end())continue;auto& it=found->second;if(!it.bind||it.kind!="Toggle")continue;bool active=it.key!=ImGuiKey_None&&it.val.is_boolean()&&it.val.get<bool>();float a=A(it.id+"/hotkey",active?1:0,Smooth);if(a<.01f)continue;float old=alpha;alpha*=std::clamp(a,0.f,1.f);std::string value=(it.name=="Enabled"?sections.at(it.section).name:it.name)+" - "+keyName(it.key);Rect b{r.x+1-14*(1-a),yy,std::ceil(textW(value))+20,24};plate(b);fill({b.x+1,b.y+5,2,14},"Accent",1);label({b.x+10,b.y,b.w-19,b.h},value);alpha=old;yy+=33*std::clamp(a,0.f,1.f);}}
 alpha=1;int i=0;for(auto it=notes.rbegin();it!=notes.rend();++it){auto& n=*it;bool live=now<n.until;float a=n.alpha.step(live?1:0,dt,Smooth);alpha=std::clamp(a,0.f,1.f);float x=n.x.step(live?16:-36,dt,Settle),y=n.y.step(16+36.f*i,dt,Settle);Rect b{x,y,std::max(80.f,textW(n.text)+38),28};plate(b);icon("check",b.x+8,b.y+7,14,"Accent");label({b.x+28,b.y,b.w-35,b.h},n.text);if(hit(b))n.until=now;if(live)i++;}
 notes.erase(std::remove_if(notes.begin(),notes.end(),[&](Note& n){return now>=n.until&&n.alpha.x<.005f;}),notes.end());shown=saveShown;overlayPass=false;alpha=1;
 }
 void keys(){if(!listening.empty()&&items.count(listening)){for(int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_NamedKey_END;k++){auto key=(ImGuiKey)k;if(key==ImGuiKey_MouseLeft||key==ImGuiKey_MouseWheelX||key==ImGuiKey_MouseWheelY)continue;if(ImGui::IsKeyPressed(key,false)){items.at(listening).key=key==ImGuiKey_Escape?ImGuiKey_None:key;listening.clear();return;}}return;}if(ImGui::IsKeyPressed(ImGuiKey_Escape,false)){if(searchOpen)searchOpen=false;else closePopup();}for(auto& [id,it]:items){if(it.held&&!ImGui::IsKeyDown(it.key)){it.held=false;setToggle(it,false);}}if(searchOpen||!editId.empty()||ImGui::GetIO().WantTextInput)return;auto* menu=setting("Menu Key");if(menu&&menu->key!=ImGuiKey_None&&ImGui::IsKeyPressed(menu->key,false)){shown=!shown;closePopup();searchOpen=false;editId.clear();listening.clear();dragId.clear();dragMode.clear();dragSection.clear();return;}for(auto& [id,it]:items){if(!it.bind||it.kind!="Toggle"||it.key==ImGuiKey_None)continue;if(it.mode=="Hold"){if(ImGui::IsKeyPressed(it.key,false)){setToggle(it,true);it.held=true;}if(it.held&&!ImGui::IsKeyDown(it.key)){it.held=false;setToggle(it,false);}}else if(ImGui::IsKeyPressed(it.key,false))setToggle(it,!it.val.get<bool>());}}
 void dragUpdate(){
 bool down=ImGui::IsMouseDown(0);
 if(!down){dragId.clear();dragOverlay.clear();if(dragMode=="section"){dragMode="section_settle";return;}if(dragMode=="section_settle")return;dragMode.clear();dragSection.clear();return;}
 ImVec2 d=sub(mouse,dragStart);
 if(dragMode=="section_pending"&&std::hypot(d.x,d.y)>5){dragMode="section";closePopup();}
 if(dragMode=="section"&&!dragSection.empty()){
   auto& group=order[tab];auto& sec=sections.at(dragSection);int side=mouse.x<wx.x+142+(ww.x-142)/2?0:1;
   auto& target=group[side];auto current=std::find(target.begin(),target.end(),dragSection);
 size_t at=0;for(auto p=target.begin();p!=target.end();++p){if(*p==dragSection)continue;auto b=sectionTargets.find(*p);if(b==sectionTargets.end())continue;float bias=(current!=target.end()&&p<current)?-14.f:14.f;if(mouse.y>b->second.y+b->second.h*.5f+bias)++at;}
 size_t oldIndex=current==target.end()?target.size():static_cast<size_t>(current-target.begin());
 if(sec.side!=side||oldIndex!=at){for(auto& list:group)list.erase(std::remove(list.begin(),list.end(),dragSection),list.end());auto& dst=group[side];dst.insert(dst.begin()+std::min(at,dst.size()),dragSection);sec.side=side;}
   float x=wx.x+152+side*((ww.x-172)/2+10),top=wy.x+10,bottom=wy.x+wh.x-10,width=(ww.x-172)/2;
   if(mouse.x>=x&&mouse.x<=x+width){auto& goal=scrollGoal[tab+"/"+std::to_string(side)];if(mouse.y<top+36)goal-=480*dt;else if(mouse.y>bottom-36)goal+=480*dt;}
 }
 if(dragMode=="window"){gx=std::clamp(dragOrigin.x+d.x,60-gw,std::max(60-gw,stageW-60));gy=std::clamp(dragOrigin.y+d.y,0.f,std::max(0.f,stageH-30));}
 if(dragMode=="resize"||dragMode=="resizeX")gw=std::clamp(std::round((startW+d.x)/2)*2,520.f,std::max(520.f,stageW-gx-4));
 if(dragMode=="resize"||dragMode=="resizeY"){float minimum=minWindowHeight();gh=std::clamp(std::round((startH+d.y)/2)*2,minimum,std::max(minimum,stageH-gy-4));}
 if(dragMode=="wm")wm=add(dragOrigin,d);if(dragMode=="hk")hk=add(dragOrigin,d);
 }
 void draw(){auto& io=ImGui::GetIO();dt=io.DeltaTime;now=ImGui::GetTime();stageW=io.DisplaySize.x;stageH=io.DisplaySize.y;mouse=io.MousePos;regions.clear();if(!init){gx=(stageW-gw)/2;gy=(stageH-gh)/2;windowAlpha.snap(0);scale.snap(.97f);pageAlpha.snap(1);pageOffset.snap(0);init=true;}consumed=false;popupAnchorSeen=false;keys();dismissOutside();dragUpdate();for(auto& [id,it]:items){if(!it.color||it.animation=="None"||(popupId==id&&!dragOverlay.empty()))continue;if(it.animation=="Rainbow"){it.h=std::fmod(float(now)*.25f,1.f);it.s=std::max(it.s,.5f);it.v=std::max(it.v,.6f);setColor(it);}else if(it.animation=="Pulse"){it.v=.55f+.45f*(.5f+.5f*std::sin(float(now)*4));setColor(it);}}for(auto& [k,c]:targetTheme)for(int i=0;i<4;i++){auto& s=themeAnim[k][i];if(!s.ready)s.snap(theme[k][i]);theme[k][i]=std::clamp(s.step(c[i],dt,Soft),0.f,1.f);}ImGui::SetNextWindowPos(V(0,0));ImGui::SetNextWindowSize(io.DisplaySize);ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,V(0,0));ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);ImGui::Begin("##BlossomStage",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoBringToFrontOnFocus);dl=ImGui::GetWindowDrawList();clip={0,0,stageW,stageH};ImGui::PushFont(pickFont(family,weight));drawOverlays();drawWindow();drawPopup();drawSearch();ImGui::PopFont();ImGui::End();ImGui::PopStyleVar(2);}
};
Interface::Interface():p(std::make_unique<Impl>()){} Interface::~Interface()=default;void Interface::Draw(){p->draw();} const std::vector<SurfaceRegion>& Interface::Regions() const{return p->regions;}
#ifdef BLOSSOM_NATIVE_TESTS
int RunNativeTests(){
 ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize=V(1100,800);io.DeltaTime=1.f/60;LoadFonts();
 int failures=0;auto check=[&](bool ok,const char* name){std::printf("%s: %s\n",name,ok?"PASS":"FAIL");if(!ok)++failures;};
 check(fonts.size()>=28,"embedded font assets");
 check(io.Fonts->Build(),"font atlas");
 for(const auto& entry:moltoIcons){ImFont* f=nullptr;ImWchar cp=0;check(iconGlyph(entry.name,f,cp),"Molto icon glyph present");}
 check(sizeof(moltoIcons)/sizeof(moltoIcons[0])==19,"all mapped icon roles");
 {ImFont* f=nullptr;ImWchar cp=0;check(iconGlyph("logo",f,cp)&&cp==58636&&f==moltoFonts[7],"exact Solar moon-bold logo");}
 const char* families[]={"Inter","Roboto","Montserrat","Source Sans Pro","Ubuntu","Nunito","Arimo"};
 std::set<ImFont*> unique;for(auto family:families){for(auto weight:{"Regular","Medium","SemiBold","Bold"})check(fonts.count(std::string(family)+"/"+weight)>0,"font face available");unique.insert(pickFont(family,"Regular"));}
 check(unique.size()==7,"separate font families");
 check(pickFont("Nunito","Regular")!=pickFont("Nunito","Bold"),"Nunito weight resources");
 io.Fonts->SetTexID((ImTextureID)1);
 {Interface ui;auto& p=*ui.p;p.stageW=1100;p.stageH=800;p.tab="Settings";auto* font=p.setting("Font");check(font!=nullptr,"Font dropdown present");
 if(font){
 p.setDrop(*font,"Nunito");check(p.family=="Nunito","font callback");
 p.openPopup(*font,"dropdown",{600,550,185,24});check(p.popupOpen&&p.popupId==font->id,"dropdown opens");
 p.closePopup();check(!p.popupOpen&&!p.popupKind.empty(),"closing retains animation state");
 p.openPopup(*font,"dropdown",{600,550,185,24});check(p.popupOpen,"dropdown reopens");
 p.closePopup();
 }
 for(int i=0;i<50;++i){io.DeltaTime=1.f/60;ImGui::NewFrame();ui.Draw();ImGui::Render();}
 check(p.popupKind.empty(),"closing animation settles");
 check(p.minWindowHeight()==400.f,"source sidebar minimum height");
 auto positions=p.navPositions();float bottom=0;for(auto& n:positions)if(!n.category)bottom=std::max(bottom,n.y+28);check(bottom+6<=p.minWindowHeight()-37,"search does not overlap tabs at minimum height");
 check(!ui.Regions().empty(),"interactive surface regions exist");
 for(auto& region:ui.Regions())check(region.x>=0&&region.y>=0&&region.x+region.w<=1100&&region.y+region.h<=800,"surface region clipped to display");
 check(ImGui::GetDrawData()!=nullptr&&ImGui::GetDrawData()->TotalVtxCount>0,"headless UI draws");
 }
 ImGui::DestroyContext();return failures?1:0;
}
#endif

}
