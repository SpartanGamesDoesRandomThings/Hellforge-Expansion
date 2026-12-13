template<class Group> static int lastListStart(int count,Group group){
    int start=count;float used=0;
    while(start>0){
        auto name=group(start-1);
        float cost=44+(name.empty()?0:22);
        if(start<count && !name.empty() && group(start)==name)cost-=22;
        if(used+cost>528)break;
        used+=cost;--start;
    }
    return start;
}
template<class Group> static bool layoutRow(int index,int first,Group group,float& cursor,bool& heading,float& rowY){
    auto name=group(index);
    heading=!name.empty()&&(index==first||group(index-1)!=name);
    rowY=cursor+(heading?22:0);
    if(rowY+40>818)return false;
    cursor=rowY+44;return true;
}


// Allocate the right-hand controls before drawing any row content. In particular,
 // an optional action must not steal the value cell when it becomes enabled.
struct TunerLayout {
    float labelWidth,valueEnd,stepPitch,stepButtonWidth,actionWidth,resetX,resetWidth;
};
static TunerLayout tunerLayout(float x,float width,bool numeric,float requestedAction,bool reserveValue=false){
    const float resetSlot=std::min(64.f,width*.25f);
    const float available=width-resetSlot;
    const float stepPitch=numeric?std::min(std::clamp(width*.055f,30.f,39.f),available*.60f/4):0.f;
    const float actionSlot=std::min(requestedAction,(available-4*stepPitch)*.35f);
    const float content=available-4*stepPitch-actionSlot;
    const float labelWidth=numeric&&!reserveValue?std::min(width*.48f,content):
        std::min(width*.48f,content-std::min(112.f,content*.5f));
    auto buttonWidth=[](float slot){return slot-std::min(2.f,slot*.15f);};
    return {labelWidth,x+content,stepPitch,buttonWidth(stepPitch),buttonWidth(actionSlot),
        x+available,buttonWidth(resetSlot)};
}
struct TunerCell {float x,w;};
static TunerCell capTunerCell(float x,float w,float styledX,float styledWidth,float minimum){
    const float width=std::max(1.f,w);
    const float minWidth=std::clamp(minimum,1.f,width);
    const float left=std::clamp(styledX,x,x+width-minWidth);
    return {left,std::clamp(styledWidth,minWidth,std::max(minWidth,x+width-left))};
}
