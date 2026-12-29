#pragma once
#define ACCELERATE_NEW_LAPACK
#include <Accelerate/Accelerate.h>
#include "coordinates.hpp"
#include <vector>
#include <cstring>
#include <cstdio>
#include <string>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <time.h>
using std::vector;
using std::string;
using std::array;
using d4::Inner;
inline void need(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
inline void space(){
    struct statvfs a{};need(statvfs(".",&a)==0&&a.f_bavail*a.f_frsize>(1ull<<30),"reserve");
}
inline void setup(){
    space();need(getpriority(PRIO_PROCESS,0)>=10,"priority");
    need(!BLASSetThreading(BLAS_THREADING_SINGLE_THREADED)&&BLASGetThreading()==BLAS_THREADING_SINGLE_THREADED,"BLAS");
}
inline double now(clockid_t id=CLOCK_PROCESS_CPUTIME_ID){
    timespec t{};need(!clock_gettime(id,&t),"clock");return t.tv_sec+t.tv_nsec*1e-9;
}
struct Shape {
    int arm,n,c[5],a[6]{},off[6]{},mix[5]{},w,b,u,h,p;
    explicit Shape(int mode):arm(mode),n(mode==3?1:8){
        need(mode>=0&&mode<4,"arm");
        const int base[2][5]={{3,2,2,2,2},{7,5,5,6,7}};
        for(int l=0;l<5;l++){
            c[l]=n*base[mode==3][l];
            a[l+1]=a[l]+c[l];
            off[l+1]=off[l]+c[l]/n*(l?c[l-1]:9);
            if(l>1)mix[l]=mix[l-1]+c[l-1]*c[l-2];
        }
        w=off[5];b=w+(direct()?0:11);u=b+(direct()?20:36);
        h=u+(direct()?3:4)*a[5]/n;p=h+(direct()?9:10)*(c[4]+1);
        need(p==(direct()?377:432),"count");
    }
    bool direct() const{return arm==0||arm==3;}
};
template<class T> vector<T> initial(const Shape& s,uint32_t seed){
    vector<T> q(s.p);
    if(s.arm==0||s.arm==1){
        auto v=d4::initialize<T>(seed);
        if(!s.arm)return {v.begin(),v.end()};
        std::copy_n(v.begin(),171,q.begin());
        for(int i=0;i<11;i++){
            T sum=0;for(int j=d4::start[i];j<d4::start[i+1];j++)sum+=v[j]*v[j];
            q[171+i]=(1-sum)/2;
            for(int j=0;j<4;j++)q[s.u+4*i+j]=j?v[191+3*i+j-1]:1;
        }
        for(int i=0;i<4;i++)for(int j=0;j<9;j++)q[s.b+9*i+j]=j<4?T(i==j):v[171+i*5+j-4];
        std::copy_n(v.begin()+224,153,q.begin()+s.h);
    }else{
        d4::Random rng{seed^(s.arm==2?0xc015u:0u)};
        auto normal=[&](){return std::sqrt(-2*std::log((1-rng.draw())*.5))*std::cos(M_PI*rng.draw());};
        for(int l=0;l<5;l++){
            int width=l?s.c[l-1]:9;
            for(int j=s.off[l];j<s.off[l+1];j+=width){
                T sum=0;
                for(int k=j;k<j+width;k++){
                    q[k]=s.direct()?T(rng.draw()):T(normal()*std::sqrt(2./width));sum+=q[k]*q[k];
                }
                if(s.direct())for(int k=j;k<j+width;k++)q[k]/=std::sqrt(sum);
            }
        }
        for(int j=s.b;j<s.p;j++)q[j]=s.direct()?T(rng.draw()*(j<s.h?.4:.25)):
            T(normal()*(j<s.u?1./3:j<s.h?.5:.25));
    }
    return q;
}
template<class T> void expand(const Shape& s,const vector<T>& q,Inner<T>& z,vector<T>* dq=nullptr){
    if(dq)dq->assign(s.p,T(0));
    if(s.arm==0){
        d4::Parameters<T> v;
        std::copy_n(q.begin(),377,v.begin());
        if(dq){
            auto g=d4::pullback(v,z);std::copy(g.begin(),g.end(),dq->begin());
        }else d4::generate(v,z);
        return;
    }
    auto link=[&](int k,T& dst){if(dq)(*dq)[k]+=dst;else dst=q[k];};
    bool direct=s.direct();
    for(int l=0;l<5;l++)for(int o=0;o<s.c[l];o++){
        int i=s.a[l]+o,r=i/s.n,g=o%s.n,width=l?s.c[l-1]:9;
        int off=s.off[l]+o/s.n*width;
        if(!direct)link(s.w+r,z.bias[i]);
        else{
            T sq=0;
            for(int k=0;k<width;k++){
                if(dq)(*dq)[off+k]-=q[off+k]*z.bias[i];
                else sq+=q[off+k]*q[off+k];
            }
            if(!dq)z.bias[i]=(1-sq)/2;
        }
        if(!l)for(int j=0;j<9;j++)link(off+d4::pixel(g,j),z.stem[o][j]);
        else for(int j=0;j<width;j++)
            link(off+(direct?j:j/8*8+d4::relative(g,j%8)),z.mix[s.mix[l]+o*width+j]);
        for(int j=0;j<9;j++){
            int col=d4::pixel(g,j);
            T val=0;
            for(int k=0;k<4;k++){
                int ix=s.u+r*(direct?3:4)+k-int(direct);
                int iy=s.b+k*(direct?5:9)+col-(direct?4:0);
                T x=direct&&!k?1:q[ix],y=direct&&col<4?T(col==k):q[iy];
                if(dq){
                    if(!direct||k)(*dq)[ix]+=z.kernel[i][j]*y;
                    if(!direct||col>=4)(*dq)[iy]+=z.kernel[i][j]*x;
                }else val+=x*y;
            }
            if(!dq)z.kernel[i][j]=val;
        }
    }
    for(int k=0;k<10;k++)for(int j=0;j<=s.c[4];j++){
        if(k==9&&direct){if(!dq)z.score[k][j]=0;}
        else link(s.h+k*(s.c[4]+1)+j,z.score[k][j]);
    }
}
struct Schedule {
    double lr,beta;
    Schedule(int j,int h){
        double t=.15*h-1;
        double r=j<=t?.5-.5*std::cos(M_PI*j/t):.5+.5*std::cos(M_PI*(j-t)/(h-1-t));
        double lo=j<=t?.0012:.0000012;
        lr=lo+(.03-lo)*r;beta=.95-.1*r;
    }
};
struct Fit{
    Shape s;
    int seed,step=0;
    vector<float> q,m,v;
    Fit(int mode,int id):s(mode),seed(id),q(initial<float>(s,id)),m(s.p),v(s.p){}
    void update(const vector<float>& g,int h){
        Schedule a(step,h);step++;
        double d1=1-std::pow(a.beta,step),d2=1-std::pow(.999,step);
        for(int j=0;j<s.p;j++){
            m[j]=float(a.beta*m[j]+(1-a.beta)*g[j]);
            v[j]=float(.999*v[j]+.001*double(g[j])*g[j]);
            q[j]=float(q[j]-a.lr*(m[j]/d1)/(std::sqrt(v[j]/d2)+1e-8));
            need(std::isfinite(q[j])&&std::isfinite(m[j])&&std::isfinite(v[j]),"nonfinite Adam");
        }
    }
};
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
        WIDTH(24);WIDTH(16);WIDTH(7);WIDTH(6);WIDTH(5);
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
    vector<T> col,pre,a[5],b[5],last,y,dy,du,dv,g;
    vector<unsigned char> winner;
    vector<int> pred;
    vector<double> bits;
    int cap;
    double norm=0,bias=0;
    explicit Engine(Shape shape,int n):s(shape),cap(n){
        col.resize(n*784*9);pre.resize(n*784*s.c[0]);winner.resize(pre.size()/4);
        for(int l=0;l<5;l++){
            int d=14-2*l;
            a[l].resize(n*d*d*s.c[l]);b[l].resize(n*(d-2)*(d-2)*s.c[l]);
        }
        last.resize(n*s.c[4]);y.resize(n*10);dy.resize(n*10);
        du.resize(a[0].size());dv.resize(a[0].size());pred.resize(n);bits.resize(n);
    }
    void load(const vector<T>& q){
        need(int(q.size())==s.p,"parameters");
        for(T u:q)need(std::isfinite(u),"coordinate");
        expand(s,q,z);
        norm=bias=0;
        for(int l=0;l<5;l++)for(int r=0;r<s.c[l];r+=s.n){
            int width=l?s.c[l-1]:9,off=s.off[l]+r/s.n*width;
            double sq=0;
            for(int j=0;j<width;j++)sq+=double(q[off+j])*q[off+j];
            T v=z.bias[s.a[l]+r];
            need(std::isfinite(v)&&std::isfinite(sq),"hidden");
            norm=std::max(norm,std::sqrt(sq));bias=std::max(bias,std::abs(double(v)));
        }
    }
    double batch(const vector<T>& q,const T* img,const int* label,int n,bool train){
        need(n>=1&&n<=cap,"batch");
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
            for(int k=0;k<10;k++){
                T u=z.score[k][f];
                for(int i=0;i<f;i++)u+=z.score[k][i]*last[t*f+i];
                need(std::isfinite(u),"logit");out[k]=u;
            }
            int top=int(std::max_element(out,out+10)-out);
            pred[t]=top;double mass=0,e[10];
            for(int k=0;k<10;k++){e[k]=std::exp(double(out[k])-out[top]);mass+=e[k];}
            int truth=label[t];need(truth>=0&&truth<10,"class");
            double ce=std::log(mass)+double(out[top])-out[truth];
            bits[t]=ce/std::log(2.);loss+=ce;
            if(train)for(int k=0;k<10;k++)dy[10*t+k]=T((e[k]/mass-(k==truth))/n);
        }
        if(!train)return loss/n;
        dz={};
        for(int t=0;t<n;t++){
            T dl[16]{};
            for(int k=0;k<10;k++){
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
        return loss/n;
    }
};
inline double step(Fit& f,Engine<float>& e,const float* x,const int* t,int H){
    e.load(f.q);
    double loss=e.batch(f.q,x,t,64,true);
    f.update(e.g,H);return loss;
}
