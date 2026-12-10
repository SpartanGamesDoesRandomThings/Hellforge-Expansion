// Adapted from the stock editor's mod-added object mapping (app.cpp).
using catalog::Row;using catalog::Object;
static std::vector<HfContent> AllContent(const HfApi* api)
{
    std::vector<HfContent> all;
    if(api->size<offsetof(HfApi,content)+sizeof(api->content)||!api->content)return all;
    std::set<std::pair<uint32_t,uint64_t>> seen;
    for (uint32_t i = 0; i < 65536; i++)
    {
        HfContent c{};
        c.size = sizeof c;
        if (!api->content(owner, i, &c)) break;
        if(seen.emplace(c.kind,c.id).second)all.push_back(c);
    }
    return all;
}

/* The entities standing for the page's (remap.entity); returns the designation of the first that has one ("" none). */
static std::string RemapEntities(const HfContent& s, const std::vector<HfContent>& all, catalog::Remap& remap)
{
    std::string designation;
    for (const HfEditorEntity* e = s.editor_entities; e != nullptr && e->entity != 0; e++)
    {
        remap.entity[e->like] = e->entity;
        for (const HfContent& c : all)
            if (c.kind == HF_KIND_ENTITY && c.id == e->entity && c.designation != nullptr && designation.empty()) designation = c.designation;
    }
    return designation;
}

/* A u32 of a record (a settings row, an entity's component) read through get_live; false when it cannot be read. */
static bool ReadU32(const char* component, uint64_t target, uint16_t offset, uint64_t* out)
{
    if (!(api->get_live != nullptr)) return false;
    HfField field{component, 25480438, offset, 4, HF_TYPE_U32, 0};
    HfLiveValue value;
    if (!api->get_live(owner, target, &field, &value)) return false;
    *out = (uint64_t)value.now.number;
    return true;
}

/* Whether a projectile type or damage id is one a mod added (of that kind). */
static bool ModAdded(const std::vector<HfContent>& all, uint32_t kind, uint64_t id)
{
    for (const HfContent& c : all) if (c.kind == kind && c.id == id) return true;
    return false;
}

/* the explosions of round b, a mod's, against those of round a, and the damage of each */
static void RemapBlasts(catalog::Remap& remap, const std::vector<HfContent>& all, uint64_t a, uint64_t b)
{
    for (uint16_t end : {(uint16_t)144, (uint16_t)156}) /* the explosion of a hit, of the end of its flight */
    {
        uint64_t ea, eb, da, db;
        if (!ReadU32("ProjectileSettings", a, end, &ea) || !ReadU32("ProjectileSettings", b, end, &eb) || ea == eb || !ModAdded(all, HF_KIND_EXPLOSION, eb)) continue;
        remap.explosion[ea] = eb;
        if (ReadU32("ExplosionSettings", ea, 4, &da) && ReadU32("ExplosionSettings", eb, 4, &db) && da != db && ModAdded(all, HF_KIND_DAMAGE, db))
            remap.damage[da] = db;
    }
}

/* what each entity standing in fires, against what the page's entity fires, and the damage of each (read from the
 * game): only a projectile or damage a mod added, never a vanilla one another weapon uses too */
static void RemapFired(catalog::Remap& remap, const std::vector<HfContent>& all)
{
    for (auto& [likeEntity, copyEntity] : remap.entity)
    {
        uint64_t a, b;
        if (ReadU32("ProjectileWeaponComponentData", likeEntity, 0, &a) && ReadU32("ProjectileWeaponComponentData", copyEntity, 0, &b) && a != b &&
            ModAdded(all, HF_KIND_PROJECTILE, b))
            remap.projectile[a] = b;
        uint64_t da, db; /* a spray's damage is in the weapon's own record (SprayWeaponComponentData +0xC8) */
        if (ReadU32("SprayWeaponComponentData", likeEntity, 0xC8, &da) && ReadU32("SprayWeaponComponentData", copyEntity, 0xC8, &db) && da != db &&
            ModAdded(all, HF_KIND_DAMAGE, db))
            remap.damage[da] = db;
    }
    for (auto& [a, b] : remap.projectile)
    {
        uint64_t da, db;
        if (ReadU32("ProjectileSettings", a, 0x3C, &da) && ReadU32("ProjectileSettings", b, 0x3C, &db) && da != db && ModAdded(all, HF_KIND_DAMAGE, db))
            remap.damage[da] = db;
        RemapBlasts(remap, all, a, b);
    }
}

