#include "geom.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace polis::geo {
namespace {

void require(bool ok,const char* error) {
    if (!ok) throw std::invalid_argument(error);
}

// Local Y lies along axis. Pick a stable fallback if the guide is parallel.
Affine frame(V3 p,V3 axis,V3 guide={0,0,1}) {
    V3 y=normalize(axis), x=cross(y,normalize(guide));
    if (length2(x)<1e-8f) x=cross(y,fabsf(y.z)<.8f ? V3{0,0,1} : V3{1,0,0});
    x=normalize(x);
    return {x,y,cross(x,y),p};
}

// Cube graph. Bits 0,1,2 select the high ends of three right-handed axes.
using Corners=std::array<V3,8>;

Corners corners(const Affine& pose,V3 size) {
    Corners p;
    V3 h=size*.5f;
    for (int i=0;i<8;i++) p[i]=point(pose,{i&1?h.x:-h.x,i&2?h.y:-h.y,i&4?h.z:-h.z});
    return p;
}

float cutSize(float requested,float minimum) {
    return requested<0 ? std::min(.012f,minimum*.035f) : std::min(requested,minimum*.3f);
}

// Each corner splits into three points on the adjacent faces. Joining the
// twelve strips and eight corner triangles gives a closed 44-triangle solid.
void hexahedron(Mesh& m,const Corners& p,const std::array<float,8>& cut,Mat mat,Tint color) {
    V3 q[8][3];
    bool chamfer=cut[0]>0;
    for (int i=0;i<8;i++) {
        V3 inset[3]{};
        if (chamfer) for (int k=0;k<3;k++)
            inset[k]=normalize(p[i^(1<<k)]-p[i])*cut[i];
        for (int k=0;k<3;k++) q[i][k]=p[i]+inset[(k+1)%3]+inset[(k+2)%3];
        if (chamfer) {
            bool flip=((i^(i>>1)^(i>>2))&1)==0;
            m.tri(q[i][0],q[i][flip?2:1],q[i][flip?1:2],mat,color);
        }
    }
    for (int k=0;k<3;k++) {
        int j=(k+1)%3, l=(k+2)%3;
        int w=1<<k, u=1<<j, v=1<<l;
        m.quad(q[w][k],q[w|u][k],q[w|u|v][k],q[w|v][k],mat,color);
        m.quad(q[0][k],q[v][k],q[u|v][k],q[u][k],mat,color);
        if (chamfer) for (int i:{0,u,v,u|v}) {
            bool flip=i==0 || i==(u|v);
            int a=flip?l:j, b=flip?j:l;
            m.quad(q[i][a],q[i|w][a],q[i|w][b],q[i][b],mat,color);
        }
    }
}

void dressed(Mesh& m,const Corners& p,float minimum,float bevel,Mat mat,Tint color) {
    require(minimum>0,"geometry needs positive dimensions");
    std::array<float,8> cut;
    cut.fill(cutSize(bevel,minimum));
    hexahedron(m,p,cut,mat,color);
}

} // namespace

void block(Mesh& m,V3 centre,V3 size,Mat mat,float bevel,Tint color) {
    dressed(m,corners(translate(centre),size),mincomp(size),bevel,mat,color);
}

void ashlar(Mesh& m,V3 centre,V3 size,Mat mat,uint32_t seed,float bevel,Tint color) {
    float minimum=mincomp(size);
    require(minimum>0,"ashlar needs positive dimensions");
    float b=bevel<0 ? std::min(.035f,.063f*minimum) : cutSize(bevel,minimum);
    Corners p=corners(translate(centre),size);
    std::array<float,8> cut;
    Rng rng(seed);
    // Keep level bedding planes. The four vertical faces have individually
    // dressed corners and one heavier loss at a randomly selected arris.
    int worn=int(rng.index(8));
    float drift=std::min(.009f,minimum*.022f);
    for (int i=0;i<8;i++) {
        p[i].x+=(i&1?-1:1)*rng.range(0,drift);
        p[i].z+=(i&4?-1:1)*rng.range(0,drift);
        cut[i]=std::min(.28f*minimum,b*(i==worn ? 1.9f : rng.range(.62f,1.35f)));
    }
    hexahedron(m,p,cut,mat,color);
}

