// Ordinary identity specialization. See ../CREDITS.md for the shared training sources.
#pragma once
#ifndef ACCELERATE_NEW_LAPACK
#define ACCELERATE_NEW_LAPACK
#endif
#include <Accelerate/Accelerate.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <cstdint>
#include <type_traits>
#include <vector>
namespace e37 {
using std::vector;
using std::array;
inline void need(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}
struct Shape {
    array<int,5> widths;
    int c[5],a[6]{},off[6]{},mix[5]{},start[41]{},rows=0,w,b,u,h,p;
    explicit Shape(array<int,5> widths):widths(widths){
        for(int l=0;l<5;l++){
            need(widths[l]==(l<2?7:8),"fixed ordinary width");
            c[l]=widths[l];a[l+1]=a[l]+c[l];
            for(int j=0;j<widths[l];j++){start[rows+1]=start[rows]+(l?c[l-1]:9);rows++;}
            off[l+1]=start[rows];
            if(l>1)mix[l]=mix[l-1]+c[l-1]*c[l-2];
        }
        w=b=off[5];u=b+20;h=u+3*rows;p=h+9*(c[4]+1);
    }
    static constexpr int n=1;
};
template<class T> struct Inner{
    T stem[7][9],bias[38],kernel[38][9],mix[233],score[9][9];
};
struct Random {
    uint32_t x;
    double draw(){
        x^=x<<13;x^=x>>17;x^=x<<5;
        return double(x)/2147483648.-1.;
    }
};
template<class T> vector<T> initial(const Shape&s,uint32_t seed){
    need(seed!=0,"seed");Random rng{seed};vector<T> q(s.p);
    for(int r=0;r<s.rows;r++){
        T sq=0;
        for(int j=s.start[r];j<s.start[r+1];j++){q[j]=T(rng.draw());sq+=q[j]*q[j];}
        need(sq>0,"row");T len=std::sqrt(sq);
        for(int j=s.start[r];j<s.start[r+1];j++)q[j]/=len;
    }
    for(int j=s.b;j<s.p;j++)q[j]=T(rng.draw()*(j<s.h?.4:.25));
    return q;
}
#include "identity.inc"
template<class T> void expand(const Shape&s,const vector<T>&q,Inner<T>&z,vector<T>*dq=nullptr){
    need(q.size()==size_t(s.p)&&dq!=&q,"coordinate shape");
    if(dq){dq->assign(s.p,0);apply<true,T>(s,q,z,dq);}
    else apply<false,T>(s,q,z,nullptr);
}
template<class T>
inline void mm(int m,int n,int k,const T* x,const T* y,T* z,bool a=false,bool b=false){
    auto u=a?CblasTrans:CblasNoTrans,v=b?CblasTrans:CblasNoTrans;
    if constexpr(std::is_same_v<T,float>)cblas_sgemm(CblasRowMajor,u,v,m,n,k,1,x,a?m:k,y,b?k:n,0,z,n);
    else cblas_dgemm(CblasRowMajor,u,v,m,n,k,1,x,a?m:k,y,b?k:n,0,z,n);
}
template<int C,bool rev,class T>
void depth(int batch,int side,const T* __restrict x,const T* kernel,T* __restrict y,T* __restrict dx,T* dk){
    int d=side-2;
    if constexpr(rev)std::fill_n(dx,batch*side*side*C,T(0));
    else std::fill_n(y,batch*d*d*C,T(0));
    for(int j=0;j<9;j++){
        T a[C],b[C]{};
        for(int i=0;i<C;i++)a[i]=kernel[i*9+j];
        for(int t=0;t<batch;t++)for(int r=0;r<d;r++){
            int q=((t*side+r+j/3)*side+j%3)*C;
            T* yy=y+(t*d+r)*d*C;
            for(int z=0;z<d*C;z+=C)for(int i=0;i<C;i++){
                if constexpr(rev){
                    dx[q+z+i]+=yy[z+i]*a[i];
                    b[i]+=yy[z+i]*x[q+z+i];
                }else yy[z+i]+=x[q+z+i]*a[i];
            }
        }
        if constexpr(rev)for(int i=0;i<C;i++)dk[i*9+j]=b[i];
    }
}
template<bool rev,class T>
void dw(int c,int n,int side,const T* x,const T* k,T* y,T* dx,T* dk){
    switch(c){
#define WIDTH(W) case W:depth<W,rev>(n,side,x,k,y,dx,dk);break
        WIDTH(7);WIDTH(8);
#undef WIDTH
        default:throw std::logic_error("channels");
    }
}

template<class T> inline T activate(T x){return x<0?T(.2)*x:x;}
template<class T> inline int pool(const T* x,int stride){
    int best=0;
    for(int j=1;j<4;j++)if(x[j*stride]>x[best*stride])best=j;
    return best;
}
template<class T> struct Engine {
    Shape s;
    Inner<T> z{},dz{};
    vector<T> loaded;
    vector<T> col,pre,a[5],b[5],last,y,dy,du,dv,g;
    vector<unsigned char> winner;
    vector<int> pred;
    vector<double> bits;
    int cap;
    double norm=0,bias=0;
    explicit Engine(Shape shape,int n):s(shape),cap(n){
        need(n>=1&&n<=4096,"capacity");
        col.resize(n*784*9);pre.resize(n*784*s.c[0]);winner.resize(pre.size()/4);
        for(int l=0;l<5;l++){
            int d=14-2*l;
            a[l].resize(n*d*d*s.c[l]);b[l].resize(n*(d-2)*(d-2)*s.c[l]);
        }
        last.resize(n*s.c[4]);y.resize(n*10);dy.resize(n*10);
        size_t sz=0;for(auto &v:a)sz=std::max(sz,v.size());du.resize(sz);dv.resize(sz);pred.resize(n);bits.resize(n);
    }
    void load(const vector<T>& q){
        loaded.clear();
        need(int(q.size())==s.p,"parameters");
        for(T u:q)need(std::isfinite(u),"coordinate");
        expand(s,q,z);
        for(auto &r:z.kernel)for(auto v:r)need(std::isfinite(v),"kernel");
        norm=bias=0;
        for(int l=0;l<5;l++)for(int r=0;r<s.c[l];r+=s.n){
            int width=l?s.c[l-1]:9,off=s.off[l]+r/s.n*width;
            double sq=0;
            for(int j=0;j<width;j++)sq+=double(q[off+j])*q[off+j];
            T v=z.bias[s.a[l]+r];
            need(std::isfinite(v)&&std::isfinite(sq),"hidden");
            norm=std::max(norm,std::sqrt(sq));bias=std::max(bias,std::abs(double(v)));
        }
        loaded=q;
    }
    double batch(const vector<T>& q,const T* img,const int* label,int n,bool train){
        need(img&&label&&int(q.size())==s.p&&n>=1&&n<=cap,"batch");
        need(q==loaded,"stale expansion"); for(int i=0;i<n*784;i++)need(std::isfinite(img[i]),"image");
        int c=s.c[0],f=s.c[4];
        // Group each 2 by 2 pool's four patches in raster order.
        for(int t=0;t<n;t++)for(int i=0;i<196;i++)for(int k=0;k<4;k++){
            int r=i/14*2+k/2,x=i%14*2+k%2;
            T* p=col.data()+((t*196+i)*4+k)*9;
            for(int j=0;j<9;j++){
                int u=r+j/3-1,v=x+j%3-1;
                p[j]=(unsigned(u)<28&&unsigned(v)<28)?img[t*784+28*u+v]:T(0);
            }
        }
        mm(n*784,c,9,col.data(),z.stem[0],pre.data(),false,true);
        for(int i=0;i<n*196;i++)for(int j=0;j<c;j++){
            T* w=pre.data()+i*4*c+j;
            T best=activate(w[0]+z.bias[j]);int at=0;
            for(int r=1;r<4;r++){
                T val=activate(w[r*c]+z.bias[j]);
                if(val>best){best=val;at=r;}
            }
            a[0][i*c+j]=best;winner[i*c+j]=at;
        }
        for(int l=0;l<5;l++){
            int side=14-2*l,d=side-2,m=n*d*d,k=s.c[l];
            dw<false>(k,n,side,a[l].data(),z.kernel[s.a[l]],b[l].data(),du.data(),dz.kernel[s.a[l]]);
            if(l<4){
                int h=s.c[l+1];
                T* dst=a[l+1].data();
                mm(m,h,k,b[l].data(),z.mix+s.mix[l+1],dst,false,true);
                for(int i=0;i<m;i++)for(int j=0;j<h;j++)
                    dst[i*h+j]=activate(dst[i*h+j]+z.bias[s.a[l+1]+j]);
            }
        }
        std::fill_n(last.data(),n*f,T(0));
        for(int t=0;t<n;t++)for(int p=0;p<16;p++)for(int j=0;j<f;j++)
            last[t*f+j]+=b[4][(16*t+p)*f+j]/16;
        double loss=0;
        for(int t=0;t<n;t++){
            T* out=y.data()+10*t;
            for(int k=0;k<9;k++){
                T u=z.score[k][f];
                for(int i=0;i<f;i++)u+=z.score[k][i]*last[t*f+i];
                need(std::isfinite(u),"logit");out[k]=u;
            }
            out[9]=T(0);int top=int(std::max_element(out,out+10)-out);
            pred[t]=top;double mass=0,e[10];
            for(int k=0;k<10;k++){e[k]=std::exp(double(out[k])-out[top]);mass+=e[k];}
            int truth=label[t];need(truth>=0&&truth<10,"class");
            double ce=std::log(mass)+double(out[top])-out[truth];
            bits[t]=ce/std::log(2.);loss+=ce;
            if(train)for(int k=0;k<10;k++)dy[10*t+k]=T((e[k]/mass-(k==truth))/n);
        }
        if(!train)return loss/n;
        backward(q,n);return loss/n;
    }
    void backward(const vector<T>& q,int n){
        need(n>0&&n<=cap&&int(q.size())==s.p,"backward shape");
        int c=s.c[0],f=s.c[4];dz={};
        for(int t=0;t<n;t++){
            T dl[64]{};
            for(int k=0;k<9;k++){
                T u=dy[t*10+k];dz.score[k][f]+=u;
                for(int j=0;j<f;j++){
                    dl[j]+=u*z.score[k][j];dz.score[k][j]+=u*last[t*f+j];
                }
            }
            for(int p=0;p<16;p++)for(int j=0;j<f;j++)dv[(t*16+p)*f+j]=dl[j]/16;
        }
        for(int l=4;l>=0;l--){
            int side=14-2*l,k=s.c[l],m=n*side*side;
            dw<true>(k,n,side,a[l].data(),z.kernel[s.a[l]],dv.data(),du.data(),dz.kernel[s.a[l]]);
            for(int i=0;i<m;i++)for(int j=0;j<k;j++){
                if(a[l][i*k+j]<=0)du[i*k+j]*=T(.2);
                dz.bias[s.a[l]+j]+=du[i*k+j];
            }
            if(l){
                int h=s.c[l-1];
                mm(k,h,m,du.data(),b[l-1].data(),dz.mix+s.mix[l],true);
                mm(m,h,k,du.data(),z.mix+s.mix[l],dv.data());
            }
        }
        std::fill_n(pre.data(),n*784*c,T(0));
        for(int i=0;i<n*196;i++)for(int j=0;j<c;j++)pre[(4*i+winner[i*c+j])*c+j]=du[i*c+j];
        mm(c,9,n*784,pre.data(),col.data(),dz.stem[0],true);
        expand(s,q,dz,&g);
        for(T val:g)need(std::isfinite(val),"gradient");
    }
};
} // namespace e37
