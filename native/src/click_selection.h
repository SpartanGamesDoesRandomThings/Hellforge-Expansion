#pragma once
#include <string>

// Adjustment controls are momentary; actual selections keep their existing state.
inline bool momentaryControl(const std::string& kind,const std::string& label){
    if(kind=="step button"||kind=="reset button")return true;
    if(kind!="button"&&kind!="utility")return false;
    return label=="<"||label==">"||label=="<<"||label==">>"||
        label=="-"||label=="+"||label=="--"||label=="++"||
        label=="More"||label=="Less"||label=="Previous"||label=="Next"||
        label=="More items"||label=="Previous items"||label=="Reset"||
        label=="Cycle"||label=="Preview"||label.rfind("Interface scale   ",0)==0;
}

// Click focus is transient UI state, independent of route, values and scroll tracking.
struct ClickSelection {
    std::string selected;
    std::string momentary;
    void begin(bool pointerPressed,bool closing=false,bool pointerDown=false){
        if(pointerPressed||closing)selected.clear();
        if(pointerPressed||closing||!pointerDown)momentary.clear();
    }
    void choose(const std::string& key,bool scrollLinked=false,bool pressOnly=false){
        selected=(scrollLinked||pressOnly)?std::string():key;
        momentary=pressOnly?key:std::string();
    }
    bool highlighted(const std::string& key)const{
        return !selected.empty()&&selected==key;
    }
    bool pressed(const std::string& key,bool hovered)const{
        return hovered&&!momentary.empty()&&momentary==key;
    }
};