void beam(Mesh& m,V3 a,V3 b,float width,float height,Mat mat,float bevel,Tint color,V3 up) {
    Affine f=frame((a+b)*.5f,b-a,up);
    V3 size{width,length(b-a),height};
    dressed(m,corners(f,size),mincomp(size),bevel,mat,color);
}

void slab(Mesh& m,V3 a,V3 b,V3 c,V3 d,float thickness,Mat mat,float bevel,Tint color) {
    V3 n=normalize(cross(b-a,d-a));
    V3 offset=n*thickness;
    Corners p{a-offset,b-offset,d-offset,c-offset,a,b,d,c};
    float minimum=thickness;
    V3 boundary[]={a,b,c,d};
    for (int i=0;i<4;i++) {
        V3 u=boundary[(i+1)%4]-boundary[i], v=boundary[(i+3)%4]-boundary[i];
        float area=dot(cross(u,v),n);
        require(area>0,"slab needs a convex boundary in order");
        minimum=std::min(minimum,area/std::max(length(u),length(v)));
    }
    dressed(m,p,minimum,bevel,mat,color);
}

namespace {

struct Vertex { V3 p,n; };

void face(Mesh& m,Vertex a,Vertex b,Vertex c,Mat mat,Tint color) {
    m.smooth(a.p,b.p,c.p,a.n,b.n,c.n,mat,color);
}

void quad(Mesh& m,Vertex a,Vertex b,Vertex c,Vertex d,Mat mat,Tint color) {
    face(m,a,b,c,mat,color);
    face(m,a,c,d,mat,color);
}

} // namespace

void sheet(Mesh& m,int cols,int rows,std::span<const V3> grid,float thickness,Mat mat,Tint color) {
    require(cols>=2 && rows>=2 && grid.size()==size_t(cols)*rows && thickness>0,
            "sheet needs a rectangular grid and positive thickness");
    std::vector<Vertex> front(grid.size()), back(grid.size());
    for (int j=0;j<rows;j++) for (int i=0;i<cols;i++) {
        int k=j*cols+i;
        V3 u=grid[k+(i+1<cols)]-grid[k-(i>0)];
        V3 v=grid[k+(j+1<rows)*cols]-grid[k-(j>0)*cols];
        V3 n=normalize(cross(u,v));
        require(length2(n)>0,"sheet has a collapsed tangent");
        front[k]={grid[k],n};
        back[k]={grid[k]-n*thickness,-n};
    }
    auto wall=[&](int a,int b) {
        m.quad(front[b].p,front[a].p,back[a].p,back[b].p,mat,color);
    };
    for (int j=0;j+1<rows;j++) for (int i=0;i+1<cols;i++) {
        int a=j*cols+i, b=a+1, d=a+cols, c=d+1;
        quad(m,front[a],front[b],front[c],front[d],mat,color);
        quad(m,back[a],back[d],back[c],back[b],mat,color);
        if (j==0) wall(a,b);
        if (i+2==cols) wall(b,c);
        if (j+2==rows) wall(c,d);
        if (i==0) wall(d,a);
    }
}

