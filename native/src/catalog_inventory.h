// Bounded category shards and exact coverage for read-only catalog diagnostics.
#pragma once
#include "json.h"
#include "log_bundle.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace hfecapture {
class CatalogInventory {
    using Json=hfjson::Value;
    struct Category {size_t total=0,configured=0,exported=0;Json rows;std::vector<std::string> members;};
    std::map<std::string,Category> categories;
    std::vector<logbundle::File>* files;
    size_t limit;
    static std::string slug(const std::string& name){
        std::string out;
        for(unsigned char c:name){
            if(out.size()>=48)break;
            out+=c>='A'&&c<='Z'?char(c-'A'+'a'):((c>='a'&&c<='z')||(c>='0'&&c<='9'))?char(c):'-';
        }
        return out.empty()?"uncategorized":out;
    }
    void flush(const std::string& name,Category& cat){
        if(!files||cat.rows.items.empty())return;
        // Use a unique global member number because insertion can change map indices.
        auto member="catalog/categories/"+slug(name)+"-"+std::to_string(files->size())+".json";
        Json part;part.kind=Json::Object;
        part.At("schema")=Json::MakeString("hfe.catalog.category.v2");
        part.At("category")=Json::MakeString(name);
        part.At("part")=Json::MakeNumber(cat.members.size()+1,true);
        part.At("row_count")=Json::MakeNumber(cat.rows.items.size(),true);
        part.At("tuners")=std::move(cat.rows);
        cat.rows=Json{};cat.rows.kind=Json::Array;
        files->push_back({member,hfjson::Write(part)});cat.members.push_back(member);
    }
public:
    explicit CatalogInventory(std::vector<logbundle::File>* output=nullptr,size_t chunk=4000):files(output),limit(chunk?chunk:1){}
    void add(const std::string& category,bool configured,Json row={}){
        auto& cat=categories[category];++cat.total;if(configured)++cat.configured;
        if(files){cat.rows.kind=Json::Array;cat.rows.items.push_back(std::move(row));++cat.exported;
            if(cat.rows.items.size()>=limit)flush(category,cat);}
    }
    // Drain partial categories one at a time before publishing the index.
    bool flushOne(){
        for(auto& entry:categories)if(!entry.second.rows.items.empty()){
            flush(entry.first,entry.second);
            return true;
        }
        return false;
    }
    Json finish(){
        Json result;result.kind=Json::Object;
        result.At("schema")=Json::MakeString("hfe.catalog.inventory.v2");
        result.At("export_mode")=Json::MakeString(files?"automatic_category_shards":"automatic_summary");
        auto& list=result.At("categories");list.kind=Json::Array;
        size_t total=0,configured=0,exported=0;
        for(auto& entry:categories){
            auto& c=entry.second;flush(entry.first,c);
            total+=c.total;configured+=c.configured;exported+=c.exported;
            Json row;row.kind=Json::Object;
            row.At("category")=Json::MakeString(entry.first);
            row.At("total_rows")=Json::MakeNumber(c.total,true);
            row.At("exported_rows")=Json::MakeNumber(c.exported,true);
            row.At("omitted_rows")=Json::MakeNumber(c.total-c.exported,true);
            row.At("configured_base_known_rows")=Json::MakeNumber(c.configured,true);
            row.At("configured_base_unknown_rows")=Json::MakeNumber(c.total-c.configured,true);
            auto& members=row.At("archive_members");members.kind=Json::Array;
            for(const auto& member:c.members)members.items.push_back(Json::MakeString(member));
            list.items.push_back(std::move(row));
        }
        result.At("total_rows")=Json::MakeNumber(total,true);
        result.At("exported_rows")=Json::MakeNumber(exported,true);
        result.At("omitted_rows")=Json::MakeNumber(total-exported,true);
        result.At("omission_reason")=Json::MakeString(files?"none":"summary_only_research_disabled_or_pending");
        result.At("configured_base_known_rows")=Json::MakeNumber(configured,true);
        result.At("configured_base_unknown_rows")=Json::MakeNumber(total-configured,true);
        return result;
    }
};
}
