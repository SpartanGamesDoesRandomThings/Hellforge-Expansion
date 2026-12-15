using Row=catalog::Row;
static bool Valid(const Row* r,double n,double* out,std::string*){if(!isfinite(n)||(r->Whole()&&n!=trunc(n))||(r->hasMin&&n<r->min)||(r->hasMax&&n>r->max))return false;*out=n;return true;}
constexpr double RETICLE_OFF = 3, RETICLE_ON = 4;

/* HD2R's reticle flag over the style number: off is 3 (damage indicator only), on the weapon's own style, or the
 * assault rifle's (4) where the game's own is off */
static bool PresetReticle(const Row* row, const hfjson::Value& v, double* out, std::string* why)
{
    double own=row->base;
    return Valid(row, !v.boolean ? RETICLE_OFF : own != RETICLE_OFF && row->OptionOf(own) ? own : RETICLE_ON, out, why);
}

/* a pod slot's pickup ({ref: pickup, id} or "empty") or a name (a mounted weapon's id, a charge weapon whose
 * overcharge explosion it takes): the option it names */
static bool PresetNamed(const Row::Hd2rAs& as, const hfjson::Value& v, double* out, std::string* why)
{
    std::string id = v.kind == hfjson::Value::String ? v.Str() :
        as.kind == "pickup" && v.kind == hfjson::Value::Object && v.GetString("ref") == "pickup" ? v.GetString("id") : "";
    auto found = as.names.find(id);
    if (found == as.names.end()) { *why = id.empty() ? "not a value of this kind" : "'" + id + "' is not one HellForge offers here"; return false; }
    *out = found->second;
    return true;
}

/* A flag (1 or 0), a number, or one of the key's value names as its number, or false with *why. */
static bool NamedValue(const Row::Hd2rAs& as, const hfjson::Value& x, double* n, std::string* why)
{
    if (x.kind == hfjson::Value::Bool) { *n = x.boolean ? 1 : 0; return true; }
    if (x.kind == hfjson::Value::Number) { *n = x.AsNumber(); return true; }
    if (x.kind == hfjson::Value::String)
    {
        auto found = as.names.find(x.Str());
        if (found != as.names.end()) { *n = found->second; return true; }
        *why = "'" + x.Str() + "' is not a value HellForge knows here"; return false;
    }
    *why = "not a value of this kind"; return false;
}

/* A flag, a named value or a slot list's entry as the row's number, or false with *why. */
static bool PresetStructured(const Row* row, const Row::Hd2rAs& as, const hfjson::Value& v, double* out, std::string* why)
{
    if (as.kind == "reticle" && v.kind == hfjson::Value::Bool) return PresetReticle(row, v, out, why);
    if (as.kind == "pickup" || as.kind == "named") return PresetNamed(as, v, out, why);
    double n = 0;
    if (as.kind == "slots")
    {
        if (v.kind != hfjson::Value::Array) { *why = "not a list"; return false; }
        if (as.slot < (int)v.items.size() && !NamedValue(as, v.items[as.slot], &n, why)) return false; /* past the list: an empty slot */
    }
    else if (!NamedValue(as, v, &n, why)) return false;
    return Valid(row, n, out, why);
}

/* A preset's {ref: expect, ...} object. */
static bool IsRef(const hfjson::Value& v, const char* expect) { return v.kind == hfjson::Value::Object && v.GetString("ref") == expect; }

static bool PresetPassive(const Row* row, const hfjson::Value& v, double* out, std::string* why)
{
    if (v.kind == hfjson::Value::String && (v.Str() == "kit" || v.Str() == "none")) { *out = -1; return true; }
    if (v.kind == hfjson::Value::Number && row->OptionOf(v.AsNumber())) { *out = v.AsNumber(); return true; }
    *why = "not a passive HellForge can give"; return false;
}

static bool PresetStatus(const hfjson::Value& v, double* out, std::string* why)
{
    if (v.kind != hfjson::Value::String) { *why = "not a status id"; return false; }
    if (v.Str() == "none") { *out = 0; return true; }
    auto s = nativeCatalog.hd2rStatuses.find(v.Str());
    if (s == nativeCatalog.hd2rStatuses.end() || !nativeCatalog.Reference("status", s->second)) { *why = "status " + v.Str() + " is not one a damage type can apply"; return false; }
    *out = s->second; return true;
}

static bool PresetExplosion(const Row* row, const hfjson::Value& v, double* out, std::string* why)
{
    if (IsRef(v, "none")) { *out = 0; return true; }
    auto e = IsRef(v, "explosion") ? nativeCatalog.hd2rExplosions.find(v.GetString("id")) : nativeCatalog.hd2rExplosions.end();
    if (e == nativeCatalog.hd2rExplosions.end()) { *why = "not a catalogued explosion"; return false; }
    if (std::find(row->exclude.begin(), row->exclude.end(), e->second) != row->exclude.end()) { *why = "an explosion this slot does not offer"; return false; }
    *out = e->second; return true;
}

static bool PresetProjectile(const hfjson::Value& v, double* out, std::string* why)
{
    auto o = IsRef(v, "output") ? nativeCatalog.hd2rOutputs.find(v.GetString("id")) : nativeCatalog.hd2rOutputs.end();
    if (o == nativeCatalog.hd2rOutputs.end()) { *why = "not a projectile donor HellForge knows"; return false; }
    *out = o->second; return true;
}

