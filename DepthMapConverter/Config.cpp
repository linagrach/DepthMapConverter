#include "Config.h"
#include "Math3D.h"
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <stdexcept>
#include <cctype>
#include <locale>

namespace
{
    struct Json
    {
        enum class Type { Object, Array, String, Number, Boolean, Null };
        Type type = Type::Null;
        std::map<std::string, Json> object;
        std::vector<Json> array;
        std::string text;
        double number = 0;

        const Json& at(const std::string& key) const
        {
            if (type != Type::Object || !object.count(key))
                throw std::runtime_error("Missing JSON field: " + key);
            return object.at(key);
        }
        std::string asString() const
        {
            if (type != Type::String) throw std::runtime_error("Expected a JSON string");
            return text;
        }
        double asNumber() const
        {
            if (type != Type::Number || !std::isfinite(number))
                throw std::runtime_error("Expected a finite JSON number");
            return number;
        }
    };

    class JsonReader
    {
        const std::string& s;
        size_t pos = 0;
        void fail() const { throw std::runtime_error("Invalid JSON at byte " + std::to_string(pos)); }
        void space()
        {
            while (pos < s.size() && (s[pos]==' ' || s[pos]=='\n' || s[pos]=='\r' || s[pos]=='\t')) ++pos;
        }
        bool take(char c)
        {
            space();
            if (pos < s.size() && s[pos] == c) { ++pos; return true; }
            return false;
        }
        void need(char c) { if (!take(c)) fail(); }
        bool digit() const { return pos < s.size() && s[pos]>='0' && s[pos]<='9'; }
        unsigned hex4()
        {
            unsigned n=0;
            for(int i=0;i<4;++i)
            {
                if(pos>=s.size()) fail();
                char c=s[pos++];
                if(c>='0' && c<='9') n=n*16+c-'0';
                else if(c>='a' && c<='f') n=n*16+c-'a'+10;
                else if(c>='A' && c<='F') n=n*16+c-'A'+10;
                else fail();
            }
            return n;
        }
        void utf8(std::string& r, unsigned n)
        {
            if(n<=0x7f) r+=static_cast<char>(n);
            else if(n<=0x7ff) {r+=static_cast<char>(0xc0|(n>>6)); r+=static_cast<char>(0x80|(n&63));}
            else if(n<=0xffff) {r+=static_cast<char>(0xe0|(n>>12)); r+=static_cast<char>(0x80|((n>>6)&63)); r+=static_cast<char>(0x80|(n&63));}
            else {r+=static_cast<char>(0xf0|(n>>18)); r+=static_cast<char>(0x80|((n>>12)&63)); r+=static_cast<char>(0x80|((n>>6)&63)); r+=static_cast<char>(0x80|(n&63));}
        }
        std::string string()
        {
            need('"'); std::string r;
            while(pos<s.size())
            {
                unsigned char c=s[pos++];
                if(c=='"') return r;
                if(c<32) fail();
                if(c!='\\') {r+=static_cast<char>(c); continue;}
                if(pos>=s.size()) fail();
                switch(s[pos++])
                {
                case '"': r+='"'; break;
                case '\\': r+='\\'; break;
                case '/': r+='/'; break;
                case 'b': r+='\b'; break;
                case 'f': r+='\f'; break;
                case 'n': r+='\n'; break;
                case 'r': r+='\r'; break;
                case 't': r+='\t'; break;
                case 'u': {
                    unsigned n=hex4();
                    if(n>=0xd800 && n<=0xdbff)
                    {
                        if(s.compare(pos,2,"\\u")!=0) fail();
                        pos+=2; unsigned low=hex4();
                        if(low<0xdc00 || low>0xdfff) fail();
                        n=0x10000+((n-0xd800)<<10)+(low-0xdc00);
                    }
                    else if(n>=0xdc00 && n<=0xdfff) fail();
                    utf8(r,n); break;
                }
                default: fail();
                }
            }
            fail(); return {};
        }
        Json value(int level)
        {
            if(level>64) fail();
            space(); if(pos>=s.size()) fail();
            Json j;
            if(take('{'))
            {
                j.type=Json::Type::Object;
                if(!take('}'))
                {
                    do { auto k=string(); need(':'); if(!j.object.emplace(k,value(level+1)).second) fail(); } while(take(','));
                    need('}');
                }
            }
            else if(take('['))
            {
                j.type=Json::Type::Array;
                if(!take(']')) {do { j.array.push_back(value(level+1)); } while(take(',')); need(']');}
            }
            else if(s[pos]=='"') {j.type=Json::Type::String; j.text=string();}
            else if(s.compare(pos,4,"true")==0) {j.type=Json::Type::Boolean; pos+=4;}
            else if(s.compare(pos,5,"false")==0) {j.type=Json::Type::Boolean; pos+=5;}
            else if(s.compare(pos,4,"null")==0) {pos+=4;}
            else
            {
                size_t start=pos;
                if(s[pos]=='-') ++pos;
                if(!digit()) fail();
                if(s[pos]=='0') ++pos; else while(digit()) ++pos;
                if(pos<s.size() && s[pos]=='.') {++pos; if(!digit()) fail(); while(digit()) ++pos;}
                if(pos<s.size() && (s[pos]=='e'||s[pos]=='E'))
                {++pos; if(pos<s.size()&&(s[pos]=='+'||s[pos]=='-')) ++pos; if(!digit()) fail(); while(digit()) ++pos;}
                std::istringstream in(s.substr(start,pos-start)); in.imbue(std::locale::classic());
                j.type=Json::Type::Number;
                if(!(in>>j.number)||!std::isfinite(j.number)) fail();
            }
            return j;
        }
    public:
        explicit JsonReader(const std::string& str):s(str){}
        Json parse()
        {
            if(s.compare(0,3,"\xef\xbb\xbf")==0) pos=3;
            Json j=value(0); space(); if(pos!=s.size()) fail(); return j;
        }
    };

