#pragma once

#include "scene.hpp"

namespace polis::wood {

// One local frame per connected piece of timber. The mesh of a table,
// door or ship can contain many boards with unrelated grain directions.
struct Piece {
    V3 centre, halfSize, axis;
    float halfLength;
};
struct Fitting {
    V3 grip;          // centre of a pull in panel space, zero when absent
    uint32_t offset;  // add the absolute triangle index to get a part slot
};
struct Lookup {
    const Fitting* fittings;
    const uint32_t* slots;
    const Piece* pieces;
};

HD bool pullSize(V3 span) {
    return span.x>.09f && span.x<.125f && span.y>.12f && span.y<.156f &&
           span.z>.046f && span.z<.074f;
}
inline bool woodMat(Mat m) { return m==WOOD || m==DARK_WOOD; }

// Weld corners in a mesh to recover disconnected shells after BLAS
// sorting. Keep separate meshes independent even at the same origin.
struct Corner {
    int x,y,z;
    uint32_t tri;
};
struct Scatter {
    V3 low{1.e30f},high{-1.e30f},mean{},xx{},xy{};
    float weight=0;
    void include(V3 p) {
        low=minv(low,p);
        high=maxv(high,p);
        V3 d=p-mean;
        mean+=d/(++weight);
        V3 q=p-mean;
        xx+=d*q;
        xy+=d*V3(q.y,q.z,q.x);
    }
    Piece piece() const {
        // Dominant eigenvector of the vertex covariance. Snap richly
        // cut but straight timbers so checks don't drift along a post.
        V3 a=xx.y>=xx.x && xx.y>=xx.z ? V3(0,1,0) : xx.x>=xx.z ? V3(1,0,0) : V3(0,0,1);
        V3 v=a;
        for(int i=0;i<10;++i) {
            v=normalize(xx*v+xy*V3(v.y,v.z,v.x)+V3(xy.z,xy.x,xy.y)*V3(v.z,v.x,v.y));
        }
        V3 size=high-low;
        if(dot(v,a)>.9998f) v=a;
        // A square packing board's longitudinal grain is specified
        // along local Y in the kit. Dressed corners can bias its PCA.
        if(size.z<.32f*size.x && fabsf(size.x-size.y)<.035f*size.y) v={0,1,0};
        return {(high+low)*.5f,size*.5f,v,0};
    }
};

struct Stock {
    std::vector<Fitting> fittings;
    std::vector<uint32_t> slots;
    std::vector<Piece> pieces;
    size_t pulls=0,panels=0;

    explicit Stock(const Scene& scene) {
        enum : uint8_t { PLACED=1, OVERRIDE=2, PANEL=4, PULL=8 };
        std::vector<uint8_t> flags(scene.blas.size());
        for(const Instance& i:scene.instances) flags[i.root]|=PLACED|(woodMat(i.mat)?OVERRIDE:0);
        std::vector<uint32_t> offsets(scene.blas.size());
        std::vector<Corner> table;
        std::vector<uint32_t> parent;
        std::vector<Scatter> shapes;
        std::vector<uint32_t> boards;
        for(uint32_t root=0;root<flags.size();++root) {
            if(!flags[root]) continue;
            const Node& bounds=scene.blas[root];
            V3 size=bounds.hi-bounds.lo;
            // The builder splits a contiguous triangle span into a left
            // and right half, so only the two outside paths are needed.
            const Node *left=&bounds,*right=&bounds;
            while(!left->count) left=&scene.blas[left->first];
            while(!right->count) right=&scene.blas[right->first+1];
            uint32_t begin=left->first,end=right->first+right->count;
            bool iron=false,bronze=false;
            boards.clear();
            for(uint32_t j=begin;j<end;++j) {
                Mat m=scene.tris[j].mat;
                iron|=m==IRON;
                bronze|=m==BRONZE;
                if(woodMat(m) || (flags[root]&OVERRIDE)) boards.push_back(j);
            }
            if(boards.empty()) {
                if(bronze && iron && pullSize(size)) flags[root]|=PULL;
                continue;
            }
            offsets[root]=uint32_t(slots.size())-begin;
            slots.resize(slots.size()+end-begin,NONE);
            size_t count=boards.size(),cap=16;
            while(cap<6*count) cap*=2;
            table.assign(cap,{0,0,0,NONE});
            parent.resize(count);
            auto find=[&](uint32_t a) {
                while(parent[a]!=a) a=parent[a]=parent[parent[a]];
                return a;
            };
            auto weld=[&](V3 p,uint32_t a) {
                // Endpoints reconstructed from a+edge carry float error.
                int x=int(roundf(p.x*10000)),y=int(roundf(p.y*10000)),z=int(roundf(p.z*10000));
                uint32_t k=x*73856093u ^ y*19349663u ^ z*83492791u;
                k^=k>>16;
                for(;;++k) {
                    Corner& v=table[k&(cap-1)];
                    if(v.tri==NONE) { v={x,y,z,a}; return; }
                    if(v.x==x && v.y==y && v.z==z) {
                        parent[find(a)]=find(v.tri);
                        return;
                    }
                }
            };
            for(uint32_t j=0;j<count;++j) {
                const Tri& t=scene.tris[boards[j]];
                parent[j]=j;
                weld(t.a,j); weld(t.a+t.e1,j); weld(t.a+t.e2,j);
            }
            shapes.clear();
            uint32_t base=uint32_t(pieces.size());
            for(uint32_t j=0;j<count;++j) {
                uint32_t& id=slots[boards[find(j)]+offsets[root]];
                if(id==NONE) {
                    id=base+uint32_t(shapes.size());
                    shapes.emplace_back();
                }
                slots[boards[j]+offsets[root]]=id;
                const Tri& t=scene.tris[boards[j]];
                Scatter& s=shapes[id-base];
                s.include(t.a); s.include(t.a+t.e1); s.include(t.a+t.e2);
            }
            for(const auto& s:shapes) pieces.push_back(s.piece());
            for(auto j:boards) {
                Piece& p=pieces[slots[j+offsets[root]]];
                const Tri& t=scene.tris[j];
                float a=dot(t.a-p.centre,p.axis);
                p.halfLength=fmaxf(p.halfLength,fmaxf(fabsf(a),
                    fmaxf(fabsf(a+dot(t.e1,p.axis)),fabsf(a+dot(t.e2,p.axis)))));
            }
            if(shapes.size()>1 && size.z<.071f && size.x>.15f && size.y>.49f)
                flags[root]|=PANEL;
        }
        if(pieces.empty()) return;
        fittings.resize(scene.instances.size());
        std::vector<V3> bosses;
        for(const auto& i:scene.instances) {
            fittings[i.id].offset=offsets[i.root];
            if(flags[i.root]&PULL) bosses.push_back(inverse(i.inv).p);
        }
        pulls=bosses.size();
        // Associate by physical proximity at assembly, independent of
        // placement order. The local abrasion then follows a moving leaf.
        for(const auto& i:scene.instances) {
            if(!(flags[i.root]&PANEL)) continue;
            const Node& b=scene.blas[i.root];
            float best=.009f;
            for(V3 c:bosses) {
                V3 v=point(i.inv,c);
                if(v.x<b.lo.x || v.x>b.hi.x || v.y<b.lo.y || v.y>b.hi.y) continue;
                float d=fminf(fabsf(v.z-b.lo.z),fabsf(v.z-b.hi.z));
                if(d<best) { best=d; fittings[i.id].grip=v; }
            }
            panels+=fittings[i.id].grip.z!=0;
        }
    }
};

} // namespace polis::wood
