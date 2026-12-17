// Root bearing on the two steep rock faces. Compare the lowest lateral
// against mineral soil and stone in a vertical section. The trunk and
// other roots do not count as ground.
#include "vegetation_ray.hpp"
#include <array>
#include <map>
using namespace polis;

namespace {
struct Section {
    float soil=-100,low=100,high=-100;
    std::array<float,9> roots;
    Section() { roots.fill(100); }
};
int inspect(const Scene& scene,unsigned base) {
    auto label=scene.label(base);
    V3 origin=scene.placementPose(base).p;
    constexpr int w=481,mid=w/2;
    constexpr float cell=.012f;
    std::vector<Section> grid(w*w);
    std::array<std::map<std::array<float,3>,unsigned>,9> caps;
    std::array<int,9> triangles{},columns{},outer{},overhang{};
    float span=0;
    for(unsigned id=base+1;id<=base+9;id++) {
        unsigned root=id-base-1;
        auto pose=scene.placementPose(id);
        if(length(pose.p-origin)>.001f) return 1;
        auto visit=[&](auto&& self,unsigned node)->void {
            auto& n=scene.blas[node];
            if(!n.count) { self(self,n.first);self(self,n.first+1);return; }
            for(unsigned i=n.first;i<n.first+n.count;i++) {
                auto& t=scene.tris[i];
                // Cancel the common translation before projection. At
                // 265 m a round trip via world space can open a seam of
                // 30 micrometres between two faces sharing an edge.
                V3 a=vector(pose,t.a)+(pose.p-origin),u=vector(pose,t.e1),v=vector(pose,t.e2);
                if(t.mat==BARK) {
                    ++triangles[root];
                    for(V3 p:{a,a+u,a+v}) span=std::max({span,fabsf(p.x),fabsf(p.z)});
                    if(t.smooth!=NONE) ++caps[root][{a.x,a.y,a.z}];
                }
                float det=u.x*v.z-u.z*v.x;
                if(fabsf(det)<1e-10f) continue;
                V3 lo=minv(a,minv(a+u,a+v)),hi=maxv(a,maxv(a+u,a+v));
                auto index=[](float x){return std::clamp(int(x/cell+mid),0,w-1);};
                for(int z=index(lo.z);z<=index(hi.z);z++) for(int x=index(lo.x);x<=index(hi.x);x++) {
                    float i=(x-mid)*cell-a.x,j=(z-mid)*cell-a.z;
                    float s=(i*v.z-j*v.x)/det,q=(j*u.x-i*u.z)/det;
                    if(s<0||q<0||s+q>1) continue;
                    float y=a.y+s*u.y+q*v.y;
                    auto& g=grid[x+z*w];
                    if(t.mat==SOIL||t.mat==LIMESTONE) g.soil=std::max(g.soil,y);
                    if(t.mat==BARK) {
                        g.high=std::max(g.high,y);
                        g.low=std::min(g.low,y);
                        g.roots[root]=std::min(g.roots[root],y);
                    }
                }
            }
        };
        visit(visit,scene.placementInstance(id).root);
    }
    float worst=0;
    V3 at{};
    int checked=0,exposed=0,over=0,unsupported=0;
    float radius=label=="vegetation.spur"?.791f:.526f;
    std::printf("%s centre %.3f %.3f %.3f base %u, grid spacing %.3f m outside %.3f m\n",
        std::string(label).c_str(),origin.x,origin.y,origin.z,base,cell,radius);
    std::puts("Elevation centimetres relative to seat by world Z and X, 15 cm spacing.");
    for(int z=-8;z<=8;z++) {
        for(int x=-8;x<=8;x++) {
            plant_test::Ray ray{origin+V3{x*.15f,12.f,z*.15f},{.0000001f,-1,.0000001f}};
            ray.cast(scene,[](auto l){return l.starts_with("terrain.");});
            std::printf("%5.0f",100*(12-ray.best));
        }
        std::putchar('\n');
    }
    std::array<std::array<char,41>,41> map{};
    for(int z=0;z<w;z++) for(int x=0;x<w;x++) {
        auto& g=grid[x+z*w];
        V3 p{(x-mid)*cell,0,(z-mid)*cell};
        bool atPoint=label=="vegetation.hillside"&&z==mid+46&&x==mid+9;
        if(!atPoint&&g.high< -99) continue;
        plant_test::Ray ray{origin+p+V3{0,12,0},{.0000001f,-1,.0000001f}};
        ray.cast(scene,[](auto l){return l.starts_with("terrain.");});
        if(atPoint) std::printf("X +.108 Z +.552 terrain %+.5f, packed surface %+.5f, root [%+.5f,%+.5f]\n",
                               12.f-ray.best,g.soil,g.low,g.high);
        if(g.high< -99) continue;
        g.soil=std::max(g.soil,12.f-ray.best);
        for(int i=0;i<9;i++) if(g.roots[i]<99) {
            ++columns[i];
            if(length(p)>=radius) {
                ++outer[i];
                overhang[i]+=g.roots[i]>g.soil+.01f;
            }
        }
        if(length(p)<radius) continue;
        float gap=g.low-g.soil;
        ++checked;
        exposed+=g.high>g.soil;
        over+=gap>.01f;
        unsupported+=gap>.05f;
        if(gap>worst) { worst=gap;at=p; }
        char& c=map[z/12][x/12];
        c=std::max(c,char(gap>.1f?'4':gap>.05f?'3':gap>.01f?'2':g.high>g.soil?'1':'0'));
    }
    for(auto& row:map) {
        std::putchar('|');
        for(char c:row) std::putchar(c?c:' ');
        std::puts("|");
    }
    std::printf("Columns %d, visible %d. Air gaps >10 mm %d and >50 mm %d. Maximum %.4f m at relative X %.3f Z %.3f\n",
        checked,exposed,over,unsupported,worst,at.x,at.z);
    std::printf("Largest bark extent from origin on X or Z %.4f m, section extends %.4f m\n",span,cell*mid);
    int missed=span>=cell*mid;
    for(int i=0;i<9;i++) {
        unsigned ends=0;
        float cover=100,packed=100;
        for(auto [p,n]:caps[i]) if(n>=8) {
            ++ends;
            V3 q{p[0],p[1],p[2]};
            plant_test::Ray ray{origin+q+V3{0,12,0},{.0000001f,-1,.0000001f}};
            ray.cast(scene,[](auto l){return l.starts_with("terrain.");});
            float margin=12.f-ray.best;
            cover=std::min(cover,margin);
            int x=mid+int(roundf(q.x/cell)),z=mid+int(roundf(q.z/cell));
            if(x>=0&&z>=0&&x<w&&z<w)
                margin=std::max(margin,grid[x+z*w].soil-q.y);
            packed=std::min(packed,margin);
        }
        std::printf("Root %d, %d bark faces, %d columns (%d outer, %d over 10 mm), %u terminal centres, least cover bare %.4f m, with fill %.4f m\n",
            i+1,triangles[i],columns[i],outer[i],overhang[i],ends,cover,packed);
        missed+=!triangles[i]||!ends||!columns[i]||packed<0;
    }
    if(label=="vegetation.spur") {
        auto c=*scene.findCamera("vegetation-belly");
        V3 f=normalize(c.target-c.eye),r=normalize(cross(f,c.up)),u=cross(r,f);
        float h=tanf(.5f*radians(c.vfov));
        std::map<unsigned,int> labels;
        std::puts("Lower left in belly. T terrain, B bole, 1..9 individual roots and beds.");
        for(int j=26;j<54;j++) {
            for(int i=0;i<48;i++) {
                V3 d=f+h*(r*((i-47.5f)/27)+u*((26.5f-j)/27));
                plant_test::Ray ray{c.eye,d};
                ray.cast(scene,[](auto l){return l=="vegetation.spur"||l.starts_with("terrain.");});
                ++labels[ray.id];
                std::putchar(ray.id==NONE?'.':ray.id==base?'B':ray.id>base&&ray.id<=base+9?
                    char('0'+ray.id-base):'T');
            }
            std::putchar('\n');
        }
        for(auto [id,n]:labels) if(id!=NONE)
            std::printf("%u %s %d samples\n",id,std::string(scene.label(id)).c_str(),n);
    }
    return !checked||!exposed||unsupported>0||missed;
}
}
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    auto s=Scene::load(argv[1]);
    int errors=0;
    for(auto name:{"vegetation.spur","vegetation.hillside"}) {
        unsigned id=0;
        while(id<s.placementCount()&&s.label(id)!=name) ++id;
        if(id==s.placementCount()) return 2;
        errors+=inspect(s,id);
    }
    return errors!=0;
}