/* A preset's stored value as the row's number (Local Stats's and the picker's), or false with *why. */
static bool PresetValue(const Row* row, const std::string& key, const hfjson::Value& v, double* out, std::string* why)
{
    if (auto as = row->hd2rAs.find(key); as != row->hd2rAs.end()) return PresetStructured(row, as->second, v, out, why);
    const std::string& kind = row->hd2rKind;
    if (kind == "passive") return PresetPassive(row, v, out, why);
    if (kind == "status") return PresetStatus(v, out, why);
    if (kind == "explosion") return PresetExplosion(row, v, out, why);
    if (kind == "projectile") return PresetProjectile(v, out, why);
    if (kind == "uses" && v.kind == hfjson::Value::String && v.Str() == "unlimited")
    {
        if (!row->unlimited) { *why = "unlimited uses are not offered here"; return false; }
        *out = mission_uses::supported(*row) ? 0 : mission_uses::unlimited; return true;
    }
    if (v.kind != hfjson::Value::Number) { *why = "not a number"; return false; }
    if(mission_uses::supported(*row) && mission_uses::display(v.AsNumber())==0){*out=0;return true;}
    return Valid(row, v.AsNumber(), out, why);
}

static hfjson::Value ValueName(const Row::Hd2rAs& as, double n)
{
    for (auto& [k, v] : as.names) if (v == n) return hfjson::Value::MakeString(k);
    return hfjson::Value::MakeNumber(n, n == floor(n));
}

/* A pod slot's pickup ({ref: pickup, id}, or "empty") or a name, for the value; null when it names none. */
static hfjson::Value EncodeNamed(const Row::Hd2rAs& as, double value)
{
    for (auto& [k, v] : as.names)
    {
        if (v != value) continue;
        if (as.kind == "named" || k == "empty") return hfjson::Value::MakeString(k);
        hfjson::Value pickup;
        pickup.kind = hfjson::Value::Object;
        pickup.members.emplace_back("ref", hfjson::Value::MakeString("pickup"));
        pickup.members.emplace_back("id", hfjson::Value::MakeString(k));
        return pickup;
    }
    return hfjson::Value();
}

/* A slot list: every slot's value, in order. */
static hfjson::Value EncodeSlots(const std::string& key, const Row::Hd2rAs& as, const std::map<const Row*, double>& values)
{
    hfjson::Value list;
    list.kind = hfjson::Value::Array;
    std::vector<std::pair<int, double>> slots;
    for (auto& [row, v] : values) slots.push_back({row->hd2rAs.at(key).slot, v});
    std::sort(slots.begin(), slots.end());
    bool rates = as.names.empty(); /* fire rates: all three, 0 an empty slot */
    if (!rates) while (!slots.empty() && slots.back().second == 0) slots.pop_back();
    for (auto& [slot, v] : slots) if (rates || v != 0) list.items.push_back(rates ? hfjson::Value::MakeNumber(v, false) : ValueName(as, v));
    return list;
}

/* A structured key's value as a preset stores it, from its rows' values (a slot list: every slot's, in order). */
static hfjson::Value PresetEncodeStructured(const std::string& key, const Row::Hd2rAs& as, const std::map<const Row*, double>& values)
{
    hfjson::Value list;
    if (values.empty()) return list;
    if (as.kind == "bool") return hfjson::Value::MakeBool(values.begin()->second != 0);
    if (as.kind == "reticle") return hfjson::Value::MakeBool(values.begin()->second != RETICLE_OFF);
    if (as.kind == "enum") return hfjson::Value::MakeNumber(values.begin()->second, true);
    if (as.kind == "pickup" || as.kind == "named") return EncodeNamed(as, values.begin()->second);
    if (as.kind != "slots") return list; /* "ap": the traits carry its bytes */
    return EncodeSlots(key, as, values);
}

/* A preset's {ref, id} object ({ref} alone without an id). */
static hfjson::Value RefObject(const char* ref, const std::string* id)
{
    hfjson::Value out;
    out.kind = hfjson::Value::Object;
    out.members.emplace_back("ref", hfjson::Value::MakeString(ref));
    if (id) out.members.emplace_back("id", hfjson::Value::MakeString(*id));
    return out;
}

static hfjson::Value EncodeStatus(double v)
{
    if (v == 0) return hfjson::Value::MakeString("none");
    auto s = nativeCatalog.statusOf.find(v);
    return s != nativeCatalog.statusOf.end() ? hfjson::Value::MakeString(s->second) : hfjson::Value();
}

static hfjson::Value EncodeExplosion(double v)
{
    if (v == 0) return RefObject("none", nullptr);
    auto e = nativeCatalog.explosionOf.find(v);
    return e != nativeCatalog.explosionOf.end() ? RefObject("explosion", &e->second) : hfjson::Value();
}

static hfjson::Value EncodeProjectile(double v)
{
    auto o = nativeCatalog.outputOf.find(v);
    return o != nativeCatalog.outputOf.end() ? RefObject("output", &o->second) : hfjson::Value();
}

/* A row's value as a preset stores it, or a null value when it has none HD2R Editor would read. */
static hfjson::Value PresetEncode(const Row* row, double v)
{
    const std::string& kind = row->hd2rKind;
    if (kind == "passive") { if (v < 0) return hfjson::Value::MakeString("kit"); return hfjson::Value::MakeNumber(v, true); }
    if (kind == "status") return EncodeStatus(v);
    if (kind == "explosion") return EncodeExplosion(v);
    if (kind == "projectile") return EncodeProjectile(v);
    if ((row->unlimited && v == mission_uses::unlimited) || (mission_uses::supported(*row) && v==0)) return hfjson::Value::MakeString("unlimited");
    return hfjson::Value::MakeNumber(v, row->Whole());
}

