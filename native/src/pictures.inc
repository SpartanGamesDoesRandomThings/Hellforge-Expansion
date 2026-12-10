struct Picture{unsigned w,h,ch;size_t offset;HfImage* image=nullptr;};
static std::map<std::pair<int,std::string>,Picture> pictures;
static std::string iconBytes;
#include "icon_atlas.h"
static bool parsePictures(const std::string& bytes){
    std::vector<icon_atlas::Entry> entries;
    if(!icon_atlas::parse(bytes,entries))return false;
    const size_t offset=iconBytes.size();
    iconBytes+=bytes;
    for(const auto& e:entries){
        if(!e.visible)continue; // A transparent cache entry cannot erase a usable bundled icon.
        pictures[{e.kind,e.name}]={e.w,e.h,e.ch,offset+e.offset};
    }
    return true;
}
// Reuse the existing game artwork cache, with an aspect-preserving target box.
// The old page icon call keeps its existing 32-unit sizing and placement.
#include "ammo_wheel_art.h"
static std::set<std::string> ammoHudSilhouettes;
static bool pictureInBox(const HfDraw* d,int kind,const std::string& key,HfRect bounds,HfColour col){
    if(!d || d->size<offsetof(HfDraw,image)+sizeof(d->image) ||
       !d->image_create || !d->image)return false;
    auto it=pictures.find({kind,key});if(it==pictures.end())return false;
    auto& p=it->second;
    auto box=ammo_wheel::fitArt(bounds,p.w,p.h);
    if(box.x1<=box.x0 || box.y1<=box.y0)return false;
    if(!p.image){
        auto bytes=(const unsigned char*)iconBytes.data()+p.offset;
        std::vector<uint32_t> mask;
        if(p.ch==1){mask.reserve(p.w*p.h);for(size_t i=0;i<p.w*p.h;i++)mask.push_back(HF_RGBA(255,255,255,bytes[i]));}
        p.image=d->image_create(p.w,p.h,p.ch==1?(const void*)mask.data():bytes);
    }
    if(!p.image)return false;
    d->image(p.image,&box,nullptr,col);return true;
}
static bool picture(const HfDraw* d,int kind,const std::string& key,float x,float y,HfColour col){
    return pictureInBox(d,kind,key,{x+1,y+4,x+33,y+36},col);
}
struct ArtRef {int kind; std::string name;};
struct RecordArt {ArtRef item,fallback;std::string tone;};
static std::map<std::string,RecordArt> artRecords;
static std::map<std::string,std::string> enemyPortraits;
static void loadArt(){
    std::string atlas;
    if(hfjson::ReadFile(ownFolder+L"\\assets\\weapon-pages.bin",&atlas))parsePictures(atlas);
    if(hfjson::ReadFile(ownFolder+L"\\assets\\equipment-icons.bin",&atlas))parsePictures(atlas);
    if(hfjson::ReadFile(ownFolder+L"\\assets\\booster-icons.bin",&atlas))parsePictures(atlas);
    // Load stock first and overlay only valid, visible local entries.
    icon_atlas::loadGameCaches(stockFolder.empty()?std::wstring{}:stockFolder+L"\\game-icons.bin",
        ownFolder+L"\\assets\\game-icons.bin",
        [](const std::wstring& path,std::string* bytes){return hfjson::ReadFile(path,bytes);},
        parsePictures);
    if(hfjson::ReadFile(ownFolder+L"\\assets\\enemy-portraits.bin",&atlas))parsePictures(atlas);
    // Bundled UI art is authoritative; the optional game cache must not shadow it.
    if(hfjson::ReadFile(ownFolder+L"\\assets\\faction-emblems.bin",&atlas))parsePictures(atlas);
    ammoHudSilhouettes.clear();
    if(hfjson::ReadFile(ownFolder+L"\\assets\\legacy-item-icons.bin",&atlas)){
        std::vector<icon_atlas::Entry> entries;
        if(icon_atlas::parse(atlas,entries) && parsePictures(atlas)){
            // The bundled legacy atlas generator uses the ammo-index HUD names
            // for original archived HUD paths; all other entries are derived art.
            hfjson::Value index;std::string raw,error;
            if(hfjson::ReadFile(ownFolder+L"\\ammo-index.json",&raw)&&hfjson::Parse(raw,&index,&error)){
                if(auto hud=index.Find("hudIcons",hfjson::Value::Object)){
                    std::set<std::string> names;
                    for(const auto& item:hud->members)if(!item.second.Str().empty())names.insert(item.first);
                    for(const auto& e:entries)if(ammo_wheel::eligibleHudSilhouette(e.kind,e.ch,e.visible,e.name,names))
                        ammoHudSilhouettes.insert(e.name);
                }
            }
        }
    }
    hfjson::Value portraits;std::string mapping,error;
    if(hfjson::ReadFile(ownFolder+L"\\assets\\enemy-portraits.json",&mapping)&&hfjson::Parse(mapping,&portraits,&error))
        for(const auto& e:portraits.members)enemyPortraits[e.first]=e.second.Str();
    hfjson::Value root;std::string bytes,why;
    // This registry is presentation-only: exact catalog IDs and named sprites,
    // not addresses or gameplay bindings. Keep bundled art on a build mismatch.
    if(!hfjson::ReadFile(ownFolder+L"\\assets\\registry.json",&bytes)||!hfjson::Parse(bytes,&root,&why))return;
    auto assets=root.Find("assets",hfjson::Value::Object),records=root.Find("records",hfjson::Value::Object);
    if(!assets||!records)return;
    std::map<std::string,ArtRef> keys;
    for(const auto& entry:assets->members)
        keys.emplace(entry.first,ArtRef{(int)entry.second.GetNumber("kind",-1),entry.second.GetString("name")});
    auto resolve=[&](const std::string& key){auto it=keys.find(key);return it==keys.end()?ArtRef{-1,""}:it->second;};
    for(const auto& entry:records->members){
        const auto& r=entry.second;
        artRecords.emplace(entry.first,RecordArt{resolve(r.GetString("asset")),resolve(r.GetString("fallback")),r.GetString("tone")});
    }
}
// Keep unregistered equipment recognizable even without an individual sprite.
static void equipmentBadge(const HfDraw* d,int pageId,float x,float y){
    const auto route=routeOf(pageId);
    if((route.area==6 || route.sub=="Mission support") && picture(d,7,"super_earth",x,y,HF_RGBA(255,255,255,255)))return;
    if(route.area<0 || route.area>6)return;
    const char* mark=route.area==6?(route.sub=="Planets"?"PL":"MS"):route.area==5?"EN":route.area==0?"HD":route.sub=="Primary"?"PR":route.sub=="Secondary"?"SC":route.sub=="Melee"?"ML":route.sub=="Throwables"?"TH":route.sub=="Field pickups"?"FP":route.sub=="Backpacks"?"BP":route.sub=="Support Weapons"?"SW":
        route.sub=="Offensive"?"OF":route.sub=="Defensive"?"DF":route.sub=="Vehicle call-ins"?vehicle_ui::badge(route.group):route.area==3?"AR":"EQ";
    d->rect(x+3,y+6,x+31,y+34,HF_RGBA(32,32,39,255),ACCENT,1);
    d->text(x+17,y+20,mark,13,HF_FACE_TITLE,1,PAPER);
}
static void ensureArt(){static bool ready=false;if(!ready){loadArt();ready=true;}}
static bool ammoGameIcon(void*,const HfDraw* d,const ammo_wheel::Entry& entry,const HfRect& bounds,HfColour){
    ensureArt();
    return ammo_wheel::drawGameArt(entry,ammoHudSilhouettes,[&](int kind,const std::string& name){
        return pictureInBox(d,kind,name,bounds,HF_RGBA(255,255,255,255));
    });
}

