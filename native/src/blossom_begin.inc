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
ImFont* pickFont(std::string family,std::string weight){auto i=fonts.find(family+"/"+weight);if(i!=fonts.end())return i->second;i=fonts.find(family+"/SemiBold");if(i!=fonts.end())return i->second;i=fonts.find("Inter/"+weight);if(i!=fonts.end())return i->second;return ImGui::GetFont();}
ImGuiKey parseKey(const std::string& k){if(k=="RightShift")return ImGuiKey_RightShift;if(k=="LeftShift")return ImGuiKey_LeftShift;if(k=="RightControl")return ImGuiKey_RightCtrl;if(k=="LeftControl")return ImGuiKey_LeftCtrl;if(k=="RightAlt")return ImGuiKey_RightAlt;if(k=="LeftAlt")return ImGuiKey_LeftAlt;for(int n=ImGuiKey_NamedKey_BEGIN;n<ImGuiKey_NamedKey_END;n++)if(k==ImGui::GetKeyName((ImGuiKey)n))return (ImGuiKey)n;return ImGuiKey_None;}
std::string keyName(ImGuiKey k){switch(k){case ImGuiKey_None:return "-";case ImGuiKey_RightShift:return "RS";case ImGuiKey_LeftShift:return "LS";case ImGuiKey_RightCtrl:return "RC";case ImGuiKey_LeftCtrl:return "LC";case ImGuiKey_RightAlt:return "RA";case ImGuiKey_LeftAlt:return "LA";case ImGuiKey_MouseRight:return "M2";case ImGuiKey_MouseMiddle:return "M3";default:return ImGui::GetKeyName(k);}}
struct Item{J spec;std::string id,name,kind,section,tab,theme,mode="Toggle",animation="None";J val;ImGuiKey key=ImGuiKey_None;bool bind=false,color=false,held=false;float h=0,s=0,v=1,alpha=0;Color rgba{1,1,1,1};Spring toggle,low,high,hover;std::array<char,256> input{};};
struct Section{std::string id,name,icon,desc,tab;int side;std::vector<std::string> items;};
struct Entry{std::string id,name,tab,section,kind;};
struct Note{std::string text;double until;Spring x,y,alpha;};
}
void LoadFonts(){auto& io=ImGui::GetIO();fonts.clear();auto load=[&](const std::string& family,const std::string& weight,const std::filesystem::path& path){std::error_code ec;if(!std::filesystem::exists(path,ec))return;auto p=path.string();ImFontConfig cfg;cfg.OversampleH=2;cfg.OversampleV=2;if(auto* f=io.Fonts->AddFontFromFileTTF(p.c_str(),13,&cfg))fonts[family+"/"+weight]=f;};const char* families[]={"Inter","Builder Sans","Roboto","Montserrat","Source Sans Pro","Ubuntu","Nunito","Arimo"};const char* weights[]={"Regular","Medium","SemiBold","Bold"};for(auto f:families)for(auto w:weights)load(f,w,std::filesystem::path("fonts")/(std::string(f)+"-"+w+".ttf"));
#ifdef _WIN32
const char* win=std::getenv("WINDIR");auto dir=std::filesystem::path(win?win:"C:/Windows")/"Fonts";if(!fonts.count("Inter/Regular"))load("Inter","Regular",dir/"segoeui.ttf");if(!fonts.count("Inter/Medium"))load("Inter","Medium",dir/"segoeui.ttf");if(!fonts.count("Inter/SemiBold"))load("Inter","SemiBold",dir/"seguisb.ttf");if(!fonts.count("Inter/Bold"))load("Inter","Bold",dir/"segoeuib.ttf");
#endif
if(fonts.empty())io.Fonts->AddFontDefault();else if(fonts.count("Inter/SemiBold"))io.FontDefault=fonts.at("Inter/SemiBold");else io.FontDefault=fonts.begin()->second;}
struct Interface::Impl{
 J data=J::parse(kBlossomData),configs=J::object();std::map<std::string,Item> items;std::map<std::string,Section> sections;std::map<std::string,std::array<std::vector<std::string>,2>> order;std::vector<Entry> index;std::map<std::string,Color> theme,targetTheme;std::map<std::string,std::array<Spring,4>> themeAnim;std::map<std::string,Spring> anim;std::map<std::string,float> scrollGoal;std::map<std::string,float> sectionY,elementY;std::map<std::string,Rect> sectionBounds;std::vector<Note> notes;std::string tab="Rage",themeName="Blossom",family="Inter",weight="SemiBold",casing="Normal",selectedConfig,autoloadName;bool autoload=false,shown=true,init=false,wmMoved=false,hkMoved=false;Spring wx,wy,ww,wh,windowAlpha,scale,pageAlpha,pageOffset,tabY,searchAlpha,searchOffset,waterAlpha,hotAlpha;float gx=0,gy=0,gw=586,gh=466;ImVec2 wm{},hk{};ImVec2 mouse{};Rect clip{};ImDrawList* dl=nullptr;float dt=0,alpha=1;bool consumed=false,overlayPass=false;std::string listening,editId,dragId,dragSection,dragMode,dragOverlay,searchJump;int dragEndpoint=0;ImVec2 dragStart{},dragOrigin{},sectionGrab{};float startW=0,startH=0;std::string popupId,popupKind;Rect popupAnchor{},popupBox{};Spring popupA,popupY;float dropdownScroll=0,searchScroll=0;bool searchOpen=false,focusSearch=false;std::array<char,256> query{},numInput{};std::string highlight;double highlightUntil=0;bool focusNum=false;std::string pendingTab;double now=0;float stageW=0,stageH=0;
 Impl(){for(auto& t:data["tabs"].items()){auto tabName=t.key();for(auto& source:t.value()){Section sec{str(source,"id"),str(source,"Name"),str(source,"Icon"),str(source,"Description"),tabName,source.value("Side",1)-1,{}};index.push_back({sec.id,sec.name,tabName,sec.id,"Section"});for(auto& spec:source["items"]){Item it;it.spec=spec;it.id=str(spec,"id");it.name=str(spec,"Name",str(spec,"Placeholder"));it.kind=str(spec,"kind");it.section=sec.id;it.tab=tabName;it.theme=str(spec,"ThemeKey");it.val=spec.contains("Default")?spec["Default"]:J();if(it.kind=="Toggle"&&!it.val.is_boolean())it.val=false;if(it.kind=="Textbox"){auto s=it.val.is_string()?it.val.get<std::string>():std::string();std::snprintf(it.input.data(),it.input.size(),"%s",s.c_str());it.val=s;}if(it.kind=="Dropdown"&&spec.value("Multi",false)&&!it.val.is_array())it.val=J::array();if(it.kind=="Slider"&&!it.val.is_number())it.val=spec.value("Min",0.f);if(it.kind=="RangeSlider"&&!it.val.is_array())it.val=J::array({spec.value("Min",0.f),spec.value("Max",100.f)});it.bind=spec.contains("Keybind")||it.kind=="Keybind";if(it.bind)it.key=parseKey(str(spec,"Keybind",str(spec,"Default")));it.color=spec.contains("Color");if(it.color){it.rgba=rgb(spec["Color"]);it.alpha=spec.value("ColorAlpha",0.f);ImGui::ColorConvertRGBtoHSV(it.rgba[0],it.rgba[1],it.rgba[2],it.h,it.s,it.v);}sec.items.push_back(it.id);if(!it.name.empty()&&it.kind!="Divider")index.push_back({it.id,it.name,tabName,sec.id,it.kind});items.emplace(it.id,std::move(it));}order[tabName][std::clamp(sec.side,0,1)].push_back(sec.id);sections.emplace(sec.id,std::move(sec));}}for(auto& p:data["themes"]["Blossom"].items())theme[p.key()]=targetTheme[p.key()]=rgb(p.value());loadStore();}
 Item* setting(const std::string& name){for(auto& [id,it]:items)if(it.tab=="Settings"&&it.name==name)return &it;return nullptr;}
 bool flag(const std::string& name,bool def=true){auto p=setting(name);return p&&p->val.is_boolean()?p->val.get<bool>():def;}
 std::string caseText(std::string s){if(casing=="Lower Case")return lower(s);if(casing=="Upper Case")for(char& c:s)c=(char)std::toupper((unsigned char)c);return s;}
 Color col(const std::string& k){auto i=theme.find(k);return i==theme.end()?Color{1,1,1,1}:i->second;}
 ImU32 C(const std::string& k,float a=1){return pack(col(k),alpha*a);}float A(const std::string& k,float v,Preset p=Smooth){return anim[k].step(v,dt,p);}
 void fill(Rect r,Color c,float rad=0,float a=1){dl->AddRectFilled(r.a(),r.b(),pack(c,alpha*a),rad);}
 void fill(Rect r,const char* k,float rad=0,float a=1){fill(r,col(k),rad,a);}
 void border(Rect r,const char* k="Outline",float rad=0,float a=1){dl->AddRect(r.a(),r.b(),C(k,a),rad,0,1);}
