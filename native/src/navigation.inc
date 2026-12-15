static const char* const workspaces[]={"Helldiver","Weapons","Stratagems","Armor & Gear","Vehicles","Enemies","Mission & Planet","Visuals","Records"};
static int area=1;
static std::string sub="Primary";
struct Route {int area;std::string sub;std::string group{};};
static std::map<int,const catalog::Object*> pageObjects;
#include "spawn_pages.h"
static std::map<std::string,int> spawnPageIndex;
#include "vehicle_ui.h"
static std::string vehicleClass(const std::string& name){return vehicle_ui::family(name);}
#include "support_equipment.h"
#include "shodan_groups.h"
static std::string defensiveGroup(const std::string& name,const std::string& fallback){
    if(name=="FX-12 Shield Generator Relay")return "Shield generators";
    if(name.rfind("A/",0)==0)return "Sentries";
    if(name.rfind("E/",0)==0)return "Emplacements";
    if(name.rfind("MD-",0)==0)return "Minefields";
    return fallback.empty()?"Other defenses":fallback;
}
static int defensiveGroupRank(const std::string& name){
    if(name=="Sentries")return 0;
    if(name=="Emplacements")return 1;
    if(name=="Minefields")return 2;
    if(name=="Shield generators")return 3;
    return 4;
}
static Route routeOf(int i){
    const std::string c=cats[pages[i].category], name=pages[i].name;
    auto it=pageObjects.find(i);
    const auto* obj=it==pageObjects.end()?nullptr:it->second;
    if(name=="Camera and visuals")return {7,"Camera"};
    if(name=="Stratagem beacons")return {2,"Beacons"};
    if(name=="Reload assistance")return {1,"Reload assistance"};
    if(name=="Mission timer")return {6,"Timer"};
    if(c=="Planets"){
        auto id=(unsigned)fields[pages[i].first].ref;
        return {6,"Planets",id==UINT32_MAX?"All planets":planets::group(id)?"Faction fronts":"Individual planets"};
    }
    if(obj && (obj->registeredCallIn || obj->id.rfind("stratagems/",0)==0)){
        if(obj->category=="support")return {2,"Support Weapons",support_equipment::group(*obj)};
        if(obj->category=="backpacks")return {2,"Backpacks",support_equipment::group(*obj)};
        if(obj->category=="vehicles"){
            auto group=vehicleClass(name);
            if(group=="Other vehicles"&&!obj->sprite.empty())group=vehicleClass(obj->sprite);
            return {2,"Vehicle call-ins",group};
        }
        if(obj->category=="mission")return {2,"Mission support"};
        if(obj->category=="defensive")return {2,"Defensive",defensiveGroup(name,obj->subtitle)};
        if(obj->category=="offensive")return {2,c,obj->subtitle};
        return {2,c};
    }
    if(obj && obj->category=="support")return {1,"Field pickups"};
    if(obj && (c=="Secondary"||c=="Throwables")){
        const auto group=shodan_groups::fallback(c,obj->name,obj->subtitle);
        if(c=="Secondary" && group=="Melee")return {1,"Melee"};
        return {1,c,group};
    }
    if(obj && spawn_pages::record(*obj))return {5,spawn_pages::tab(obj->faction),spawn_pages::group(*obj)};
    if(c=="Rosters"||c=="Compositions"||c=="Spawn Rosters"||c=="Spawn Compositions")return {5,"Other Spawns","Unmapped records"};
    if(c.size()>=7&&c.compare(c.size()-7,7," Spawns")==0)return {5,c,"Overview"};
    if(obj && (c.find("Roster")!=std::string::npos||c.find("Composition")!=std::string::npos))return {5,c,obj->group};
    if(c=="Helldiver")return {0,c};
    if(c=="Primary" && obj){
        const auto group=shodan_groups::fallback(c,obj->name,obj->subtitle);
        if(!group.empty())return {1,"Primary",group};
    }
    if(c=="Secondary"||c=="Throwables"||c=="Support Weapons"||c=="Weapons"||c=="Primary")return {1,c};
    if(c=="Support Backpacks")return {2,"Backpacks"};
    if(c=="Offensive"||c=="Defensive"||c=="Stratagems")return {2,c};
    if(c=="Armor perks")return {3,"Extra armor passives"};
    if(c.find("Armor")!=std::string::npos||c=="Boosters")return {3,c};
    if(c=="Vehicles")return {2,"Vehicle call-ins",vehicleClass(name)};
    if(c=="Difficulty"||c=="Mission Difficulty"||c=="Mission"||c=="Demolition Templates")return {6,c};
    if(c=="Terminids"||c=="Automatons"||c=="Illuminate"||c=="Structures"||c=="Enemies"||c=="Other Entities"||
       c.find("Roster")!=std::string::npos||c.find("Composition")!=std::string::npos)return {5,c};
    return {8,c};
}
static bool naturalLess(const char* a,const char* b){
    while(*a&&*b){
        if(isdigit((unsigned char)*a)&&isdigit((unsigned char)*b)){
            const char *ae=a,*be=b;while(isdigit((unsigned char)*ae))++ae;while(isdigit((unsigned char)*be))++be;
            while(a+1<ae&&*a=='0')++a;while(b+1<be&&*b=='0')++b;
            if(ae-a!=be-b)return ae-a<be-b;int cmp=strncmp(a,b,ae-a);if(cmp)return cmp<0;a=ae;b=be;
        }else{int x=tolower((unsigned char)*a++),y=tolower((unsigned char)*b++);if(x!=y)return x<y;}
    }
    return !*a&&*b;
}
