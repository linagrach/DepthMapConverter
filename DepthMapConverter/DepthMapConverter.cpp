#include <iostream>
#include <filesystem>
#include <stdexcept>
#include <utility>
#include "DepthMapReader.h"
#include "Triangulation.h"
#include "OpenGLViewer.h"
#include "Config.h"
#include "MeshExporter.h"
#include "ImageViewer.h"

void printImageInfo(const Config& c,const Image& img)
{
    const auto& m=c.reflection;
    std::cout<<"\nReflection: "<<m.type<<'\n'
             <<"Color RGB: "<<m.color.x<<", "<<m.color.y<<", "<<m.color.z<<'\n'
             <<"Ambient: "<<m.ambient<<"  Diffuse: "<<m.diffuse<<'\n';
    if(m.type=="phong") std::cout<<"Specular: "<<m.specular<<"  Shininess: "<<m.shininess<<'\n';
    if(m.type=="oren_nayar") std::cout<<"Roughness (degrees): "<<m.roughnessDegrees<<'\n';
    std::cout<<"Light direction: "<<c.light.direction.x<<", "<<c.light.direction.y<<", "<<c.light.direction.z<<'\n'
             <<"Light intensity: "<<c.light.intensity<<'\n'
             <<"Camera position: "<<c.camera.position.x<<", "<<c.camera.position.y<<", "<<c.camera.position.z<<'\n'
             <<"Image: "<<img.width<<" x "<<img.height<<'\n'
             <<"Visible pixels: "<<img.visiblePixels<<'\n'
             <<"Image checksum: "<<imageChecksum(img)<<std::endl;
}

int main(int argc,char** argv)
{
    try
    {
        std::string configFile="config.json";
        bool check=false,meshView=false;
        for(int i=1;i<argc;++i)
        {
            std::string arg=argv[i];
            if(arg=="--config" && i+1<argc) configFile=argv[++i];
            else if(arg=="--check") check=true;
            else if(arg=="--mesh") meshView=true;
            else throw std::runtime_error("Usage: DepthMapConverter [--config FILE] [--check | --mesh]");
        }
        if(check && meshView) throw std::runtime_error("Choose --check or --mesh");
        Config config=loadConfig(configFile);
        DepthMap depthMap;
        if(!readDepthMap(config.inputFile,depthMap)) return 1;
        Mesh mesh=triangulateDepthMap(depthMap);
        if(mesh.vertices.empty() || mesh.triangles.empty()) throw std::runtime_error("Empty mesh");
        std::cout<<"Config: "<<configFile<<'\n'
                 <<"Input: "<<config.inputFile<<'\n'
                 <<"Height: "<<depthMap.height<<'\n'
                 <<"Width: "<<depthMap.width<<'\n'
                 <<"Vertices: "<<mesh.vertices.size()<<'\n'
                 <<"Triangles: "<<mesh.triangles.size()<<std::endl;
        const auto output=std::filesystem::path(config.outputFile);
        const auto ext=output.extension().string();
        if((config.outputFormat=="vrml" && ext!=".vrml" && ext!=".wrl") ||
           (config.outputFormat!="vrml" && ext!="."+config.outputFormat))
            throw std::runtime_error("Output filename extension does not match output.format");
        if(output.has_parent_path()) std::filesystem::create_directories(output.parent_path());
        if(!exportMesh(config.outputFile,config.outputFormat,mesh)) throw std::runtime_error("Mesh export failed");
        std::cout<<"Export format: "<<config.outputFormat<<"\nOutput file: "<<config.outputFile<<std::endl;
        int glutArgc=1;
        char* glutArgv[]={argv[0],nullptr};
        if(meshView) {runOpenGLViewer(glutArgc,glutArgv,mesh); return 0;}
        Image image=renderImage(mesh,config);
        printImageInfo(config,image);
        if(!image.visiblePixels) throw std::runtime_error("No visible pixels: check camera settings");
        if(!check) runImageViewer(glutArgc,glutArgv,mesh,std::move(config),std::move(image));
        return 0;
    }
    catch(const std::exception& e)
    {
        std::cerr<<"Error: "<<e.what()<<std::endl;
        return 1;
    }
}
