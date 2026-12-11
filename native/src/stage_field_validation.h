#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

// Pure validation shared by preset preview and actual staging. No edits or writes.
namespace stage_field {
template<class Field, class Choice>
bool valid(const std::vector<Field>& fields, const std::vector<Choice>& options,
           int index, double value, unsigned floatType) {
    if(index < 0 || static_cast<std::size_t>(index) >= fields.size()) return false;
    const auto& f = fields[static_cast<std::size_t>(index)];
    if(!std::isfinite(value) || value < f.low || value > f.high ||
       (f.type != floatType && value != std::trunc(value))) return false;
    if(f.count == 0) return true;
    if(f.count < 0 || f.options < 0) return false;
    const auto start = static_cast<std::size_t>(f.options);
    const auto count = static_cast<std::size_t>(f.count);
    if(start > options.size() || count > options.size() - start) return false;
    return std::any_of(options.begin() + start, options.begin() + start + count,
                       [value](const Choice& c){ return c.value == value; });
}
}
