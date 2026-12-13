#pragma once

namespace settings_navigation {
inline constexpr int Update=4;
inline constexpr int WeaponProfile=14;
inline constexpr int ModLibrary=15;
struct Destination { int id; const char* title; };
inline constexpr Destination destinations[]={
    {11,"HF Expansion"},{2,"Controls"},{13,"Interface"},{10,"Sounds"},
    {ModLibrary,"Mod library"},{Update,"Update"},{5,"Credits"},{6,"Session logs"}
};
constexpr bool isSettingsPage(int id){
    for(const auto& destination:destinations)if(destination.id==id)return true;
    return false;
}
enum class LibraryPanel { Inventory, Conflicts };
constexpr LibraryPanel panelOnEnter(int from,int to,LibraryPanel current){
    return to==ModLibrary && from!=ModLibrary ? LibraryPanel::Inventory : current;
}
static_assert(!isSettingsPage(WeaponProfile),"Weapon profile must not intercept Settings");
}
