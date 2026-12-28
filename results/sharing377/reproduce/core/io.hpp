#pragma once
#include "model.hpp"
#include <CommonCrypto/CommonDigest.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <unistd.h>
using Bytes=vector<uint8_t>;
inline string hash(const void* p,size_t n){
    unsigned char out[32];char hex[65];
    CC_SHA256(p,n,out);for(int i=0;i<32;i++)std::snprintf(hex+2*i,3,"%02x",out[i]);
    return hex;
}
inline string sha(const string& s){return hash(s.data(),s.size());}
inline string readall(const string& path){
    std::ifstream f(path,std::ios::binary);
    need(f.good(),path.c_str());
    return string(std::istreambuf_iterator<char>(f),{});
}
inline void writefile(const string& path,const string& data){
    space();std::ofstream f(path+".part",std::ios::binary);
    f.write(data.data(),data.size());f.close();
    need(f.good()&&std::rename((path+".part").c_str(),path.c_str())==0,"write");
}
inline string pack(const Fit& f,int H,bool restart){
    uint32_t meta[]={0x4d313501u,uint32_t(f.s.arm),uint32_t(f.seed),uint32_t(H),
                     uint32_t(f.step),uint32_t(f.s.p),uint32_t(restart)};
    string buf((char*)meta,sizeof meta);
    for(auto p:{&f.q,&f.m,&f.v}){
        buf.append((const char*)p->data(),p->size()*4);
        if(!restart)break;
    }
    return buf;
}
inline void loadfit(Fit& f,int H,int j,bool restart,const string& record){
    f.step=j;
    auto old=pack(f,H,restart);
    need(old.size()==record.size()&&!std::memcmp(old.data(),record.data(),28),"identity");
    size_t offset=28;
    for(auto p:{&f.q,&f.m,&f.v}){
        std::memcpy(p->data(),record.data()+offset,p->size()*4);offset+=p->size()*4;
        for(auto x:*p)need(std::isfinite(x),"state");
        if(!restart)break;
    }
}