/* Whether the copy entity has a record of its own of the component, not the page's entity's shared with it: a field
 * of a shared record is left off the copy's page, so an edit there never reaches the base. */
static bool OwnsRecord(const std::string& component, uint64_t like, uint64_t copy)
{
    if (api->component_record == nullptr) return false;
    /* asked once per record: a page has many fields of each (a weapon's 15 of WeaponData) */
    static std::map<std::string, bool> known;
    std::string key = component + '\t' + std::to_string(like) + '\t' + std::to_string(copy);
    if (auto found = known.find(key); found != known.end()) return found->second;
    uint32_t stride;
    uintptr_t own = api->component_record(component.c_str(), copy, &stride);
    return known[key] = own != 0 && own != api->component_record(component.c_str(), like, &stride);
}

/* A field of the copy's page: an entity's field only where the copy owns the record and get_live reads it (a Pelican's
 * turret has no hellpod payload, say); a settings row's always (remap points it at the mod's own). */
static bool OwnField(const Row& r, uint64_t ref)
{
    if (r.component.find("ComponentData") == std::string::npos) return true;
    if (!OwnsRecord(r.component, r.ref, ref)) return false;
    if (!(api->get_live != nullptr)) return true;
    HfField field = HfField{r.component.c_str(),25480438,(uint16_t)r.offset,(uint16_t)(r.type==HF_TYPE_U8?1:r.type==HF_TYPE_U16?2:r.type==HF_TYPE_U64?8:4),r.type,0};
    HfLiveValue value;
    return api->get_live(owner, ref, &field, &value) != 0;
}

/* A content of the stratagem's own mod. */
static bool SameMod(const HfContent& c, const HfContent& s) { return c.mod != nullptr && s.mod != nullptr && !strcmp(c.mod, s.mod); }

/* How many projectiles and damage records the stratagem's mod copied from each base. */
static void CountCopies(const HfContent& s, const std::vector<HfContent>& all, std::map<uint64_t, int>& projectiles, std::map<uint64_t, int>& damages)
{
    for (const HfContent& c : all)
    {
        if (!SameMod(c, s)) continue;
        if (c.kind == HF_KIND_PROJECTILE) projectiles[c.base]++;
        if (c.kind == HF_KIND_DAMAGE) damages[c.base]++;
    }
}

/* else the projectiles and damage its mod copied from the page's, one copy of each base */
static void RemapCopied(const HfContent& s, const std::vector<HfContent>& all, catalog::Remap& remap)
{
    std::map<uint64_t, int> projectiles, damages;
    CountCopies(s, all, projectiles, damages);
    for (const HfContent& c : all)
    {
        if (!SameMod(c, s)) continue;
        if (c.kind == HF_KIND_PROJECTILE && projectiles[c.base] == 1) remap.projectile.emplace(c.base, c.id);
        if (c.kind == HF_KIND_DAMAGE && damages[c.base] == 1) remap.damage.emplace(c.base, c.id);
    }
}

/* The page's name: the mod's title (else the page's), after the designation where the title lacks it. */
static std::string PageName(const HfContent& s, const Object* like, const std::string& designation)
{
    std::string title = s.title != nullptr && *s.title ? s.title : like->name;
    return designation.empty() || title.rfind(designation, 0) == 0 ? title : designation + " " + title;
}

