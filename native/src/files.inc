namespace fs=std::filesystem;
using Json=hfjson::Value;
static int button(const HfDraw*,const HfInput*,float,float,float,const char*,int,const std::string& selectionKey={});
static std::map<const Row*,int> rowIndices;

static size_t authoredRows,uniqueFields;
static std::map<std::string,std::vector<std::string>> oldKeys;
#include "record_users.inc"
#include "support_ammo.h"
#include "player_help.h"
#include "armor_effect_menu.h"
#include "original_value.h"
// Keep the shipped option indices intact. Build both menus from the runtime choices.
static std::vector<Field> extraEquipmentFields(){
    const auto& specs=armor_menu::specs;
    static constexpr std::pair<const char*,const char*> labels[]={
    {"extended.diver.effect_stim_duration","Stim duration (diver)"},
    {"extended.diver.effect_bleeding","Chest bleeding damage (diver)"},
    {"extended.diver.effect_primary_reload","Primary reload speed (diver)"},
    {"extended.diver.effect_ammo_capacity","Ammo capacity (diver)"},
    {"extended.diver.effect_secondary_reload","Sidearm reload speed (diver)"},
    {"extended.diver.effect_secondary_draw","Sidearm draw speed (diver)"},
    {"extended.diver.effect_secondary_recoil","Sidearm recoil (diver)"},
    {"extended.diver.effect_flinch","Flinch when hit (diver)"},
    {"extended.diver.effect_marker_scan","Map marker scan interval (diver)"},
    {"extended.diver.effect_support_reload","Support reload speed (diver)"},
    {"extended.diver.effect_slide_speed","Sprint speed multiplier (diver)"},
    {"extended.diver.effect_slide_boost","Oxygenator slide boost (diver)"},
    {"extended.diver.effect_arc_buildup","Arc status buildup (diver)"},
    {"extended.diver.effect_death_delay","Integrated Explosives delay (diver)"},
    {"extended.diver.effect_leg_immunity","Leg injury immunity (diver)"},
    };
    std::vector<Field> result;
    for(const auto& label:labels)for(const auto& spec:specs){
        if(strcmp(label.first,spec.name))continue;
        const int first=(int)options.size();
        options.push_back({0,"Use equipment"});
        for(unsigned i=0;i<spec.count;++i){
            std::string value=hfe::tunerNumber(spec.values[i]);
            if(armor_menu::slide==spec.name)value="Add slide boost";
            else if(spec.op==0)value=i?"On":"Off";
            else if(spec.key==armor_effect_profiles::deathDelayKey)value+=" s";
            else if(spec.op==3)value="+"+value+" s";
            else value+="x";
            options.push_back({double(i+1),keep(value)});
        }
        result.push_back({label.second,"",0,0,HF_TYPE_U32,0,double(spec.count),
            player_help::armorEffect(spec.name),0,"Helldiver",spec.name,0,first,int(spec.count+1),"now",nullptr,nullptr});
    }
    return result;
}
static void combinePages(){
    const auto extraEffects=extraEquipmentFields();
    // Extend both rating pickers without renumbering any saved selection.
    const auto& ratingSpec=armor_menu::specs[0];
    const int ratingStart=(int)options.size();
    options.push_back({0,"Use equipment"});
    for(unsigned n=0;n<ratingSpec.count;++n)
        options.push_back({double(n+1),keep("+"+hfe::tunerNumber(ratingSpec.values[n])+" armor bonus")});
    auto extendRating=[&](Field& field){
        if(armor_menu::rating!=field.key)return;
        field.options=ratingStart;
        field.count=int(ratingSpec.count)+1;
        field.high=ratingSpec.count;
        field.label="Extra armor (diver)";
    };
    std::vector<Field> equipment;
    for(const auto& source:builtinFields)
        if(source.target&&!strcmp(source.target,"Helldiver")&&source.key&&player_help::armorEffect(source.key))
            equipment.push_back(source);
    for(auto& field:equipment)extendRating(field);
    equipment.insert(equipment.end(),extraEffects.begin(),extraEffects.end());
    std::stable_sort(equipment.begin(),equipment.end(),[](const Field& a,const Field& b){
        return armor_menu::sources(a.key)>armor_menu::sources(b.key);
    });
    // The same shipped index drives the runtime selector. Do not advertise donors it cannot resolve.
    Json ammoIndex;std::string ammoRaw,ammoWhy;
    if(hfjson::ReadFile(ownFolder+L"\\ammo-index.json",&ammoRaw))hfjson::Parse(ammoRaw,&ammoIndex,&ammoWhy);
    std::set<std::string> supportRecipients;
    if(auto weapons=ammoIndex.Find("weapons"))for(const auto& e:weapons->members)
        if(support_ammo::indexedSupport(e.second.Str()))supportRecipients.insert(e.second.Str());
    int supportChoices=(int)options.size();
    options.push_back({0,"None (native ammunition)"});
    if(auto donors=ammoIndex.Find("labels"))for(const auto& e:donors->members){
        char* end=nullptr;auto id=strtoul(e.first.c_str(),&end,10);
        if(!end||*end||!id||id>=UINT32_MAX)continue;
        options.push_back({(double)id,keep(e.second.Str())});
    }
    int supportChoiceCount=(int)options.size()-supportChoices;
    indexConsumers(nativeCatalog);
    Json notes;std::string raw,why;
    if(hfjson::ReadFile(ownFolder+L"\\field-help.json",&raw)&&hfjson::Parse(raw,&notes,&why))
        for(auto &e:notes.members)if(e.second.kind==Json::String)privateHelp.emplace(e.first,std::move(e.second.text));
    auto address=[](const Field& f){return std::string(f.component)+"|"+std::to_string(f.ref)+"|"+std::to_string(f.offset)+"|"+std::to_string(f.type);};
    spawn_pages::Owners owners;
    std::map<std::string,int> variants;
    for(const auto& f:fields){
        const auto* r=f.native;
        if(r&&r->object&&spawn_pages::record(*r->object)&&r->Live()&&r->choice.empty())
            owners.add(address(f),*r->object);
    }
    std::map<std::string,std::vector<int>> groups;
    std::map<std::string,std::string> namesById;std::set<std::string> ambiguousIds;
    for(const auto& obj:nativeCatalog.objects){
        auto slash=obj->id.find('/');if(slash==std::string::npos)continue;auto id=obj->id.substr(slash+1);
        auto found=namesById.emplace(id,obj->name);
        if(!found.second && found.first->second!=obj->name)ambiguousIds.insert(id);
    }
    Json recordNames;
    if(hfjson::ReadFile(ownFolder+L"\\record-names.json",&raw))hfjson::Parse(raw,&recordNames,&why);
    std::map<std::string,std::string> perks;
    auto folded=[](std::string v){for(auto& c:v)c=(char)tolower((unsigned char)c);return v;};
    for(const auto& obj:nativeCatalog.objects)if(obj->category=="perks")perks[folded(obj->name)]=obj->name;
    for(int i=0;i<(int)pages.size();i++){
        std::string name=pages[i].name;auto found=namesById.find(name);
        if(!fields[pages[i].first].native&&found!=namesById.end()&&!ambiguousIds.count(name))name=found->second;
        if(!strncmp(name.c_str(),"Difficulty ",11)&&isdigit((unsigned char)name[11])){
            int level=atoi(name.c_str()+11);for(auto& o:nativeCatalog.objects)
                if(o->id=="difficulty/"+std::to_string(level)){name=o->name;break;}}
        if(!_stricmp(cats[pages[i].category],"Armor perks")){
            auto same=perks.find(folded(name));if(same!=perks.end())name=same->second;
        }
        if(const auto* row=fields[pages[i].first].native;row && row->object && diver_workspace::isObject(row->object->id))
            name=std::string(diver_workspace::pageName(row->object->id,name));
        const auto* native=fields[pages[i].first].native;
        std::string_view categoryName=cats[pages[i].category];
        if(native&&native->object&&spawn_pages::record(*native->object)){
            name=spawn_pages::bucket(*native->object);
            ++variants[name];
        }else if(!native&&(categoryName=="Rosters"||categoryName=="Compositions")){
            if(auto owner=owners.resolve(pages[i],fields,address))name=spawn_pages::bucket(*owner);
        }
        groups[name].push_back(i);
    }
    std::vector<Page> merged;std::vector<Field> rows;std::vector<const char*> labels;
    std::set<std::string> unique;std::map<std::string,std::string> aliases;
    for(auto& group:groups){
        std::map<int,std::vector<int>> buckets;int nativeCategory=-1;bool ambiguous=false;
        for(int i:group.second)if(fields[pages[i].first].native){if(nativeCategory>=0&&nativeCategory!=pages[i].category)ambiguous=true;nativeCategory=pages[i].category;}
        std::map<std::string,int> nativeByCategory;
        int enemyCategory=-1;
        for(int i:group.second){
            const auto& page=pages[i];const auto* native=fields[page.first].native;
            if(!native)continue;
            nativeByCategory[folded(cats[page.category])]=page.category;
            const auto& id=native->object->id;
            if(id.rfind("enemies/",0)==0)enemyCategory=page.category;
        }
        for(int i:group.second){
            const auto& page=pages[i];int cat=page.category;
            if(!fields[page.first].native){
                auto label=folded(cats[cat]);auto same=nativeByCategory.find(label);
                if(same!=nativeByCategory.end())cat=same->second;
                else if(enemyCategory>=0 && (label=="enemies"||label=="combat"||label=="illuminate"||label=="automatons"||label=="terminids"))cat=enemyCategory;
                else if(nativeCategory>=0 && !ambiguous)cat=nativeCategory;
            }
            buckets[cat].push_back(i);
        }
        for(auto& bucket:buckets){
            // Search across all row IDs and subtitles even though the left list
            // only displays the unit once per faction and record type.
            std::string variantSearch;
            if(variants.count(group.first))for(int i:bucket.second){
                const auto* r=fields[pages[i].first].native;
                if(!r)continue;
                auto& o=*r->object;
                variantSearch+=" "+o.id+" "+o.subtitle+" "+o.search;
            }
            int start=(int)rows.size();int pageIndex=(int)merged.size();
            std::set<std::string> seen;std::map<std::string,std::string> nativeAddresses;
            auto appendSlideControls=[&](const Field& boost,bool local){
                for(bool speed:{true,false}){
                    auto control=boost;
                    control.key=local?(speed?"extended.diver.effect_oxygenator_speed":"extended.diver.effect_oxygenator_duration"):
                        (speed?"extended.armor.effect_oxygenator_speed":"extended.armor.effect_oxygenator_duration");
                    control.label=speed?"Slide speed multiplier":"Slide duration multiplier";
                    control.type=HF_TYPE_F32;control.low=0;control.high=effect_range::slideMax;control.base=0;
                    control.options=0;control.count=0;
                    control.help=keep(std::string(speed?"2 requests double slide speed. ":"2 requests double slide duration. ")+
                        "Any value above 0 adds slide boost automatically. Reset both slide multipliers to remove it. Terrain and Overall slide overrides take priority. "+
                        (local?"Applies across armor sets.":"Only for this armor. Local slide settings take priority."));
                    const auto controlId=identity(control);
                    if(!seen.insert(controlId).second)continue;
                    lookup.emplace(controlId,(int)rows.size());rows.push_back(control);
                }
            };
            for(int pass=0;pass<2;pass++)for(int i:bucket.second){
                for(int n=0;n<pages[i].count;n++){
                    auto f=fields[pages[i].first+n];if((f.native==nullptr)!=(pass==1))continue;
                    // Do not register obsolete passive controls from legacy catalog data.
                    if(diver_workspace::retiredPassive(f.key?f.key:""))continue;
                    // Retire local reaction tuners; the settings toggle is their only owner.
                    if(diver_workspace::retiredReaction(f.key?f.key:"",f.target?f.target:"",
                       f.native&&f.native->object?f.native->object->id:"",f.component?f.component:""))continue;
                    // Retire side assignments before any field, alias, or preset lookup is registered.
                    if(weapon_workspace::retiredFunctionAlignment(f.key?f.key:"",f.component?f.component:"",f.offset))continue;
                    if(f.key && (!strncmp(f.key,"extended.beacon.",16) || !strncmp(f.key,"extended.camera.",16)))continue;
                    auto id=identity(f);
                    if(f.native){
                        auto r=f.native;
                        pageObjects[pageIndex]=r->object;
                        if(spawn_pages::record(*r->object)){
                            spawnPageIndex[r->object->id]=pageIndex;
                            if(variants[group.first]>1)f.section=keep(spawn_pages::variant(*r->object)+" / "+f.section);
                        }
                        auto note=privateHelp.find(r->category+"\t"+r->target+"\t"+r->key);
                        if(note!=privateHelp.end())f.help=note->second.c_str();
                        if(!*f.help){
                            std::string note=r->label+" for "+r->object->name+". ";
                            if(r->shared)note+="Editing this record affects every item that uses it. ";
                            note+=r->applies=="now"?"The game reads this value during play.":
                                  r->applies=="respawn"?"Takes effect when the item or unit is created again.":
                                  r->applies=="mission"?"Takes effect when the next mission loads.":
                                  r->applies=="boot"?"Loaded at game startup.":"Timing depends on the active instance.";
                            f.help=keep(note);
                        }
                        if(ammo_ui::factory(ammo_ui::role(*r))){
                            f.label=keep(ammo_ui::factoryLabel(*r));
                            f.help="The factory ammunition selector, not an added slot. Reset restores the original projectile. Catalog default is shown when a live reading is unavailable.";
                        }else if(r->key=="function_ammo.projectile"){
                            f.label="Custom weapon-function projectile";
                            f.help="Optional native function binding, not a factory round or one of the three added slots. Zero means not assigned.";
                        }else if(r->key=="attack.primary.projectile")f.help="The projectile used by the regular attack. Reset restores the weapon's original projectile.";
                        else if(r->choice=="pod")f.help="Choose what this mount carries on a newly called pod. The vanilla option restores its original pickup. Mounts shared by multiple pods affect each of those pods.";
                        else if(r->object->id=="helldiver/Helldiver" && r->key=="unit.scale_min"){
                            f.label="Model size (uniform scale)";
                            f.help="Apply updates the spawn template and requests a live solo root-model resize. Reset restores the effective template scale. See model status; collision and hit geometry are not live-resized.";
                        }else if(r->object->id=="helldiver/Helldiver" && r->key=="unit.radius"){
                            f.label="Unit radius (next spawn)";
                            f.help="Authored unit radius, separate from visible model size. Existing physics and hit geometry are not guaranteed to refresh; respawn and test.";
                        }
                        else if(r->key=="entity.health")f.help=r->object->name=="Helldiver"?"Sets the Helldiver health template. The live reading shows current and maximum health for the active solo Helldiver.":"Sets the health used when this entity spawns.";
                        if(r->Live()&&r->choice.empty())nativeAddresses.emplace(address(f),id);
                    }else{
                        if(auto obj=pageObjects.find(pageIndex);obj!=pageObjects.end()){
                            auto channel=weapon_workspace::legacyChannelSection(*obj->second,f.ref,
                                f.component?f.component:"",f.key?f.key:"",f.label?f.label:"",f.target?f.target:"");
                            if(!channel.empty())f.section=keep(std::move(channel));
                        }
                        if(!planetary(f)){authoredRows++;unique.insert(id);}
                        if(!f.target&&!planetary(f)){auto found=nativeAddresses.find(address(f));if(found!=nativeAddresses.end()){aliases.emplace(id,found->second);continue;}}
                    }
                    if(!f.native && f.key && ammo_ui::bindingKey(f.key)){
                        f.label="Custom weapon-function projectile";
                        f.help="Optional native function binding, not a factory round or one of the three added slots. Zero means not assigned.";
                    }
                    if(f.key && !f.count && (strstr(f.key,"weapon_function_projectile_type") || !strcmp(f.key,"function_ammo.projectile") || !strcmp(f.key,"extended.ammo.third"))){
                        static const Field* source=[](){for(const auto& v:builtinFields)if(v.key&&!strcmp(v.key,"extended.ammo.third")&&v.count>2)return &v;return (const Field*)nullptr;}();
                        if(source){f.options=source->options;f.count=source->count;}
                    }
                    if(!seen.insert(id).second)continue;
                    if(f.native&&mission_uses::supported(*f.native))
                        f.help="0 removes the mission limit. Higher positive numbers grant more calls. Apply before launch. Cooldown and rearming still apply. Reset restores this call-in's original limit.";
                    else if(f.component&&!strcmp(f.component,"EnemyRoster"))
                        f.help="How often this enemy is picked at this difficulty. Double the weight for twice the relative chance against an unchanged alternative. This does not double the squad size.";
                    else if(f.component&&!strcmp(f.component,"EnemyComposition")&&!strcmp(f.label,"Weight"))
                        f.help="Raise this group's weight to favor it over other eligible groups. The number of units inside the group stays the same.";
                    else if(f.key&&!planetary(f)){
                        const char* plain=player_help::direction(f.key);
                        const bool customDiver=f.native&&f.native->object->id=="helldiver/Helldiver"&&
                            (f.native->key=="unit.scale_min"||f.native->key=="unit.radius"||f.native->key=="entity.health");
                        if(plain&&!customDiver){
                            const std::string original=f.help?f.help:"";
                            f.help=keep(std::string(plain)+(original.empty()||original==f.label?"":"  "+original));
                        }
                    }
                    if(!f.native && !f.target && f.ref && !planetary(f)){
                        auto addr=address(f);auto alias=nativeAddresses.find(addr);if(alias!=nativeAddresses.end()){aliases.emplace(id,alias->second);continue;}
                        nativeAddresses.emplace(addr,id);
                    }
                    if(f.target&&f.key&&!strcmp(f.target,"Helldiver")&&
                       (!strncmp(f.key,"extended.diver.water_",21)||!strncmp(f.key,"extended.diver.danger_",22)))
                        f.help=keep(std::string(f.help)+" Apply saves your request. It waits for a valid solo record. Reset cancels it.");
                    if(f.target&&f.key&&!strcmp(f.target,"Helldiver")&&player_help::armorEffect(f.key)){
                        extendRating(f);
                        f.help=keep(std::string(player_help::armorEffect(f.key))+" Solo, across armors. Equipped bonuses take priority. Reset clears this request.");
                        if(!strcmp(f.key,"extended.diver.effect_impact_resistance")){
                            for(auto extra:extraEffects){
                                auto extraId=identity(extra);
                                if(!seen.insert(extraId).second)continue;
                                if(strcmp(extra.key,"extended.diver.effect_death_delay"))
                                    extra.help=keep(std::string(extra.help)+" Solo, across armors. Equipped bonuses take priority. Reset clears this request.");
                                lookup.emplace(extraId,(int)rows.size());rows.push_back(extra);
                                if(armor_menu::slide==extra.key)appendSlideControls(extra,true);
                            }
                        }
                    }
                    if(f.target && f.key && !strcmp(f.key,"extended.armor.passive")){
                        f.label="Base armor passive";
                        f.help="Changes this armor in solo play. Original restores its own passive. Re-equip for cached bonuses. Integrated Explosives and Adreno-Defibrillator require their original armor package.";
                        for(const auto& source:equipment){
                            if(!source.target||strcmp(source.target,"Helldiver")||!source.key||source.native)continue;
                            if(!strcmp(source.key,"extended.diver.effect_death_delay")&&
                               !armor_effect_profiles::integratedKit(f.target))continue;
                            auto profileKey=armor_effect_profiles::key(source.key);
                            if(profileKey.empty()||!source.count)continue;
                            auto effect=source;effect.target=f.target;effect.key=keep(profileKey);
                            std::string label=source.label;
                            const auto suffix=label.rfind(" (diver)");
                            if(suffix!=std::string::npos&&suffix+8==label.size())label.erase(suffix);
                            effect.label=keep(label);
                            const char* plain=player_help::armorEffect(source.key);
                            effect.help=keep(std::string(plain?plain:"Additional effect; gameplay behavior unverified.")+"  Saved for this armor only. Reset removes the extra. Existing global Equipment Effects retain priority.");
                            effect.section="Additional armor effects";
                            const auto groupLabel=armor_menu::group(source.key);
                            if(!groupLabel.empty())effect.section=keep(groupLabel);
                            const auto donors=armor_menu::heading(source.key,options.data()+f.options,f.count);
                            if(!donors.empty())effect.help=keep(std::string(effect.help)+"  "+donors+".");
                            const auto effectId=identity(effect);
                            if(!seen.insert(effectId).second)continue;
                            lookup.emplace(effectId,(int)rows.size());rows.push_back(effect);
                            if(armor_menu::slide==source.key)appendSlideControls(effect,false);
                        }
                    }
                    if(f.native)rowIndices[f.native]=(int)rows.size();
                    lookup.emplace(id,(int)rows.size());rows.push_back(f);
                    if(f.target&&!strcmp(f.key,"extended.ammo.third")&&!supportRecipients.count(group.first)){
                        auto obj=pageObjects.find(pageIndex);
                        bool standard=obj!=pageObjects.end()&&(obj->second->category=="primary"||obj->second->category=="secondary");
                        rows.back().label="Second added projectile";
                        if(!standard)rows.back().help="Second HFE-added round. Factory projectile choices are separate.";
                        if(standard)rows.back().help="Optional HFE round 2. F10 cycles added rounds independently of native ammunition.";
                        auto first=f;first.key="extended.ammo.firstExtra";first.label="First added projectile";
                        first.help="First added round. The weapon keeps its native projectile choices.";
                        rows.push_back(first);lookup.emplace(identity(first),(int)rows.size()-1);
                        if(standard)rows.back().help="Optional HFE round 1. F10 cycles added rounds independently of native ammunition.";
                        auto count=f;count.label=standard?"Additional HFE ammo slots":"Added ammunition slots";count.key="extended.ammo.slots";count.base=standard?3:2;count.low=0;count.high=3;count.count=0;
                        count.help=standard?"Zero disables HFE extras; one to three enables optional slots. Native ammunition modes are separate. F10 cycles extras and returns to native.":"Zero leaves ammunition selection to the weapon. One to three enables Expansion cycling. Independently edited weapon bindings and projectile definitions retain their applied settings.";rows.push_back(count);lookup.emplace(identity(count),(int)rows.size()-1);
                        auto extra=f;extra.label="Third added projectile";extra.key="extended.ammo.fourth";extra.help="Third added round. Choose three slots to include it in the rotation.";if(standard)extra.help="Optional HFE round 3. Native ammunition is not counted against the three slots.";rows.push_back(extra);lookup.emplace(identity(extra),(int)rows.size()-1);
                    }
                }
            }
            if(auto found=pageObjects.find(pageIndex);found!=pageObjects.end() &&
                support_equipment::isCallIn(*found->second) && found->second->category=="support" &&
                supportRecipients.count(found->second->name) && supportChoiceCount>1){
                const auto& item=*found->second;
                auto add=[&](Field field){
                    auto id=identity(field);auto existing=lookup.find(id);
                    if(existing!=lookup.end()){
                        if(existing->second>=start&&existing->second<(int)rows.size())rows[existing->second]=field;
                        return;
                    }
                    lookup.emplace(id,(int)rows.size());rows.push_back(field);
                };
                Field count{};count.component="";count.target=item.name.c_str();count.type=HF_TYPE_U32;
                count.key="extended.ammo.slots";count.label="Additional ammunition slots";
                count.base=support_ammo::maxExtras;count.high=support_ammo::maxExtras;count.timing="now";
                count.help=support_ammo::nativeAlternate(item)?
                    "Two factory modes plus up to three additional projectile choices. Native modes stay independent; Cycle selects extras in solo play.":
                    "Keep native ammunition plus up to three additional projectile choices. Cycle selects extras in solo play.";
                add(count);
                for(int j=0;j<support_ammo::maxExtras;++j){
                    auto slot=count;slot.key=support_ammo::slotKeys[j];
                    slot.label=keep("Additional ammunition "+std::to_string(j+1));
                    slot.base=0;slot.high=UINT32_MAX-1;slot.options=supportChoices;slot.count=supportChoiceCount;
                    slot.help="Optional projectile donor. None disables this slot. Apply first; Use selects it on the matching equipped support weapon.";
                    add(slot);
                }
            }
            if((int)rows.size()==start)continue;
            auto cat=cats[bucket.first];auto it=std::find_if(labels.begin(),labels.end(),[&](const char* s){return !_stricmp(cat,s);});
            int index=(int)(it-labels.begin());if(it==labels.end())labels.push_back(cat);
            if(!strcmp(cat,"Boosters")&&!pageObjects.count(pageIndex)){
                for(const auto& o:nativeCatalog.objects)if(o->category=="boosters"&&o->name==group.first){pageObjects[pageIndex]=o.get();break;}
            }
            std::string title=group.first;auto obj=pageObjects.find(pageIndex);
            if(obj!=pageObjects.end()){
                auto& o=*obj->second;auto mapped=recordNames.GetString(o.id);
                if(spawn_pages::record(o)){
                    title=o.name;
                    spawnSearch.emplace(pageIndex,std::move(variantSearch));
                }
                if(mapped.empty()&&!o.rows.empty()){
                    auto r=o.rows.front();if(o.category=="damage"||o.category=="statuses"||o.category=="explosions"||o.category=="projectiles")
                        mapped=recordNames.GetString(r->category+"/"+std::to_string(r->ref));}
                if(!mapped.empty()&&title.find(mapped)==std::string::npos)title=mapped+"  ("+title+")";
                if(o.category=="projectiles"&&!o.rows.empty()){
                    auto name=shodan_metadata::sourceRound(o.rows.front()->ref);
                    if(!name.empty()&&title.find(name)==std::string::npos)title+=" / "+name+" [4.6 ref]";
                }
            }
            merged.push_back({keep(title),start,(int)rows.size()-start,index});
        }
    }
    for(auto& a:aliases){auto it=lookup.find(a.second);if(it!=lookup.end()&&lookup.emplace(a.first,it->second).second){oldKeys[a.second].push_back(a.first);}}
    // Convert after both menus are built so donor grouping still uses the original choices.
    for(auto& field:rows)if(auto spec=numericEffect(field)){
        field.high=effect_range::limit(*spec);
        field.count=0;
        field.options=0;
    }
    uniqueFields=unique.size();fields.swap(rows);pages.swap(merged);cats.swap(labels);arranged=-2;
    for(int i=0;i<(int)cats.size();i++)if(!_stricmp(cats[i],"Helldiver"))category=i;
}
static fs::path dataHome(){return fs::path(pref).parent_path()/L"HellForge Expansion";}
static fs::path legacyHome(){
    wchar_t path[MAX_PATH];auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",path,MAX_PATH);
    return n&&n<MAX_PATH?fs::path(path):fs::path{};
}
static std::vector<fs::path> presetFiles;
static int presetTop;static std::string presetName,comment;static bool typingName,typingComment,research;
static fs::path selectedFile;
static std::string activeName,presetDescription;
static void rememberPreset(const std::string& name){activeName=name;
    WritePrivateProfileStringW(L"screen",L"lastPreset",hfjson::Wide(name).c_str(),pref);}

