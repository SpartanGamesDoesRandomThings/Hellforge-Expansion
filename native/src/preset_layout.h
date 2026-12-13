#pragma once
#include <algorithm>
#include <array>

namespace preset_layout {
struct Cell { float x,w; };
struct Grid {
    std::array<Cell,5> toolbar;
    std::array<Cell,6> row;
    Cell notes;
};
inline Grid layout(float left,float width){
    // The scaled overlay guarantees at least 1320 logical pixels.
    width=std::min(width,1720.f);
    Grid grid{};
    float x=left;
    auto take=[&](float w){Cell cell{x,w};x+=w+8;return cell;};
    grid.toolbar={take(width-778),take(142),take(112),take(242),take(250)};
    x=left;
    const float notes=std::clamp(width*.26f,316.f,430.f);
    grid.row={take(width-notes-680),take(84),take(120),take(104),take(150),take(158)};
    grid.notes={left+width-notes,notes};
    return grid;
}
}