/* its loadout section: the one its mod gave it, else its page's */
static std::string StratagemNav(const HfContent& s, const Object* like)
{
    return s.category == HF_CATEGORY_OFFENSIVE ? "offensive" : s.category == HF_CATEGORY_DEFENSIVE ? "defensive"
        : s.category == HF_CATEGORY_MISSION ? "mission" : s.category == HF_CATEGORY_SUPPLY && like->tone != "support" ? "support" : "";
}

static bool AddStratagemPage(const HfContent& s, const std::vector<HfContent>& all)
{
    
    const Object* like = nativeCatalog.StratagemObject(s.editor_like);
    if(!like && s.base)like=nativeCatalog.StratagemObject(s.base);
    if (like == nullptr) { api->log(owner, "editor: %s has no page (stratagem type %llu has none)", s.name, (unsigned long long)s.editor_like); return false; }
    /* its own settings row, the entities standing for the page's, and the projectiles and damage its mod copied from
     * the page's (one copy of each: two of the same base would be a guess) */
    catalog::Remap remap;
    remap.stratagem[s.editor_like?s.editor_like:s.base] = s.id;
    if(s.base)remap.stratagem.emplace(s.base,s.id);
    std::string designation = RemapEntities(s, all, remap);
    RemapFired(remap, all);
    RemapCopied(s, all, remap);
    std::string name = PageName(s, like, designation);
    std::string nav = StratagemNav(s, like);
    Object* o = nativeCatalog.AddCopy(*like, {std::string("mod/") + s.name, name, std::string("mod:") + s.name, s.name, nav}, remap, OwnField);
    if (o == nullptr) { api->log(owner, "editor: %s: none of its page's fields are its own", s.name); return false; }
    o->registeredCallIn = true;
    if(support_equipment::isCallIn(*like) && o->category==like->category)
        o->group=support_equipment::group(*like);
    o->detail = s.mod?std::string("Added by ") + s.mod:"Registered mod content";

    api->log(owner, "editor: %s gets a page (%s's, %d field(s) of its own)", name.c_str(), like->name.c_str(), (int)o->rows.size());
    return true;
}

static std::string OwnName(const HfContent& c)
{
    std::string name = c.name != nullptr ? c.name : "";
    size_t at = name.rfind(':');
    return at == std::string::npos ? name : name.substr(at + 1);
}

/* A content of that kind and id, or nullptr. */
static const HfContent* ContentOf(const std::vector<HfContent>& all, uint32_t kind, uint64_t id)
{
    for (const HfContent& c : all) if (c.kind == kind && c.id == id) return &c;
    return nullptr;
}

/* Its own explosion, beam or arc on the page, and the damage it deals: their base's rows, wherever a vanilla page has them,
 * pointed at them. A Liberator copy's page has no explosion to remap, so these are added, not copied with the page. */
struct OwnSpot { const char* category; const char* title; const char* role; const char* component; uint16_t damageAt; };
static void AddOwnRows(Object* o, const catalog::CopyNames& names, const HfContent& mine, const std::vector<HfContent>& all, const OwnSpot& s)
{
    std::string label = std::string(s.title) + ": " + OwnName(mine);
    nativeCatalog.AddOwnPart(o, names, {s.category, label, s.role, s.component, mine.base, mine.id});
    uint64_t own, base;
    if (!ReadU32(s.component, mine.id, s.damageAt, &own) || !ReadU32(s.component, mine.base, s.damageAt, &base) || own == base) return;
    if (const HfContent* d = ContentOf(all, HF_KIND_DAMAGE, own))
        nativeCatalog.AddOwnPart(o, names, {s.category, label + " damage", std::string(s.role) + ".damage", "DamageInfo", base, d->id});
}