#include "item_icons.inc"
static void drawPageIcon(const HfDraw*d,int pageId,float x,float y){
    ensureArt();
    auto registered=pageObjects.find(pageId);
    if(registered!=pageObjects.end()&&registered->second->id.rfind("mod/",0)==0){
        const auto& o=*registered->second;
        static std::map<std::string,HfImage*> modImages;
        if(o.modIconPixels.size()==48*48*4){
            auto& image=modImages[o.id];
            if(!image)image=d->image_create(48,48,o.modIconPixels.data());
            if(image){HfRect box{x+1,y+4,x+33,y+36};d->image(image,&box,nullptr,PAPER);return;}
        }
        if(!o.modIconResource.empty()&&picture(d,2,o.modIconResource,x,y,PAPER))return;
        if(!o.sprite.empty()&&(picture(d,10,o.sprite,x,y,PAPER)||picture(d,2,o.sprite,x,y,PAPER)))return;
        equipmentBadge(d,pageId,x,y);return;
    }
    auto obj=pageObjects.find(pageId);if(obj==pageObjects.end()){
        const std::string cat=cats[pages[pageId].category];
        if(const char* key=factionEmblemKey(cat)){if(drawFactionEmblem(d,key,x,y))return;}
        if(picture(d,11,pages[pageId].name,x,y,PAPER)||picture(d,10,pages[pageId].name,x,y,PAPER))return;
        equipmentBadge(d,pageId,x,y);
        return;
    }
    if(drawLegacyItemIcon(d,*obj->second,x,y))return;
    if(picture(d,10,pages[pageId].name,x,y,PAPER))return;
    if(picture(d,10,obj->second->name,x,y,PAPER))return;
    auto portrait=enemyPortraits.find(obj->second->id);
    if(portrait!=enemyPortraits.end() && picture(d,9,portrait->second,x,y,HF_RGBA(255,255,255,255)))return;
    auto it=artRecords.find(obj->second->id);
    static const RecordArt missing{{-1,""},{-1,""},""};
    const auto& record=it==artRecords.end()?missing:it->second;
    const auto white=HF_RGBA(255,255,255,255);
    const auto& item=record.item;
    if(item.kind>=0){
        auto sprite=pictures.find({item.kind,item.name});
        auto tint=(item.kind!=2 || (sprite!=pictures.end()&&sprite->second.ch==4))?white:record.tone=="offensive"?HF_RGBA(249,96,74,255):
            record.tone=="defensive"?HF_RGBA(120,206,112,255):HF_RGBA(94,184,231,255);
        if(picture(d,item.kind,item.name,x,y,tint)){
            if(item.kind==2)picture(d,3,item.name,x,y,white);
            return;
        }
    }
    if(picture(d,2,obj->second->name,x,y,white))return;
    if(obj->second->category=="vehicles" && !obj->second->sprite.empty() &&
       (picture(d,10,obj->second->sprite,x,y,white)||picture(d,2,obj->second->sprite,x,y,white)))return;
    const auto& f=record.fallback;
    auto faction=obj->second->faction;
    if(f.kind==7 && drawFactionEmblem(d,f.name,x,y))return;
    if(!faction.empty()&&drawFactionEmblem(d,faction,x,y))return;
    equipmentBadge(d,pageId,x,y);

}
static void drawLogo(const HfDraw* d,float x,float y,float w=40,float h=40,HfColour tint=HF_RGBA(255,255,255,255)){
    static HfImage* logo=nullptr;static bool tried=false;
    if(!tried){tried=true;std::string pixels;
        if(hfjson::ReadFile(ownFolder+L"\\assets\\logo.rgba",&pixels)&&pixels.size()==48*48*4)
            logo=d->image_create(48,48,pixels.data());}
    if(logo){HfRect box{x,y,x+w,y+h};d->image(logo,&box,nullptr,tint);}
}