static std::string filename(const fs::path& p){return p.filename().u8string();}
static fs::path sandboxPresets(){
    wchar_t path[MAX_PATH];auto n=GetEnvironmentVariableW(L"HELLFORGE_SANDBOX_STATS",path,MAX_PATH);
    return n && n<MAX_PATH?fs::path(path)/L"presets":fs::path{};
}
static fs::path downloadsFolder();
#include "preset_library.h"
static fs::path transferLocalAppData();
static fs::path presetHome(){
    if(!pref[0])return {};
    // The launcher may redirect the environment to a short-lived session.
    // Use the Windows profile known folder, independent of session copy-back.
    static const auto profile=transferLocalAppData();
    return profile.is_absolute()?profile/L"HellForge Expansion Settings"/L"Preset Library":dataHome()/L"presets";
}
static bool presetScanFailed=false,presetMigrationFailed=false;
static bool publishMigratedPreset(const fs::path& source,const fs::path& dest){
    std::string bytes;
    if(!hfjson::ReadFile(source.wstring(),&bytes))return false;
    auto tmp=dest;tmp+=L".migration."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    if(!hfjson::WriteAtomically(tmp.wstring(),bytes))return false;
    if(MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH))return true;
    std::error_code ec;fs::remove(tmp,ec);
    // Another session may have published the same name. Never replace it.
    return fs::is_regular_file(dest,ec)&&!ec;
}
static bool completePresetMigration(const fs::path& marker){
    return hfjson::WriteAtomically(marker.wstring(),"migration complete\n");
}
static void scanFiles(){
    auto home=presetHome();
    auto downloads=downloadsFolder();
    auto legacy=legacyHome();
    bool migrated=true;
    if(!home.empty()){
        migrated=preset_library::migrate(dataHome()/L"presets",home,L".settings-migrated-v1",publishMigratedPreset,completePresetMigration);
        // Carry forward completed migrations so deleted presets stay deleted.
        if(migrated&&home!=dataHome()/L"presets"){
            for(auto marker:{L".downloads-migrated-v1",L".local-migrated-v1",L".install-migrated-v1"}){
                std::error_code ec;
                if(fs::is_regular_file(dataHome()/L"presets"/marker,ec)&&!fs::exists(home/marker,ec))
                    migrated=completePresetMigration(home/marker)&&migrated;
            }
        }
        if(!downloads.empty())migrated=preset_library::migrate(downloads/L"HellForge Expansion"/L"Presets",home,L".downloads-migrated-v1",publishMigratedPreset,completePresetMigration)&&migrated;
        if(!legacy.empty())migrated=preset_library::migrate(legacy/L"HellForge Expansion"/L"presets",home,L".local-migrated-v1",publishMigratedPreset,completePresetMigration)&&migrated;
        if(!planets::path.empty())migrated=preset_library::migrate(planets::path.parent_path()/L"expansion-settings"/L"HellForge Expansion"/L"presets",home,L".install-migrated-v1",publishMigratedPreset,completePresetMigration)&&migrated;
    }
    // External editor presets still require explicit Import.
    presetMigrationFailed=!migrated;
    presetScanFailed=!preset_library::scan(home,presetFiles);
    presetTop=limit(presetTop,(int)presetFiles.size()-10);
    if(!presetScanFailed&&!selectedFile.empty()&&selectedFile.parent_path()==home&&
       std::find(presetFiles.begin(),presetFiles.end(),selectedFile)==presetFiles.end()){
        selectedFile.clear();
    }
}
#include "text_input.inc"
static bool readDoc(const fs::path& p,Json& root){std::string s,why;return hfjson::ReadFile(p.wstring(),&s)&&hfjson::Parse(s,&root,&why)&&root.kind==Json::Object;}
// Read external saved entries by catalog identity; these are evidence, never stock.
static std::map<std::string,double> externalValues;
static std::map<std::string,std::string> externalSources;
static void readExternalValues(bool force=false){
    static ULONGLONG next=0;auto now=GetTickCount64();if(!force && now<next)return;next=now+1500;
    std::map<std::string,double> current;
    std::map<std::string,std::string> sources;
    for(const auto& file:{fs::path(stockFolder).parent_path()/L"zz.local.stats"/L"hellforge-stats.json",fs::path(stockFolder)/L"mod-stats.json"}){
        Json doc;if(stockFolder.empty()||!readDoc(file,doc))continue;
        for(auto& c:doc.members)for(auto& t:c.second.members)for(auto& f:t.second.members)
            if(f.second.kind==Json::Number && std::isfinite(f.second.AsNumber())){
                auto id="F8|"+c.first+"|"+t.first+"|"+f.first;
                current[id]=f.second.AsNumber();sources[id]=file.filename().u8string();
            }
    }
    auto sandbox=sandboxPresets();Json doc;
    if(!sandbox.empty()&&readDoc(sandbox.parent_path()/L"changes.json",doc)){
        auto rows=doc.Find("changes",Json::Array);if(rows)for(auto& r:rows->items){
            auto id="F8|"+r.GetString("category")+"|"+r.GetString("target")+"|"+r.GetString("key");
            if(r.GetBool("remove")){current.erase(id);sources.erase(id);}
            else if(auto value=r.Find("value",Json::Number);value&&std::isfinite(value->AsNumber())){
                current[id]=value->AsNumber();sources[id]="session changes.json";
            }
        }
    }
    externalValues.swap(current);externalSources.swap(sources);
}
// External editor values are diagnostic only. Do not include the legacy destructive reset helper.
static bool standard(const Json& j){return j.GetString("format")=="hd2r-editor-preset"&&j.GetNumber("version")==1&&j.Find("fields",Json::Array);}
static fs::path extras(const fs::path& p){return dataHome()/L"preset-extras"/p.filename();}
static bool validStageField(int i,double v){
    return stage_field::valid(fields,options,i,v,HF_TYPE_F32);
}
static void refreshConversion(Json& root);
static std::string stagedPreset;
static void prepareBrowser();
static bool loadNamed(const fs::path& path){
    prepareBrowser();
    if(!pending.empty()){
        strcpy(message,"Apply or discard pending edits before switching presets.");return false;
    }
    Json root;
    if(!readDoc(path,root)){strcpy(message,"Could not read preset.");return false;}
    // Decode into a separate draft so unreadable files cannot clear live settings.
    decltype(pending) next;
    auto stageField=[&](int i,double v){
        if(!validStageField(i,v))return false;
        next[identity(fields[i])]={i,v,false};return true;
    };
    bool emptySnapshot=false;
    int ok=0,skip=0;
    auto fromExtras=[&](const Json& j){for(auto& e:j.members){
        auto it=lookup.find(e.first);
        if(it!=lookup.end()&&e.second.kind==Json::Number&&stageField(it->second,e.second.AsNumber()))ok++;else skip++;
    }};
    if(standard(root)){
        if(root.Find("hellforgeExpansion")&&!root.Find("hellforgeExpansion",Json::Object)){
            strcpy(message,"Invalid preset values. No changes staged.");return false;
        }
        refreshConversion(root);
        for(auto& entry:root.Find("fields")->items){
            auto key=entry.GetString("key");auto v=entry.Find("value");auto range=nativeCatalog.byHd2r.equal_range(key);bool matched=false;
            for(auto it=range.first;v&&it!=range.second;it++){
                auto i=rowIndices.find(it->second);double n;std::string why;
                if(i!=rowIndices.end()&&PresetValue(it->second,key,*v,&n,&why)&&stageField(i->second,n)){matched=true;ok++;}
            }
            if(!matched)skip++;
        }
        Json extra;
        if(auto embedded=root.Find("hellforgeExpansion",Json::Object)){
            fromExtras(*embedded);
            emptySnapshot=embedded->members.empty()&&root.Find("fields")->items.empty();
        }else if(readDoc(extras(path),extra)||(!planets::path.empty()&&readDoc(planets::path.parent_path()/L"expansion-settings"/L"HellForge Expansion"/L"preset-extras"/path.filename(),extra))||readDoc(legacyHome()/L"HellForge Expansion"/L"preset-extras"/path.filename(),extra))fromExtras(extra);
    }else if(path.parent_path()==legacyHome())fromExtras(root);
    else{strcpy(message,"Unsupported preset format.");return false;}
    if(!preset_library::canSwitch(ok,skip,root.Find("shodanTransfer")!=nullptr,emptySnapshot)){
        strcpy(message,"No compatible settings. Current changes kept.");return false;
    }
    const auto resets=preset_library::stageMissing(savedPresetValues(),next,[](const std::string& key){
        auto it=lookup.find(key);
        return it==lookup.end()||released.count(key)?-1:it->second;
    });
    pending.swap(next);
    sessionCapture.record("preset_stage","","","mapped entries",ok,true);
    sessionCapture.record("preset_stage_resets","","","omitted overrides",resets,true);
    if(skip)sessionCapture.record("preset_stage","","","unmapped entries",skip,false);
    if(pending.empty()){
        stagedPreset.clear();rememberPreset(presetName);
        strcpy(message,"Already at defaults. No changes needed.");return true;
    }
    stagedPreset=presetName;
    snprintf(message,sizeof message,"Staged %d settings and %zu resets. %d unmapped. Apply to switch.",ok,resets,skip);
    return true;
}
static bool validPresetName(const std::string& n){
    if(n.empty()||n.size()>64||n.back()==' '||n.front()==' ')return false;
    if(n.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_")!=std::string::npos)return false;
    std::string u=n;for(char& c:u)c=(char)toupper(c);
    return u!="CON"&&u!="PRN"&&u!="AUX"&&u!="NUL"&&!(u.size()==4&&(u.substr(0,3)=="COM"||u.substr(0,3)=="LPT")&&isdigit(u[3]));
}
static void prepareBrowser();
static void revealPreset(const fs::path& file){
    auto it=std::find(presetFiles.begin(),presetFiles.end(),file);
    if(it==presetFiles.end())return;
    int index=(int)(it-presetFiles.begin());
    presetTop=std::clamp(presetTop,std::max(0,index-9),index);
}
static void saveNamed(bool create=false){
    prepareBrowser();
    for(const auto& entry:pending)if(faction_batch::isControl(fields[entry.second.index])){
        strcpy(message,"Apply or discard faction multipliers before saving a preset.");return;
    }


    if(!pref[0]){strcpy(message,"Expansion settings folder unavailable.");return;}
    scanFiles();
    if(presetScanFailed||presetMigrationFailed){strcpy(message,"Preset library unavailable. Save cancelled to protect existing presets.");return;}
    auto folder=presetHome();
    if(create){
        selectedFile.clear();presetDescription.clear();
        auto typed=hfjson::Wide(presetName)+L".hd2rpreset.json";
        for(const auto& file:presetFiles)if(!_wcsicmp(file.filename().c_str(),typed.c_str()))presetName.clear();
    }
    if(presetName.empty()||presetName.find_first_not_of(' ')==std::string::npos){
        presetName=preset_library::automaticName(presetFiles);
        selectedFile.clear();
    }
    if(!validPresetName(presetName)){strcpy(message,"Use letters, numbers, spaces, hyphens or underscores.");return;}
    auto dest=folder/(hfjson::Wide(presetName)+L".hd2rpreset.json");
    // Preserve the actual on-disk casing for an existing selection.
    if(!selectedFile.empty()&&!_wcsicmp(dest.c_str(),selectedFile.c_str()))dest=selectedFile;
    std::error_code ec;bool exists=fs::exists(dest,ec);
    if(ec){strcpy(message,"Could not check preset destination.");return;}
    if(exists&&dest!=selectedFile){strcpy(message,"That name already exists. Select that preset to update it.");return;}
    Json root,extra;root.kind=extra.kind=Json::Object;
    if(!selectedFile.empty()){
        if(!readDoc(selectedFile,root)||!standard(root)){strcpy(message,"Original preset could not be read. Save cancelled.");return;}
        refreshConversion(root);
        if(auto old=root.Find("hellforgeExpansion",Json::Object))extra=*old;
        else{
            bool found=false;
            if(!planets::path.empty())found=readDoc(planets::path.parent_path()/L"expansion-settings"/L"HellForge Expansion"/L"preset-extras"/selectedFile.filename(),extra);
            if(!found)readDoc(legacyHome()/L"HellForge Expansion"/L"preset-extras"/selectedFile.filename(),extra);
        }
        if(!root.Find("hellforgeExpansion",Json::Object)&&fs::exists(extras(selectedFile),ec)&&!readDoc(extras(selectedFile),extra)){strcpy(message,"Could not read companion preset.");return;}
    }
    root.At("format")=Json::MakeString("hd2r-editor-preset");root.At("version")=Json::MakeNumber(1,true);
    root.At("description")=Json::MakeString(presetDescription);
    root.At("name")=Json::MakeString(presetName);auto& list=root.At("fields");list.kind=Json::Array;
    auto removed= released;
    for(const auto& item:pending)if(item.second.reset)removed.insert(item.first);
    for(const auto& key:removed){
        extra.Erase(key);
        auto aliases=oldKeys.find(key);
        if(aliases!=oldKeys.end())for(const auto& alias:aliases->second)extra.Erase(alias);
        auto it=lookup.find(key);
        if(it==lookup.end())continue;
        auto r=fields[it->second].native;if(!r)continue;
        list.items.erase(std::remove_if(list.items.begin(),list.items.end(),[&](auto& item){
            return std::find(r->hd2r.begin(),r->hd2r.end(),item.GetString("key"))!=r->hd2r.end();}),list.items.end());
    }
    auto snapshot=savedPresetValues();
    for(const auto& item:pending){if(item.second.reset)snapshot.erase(item.first);else snapshot[item.first]=item.second.value;}
    for(auto& id:released)if(!pending.count(id))snapshot.erase(id);
    for(auto& e:snapshot){auto it=lookup.find(e.first);if(it==lookup.end())continue;auto& f=fields[it->second];
        if(!f.native||f.native->hd2r.empty()){extra.At(e.first)=Json::MakeNumber(e.second,false);continue;}
        auto r=f.native;auto key=r->hd2r.front();Json val;auto as=r->hd2rAs.find(key);
        if(as==r->hd2rAs.end())val=PresetEncode(r,e.second);
        else{std::map<const Row*,double> values;bool complete=true;auto range=nativeCatalog.byHd2r.equal_range(key);
            for(auto m=range.first;m!=range.second;m++){auto q=m->second;auto fi=rowIndices.find(q);if(fi==rowIndices.end())continue;
                auto fieldKey=identity(fields[fi->second]);auto v=snapshot.find(fieldKey);
                if(v!=snapshot.end())values[q]=v->second;
                else if(q->hasBase && std::isfinite(q->base))values[q]=q->base;
                else complete=false;}
            if(complete)val=PresetEncodeStructured(key,as->second,values);}
        if(val.IsNull()){extra.At(e.first)=Json::MakeNumber(e.second,false);continue;}
        extra.Erase(e.first);
        auto aliases=oldKeys.find(e.first);
        if(aliases!=oldKeys.end())for(const auto& alias:aliases->second)extra.Erase(alias);
        auto item=std::find_if(list.items.begin(),list.items.end(),[&](const Json& x){return x.GetString("key")==key;});
        if(item==list.items.end()){list.items.emplace_back();item=list.items.end()-1;}
        item->kind=Json::Object;item->At("key")=Json::MakeString(key);item->At("value")=val;item->At("label")=Json::MakeString(f.label);
    }
    root.At("hellforgeExpansion")=extra;
    fs::create_directories(folder,ec);
    if(ec){strcpy(message,"Could not open preset folder.");return;}
    auto output=dest;
    if(!exists)output+=L".new."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    if(!hfjson::WriteAtomically(output.wstring(),hfjson::Write(root))){strcpy(message,"Expansion preset could not be saved.");return;}
    if(!exists&&!MoveFileExW(output.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)){
        fs::remove(output,ec);strcpy(message,"Save failed. Check the name and folder permissions.");return;
    }
    Json verified;
    if(!readDoc(dest,verified)||!standard(verified)){strcpy(message,"Preset write could not be verified.");return;}
    selectedFile=dest;sessionCapture.record("preset_save","","","saved",snapshot.size(),true);if(hoverEnabled)playPending=4;scanFiles();revealPreset(dest);typingName=false;snprintf(message,sizeof message,"Saved %s (%zu values).",presetName.c_str(),snapshot.size());
}
static void manageNamed(bool remove){
    scanFiles();
    if(presetScanFailed||presetMigrationFailed){strcpy(message,"Preset library unavailable. Rename or remove cancelled.");return;}
    if(selectedFile.empty()){strcpy(message,"Select a preset first.");return;}
    if(selectedFile.parent_path()!=presetHome()){strcpy(message,"Save an Expansion copy before renaming or removing this shared preset.");return;}
    Json root;if(!readDoc(selectedFile,root)||!standard(root)){strcpy(message,"Select a named HellForge preset.");return;}
    if(remove && std::find(presetFiles.begin(),presetFiles.end(),selectedFile)==presetFiles.end()){strcpy(message,"Select a listed preset.");return;}
    if(!remove&&!validPresetName(presetName)){strcpy(message,"Enter a valid new name first.");return;}
    fs::path old=selectedFile;std::error_code ec;
    auto dest=remove?dataHome()/L"removed-presets"/std::to_wstring(GetTickCount64())/old.filename():
        old.parent_path()/(hfjson::Wide(presetName)+L".hd2rpreset.json");
    if(dest==old||fs::exists(dest,ec)){strcpy(message,"Choose an unused name.");return;}
    fs::create_directories(dest.parent_path(),ec);
    auto oldSide=extras(old),newSide=remove?dest.parent_path()/L"expansion-values.json":extras(dest);
    bool side=!root.Find("hellforgeExpansion",Json::Object)&&fs::exists(oldSide,ec);
    if(ec){strcpy(message,"Could not check companion preset.");return;}
    // Older migrated presets may still have a companion in a legacy location.
    if(!side&&!root.Find("hellforgeExpansion",Json::Object)&&!remove){
        Json legacyExtra;
        if((!planets::path.empty()&&readDoc(planets::path.parent_path()/L"expansion-settings"/L"HellForge Expansion"/L"preset-extras"/old.filename(),legacyExtra))||
           (!legacyHome().empty()&&readDoc(legacyHome()/L"HellForge Expansion"/L"preset-extras"/old.filename(),legacyExtra)))
            root.At("hellforgeExpansion")=legacyExtra;
    }
    if(side&&fs::exists(newSide,ec)){strcpy(message,"That companion name already exists.");return;}
    if(!MoveFileExW(old.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)){strcpy(message,"Could not move the selected preset.");return;}
    if(side&&!MoveFileExW(oldSide.c_str(),newSide.c_str(),MOVEFILE_WRITE_THROUGH)){
        MoveFileExW(dest.c_str(),old.c_str(),MOVEFILE_WRITE_THROUGH);strcpy(message,"Could not move the preset companion.");scanFiles();return;
    }
    if(!remove){
        root.At("name")=Json::MakeString(presetName);
        if(!hfjson::WriteAtomically(dest.wstring(),hfjson::Write(root))){if(side)MoveFileExW(newSide.c_str(),oldSide.c_str(),MOVEFILE_WRITE_THROUGH);
            MoveFileExW(dest.c_str(),old.c_str(),MOVEFILE_WRITE_THROUGH);strcpy(message,"Could not update the preset name.");scanFiles();return;}
    }
    if(!_wcsicmp(old.filename().c_str(),(hfjson::Wide(activeName)+L".hd2rpreset.json").c_str()))rememberPreset(remove?"":presetName);
    sessionCapture.record(remove?"preset_remove":"preset_rename","","","completed",{},true);
    selectedFile=remove?fs::path():dest;if(remove)presetName.clear();scanFiles();strcpy(message,remove?"Preset moved to removed-presets.":"Preset renamed.");
}
static fs::path downloadsFolder();

static bool typingDescription=false;
static void selectPreset(const fs::path& file){
    revealPreset(file);selectedFile=file;presetName=filename(file);
    if(preset_library::named(file))presetName.resize(presetName.size()-std::string(".hd2rpreset.json").size());
    Json root;presetDescription=readDoc(file,root)?root.GetString("description"):"";
    typingName=typingDescription=false;
}
#include "preset_share.h"
static void copyPreset(bool exporting,const fs::path& incoming={}){
    bool importing=!incoming.empty();
    auto downloads=downloadsFolder();
    if((exporting||importing)&&downloads.empty()){strcpy(message,"Could not locate Downloads.");return;}
    if(!importing&&!validPresetName(presetName)){strcpy(message,"Enter a valid preset name first.");return;}
    auto source=importing?incoming:selectedFile;
    Json root;
    if(!readDoc(source,root)||!standard(root)||(importing&&!preset_share::valid(root))){
        strcpy(message,"Select a valid .hd2rpreset.json file.");return;
    }
    if(!importing)refreshConversion(root);
    if((importing||exporting)&&preset_share::archiveOnly(root)){
        strcpy(message,"This SHODAN archive has no compatible settings to share yet.");return;
    }
    if(importing)root=preset_share::portable(root);
    if(!exporting){scanFiles();if(presetScanFailed||presetMigrationFailed){strcpy(message,"Preset library unavailable. Copy cancelled.");return;}}
    auto folder=exporting?downloads:presetHome();std::error_code ec;fs::create_directories(folder,ec);
    if(ec){strcpy(message,"Could not open the destination folder.");return;}
    std::string targetName=presetName;
    if(importing){
        targetName=root.GetString("name");
        if(!validPresetName(targetName))targetName=preset_library::automaticName(presetFiles);
        if(!root.Find("hellforgeExpansion"))root.At("hellforgeExpansion").kind=Json::Object;
    }else if(!exporting)targetName=presetName.substr(0,59)+" copy";
    if(!importing&&!root.Find("hellforgeExpansion",Json::Object)){
        Json side;
        if(readDoc(extras(source),side)||(!planets::path.empty()&&readDoc(planets::path.parent_path()/L"expansion-settings"/L"HellForge Expansion"/L"preset-extras"/source.filename(),side))
           ||readDoc(legacyHome()/L"HellForge Expansion"/L"preset-extras"/source.filename(),side))root.At("hellforgeExpansion")=side;
    }
    if(exporting)root=preset_share::portable(root);
    auto base=targetName;
    auto dest=folder/(hfjson::Wide(targetName)+L".hd2rpreset.json");
    for(int n=2;fs::exists(dest,ec)&&n<=10000;++n){
        targetName=base.substr(0,58)+" "+std::to_string(n);
        dest=folder/(hfjson::Wide(targetName)+L".hd2rpreset.json");
    }
    if(ec){strcpy(message,"Could not check the destination.");return;}
    root.At("name")=Json::MakeString(targetName);
    // Publish a complete temporary file with a no-replace rename, including across simultaneous sessions.
    auto tmp=dest;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    if(!hfjson::WriteAtomically(tmp.wstring(),hfjson::Write(root))){strcpy(message,"Could not write the preset copy.");return;}
    if(!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)){
        fs::remove(tmp,ec);strcpy(message,"Copy failed. Choose a new name and check destination permissions.");return;
    }
    if(!exporting){scanFiles();selectPreset(dest);}
    snprintf(message,sizeof message,"%s %s",exporting?"Exported":importing?"Imported":"Duplicated",dest.u8string().c_str());
    if(hoverEnabled)playPending=4;
}
// Preset codes are user-initiated clipboard exchange, not game writes.
// Keep imports in the same library and require the existing Load/Apply flow.
static bool putPresetCode(const std::string& code){
    HWND window=GetForegroundWindow();DWORD pid=0;
    if(!window||!GetWindowThreadProcessId(window,&pid)||pid!=GetCurrentProcessId())return false;
    const std::wstring wide(code.begin(),code.end());
    const auto bytes=(wide.size()+1)*sizeof(wchar_t);
    HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,bytes);
    if(!mem)return false;
    void* ptr=GlobalLock(mem);
    if(!ptr){GlobalFree(mem);return false;}
    memcpy(ptr,wide.c_str(),bytes);GlobalUnlock(mem);
    if(!OpenClipboard(window)){GlobalFree(mem);return false;}
    const bool done=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,mem)!=nullptr;
    CloseClipboard();if(!done)GlobalFree(mem);
    return done;
}
static bool getPresetCode(std::string& code){
    if(!OpenClipboard(nullptr))return false;
    HANDLE mem=GetClipboardData(CF_UNICODETEXT);
    const auto* ptr=mem?static_cast<const wchar_t*>(GlobalLock(mem)):nullptr;
    bool ok=false;
    if(ptr){
        const auto count=std::min<std::size_t>(GlobalSize(mem)/sizeof(wchar_t),preset_share::maxCode+1);
        std::string text;
        for(std::size_t i=0;i<count;++i){
            if(!ptr[i]){ok=true;break;}
            if(ptr[i]>127u)break;
            text+=static_cast<char>(ptr[i]);
        }
        if(ok)code=std::move(text);
        GlobalUnlock(mem);
    }
    CloseClipboard();return ok;
}
static void copyNamedCode(){
    Json root;
    if(!pref[0]||selectedFile.empty()||!readDoc(selectedFile,root)||!standard(root)){
        strcpy(message,"Select a readable preset first.");return;
    }
    if(!root.Find("hellforgeExpansion",Json::Object)){
        Json side;std::error_code ec;
        const auto own=extras(selectedFile);
        if(fs::exists(own,ec)){
            if(!readDoc(own,side)){strcpy(message,"Could not read companion preset.");return;}
            root.At("hellforgeExpansion")=side;
        }else if(ec){strcpy(message,"Could not check companion preset.");return;}
        else if((!planets::path.empty()&&readDoc(planets::path.parent_path()/L"expansion-settings"/L"HellForge Expansion"/L"preset-extras"/selectedFile.filename(),side))||
            (!legacyHome().empty()&&readDoc(legacyHome()/L"HellForge Expansion"/L"preset-extras"/selectedFile.filename(),side)))
            root.At("hellforgeExpansion")=side;
    }
    refreshConversion(root);
    if(preset_share::archiveOnly(root)){strcpy(message,"This SHODAN archive has no compatible settings to share yet.");return;}
    std::string code;
    if(!preset_share::encode(root,code)){strcpy(message,"Preset is invalid, ambiguous or exceeds the 2 MiB code limit.");return;}
    if(!putPresetCode(code)){strcpy(message,"Could not copy code. Focus the game window and retry.");return;}
    sessionCapture.record("preset_code_copy","","","completed",{},true);
    strcpy(message,"HFE preset code copied to clipboard. Share only with your intended recipients.");
    if(hoverEnabled)playPending=4;
}
static void importNamedCode(){
    if(!pref[0]){strcpy(message,"Expansion settings folder unavailable.");return;}
    std::string code;Json root;
    if(!getPresetCode(code)||!preset_share::decode(code,root)){
        strcpy(message,"Clipboard does not contain a valid HFE1 preset code.");return;
    }
    scanFiles();
    if(presetScanFailed||presetMigrationFailed){strcpy(message,"Preset library unavailable. Import cancelled.");return;}
    auto folder=presetHome();std::error_code ec;fs::create_directories(folder,ec);
    if(ec){strcpy(message,"Could not open preset library.");return;}
    if(!root.Find("hellforgeExpansion"))root.At("hellforgeExpansion").kind=Json::Object;
    auto name=root.GetString("name");
    if(!validPresetName(name))name="Imported preset";
    fs::path dest;bool available=false;
    for(unsigned i=0;i<10000;++i){
        if(i)name="Imported preset "+std::to_string(i);
        dest=folder/(hfjson::Wide(name)+L".hd2rpreset.json");
        bool exists=fs::exists(dest,ec);
        if(ec)break;
        if(!exists){available=true;break;}
    }
    if(!available){strcpy(message,"Could not find an unused preset name.");return;}
    root.At("name")=Json::MakeString(name);
    auto tmp=dest;tmp+=L".code."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".tmp";
    if(!hfjson::WriteAtomically(tmp.wstring(),hfjson::Write(root))){strcpy(message,"Could not write imported preset.");return;}
    if(!MoveFileExW(tmp.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH)){
        fs::remove(tmp,ec);strcpy(message,"Import failed without replacing existing presets.");return;
    }
    scanFiles();selectPreset(dest);
    sessionCapture.record("preset_code_import","","","completed",{},true);
    snprintf(message,sizeof message,"Imported %s. Load and Apply separately to use it.",name.c_str());
    if(hoverEnabled)playPending=4;
}

