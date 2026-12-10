#include "MeshExporter.h"
#include "VRMLExporter.h"
#include <fstream>
#include <iomanip>
#include <locale>

bool exportMesh(const std::string& fileName, const std::string& format, const Mesh& mesh)
{
    if(format=="vrml") return exportToVRML(fileName,mesh);
    if(format!="obj" && format!="ply") return false;
    std::ofstream out(fileName);
    if(!out) return false;
    out.imbue(std::locale::classic());
    out<<std::fixed<<std::setprecision(6);
    if(format=="ply")
    {
        out<<"ply\nformat ascii 1.0\n"
           <<"element vertex "<<mesh.vertices.size()<<"\n"
           <<"property double x\nproperty double y\nproperty double z\n"
           <<"element face "<<mesh.triangles.size()<<"\n"
           <<"property list uchar int vertex_indices\nend_header\n";
    }
    for(const auto& v:mesh.vertices)
    {
        if(format=="obj") out<<"v ";
        out<<v.x<<' '<<v.y<<' '<<v.z<<'\n';
    }
    for(const auto& t:mesh.triangles)
    {
        if(format=="obj") out<<"f "<<t.v1+1<<' '<<t.v2+1<<' '<<t.v3+1<<'\n';
        else out<<"3 "<<t.v1<<' '<<t.v2<<' '<<t.v3<<'\n';
    }
    out.close();
    return bool(out);
}