    Vertex vector3(const Json& j)
    {
        if(j.type!=Json::Type::Array || j.array.size()!=3)
            throw std::runtime_error("Expected three numbers in a JSON array");
        return {j.array[0].asNumber(),j.array[1].asNumber(),j.array[2].asNumber()};
    }
    double range(const Json& j, double lo, double hi)
    {
        double x=j.asNumber();
        if(x<lo || x>hi) throw std::runtime_error("JSON parameter out of range");
        return x;
    }
    Vertex color(const Json& j)
    {
        Vertex v=vector3(j);
        if(v.x<0||v.x>1||v.y<0||v.y>1||v.z<0||v.z>1)
            throw std::runtime_error("Color components must be in [0,1]");
        return v;
    }
    int dimension(const Json& j)
    {
        double n=range(j,64,4096);
        if(n!=std::floor(n)) throw std::runtime_error("Image dimensions must be integers");
        return static_cast<int>(n);
    }
}

Config loadConfig(const std::string& fileName)
{
    std::ifstream in(fileName,std::ios::binary);
    if(!in) throw std::runtime_error("Cannot open config: "+fileName);
    std::ostringstream text; text<<in.rdbuf();
    const std::string contents=text.str();
    const Json j=JsonReader(contents).parse();
    Config c{};
    c.inputFile=j.at("input").at("file_name").asString();
    const auto& out=j.at("output");
    c.outputFile=out.at("file_name").asString();
    c.outputFormat=out.at("format").asString();
    if(c.inputFile.empty()||c.outputFile.empty()) throw std::runtime_error("Empty input/output path");
    if(c.outputFormat!="vrml"&&c.outputFormat!="obj"&&c.outputFormat!="ply")
        throw std::runtime_error("Output format must be vrml, obj or ply");
    const auto& m=j.at("reflection_model");
    c.reflection={m.at("type").asString(),color(m.at("color")),range(m.at("ambient"),0,1),
        range(m.at("diffuse"),0,1),range(m.at("specular"),0,1),range(m.at("shininess"),1,512),
        range(m.at("roughness_degrees"),0,90)};
    if(c.reflection.type!="lambert"&&c.reflection.type!="phong"&&c.reflection.type!="oren_nayar")
        throw std::runtime_error("Unknown reflection model");
    const auto& l=j.at("light");
    c.light={vector3(l.at("direction")),color(l.at("color")),range(l.at("intensity"),0,10)};
    if(magnitude(c.light.direction)<1e-10) throw std::runtime_error("Zero light direction");
    const auto& cam=j.at("camera");
    if(cam.at("projection").asString()!="orthographic") throw std::runtime_error("Only orthographic projection is supported");
    c.camera={vector3(cam.at("position")),vector3(cam.at("target")),vector3(cam.at("up")),range(cam.at("ortho_height"),0.05,100)};
    Vertex f=unit(sub(c.camera.target,c.camera.position));
    if(magnitude(f)<1e-10 || magnitude(cross(f,unit(c.camera.up)))<1e-10)
        throw std::runtime_error("Invalid camera direction or up vector");
    c.width=dimension(j.at("image").at("width"));
    c.height=dimension(j.at("image").at("height"));
    return c;
}