namespace {

// Connect consecutive rings. Reuse sample zero at the seam. A collapsed
// endpoint is a single pole and contributes one triangle per sector.
template<class Sample>
void strip(Mesh& m,int sides,Sample sample,Mat mat,Tint color,bool pole0=false,bool pole1=false) {
    auto first=sample(1.f,0.f), prev=first;
    for (int i=1;i<=sides;i++) {
        float theta=TAU*i/sides;
        auto next=i==sides ? first : sample(cosf(theta),sinf(theta));
        if (!pole1) face(m,prev.first,prev.second,next.second,mat,color);
        if (!pole0) face(m,prev.first,next.second,next.first,mat,color);
        prev=next;
    }
}

// Flat cap. The increasing azimuth winds toward -Y in the local frame.
void cap(Mesh& m,const Affine& f,float radius,int sides,bool upper,Mat mat,Tint color) {
    if (radius==0) return;
    V3 first=f.p+f.x*radius, prev=first;
    for (int i=1;i<=sides;i++) {
        float theta=TAU*i/sides;
        V3 next=i==sides ? first : f.p+(f.x*cosf(theta)+f.z*sinf(theta))*radius;
        if (upper) m.tri(f.p,next,prev,mat,color);
        else m.tri(f.p,prev,next,mat,color);
        prev=next;
    }
}

void revolve(Mesh& m,const Affine& f,std::span<const Ring> profile,Mat mat,int sides,
             Tint color,bool smooth) {
    require(profile.size()>=2 && sides>=3,"lathe needs at least two rings and three sides");
    int n=int(profile.size())-1;
    bool closed=profile[0].height==profile[n].height && profile[0].radius==profile[n].radius;
    // Signed section area also covers a closed section with a return down
    // its inside wall. Check before appending any triangles to the caller.
    double area=0;
    for (int i=0;i<=n;i++) {
        Ring a=profile[i];
        require(a.radius>0 || (a.radius==0 && !closed && (i==0 || i==n)),
                "lathe radius must be positive except at open ends");
        if (i<n) {
            Ring b=profile[i+1];
            require(a.height!=b.height || a.radius!=b.radius,"lathe has duplicate adjacent rings");
            area+=(double(b.height)-a.height)*(b.radius+a.radius);
        }
    }
    require(area>0,"lathe needs a positive section area, traced up the outside");
    auto slope=[&](int i) {
        Ring a=profile[i], b=profile[i+1];
        return normalize(V3{b.height-a.height,a.radius-b.radius,0});
    };
    auto blend=[](V3 a,V3 b) { return dot(a,b)>.72f ? normalize(a+b) : a; };
    for (int i=0;i<n;i++) {
        Ring a=profile[i], b=profile[i+1];
        V3 pa=f.p+f.y*a.height, pb=f.p+f.y*b.height;
        V3 norm=slope(i), na=norm, nb=norm;
        if (smooth && (i>0 || closed)) na=blend(norm,slope(i>0?i-1:n-1));
        if (smooth && (i+1<n || closed)) nb=blend(norm,slope(i+1<n?i+1:0));
        strip(m,sides,[&](float x,float z) {
            V3 d=f.x*x+f.z*z;
            return std::pair{Vertex{pa+d*a.radius,d*na.x+f.y*na.y},
                             Vertex{pb+d*b.radius,d*nb.x+f.y*nb.y}};
        },mat,color,a.radius==0,b.radius==0);
    }
    if (!closed) for (int end:{0,n}) {
        Affine rim=f;
        rim.p+=f.y*profile[end].height;
        cap(m,rim,profile[end].radius,sides,end==n,mat,color);
    }
}

} // namespace

void lathe(Mesh& m,V3 base,std::span<const Ring> profile,Mat mat,int sides,Tint color) {
    if (!profile.empty() && profile.front().height==profile.back().height &&
        profile.front().radius!=profile.back().radius) {
        // At equal heights two caps would be coplanar and overlap.
        std::vector<Ring> closed(profile.begin(),profile.end());
        closed.push_back(profile.front());
        return revolve(m,translate(base),closed,mat,sides,color,true);
    }
    revolve(m,translate(base),profile,mat,sides,color,true);
}

