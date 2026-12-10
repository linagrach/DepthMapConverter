#include "SoftwareRenderer.h"
#include "Reflection.h"
#include "Math3D.h"
#include <limits>
#include <stdexcept>

namespace
{
    struct Projected
    {
        double x,y,depth;
        Vertex normal;
    };
    double edge(const Projected& a, const Projected& b, double x, double y)
    {
        return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
    }
    unsigned char channel(double x)
    {
        return static_cast<unsigned char>(std::lround(255*clamp01(x)));
    }
}

Image renderImage(const Mesh& mesh, const Config& c)
{
    if(mesh.vertices.empty() || mesh.triangles.empty()) throw std::runtime_error("Empty mesh");
    Vertex lo=mesh.vertices.front(), hi=lo;
    for(const Vertex& p:mesh.vertices)
    {
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    const Vertex center=mul(add(lo,hi),0.5);
    const double extent=std::max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z});
    if(extent<1e-12) throw std::runtime_error("Degenerate mesh");
    const double scale=2.0/extent;
    const Vertex forward=unit(sub(c.camera.target,c.camera.position));
    const Vertex right=unit(cross(forward,c.camera.up));
    const Vertex up=unit(cross(right,forward));
    const Vertex view=mul(forward,-1);
    const Vertex light=unit(c.light.direction);
    const double pixelsPerUnit=c.height/c.camera.orthoHeight;

    std::vector<Vertex> normals(mesh.vertices.size(),Vertex{0,0,0});
    for(const auto& t:mesh.triangles)
    {
        const auto n=cross(sub(mesh.vertices[t.v2],mesh.vertices[t.v1]),
                           sub(mesh.vertices[t.v3],mesh.vertices[t.v1]));
        normals[t.v1]=add(normals[t.v1],n);
        normals[t.v2]=add(normals[t.v2],n);
        normals[t.v3]=add(normals[t.v3],n);
    }
    std::vector<Projected> projected;
    projected.reserve(mesh.vertices.size());
    for(size_t i=0;i<mesh.vertices.size();++i)
    {
        const Vertex p=sub(mul(sub(mesh.vertices[i],center),scale),c.camera.position);
        projected.push_back({c.width/2.0+dot(p,right)*pixelsPerUnit,
                             c.height/2.0+dot(p,up)*pixelsPerUnit,
                             dot(p,forward),unit(normals[i])});
    }

    Image image;
    image.width=c.width; image.height=c.height;
    const size_t count=static_cast<size_t>(c.width)*c.height;
    image.rgb.resize(count*3);
    for(size_t i=0;i<count;++i)
    {
        image.rgb[3*i]=25; image.rgb[3*i+1]=29; image.rgb[3*i+2]=36;
    }
    std::vector<double> zbuffer(count,std::numeric_limits<double>::infinity());
    for(const auto& t:mesh.triangles)
    {
        const auto& a=projected[t.v1]; const auto& b=projected[t.v2]; const auto& d=projected[t.v3];
        const double area=edge(a,b,d.x,d.y);
        if(std::abs(area)<1e-10) continue;
        const double x0=std::max(0.0,std::floor(std::min({a.x,b.x,d.x})));
        const double x1=std::min(double(c.width-1),std::ceil(std::max({a.x,b.x,d.x})));
        const double y0=std::max(0.0,std::floor(std::min({a.y,b.y,d.y})));
        const double y1=std::min(double(c.height-1),std::ceil(std::max({a.y,b.y,d.y})));
        if(x0>x1 || y0>y1) continue;
        for(int y=static_cast<int>(y0);y<=static_cast<int>(y1);++y)
        for(int x=static_cast<int>(x0);x<=static_cast<int>(x1);++x)
        {
            const double wa=edge(b,d,x+0.5,y+0.5)/area;
            const double wb=edge(d,a,x+0.5,y+0.5)/area;
            const double wd=1-wa-wb;
            if(wa<-1e-9||wb<-1e-9||wd<-1e-9) continue;
            const double depth=wa*a.depth+wb*b.depth+wd*d.depth;
            const size_t k=static_cast<size_t>(y)*c.width+x;
            if(depth<=0 || depth>=zbuffer[k]) continue;
            if(!std::isfinite(zbuffer[k])) ++image.visiblePixels;
            zbuffer[k]=depth;
            Vertex n=unit(add(add(mul(a.normal,wa),mul(b.normal,wb)),mul(d.normal,wd)));
            if(magnitude(n)<1e-10) n=t.normal;
            const Vertex rgb=shadePixel(n,light,view,c);
            image.rgb[3*k]=channel(rgb.x);
            image.rgb[3*k+1]=channel(rgb.y);
            image.rgb[3*k+2]=channel(rgb.z);
        }
    }
    return image;
}

uint64_t imageChecksum(const Image& image)
{
    uint64_t hash=14695981039346656037ull;
    for(unsigned char c:image.rgb) {hash^=c; hash*=1099511628211ull;}
    return hash;
}