using PresetGroup=preset_library::Group;
static std::map<unsigned,PresetGroup> presetBindings;
static std::string keyName(unsigned);
static std::string presetToken(const fs::path& path){return (path.parent_path()==presetHome()?"private/":"shared/")+filename(path);}
static bool bindPreset(unsigned key,const PresetGroup& group){
    const auto value=hfjson::Wide(preset_library::serialize(group));
    if(value.size()>=8191||!WritePrivateProfileStringW(L"presetKeys",std::to_wstring(key).c_str(),group.empty()?nullptr:value.c_str(),pref)){
        strcpy(message,"Could not save shortcut group. Check settings or use another key.");return false;
    }
    if(group.empty())presetBindings.erase(key);else presetBindings[key]=group;
    return true;
}
static bool forgetBinding(const std::string& token,const std::string& replacement="",unsigned keep=0){
    for(unsigned k=1;k<preset_library::keyLimit;k++)if(k!=keep&&presetBindings.count(k)){
        auto group=presetBindings.at(k);
        auto it=std::find(group.begin(),group.end(),token);
        if(it==group.end())continue;
        if(replacement.empty())group.erase(it);else *it=replacement;
        if(!bindPreset(k,group))return false;
    }
    return true;
}
#include "external_transfer.inc"
#include "preset_layout.h"
static bool confirmRevert=false,confirmDelete=false,assigningKey=false;
static void beginPresetCapture();
static void capturePreset(const HfInput* in);
static void presetPanel(const HfDraw*d,const HfInput* in,float x){
    if(transferOpen){externalTransferPanel(d,in,x);return;}
    if(confirmDelete){
        d->text(x,180,fitExternalText(d,"Move "+presetName+" to removed-presets?",1100).c_str(),18,0,0,PAPER);
        if(button(d,in,x,220,180,"Confirm",0)){
            auto token=presetToken(selectedFile);manageNamed(true);
            if(selectedFile.empty())forgetBinding(token);
            confirmDelete=false;
        }
        if(button(d,in,x+195,220,160,"Cancel",0))confirmDelete=false;
        return;
    }
    const auto grid=preset_layout::layout(x,d->width-2*x);
    auto control=[&](preset_layout::Cell cell,float y,const std::string& label,int state,const std::string& key){
        return button(d,in,cell.x,y,cell.w,label.c_str(),state,"preset/grid/"+key);
    };
    textKeys(in,presetName,64,typingName);textKeys(in,presetDescription,150,typingDescription);
    const auto& bar=grid.toolbar;
    if(control(bar[0],150,"Name: "+presetName,typingName,"name")){typingName=true;typingDescription=false;}
    if(control(bar[1],150,"Save preset",0,"save"))saveNamed();
    if(control(bar[2],150,"Add new",0,"new"))saveNamed(true);
    if(control(bar[3],150,"Import from Downloads",0,"import")){openDownloads();return;}
    if(control(bar[4],150,"Export to Downloads",selectedFile.empty()?-1:0,"export"))copyPreset(true);
    const auto side=grid.notes;
    auto note=[&](float y,const std::string& text){
        helpText(d,side.x,y,side.w,text.c_str());
    };
    note(240,"Saved presets: "+std::to_string(presetFiles.size()));
    note(285,"Set the same key on several presets to cycle through them.");
    note(370,"Add new saves the current settings as a separate preset.");
    note(455,"Switching resets HFE changes missing from the selected preset.");
    note(540,"For SHODAN files, open Import from Downloads and select SHODAN.");
    if(control(side,637,"Refresh list",0,"refresh")){scanFiles();return;}
    const float right=side.x+side.w;
    if(control({x,right-x-448},724,"Description: "+presetDescription,typingDescription,"description")){
        typingDescription=true;typingName=false;
    }
    if(control({right-440,200},724,"Copy preset code",selectedFile.empty()?-1:0,"copy-code"))copyNamedCode();
    if(control({right-232,232},724,"Import clipboard code",0,"import-code"))importNamedCode();
    d->text(x,930,presetScanFailed?"Preset library could not be read. Reopen Presets to retry.":presetMigrationFailed?"Some older presets could not be recovered. Reopen Presets to retry.":"Blank names are automatic. Share a file or clipboard code. Stage, then Apply to use a preset.",18,0,0,PAPER);
    auto last=activeName.empty()?std::string("None"):activeName;
    if(!activeName.empty()&&!presetScanFailed){
        auto file=hfjson::Wide(activeName)+L".hd2rpreset.json";
        if(std::none_of(presetFiles.begin(),presetFiles.end(),[&](const auto& path){return !_wcsicmp(path.filename().c_str(),file.c_str());}))
            last+=" (file missing)";
    }
    d->text(x,870,fitExternalText(d,"Last applied: "+last,430).c_str(),17,0,0,PAPER);
    if(!pending.empty()&&button(d,in,x,785,190,("Apply ("+std::to_string(pending.size())+")").c_str(),pending.empty()?0:2))applyPending();
    if(!pending.empty()&&button(d,in,x+200,785,160,"Discard pending",0)){pending.clear();stagedPreset.clear();}
    if(button(d,in,x+375,785,160,"Rename",0)){
        auto old=selectedFile;auto token=presetToken(old);manageNamed(false);
        if(!old.empty()&&!selectedFile.empty()&&old!=selectedFile){
            forgetBinding(token,presetToken(selectedFile));revealPreset(selectedFile);
        }
    }
    if(in->wheel)presetTop=limit(presetTop+(in->wheel>0?-3:3),(int)presetFiles.size()-10);
    for(int j=0;j<10&&j+presetTop<(int)presetFiles.size();j++){
        // Copy the path before any operation that can rescan the library.
        const auto path=presetFiles[j+presetTop];
        auto name=filename(path);
        if(preset_library::named(path))name.resize(name.size()-std::string(".hd2rpreset.json").size());
        if(path.parent_path()!=presetHome())name+=" (shared)";
        const auto token=presetToken(path);
        std::string binding;
        for(const auto& entry:presetBindings){
            if(std::find(entry.second.begin(),entry.second.end(),token)==entry.second.end())continue;
            binding=keyName(entry.first);
            if(entry.second.size()>1)binding+=" ("+std::to_string(entry.second.size())+")";
            break;
        }
        const auto row=[&](int col,const std::string& label,int state=0){
            return control(grid.row[col],220+50*j,label,state,std::to_string(j+presetTop)+"/"+std::to_string(col));
        };
        if(row(0,name,path==selectedFile))selectPreset(path);
        if(row(1,"Stage")){selectPreset(path);loadNamed(path);return;}
        if(row(2,"Duplicate")){selectPreset(path);copyPreset(false);return;}
        if(row(3,"Remove")){selectPreset(path);confirmDelete=true;return;}
        if(row(4,binding.empty()?"Set key bind":"Set: "+binding)){
            selectPreset(path);beginPresetCapture();return;
        }
        if(row(5,"Remove key bind",binding.empty()?-1:0)){
            if(forgetBinding(token))strcpy(message,"Shortcut removed from this preset.");
            return;
        }
    }
}
static Json discovery;static std::string discoverySummary;
static std::map<std::string,Json> observedContent;
static size_t discoveryOverflow=0;
static bool discoveryDirty=false;
static void discover(){
    auto previousOverflow=discoveryOverflow;discoveryOverflow=0;
    size_t added=0,renamed=0;
    for(auto& c:AllContent(api)){
        // Registered game resources only; mod-defined names and IDs may be private.
        if(c.mod&&*c.mod)continue;
        Json row;row.kind=Json::Object;
        row.At("id_hex")=Json::MakeString([](uint64_t n){char text[24];snprintf(text,sizeof text,"0x%016llX",(unsigned long long)n);return std::string(text);}(c.id));
        row.At("kind")=Json::MakeNumber(c.kind,true);
        auto id=std::to_string(c.kind)+"/"+row.GetString("id_hex");
        auto existing=observedContent.find(id);
        if(existing!=observedContent.end()){
            if(existing->second.GetString("name")!=row.GetString("name")||existing->second.GetString("mod")!=row.GetString("mod")){existing->second=std::move(row);discoveryDirty=true;++renamed;}
        }else if(observedContent.size()<20000){observedContent.emplace(id,std::move(row));discoveryDirty=true;++added;}
        else ++discoveryOverflow;
    }
    size_t missing=0,experimental=0;for(auto& f:fields){
        if(!f.help||!*f.help)missing++;else if(strstr(f.help,"Experimental mapping"))experimental++;
    }
    auto summary=std::to_string(observedContent.size())+" content records; "+std::to_string(missing)+" fields without help; "+std::to_string(experimental)+" experimental rows.";
    if(added||renamed||previousOverflow!=discoveryOverflow||discoverySummary!=summary||discovery.IsNull()){
        discoveryDirty=true;discovery=Json{};discovery.kind=Json::Object;
        auto& records=discovery.At("registered_content");records.kind=Json::Array;
        for(const auto& entry:observedContent)records.items.push_back(entry.second);
        discovery.At("current_scan_overflow")=Json::MakeNumber(discoveryOverflow,true);
        discoverySummary=summary;discovery.At("summary")=Json::MakeString(discoverySummary);
        sessionCapture.record("content_scan","","","new records",added);
        if(renamed)sessionCapture.record("content_scan","","","changed names or source",renamed);
    }
}
#include "log_export.inc"
// New shared preference: old development defaults must not silently opt players in.
static const wchar_t* researchPreference(){return L"diagnosticsEnabledV2";}
static void setResearch(bool on){
    if(research==on)return;
    if(!on){
        hfecapture::researchEnabled=false;shipActionTraceRequested=false;
        resetArmorResearchInterval();
        sessionCapture.record("capture","","","capture paused");
        // Save the last full research report once, not a reduced report over it.
        captureCheckpoint(true);captureReport(true);
        sessionCapture.enable(false);research=false;
        captureStatus="Diagnostics paused. Existing research retained.";
    }else{
        research=true;sessionCapture.enable(true);hfecapture::researchEnabled=true;
        sessionCapture.record("capture","","","detailed research enabled");
        captureCheckpoint(true);captureReport(true);
    }
    if(!WritePrivateProfileStringW(L"screen",researchPreference(),on?L"1":L"0",pref))
        captureStatus="Diagnostics changed for this session; preference could not be saved.";
}
static void reportPanel(const HfDraw*d,const HfInput* in,float x){
    d->text(x,170,"Session logs",26,HF_FACE_TITLE,0,ACCENT);
    d->text(x,225,"Diagnostics are optional. Normal gameplay does not need them.",19,0,0,PAPER);
    d->text(x,275,captureStatus,17,0,0,PAPER);
    d->text(x,345,"Diagnostics / research",19,0,0,PAPER);
    if(button(d,in,x+300,322,90,"Off",!research))setResearch(false);
    if(button(d,in,x+400,322,90,"On",research))setResearch(true);
    d->text(x,405,"Off (default): no automatic research scans or reports. Gameplay unchanged.",17,0,0,PAPER);
    d->text(x,445,"On: collects mappings, values and detailed evidence; may affect performance.",17,0,0,PAPER);
    d->text(x,485,"Saved locally in session logs. No raw logs or uploads.",17,0,0,PAPER);
    if(research){
        auto progress=std::to_string(researchObserved)+" readable / "+std::to_string(researchUnavailable)+" unavailable samples";
        d->text(x,555,progress.c_str(),17,0,0,PAPER);
        auto progress2=std::string("Ship: ")+std::to_string(researchSweeps[0].cursor)+" / "+std::to_string(researchOrder.size())+
            " | Mission: "+std::to_string(researchSweeps[1].cursor)+" / "+std::to_string(researchOrder.size());
        d->text(x,595,progress2.c_str(),17,0,0,PAPER);
        d->text(x,675,researchPass>=2?"Both mapping sweeps complete.":"Automatically testing mappings while in solo play.",17,0,0,PAPER);
        if(!discoverySummary.empty())d->text(x,635,discoverySummary.c_str(),17,0,0,PAPER);
    }
    if(button(d,in,x,714,270,"Export logs to Desktop",false))exportResearchDesktop();
    d->text(x,770,desktopExportStatus.c_str(),17,0,0,PAPER);
}
