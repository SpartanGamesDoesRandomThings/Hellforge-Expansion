#include "json.h"
#include <algorithm>
#include <fstream>
#include <iterator>
namespace hfjson {
std::wstring Wide(const std::string& text){return {text.begin(),text.end()};}
bool ReadFile(const std::wstring& path,std::string* text,std::string* why){
    std::string name(path.begin(),path.end());
    std::replace(name.begin(),name.end(),'\\','/');
    std::ifstream file(name,std::ios::binary);
    if(!file){if(why)*why="unreadable";return false;}
    text->assign(std::istreambuf_iterator<char>(file),{});
    return true;
}
}
