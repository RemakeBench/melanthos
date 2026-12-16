#pragma once
#include <array>
#include <algorithm>
#include <cstddef>

namespace polis {
namespace housing {

// Finished cross-street levels, from the inland crown to the harbour.
// Stations 95.5, 109 and 122.5 are the market stair's side landings.
// The landside transverse route has its two gate approaches at 17.50.
constexpr float street(float south) {
    if (south==136) return 2.10f;
    if (south==122.5f) return 5.45f;
    if (south==109) return 8.82f;
    if (south==95.5f) return 12.18f;
    if (south==82) return 15.38f;
    if (south==65.5f) return 16.55f;
    if (south==49.6f) return 17.84f;
    if (south==31.5f) return 19.05f;
    if (south==14) return 20.75f;
    if (south==0) return 24.85f;
    if (south>=-45) return 24.62f-south*10/45;
    if (south>=-90) return 34.67f-(south+45)*11/45;
    return 45.53f-(south+90)*11/65;
}
struct Strip {
    float left,right,north,south;
    constexpr float width() const {
        return south==49.6f?3.2f:south>82?(south==136?2.5f:2.f):
               south==0?2.5f:2.25f;
    }
    constexpr float road() const { return street(south); }
    constexpr float rise() const {
        return std::min(1.86f,std::max(.46f,.49f*(street(north)-road())));
    }
};

// Each island of houses includes its own lane along the contour.
// Gaps between strips include theatre, temples, agora and workshops.
inline constexpr Strip plan[]={
    {-124,-4,-149,-135}, {-139,-4,-135,-121}, {-154,-4,-121,-107},
    {-169,-4,-107,-94},
    {-78,-4,-94,-78}, {-78,-4,-78,-62}, {-78,-4,-62,-46},
    {-78,-4,-46,-30}, {-78,-4,-30,-14},
    {-188,-175,-94,-78}, {-194,-175,-78,-62}, {-194,-175,-62,-46},
    {-194,-175,-46,-30}, {-194,-175,-30,-14},
    {-194,33,-14,0}, {-194,33,0,14},
    {-191,-68,14,31.5f}, {-191,-68,31.5f,49.6f},
    {-190,-68,49.6f,65.5f}, {-190,-68,65.5f,82},
    {-186,-148,82,95.5f}, {-186,-148,95.5f,109},
    {-186,-148,109,122.5f}, {-186,-148,122.5f,136},
    {-148,-82,82,95.5f},
    {-82,-16,82,95.5f}, {-82,-16,95.5f,109},
    {-82,-16,109,122.5f}, {-82,-16,122.5f,136},
    {165,193,-92,-78}, {165,193,-78,-62}, {165,193,-62,-46},
    {165,193,-46,-30}, {165,193,-30,-14},
    {62,191,-14,0},
    {61,85,0,14}, {61,85,14,31.5f}, {61,85,31.5f,49.6f},
    {41,85,49.6f,65.5f}, {41,85,65.5f,82},
    {119,187,0,14}, {119,187,14,31.5f}, {119,187,31.5f,49.6f},
    {119,186,49.6f,65.5f}, {119,186,65.5f,82},
    {-4,85,82,95.5f}, {-4,85,95.5f,109},
    {-4,85,109,122.5f}, {-4,85,122.5f,136},
    {119,182,82,95.5f}, {119,182,95.5f,109},
    {119,182,109,122.5f}, {119,182,122.5f,136}
};

// Index the few possible strips for any metre of northing at compile time.
inline constexpr auto rows=[] {
    struct Row { int count=0; int index[10]{}; };
    std::array<Row,287> bins{};
    for (int i=0;i<int(std::size(plan));++i) {
        for(int z=-150;z<=136;++z) if(z+1>=plan[i].north && z<=plan[i].south) {
            Row& row=bins[z+150];
            row.index[row.count++]=i;
        }
    }
    return bins;
}();
} // namespace housing

// Pure cut under the built terraces. Keep the uphill room a half-flight
// above the open court. The street surface, retaining beds and cellar fill
// are supplied by the housing builder. No survey or build-time dependency.
inline float housingCut(float x,float z,float terrainY) {
    if(x<-194 || x>193 || z<-149 || z>136) return terrainY;
    const auto& row=housing::rows[int(z+150)];
    for(int j=0;j<row.count;++j) {
        const auto& a=housing::plan[row.index[j]];
        if(x<a.left || x>a.right || z<a.north || z>a.south) continue;
        float cut=a.road()-.22f+(z<a.north+3.30f?a.rise():0);
        if(a.south==136 && z>=134.5f) cut=1.31f;
        terrainY=std::min(terrainY,cut);
    }
    return terrainY;
}
} // namespace polis
