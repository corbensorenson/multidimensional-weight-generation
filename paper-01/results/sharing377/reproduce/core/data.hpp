#pragma once
#include "io.hpp"
#include <zlib.h>
#include <numeric>

inline Bytes inflateTraining(bool pixels){
    const char* root=std::getenv("TRAIN_ROOT"); need(root,"training path");
    const char* name=pixels?"train-images-idx3-ubyte.gz":"train-labels-idx1-ubyte.gz";
    auto src=readall(string(root)+name);
    const string identity=pixels?"440fcabf73cc546fa21475e81ea370265605f56be210a4024d2ca8f203523609":
                                 "3552534a0a558bbed6aed32b30c495cca23d567ec52cac8be1a0730e8010255c";
    auto id=sha(src);
    std::fprintf(stderr,"identity %s %zu %s\n",name,src.size(),id.c_str());
    need(id==identity,"published training digest");
    Bytes raw(pixels?60000*784+16:60008);
    z_stream z{};z.next_in=(Bytef*)src.data();z.avail_in=src.size();
    z.next_out=raw.data();z.avail_out=raw.size();
    need(inflateInit2(&z,31)==Z_OK,"gzip");
    int status=inflate(&z,Z_FINISH);
    need(status==Z_STREAM_END&&z.total_in==src.size()&&z.total_out==raw.size()&&inflateEnd(&z)==Z_OK,"size or CRC");
    auto num=[&](int j){return uint32_t(raw[j])<<24|raw[j+1]<<16|raw[j+2]<<8|raw[j+3];};
    need(num(0)==(pixels?2051u:2049u)&&num(4)==60000,"IDX");
    if(pixels)need(num(8)==28&&num(12)==28,"dimensions");
    else for(int i=0;i<60000;i++)need(raw[8+i]<10,"label");
    return raw;
}
struct Data{
    Bytes img=inflateTraining(true),label=inflateTraining(false);
    vector<int> roster;
    const uint8_t* at(int i) const{return &img[16+784*i];}
    void audit(){
        vector<int> order(60000);std::iota(order.begin(),order.end(),0);
        std::sort(order.begin(),order.end(),[&](int a,int b){
            int d=std::memcmp(at(a),at(b),784);return d?d<0:a<b;
        });
        int repeated=0,conflict=0,inside=0,dev=0,overlap=0;
        for(int j=0,k;j<60000;j=k){
            k=j+1;bool diff=false;
            while(k<60000&&!std::memcmp(at(order[j]),at(order[k]),784)){
                diff|=label[8+order[j]]!=label[8+order[k]];k++;
            }
            int split=j;while(split<k&&order[split]<55000)split++;
            if(k-j>1){repeated++;conflict+=diff;}
            if(split>j)inside+=split-j-1;
            if(k>split)dev+=k-split-1;
            if(k==split)roster.insert(roster.end(),order.begin()+j,order.begin()+k);
            else if(split!=j){
                overlap++;
                for(int i=j;i<split;i++)std::printf("exclude %d match %d\n",order[i],order[split]);
            }
        }
        std::sort(roster.begin(),roster.end());
        std::printf("groups %d conflicting %d fit_extras %d development_extras %d overlap_groups %d eligible %zu\n",
            repeated,conflict,inside,dev,overlap,roster.size());
        int hist[2][10]{};
        for(int i:roster)hist[0][label[8+i]]++;
        for(int i=55000;i<60000;i++)hist[1][label[8+i]]++;
        for(auto& h:hist){for(int i:h)std::printf("%d ",i);std::puts("");}
        string bytes((const char*)roster.data(),4*roster.size());
        std::printf("roster %s\n",sha(bytes).c_str());writefile("roster.idx",bytes);
    }
    void load(){
        auto r=readall("roster.idx");
        need(r.size()%4==0&&r.size()>=50000*4&&r.size()<=55000*4,"roster");
        roster.resize(r.size()/4);std::memcpy(roster.data(),r.data(),r.size());
        int last=-1;for(int i:roster){need(last<i&&i<55000,"roster order");last=i;}
    }
    vector<int> stream(uint32_t seed,int H)const{
        vector<int> out;
        for(uint32_t e=1;int(out.size())<H*64;e++){
            auto order=roster;
            d4::Random rng{seed^0x15ba7cu^(e*0x9e3779b9u)};
            for(int i=int(order.size())-1;i>0;i--){
                rng.draw();std::swap(order[i],order[rng.x%(i+1)]);
            }
            int len=std::min(H*64-int(out.size()),int(order.size()/64)*64);
            out.insert(out.end(),order.begin(),order.begin()+len);
        }
        return out;
    }
    void batch(float* x,int* t,const int* ids,int n,bool dev)const{
        for(int i=0;i<n;i++){
            int j=ids[i];need(j>=0&&j<60000&&((j>=55000)==dev),"split");
            t[i]=label[8+j];
            auto p=at(j);
            for(int k=0;k<784;k++)x[i*784+k]=float(p[k])/255.f;
        }
    }
};