void post(Mesh& m,V3 a,V3 b,float r0,float r1,Mat mat,int sides,float bevel,Tint color) {
    float h=length(b-a);
    require(h>0 && r0>=0 && r1>=0 && r0+r1>0,"post needs length and at least one radius");
    float b0=cutSize(bevel,std::min(h,r0)), b1=cutSize(bevel,std::min(h,r1));
    // Measure along the sloping wall so even a shallow frustum keeps its
    // chamfer inside the envelope and a point remains a true single pole.
    float slant=std::hypot(h,r1-r0);
    Ring profile[4];
    int n=0;
    profile[n++]={0,r0-b0};
    if (b0>0) profile[n++]={h*(b0/slant),mix(r0,r1,b0/slant)};
    if (b1>0) profile[n++]={h-h*(b1/slant),mix(r1,r0,b1/slant)};
    profile[n++]={h,r1-b1};
    revolve(m,frame(a,b-a),{profile,size_t(n)},mat,sides,color,false);
}

void ellipsoid(Mesh& m,V3 centre,V3 radii,Mat mat,int sides,int stacks,Tint color) {
    require(mincomp(radii)>0 && sides>=3 && stacks>=2,"invalid ellipsoid radii or resolution");
    for (int j=0;j<stacks;j++) {
        float a=PI*(float(j)/stacks-.5f), b=PI*(float(j+1)/stacks-.5f);
        float ra=j==0 ? 0 : cosf(a), rb=j+1==stacks ? 0 : cosf(b);
        strip(m,sides,[&](float x,float z) {
            V3 u{x*ra,sinf(a),z*ra}, v{x*rb,sinf(b),z*rb};
            return std::pair{Vertex{centre+u*radii,u/radii},Vertex{centre+v*radii,v/radii}};
        },mat,color,j==0,j+1==stacks);
    }
}

void tube(Mesh& m,std::span<const Knot> path,Mat mat,int sides,Tint color) {
    require(path.size()>=2 && sides>=3,"tube needs at least two knots and three sides");
    int n=int(path.size())-1;
    bool closed=length2(path[0].p-path[n].p)==0;
    if (closed) require(n>=3 && path[0].radius==path[n].radius,"invalid closed tube");
    std::vector<Affine> frames(path.size());
    std::vector<float> slope(path.size());
    for (int i=0;i<=n;i++) {
        int a=i>0 ? i-1 : (closed ? n-1 : i);
        int b=i<n ? i+1 : (closed ? 1 : i);
        require(path[i].radius>0 || (path[i].radius==0 && !closed && (i==0 || i==n)),
                "tube needs positive radii except at open ends");
        if (i>0) require(length2(path[i].p-path[a].p)>0 && path[i].radius+path[a].radius>0,
                         "tube has a collapsed segment");
        V3 tangent=normalize(normalize(path[b].p-path[i].p)+normalize(path[i].p-path[a].p));
        float travel=dot(path[b].p-path[a].p,tangent);
        require(travel>0,"tube doubles back on itself");
        slope[i]=(path[b].radius-path[a].radius)/travel;
        if (i==0) {
            frames[i]=frame(path[i].p,tangent);
        } else {
            // Shortest rotation from the old tangent to the new one.
            // Transport the section frame through inflections without a flip.
            const Affine& prev=frames[i-1];
            V3 k=cross(prev.y,tangent);
            float d=1+dot(prev.y,tangent);
            require(d>1e-6f,"tube bend too sharp");
            V3 x=prev.x+cross(k,prev.x)+cross(k,cross(k,prev.x))/d;
            V3 z=normalize(cross(x,tangent));
            frames[i]={cross(tangent,z),tangent,z,path[i].p};
        }
    }
    if (closed) {
        // Distribute the residual twist instead of leaving a kink at closure.
        V3 u=frames[n].x, v=frames[0].x;
        float angle=atan2f(dot(frames[0].y,cross(u,v)),dot(u,v));
        for (int i=1;i<n;i++) frames[i]=frames[i]*rotY(angle*i/n);
        frames[n]=frames[0];
    }
    for (int i=0;i<n;i++) {
        strip(m,sides,[&](float x,float z) {
            auto at=[&](int j) {
                const Affine& f=frames[j];
                V3 d=f.x*x+f.z*z;
                return Vertex{f.p+d*path[j].radius,d-f.y*slope[j]};
            };
            return std::pair{at(i),at(i+1)};
        },mat,color,path[i].radius==0,path[i+1].radius==0);
    }
    if (!closed) {
        cap(m,frames[0],path[0].radius,sides,false,mat,color);
        cap(m,frames[n],path[n].radius,sides,true,mat,color);
    }
}

