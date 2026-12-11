static bool repeatBackspace(const HfInput* in,const void* target){
    static const void* heldTarget=nullptr;static ULONGLONG next=0;
    bool pressed=false;for(unsigned i=0;i<std::min(in->key_count,16u);++i)if(in->keys[i]==VK_BACK)pressed=true;
    bool held=(GetAsyncKeyState(VK_BACK)&0x8000)!=0;auto now=GetTickCount64();
    if(pressed&&(!held||heldTarget!=target||!next)){heldTarget=target;next=held?now+350:0;return true;}
    if(!held){if(heldTarget==target){heldTarget=nullptr;next=0;}return false;}
    if(heldTarget!=target || !next){heldTarget=target;next=now+350;return true;}
    if(now>=next){next=now+45;return true;}return false;
}
static void textKeys(const HfInput* in,std::string& s,size_t max,bool& active){
    if(!active)return;
    if(in->x>-9999&&repeatBackspace(in,&s)&&!s.empty())s.pop_back();
    for(unsigned i=0;i<std::min(in->key_count,16u);i++){auto k=in->keys[i];
        if(k==VK_RETURN){active=false;break;}if(k==VK_BACK)continue;
        char c=0;if(k>='A'&&k<='Z')c=GetKeyState(VK_SHIFT)<0?(char)k:(char)tolower(k);
        else if(k>='0'&&k<='9')c=(char)k;else if(k==VK_SPACE)c=' ';else if(k==VK_OEM_MINUS)c=GetKeyState(VK_SHIFT)<0?'_':'-';
        if(k==VK_OEM_PERIOD)c='.';else if(k==VK_OEM_2)c='/';else if(k==VK_OEM_5)c='|';
        if(c&&s.size()<max)s+=c;
    }
}
