#include "Reflection.h"
#include "Math3D.h"

double lambert(Vertex n, Vertex l)
{
    return clamp01(dot(n,l));
}

double phong(Vertex n, Vertex l, Vertex v, double shininess)
{
    const double nl=lambert(n,l);
    if(nl<=0) return 0;
    const Vertex reflected=sub(mul(n,2*nl),l);
    return std::pow(clamp01(dot(reflected,v)),shininess);
}

double orenNayar(Vertex n, Vertex l, Vertex v, double roughnessDegrees)
{
    const double nl=lambert(n,l), nv=lambert(n,v);
    if(nl<=0 || nv<=0) return 0;
    const double sigma=roughnessDegrees*3.14159265358979323846/180.0;
    const double s2=sigma*sigma;
    const double a=1-0.5*s2/(s2+0.33);
    const double b=0.45*s2/(s2+0.09);
    const Vertex lt=sub(l,mul(n,nl)), vt=sub(v,mul(n,nv));
    double cosPhi=0;
    if(magnitude(lt)>1e-10 && magnitude(vt)>1e-10)
        cosPhi=clamp01(dot(unit(lt),unit(vt)));
    const double alpha=std::max(std::acos(nl),std::acos(nv));
    const double beta=std::min(std::acos(nl),std::acos(nv));
    return nl*(a+b*cosPhi*std::sin(alpha)*std::sin(beta)/std::max(std::cos(beta),1e-8));
}

Vertex shadePixel(Vertex n, Vertex l, Vertex v, const Config& c)
{
    if(dot(n,v)<0) n=mul(n,-1);
    const auto& m=c.reflection;
    double diffuse=lambert(n,l);
    double specular=0;
    if(m.type=="phong") specular=m.specular*phong(n,l,v,m.shininess);
    if(m.type=="oren_nayar") diffuse=orenNayar(n,l,v,m.roughnessDegrees);
    const double d=m.diffuse*diffuse;
    const auto& lc=c.light.color;
    const double i=c.light.intensity;
    return {clamp01(m.color.x*m.ambient+i*lc.x*(m.color.x*d+specular)),
            clamp01(m.color.y*m.ambient+i*lc.y*(m.color.y*d+specular)),
            clamp01(m.color.z*m.ambient+i*lc.z*(m.color.z*d+specular))};
}