void rope(Mesh& m,V3 a,V3 b,float radius,float sag,Mat mat,int segments,int sides,Tint color) {
    require(segments>0 && sag>=0,"rope needs nonnegative sag and at least one segment");
    double h=std::hypot(double(b.x)-a.x,double(b.z)-a.z);
    if (h<1e-6 || sag==0 || segments==1) {
        post(m,a,b,radius,radius,mat,sides,0,color);
        return;
    }
    // y(x) = scale*cosh(mid + x/scale) + constant, with x centred on
    // the horizontal span. Eliminate mid using endpoint rise and solve for
    // k = half-span / scale from the prescribed midpoint sag.
    double rise=double(b.y)-a.y;
    double lo=0,hi=128;
    for (int i=0;i<56;i++) {
        double k=(lo+hi)*.5;
        double drop=.5*std::hypot(h*std::sinh(k)/k,rise)*std::tanh(.5*k);
        if (drop<sag) lo=k;
        else hi=k;
    }
    double k=(lo+hi)*.5, scale=h/(2*k), mid=std::asinh(rise/(2*scale*std::sinh(k)));
    std::vector<Knot> path(segments+1);
    path[0]={a,radius};
    path[segments]={b,radius};
    for (int i=1;i<segments;i++) {
        double t=double(i)/segments, half=k*(t-.5);
        V3 p=mix(a,b,float(t));
        p.y=float(a.y+rise*.5-sag+2*scale*std::sinh(mid+half)*std::sinh(half));
        path[i]={p,radius};
    }
    tube(m,path,mat,sides,color);
}

void append(Mesh& dst,const Mesh& src,const Affine& pose,Mat mat,Tint color) {
    float det=determinant(pose);
    require(std::isfinite(det) && fabsf(det)>=1e-20f,"singular mesh transform");
    Affine inv=inverse(pose);
    V3 multiplier=untint(color);
    // Copy each source triangle before appending to allow append(m,m,...).
    size_t count=src.tris.size();
    for (size_t i=0;i<count;i++) {
        Tri t=src.tris[i];
        Mat material=mat==INHERIT ? t.mat : mat;
        Tint c=color==WHITE ? t.tint : tint(untint(t.tint)*multiplier);
        V3 a=point(pose,t.a), b=point(pose,t.a+t.e1), d=point(pose,t.a+t.e2);
        if (det<0) std::swap(b,d);
        if (t.smooth==NONE) {
            dst.tri(a,b,d,material,c);
        } else {
            Smooth n=src.normals.at(t.smooth);
            if (det<0) std::swap(n.b,n.c);
            dst.smooth(a,b,d,normal(inv,unpackNormal(n.a)),normal(inv,unpackNormal(n.b)),
                       normal(inv,unpackNormal(n.c)),material,c);
        }
    }
}

void batch(Mesh& dst,const Mesh& part,std::span<const Copy> copies) {
    if (&dst==&part) return batch(dst,Mesh(part),copies);
    for (const auto& c:copies) append(dst,part,c.pose,c.mat,c.color);
}

MeshId instances(Scene& scene,std::string_view label,Mesh group,std::span<const Copy> copies,
                 const Affine& parent) {
    MeshId id=scene.addMesh(label,std::move(group));
    for (const auto& c:copies) scene.place(id,parent*c.pose,c.mat,c.color);
    return id;
}

} // namespace polis::geo
