#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include "tables.hpp"

namespace d4 {
constexpr int count=377, basis=171, coef=191, head=224;
constexpr int start[]={0,9,18,27,51,75,91,107,123,139,155,171};
constexpr int first[]={0,3,5,7,9,11};
template<class T> using Parameters=std::array<T,count>;
template<class T> struct Inner {
    T stem[24][9], bias[88], kernel[88][9], mix[1152], score[10][17];
};
static_assert(sizeof(Inner<float>)==2418*sizeof(float));
struct Random {
    uint32_t x;
    double draw(){
        x^=x<<13;x^=x>>17;x^=x<<5;
        return double(x)/2147483648.-1.;
    }
};
template<class T> Parameters<T> initialize(uint32_t seed){
    if(!seed)throw std::invalid_argument("nonzero seed required");
    Random rng{seed};
    Parameters<T> q{};
    for(int r=0;r<11;r++){
        T sum=0;
        for(int j=start[r];j<start[r+1];j++){
            q[j]=T(rng.draw());sum+=q[j]*q[j];
        }
        if(!(sum>0))throw std::domain_error("seed degeneracy");
        T length=std::sqrt(sum);
        for(int j=start[r];j<start[r+1];j++)q[j]/=length;
    }
    for(int j=basis;j<count;j++)q[j]=T(rng.draw()*(j<head?.4:.25));
    return q;
}
// Destination pixel -> source pixel for R^k F^f, row-major.
inline int pixel(int g,int i){
    int y=i/3,x=i%3;
    for(int k=0;k<(g&3);k++){int t=x;x=2-y;y=t;}
    return y*3+((g&4)?2-x:x);
}
inline int relative(int h,int g){
    int d=(g&3)-(h&3);
    return ((h^g)&4)+((4+((h&4)?-d:d))%4);
}
template<bool reverse,class T>
inline void apply(const Parameters<T>& q, std::conditional_t<reverse,const Inner<T>,Inner<T>>& y,
                  Parameters<T>* grad){
    // Read dL/d(inner) on reverse. Direct execution never uses the inverse chart.
    auto link=[&](int j,auto& v){
        if constexpr(reverse)(*grad)[j]+=v;
        else v=q[j];
    };
    for(int r=0;r<11;r++){
        if constexpr(reverse){
            T db=0;
            for(int g=0;g<8;g++)db+=y.bias[8*r+g];
            for(int i=start[r];i<start[r+1];i++)(*grad)[i]-=q[i]*db;
        }else{
            T sq=0;
            for(int i=start[r];i<start[r+1];i++)sq+=q[i]*q[i];
            std::fill_n(y.bias+8*r,8,(T(1)-sq)/2);
        }
        for(int j=0;j<9;j++){
            T k=0;
            if constexpr(!reverse){
                if(j==0)k=1;
                else if(j<4)k=q[coef+3*r+j-1];
                else{
                    k=q[basis+j-4];
                    for(int a=1;a<4;a++)k+=q[coef+3*r+a-1]*q[basis+a*5+j-4];
                }
            }
            for(int g=0;g<8;g++){
                int i=pixel(g,j);
                if(r<3)link(start[r]+i,y.stem[8*r+g][j]);
                // g^{-1} j is the source pixel. Here j is the source, so use inverse g.
                int inv=g>=4?g:(4-g)%4;
                auto &v=y.kernel[8*r+g][pixel(inv,j)];
                if constexpr(reverse)k+=v;
                else v=k;
            }
            if constexpr(reverse){
                if(j>0&&j<4)(*grad)[coef+3*r+j-1]+=k;
                if(j>=4){
                    (*grad)[basis+j-4]+=k;
                    for(int a=1;a<4;a++){
                        (*grad)[coef+3*r+a-1]+=k*q[basis+5*a+j-4];
                        (*grad)[basis+5*a+j-4]+=k*q[coef+3*r+a-1];
                    }
                }
            }
        }
        if(r>=3){
            int n=start[r+1]-start[r];
            for(int h=0;h<8;h++)for(int i=0;i<n;i++)
                link(start[r]+(i/8)*8+tables[policy][8*h+i%8],y.mix[8*(start[r]-27)+h*n+i]);
        }
    }
    for(int t=0;t<9;t++)for(int j=0;j<17;j++)link(head+17*t+j,y.score[t][j]);
    if constexpr(!reverse)std::fill_n(y.score[9],17,T(0));
}
template<class T> void generate(const Parameters<T>& q,Inner<T>& y){
    apply<false,T>(q,y,nullptr);
}
template<class T> Parameters<T> pullback(const Parameters<T>& q,const Inner<T>& adjoint){
    Parameters<T> grad{};
    apply<true,T>(q,adjoint,&grad);
    return grad;
}
template<class T> void sgd(Parameters<T>& q,const Parameters<T>& grad,T step){
    for(int i=0;i<count;i++)q[i]-=step*grad[i];
}
} // namespace d4