static void AddFiredRows(Object* o, const catalog::CopyNames& names, const HfContent& w, const std::vector<HfContent>& all)
{
    uint64_t round;
    if (ReadU32("ProjectileWeaponComponentData", w.entity, 0, &round) && ModAdded(all, HF_KIND_PROJECTILE, round))
    {
        uint64_t impact = 0, expiry = 0;
        ReadU32("ProjectileSettings", round, 144, &impact);
        ReadU32("ProjectileSettings", round, 156, &expiry);
        const HfContent* hit = ContentOf(all, HF_KIND_EXPLOSION, impact);
        const HfContent* end = ContentOf(all, HF_KIND_EXPLOSION, expiry);
        if (hit != nullptr) AddOwnRows(o, names, *hit, all, {"Own explosion", impact == expiry ? "Hit and end of flight" : "Hit", "explosion.impact", "ExplosionSettings", 4});
        if (end != nullptr && impact != expiry) AddOwnRows(o, names, *end, all, {"Own explosion", "End of flight", "explosion.expiry", "ExplosionSettings", 4});
    }
    if (w.size < offsetof(HfContent, arc) + sizeof w.arc) return;
    if (const HfContent* b = ContentOf(all, HF_KIND_WEAPON_BEAM, w.beam)) AddOwnRows(o, names, *b, all, {"Own beam", "Beam", "beam", "BeamSettings", 12});
    if (const HfContent* a = ContentOf(all, HF_KIND_ARC, w.arc)) AddOwnRows(o, names, *a, all, {"Own arc", "Arc", "arc", "ArcSettings", 36});
}

/* A mod's arsenal weapon's page: a copy of its base weapon's page in the same section, pointed at the weapon's own
 * entity and at the projectile and damage it fires where a mod added them. Only the records it owns: HfWeapon.own_all
 * gives it all of them, else own_components and its own projectile's ProjectileWeapon record. False (logged why) when
 * it gets none. */
static bool AddWeaponPage(const HfContent& w, const std::vector<HfContent>& all)
{
    
    if (w.size < offsetof(HfContent, base_entity) + sizeof w.base_entity || w.entity == 0 || w.base_entity == 0) return false;
    const Object* like = nativeCatalog.EntityObject(w.base_entity);
    if (like == nullptr)
    {
        api->log(owner, "editor: %s has no page (its base, entity %016llx, has none)", w.name, (unsigned long long)w.base_entity);
        return false;
    }
    /* what it fires is its own ProjectileWeapon record's (it owns one with a projectile of its own): never a guess from
     * what else its mod copied */
    catalog::Remap remap;
    remap.entity[w.base_entity] = w.entity;
    RemapFired(remap, all);
    std::string name = PageName(w, like, w.designation != nullptr ? w.designation : "");
    catalog::CopyNames names{std::string("mod/") + w.name, name, std::string("mod:") + w.name, w.name, ""};
    Object* o = nativeCatalog.AddCopy(*like, names, remap, OwnField);
    uint64_t round=0;
    if(ReadU32("ProjectileWeaponComponentData",w.entity,0,&round) && round &&
       !ModAdded(all,HF_KIND_PROJECTILE,round)){
        if(o){
            nativeCatalog.AddOwnPart(o,names,{"Shared projectile","Flight and impact","shared.projectile","ProjectileSettings",round,round});
        }else{
            // A registered weapon may have no private records. Only project the
            // actual projectile read from its own entity through the SDK.
            for(const auto* record:nativeCatalog.Of("projectiles")){
                if(record->rows.empty() || record->rows.front()->ref!=round)continue;
                catalog::Remap shared;shared.projectile.emplace(round,round);
                names.nav=like->category;
                o=nativeCatalog.AddCopy(*record,names,shared);
                if(o){o->subtitle=like->subtitle;o->icon=like->icon;o->sprite=like->name;}
                break;
            }
        }
        if(o)for(auto* row:o->rows)
            if(row->component=="ProjectileSettings" && row->ref==round)row->shared=true;
    }
    if(!o){
        api->log(owner,"Expansion could not map a private field or a shared projectile for %s",w.name);
        return false;
    }
    o->detail = w.mod?std::string("Added by ") + w.mod:"Registered mod content";
    AddFiredRows(o, names, w, all);
    api->log(owner, "editor: %s gets a page (%s's, %d field(s) of its own)", name.c_str(), like->name.c_str(), (int)o->rows.size());
    return true;
}

