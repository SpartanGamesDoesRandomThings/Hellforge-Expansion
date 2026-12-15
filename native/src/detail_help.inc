static void helpText(const HfDraw* d,float x,float y,float width,const char* text){
    std::string rest=text;
    for(int line=0;line<3 && !rest.empty();line++){
        size_t n=rest.size();
        while(n>0 && d->text_width(rest.substr(0,n).c_str(),17,0)>width){
            size_t space=rest.rfind(' ',n-1);if(space==std::string::npos)break;n=space;
        }
        if(!n)break;
        d->text(x,y+line*23,rest.substr(0,n).c_str(),17,0,0,PAPER);
        rest.erase(0,n);while(!rest.empty() && rest.front()==' ')rest.erase(0,1);
    }
}
