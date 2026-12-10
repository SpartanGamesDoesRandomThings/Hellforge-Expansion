#include "state.h"
#include <mutex>
#include <atomic>
static std::mutex guard;
static hfjson::Value group;
static std::atomic<bool> dirty{true};
bool tuning_changed(){return dirty.load();}
bool read_tuning(const char* target,const char* key,double* value){
    std::lock_guard<std::mutex> lock(guard);
    auto entry=group.Find(target);
    auto v=entry?entry->Find(key,hfjson::Value::Number):nullptr;
    if(v)*value=v->AsNumber();
    return v!=nullptr;
}
void change_tuning(const char* target,const char* key,double value,bool reset){
    std::lock_guard<std::mutex> lock(guard);
    if(reset)group.At(target).Erase(key);
    else group.At(target).At(key)=hfjson::Value::MakeNumber(value,false);
    dirty=true;
}
bool take_tuning(hfjson::Value& dest){
    std::lock_guard<std::mutex> lock(guard);
    if(!dirty)return false;
    dest=group; dirty=false;return true;
}
