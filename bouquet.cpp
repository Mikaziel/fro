#include "bouquet.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace fro {
namespace {
using std::sin;
using std::cos;
using std::abs;
using std::pow;
using Pixel = std::uint32_t;
constexpr int cols = width/6, rows = height/8;
constexpr double pi = 3.141592653589793, tau = 2*pi;

double unit(double x) { return std::clamp(x, 0., 1.); }
double ease(double lo, double hi, double x) {
    double t=unit((x-lo)/(hi-lo));
    return t*t*(3-2*t);
}
struct V {
    double x=0,y=0,z=0;
    V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; }
    V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; }
    V operator*(double t) const { return {x*t,y*t,z*t}; }
};
V blend(V a,V b,double t){return a+(b-a)*t;}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V norm(V a){return a*(1/std::sqrt(1.e-12+dot(a,a)));}
V radial(double a){return {sin(a),0,cos(a)};}
V vertical(double h){return {0,h,0};}
V tilt(double a,double pitch){return radial(a)*sin(pitch)+vertical(cos(pitch));}
Pixel pixel(V c) {
    auto ch=[](double x){return Pixel(std::clamp(x,0.,255.));};
    return 0xff000000u | ch(c.x)<<16 | ch(c.y)<<8 | ch(c.z);
}
V unpack(Pixel p){return {double((p>>16)&255),double((p>>8)&255),double(p&255)};}
double random01(unsigned n){
    n ^= n>>16; n*=0x7feb352d; n ^= n>>15; n*=0x846ca68b; n ^= n>>16;
    return n/4294967296.;
}

enum Part { Air, Lily, Rose, Leaf, Wrap, Ribbon, Pollen, Dew };
struct Vertex {
    V point, color, closed, normal;
    double bloom=-1;
    Vertex(V p,V c):point(p),color(c){}
    Vertex(V p,V c,V b,double delay):point(p),color(c),closed(b),bloom(delay){}
};
struct Face {int a,b,c; Part part;};
struct Screen {V p,c;};
struct Cell {double depth=-100; V color; Part part=Air;};

struct Model {
    std::vector<Vertex> vertices;
    std::vector<Face> faces;
    V focus;
    // Each parametric surface is tessellated once. Only projection and
    // interpolation between closed and open petals change during playback.
    template<typename F> void sheet(Part part,int m,int n,F sample) {
        int start=int(vertices.size());
        auto idx=[=](int i,int j){return start+i*(n+1)+j;};
        for(int i=0;i<=m;++i) for(int j=0;j<=n;++j)
            vertices.push_back(sample(double(i)/m,2.*j/n-1));
        for(int i=0;i<=m;++i) for(int j=0;j<=n;++j) {
            int a=idx(i,j);
            V du=vertices[idx(std::min(i+1,m),j)].point-vertices[idx(std::max(i-1,0),j)].point;
            V dv=vertices[idx(i,std::min(j+1,n))].point-vertices[idx(i,std::max(j-1,0))].point;
            vertices[a].normal=norm(cross(du,dv));
            if(i<m && j<n) {
                faces.push_back({a,a+1,a+n+1,part});
                faces.push_back({a+1,a+n+2,a+n+1,part});
            }
        }
    }
    void lily(double a,double pitch,double r,double size,int id) {
        V up=tilt(a,pitch), east=radial(a+pi/2), north=cross(up,east);
        V base=up*r-vertical(.39);
        if(id==0) focus=base+up*.56;
        double delay=.52+.105*random01(94+id);
        for(int k=0;k<6;++k){
            double phi=pi*k/3+.37+id*.91;
            V d=east*cos(phi)+north*sin(phi), side=cross(up,d);
            double length=size*(1+.065*sin(3.1*id+1.9*k));
            auto petal=[&](double t,double u){
                double arc=std::max(0.,sin(pi*t));
                double w=(k%2?.247:.327)*pow(arc,.73)*(1.22-.36*t);
                double edge=u*u*(.085+.027*sin(18*t+id+k+u))*arc;
                double fwd=.69*sin(2.28*t)+.045*t-.14*pow(t,5)+edge-.056*arc*abs(u);
                double reach=1.12*pow(t,1.45)+.06*arc+.023*sin(8*t+k)*u;
                V p=base+(up*(fwd-.09*(k%2)*t)+d*reach+side*(u*w))*length;
                V bud=base+(up*(1.12*t)+d*(.16*arc+.045*t)+side*(w*u*.43))*length;
                V pink=blend({182,12,73},{255,101,168},ease(.1,.66,t));
                pink=blend(pink,{255,241,245},ease(.27,.93,abs(u)+.29*t*t));
                pink=blend(pink,{251,255,160},(1-ease(.08,.36,t))*(1-abs(u)*.8));
                pink=pink*(.95+.04*cos(40*u+t*3)+.12*pow(1-abs(u),12));
                double fleck=random01(unsigned(761*id+53*k+int(t*68)*27+int((u+1)*12)));
                if(t>.32 && t<.75 && abs(u)<.7 && fleck<.075) pink=pink*.32;
                return Vertex(p,pink,bud,delay);
            };
            sheet(Lily,34,16,petal);
            for(int j=0;j<3;++j) {
                double t=.57+.32*random01(k*101+11*j+id), u=.86*random01(84*k+16*j+id)-.43;
                auto drop=petal(t,u);
                double radius=.014+.021*random01(k*19+j*46+id);
                sheet(Dew,4,6,[&](double v,double b){
                    V delta=(up*cos(pi*v)+(d*cos(pi*b)+side*sin(pi*b))*sin(pi*v))*radius;
                    return Vertex(drop.point+delta,{255,241,250},drop.closed+delta,delay);
                });
            }
        }
        for(int k=0;k<7;++k){
            double phi=pi*k/3+id;
            V d=east*cos(phi)+north*sin(phi), side=cross(up,d);
            double h=(k==6?1.05:.87+.095*cos(k*4))*size, s=(k==6?0:.29)*size;
            auto rod=[&](double t){return up*(h*t)+d*(s*t*t);};
            sheet(Pollen,9,6,[&](double t,double u){
                V p=rod(t)+(side*sin(pi*u)+d*cos(pi*u))*(.026-.01*t);
                return Vertex(base+p,{249,243,159},base+p*.31,delay);
            });
            sheet(Pollen,7,8,[&](double t,double u){
                V p=rod(1)+(side+d*.62)*(.091*cos(pi*t))+
                    (up*cos(pi*u)+d*sin(pi*u))*(.042*sin(pi*t));
                return Vertex(base+p,k==6?V{244,164,114}:V{215,92,17},base+p*.31,delay);
            });
        }
    }
    void rose(double a,double pitch,double radius,double size,bool ivory){
        V up=tilt(a,pitch), east=radial(a+pi/2), north=cross(up,east);
        V base=up*radius-vertical(.42);
        for(int k=0;k<14;k++){
            double q=(k+1.)/14;
            sheet(Rose,6,12,[&](double t,double u){
                double phi=2.4*k+u*(1.5-.48*q)+a+.34*t;
                double r=.07+.59*q+.25*t*q+.13*pow(t,5)+.095*u;
                double h=.26+(.71-.32*q)*t-.18*u*u+.06*sin(4*u+k)*t;
                V p=base+((east*cos(phi)+north*sin(phi))*r+up*h)*size;
                V c=blend(ivory?V{138,72,45}:V{105,12,45},ivory?V{255,229,183}:V{255,149,155},
                        .12+.76*pow(t,3)+.12*q);
                return Vertex(p,c,blend(base,p,.44),.435);
            });
        }
    }
    // Red garden rose. The outer guard petals unfurl before the inner spiral.
    void redRose(double a,double pitch,double distance,double size,int id) {
        V axis=tilt(a,pitch), east=radial(a+pi/2), north=cross(axis,east);
        V base=axis*distance-vertical(.42);
        if(id==0) focus=base+axis*(.79*size);
        // Support the buds before the petals cover the stems.
        sheet(Leaf,4,8,[&](double t,double u) {
            V stem=blend(vertical(-2.4),base+axis*.18,t);
            return Vertex(stem+(east*cos(pi*u)+north*sin(pi*u))*.05,{63,127,62});
        });
        for(int k=0;k<21;k++) {
            const double q=(k+1.)/21;
            const double angle=id*1.731+k*2.39996;
            const double delay=.44+.14*(1-q)+.055*random01(7+id);
            auto petal=[&](double t,double u) {
                const double roll=pow(t,5);
                const double arc=angle+u*(1.74-.92*q)+.4*t;
                const V out=east*cos(arc)+north*sin(arc);
                double lip=1-u*u;
                double radius=(.045+.67*q)*(.25+.75*sin(1.95*t))
                    +t*(.105*u+.082*q*lip)+roll*(.047+.18*q)*lip;
                double height=t*(1.04-.36*q*q-.23*u*u)+.12*q*sin(pi*t)
                    +roll*(.046*sin(6*u+angle)-.14*q*lip);
                V open=base+(axis*height+out*radius)*size;
                V bud=base+(axis*(t*(1.01-.18*u*u))+
                            out*((.06+.32*q)*sin(2.55*t)+.035*t*u))*size;
                V red=blend({51,2,14},{251,14,42},.08+.83*t*t+.09*sin(angle));
                red=blend(red,{255,142,120},(.59+.28*lip)*ease(.82,1,t));
                return Vertex(open,red*(.9+.10*cos(4*u+angle)),bud,delay);
            };
            sheet(Rose,10,16,petal);
            if(k==9 || k==15 || k==19) {
                const Vertex drop=petal(.94,.9*random01(id*23+k)-.45);
                sheet(Dew,4,6,[&](double t,double u) {
                    V d=(axis*cos(pi*t)+(east*cos(pi*u)+north*sin(pi*u))*sin(pi*t))*.027;
                    return Vertex(drop.point+d,{255,235,230},drop.closed+d,delay);
                });
            }
        }
    }
    explicit Model(Arrangement kind);
};
} // namespace

namespace {
Model::Model(Arrangement kind) {
    vertices.reserve(88000);
    faces.reserve(150000);
    if(kind==Arrangement::Roses) {
        redRose(0,0,1.50,.98,15);
        for(int i=0;i<6;i++)
            redRose(pi+.12+tau*i/6,.73,1.66,.94+.05*cos(i*5.),i);
        for(int i=0;i<9;i++)
            redRose(.43+tau*i/9,1.33,1.75,.91+.06*sin(i*7.),i+6);
    } else {
        for(int i=0;i<3;i++) lily(pi+tau*i/3+.12,.5,1.67,1.07,i);
        for(int i=0;i<6;i++) lily(tau*i/6+.52,1.19,1.86,1+.07*cos(i*9),3+i);
        rose(0,0,1.82,.52,true);
        for(int i=0;i<8;i++) rose(tau*i/8,.53,1.55,.53,i%2==1);
        for(int i=0;i<9;i++) rose(tau*i/9+.26,.84,1.84,.42+.052*cos(i*8),i%3==2);
        for(int i=0;i<6;i++) rose(tau*i/6,1.38,1.96,.43,i%2==1);
    }

    // Curled leaves, with a crease along the central vein.
    for(int i=0;i<28;++i){
        double a=tau*i/28+.16*sin(2*i);
        V d=radial(a), side=radial(a+pi/2);
        double len=1.76+1.06*random01(i+61), h=1.04+1.69*random01(i+100);
        if(kind==Arrangement::Roses) { len*=.82; h*=.85; }
        sheet(Leaf,18,8,[&](double t,double u){
            double w=sin(pi*t);
            V p=d*(.33+len*t)+vertical(-1.78+h*t+.49*w+.076*abs(u)*w)
                +side*(w*(.32*u+.39*sin(i*4)));
            V c=blend({12,51,45},{120,186,84},.78*t+.22*cos(i));
            return Vertex(p,c*(u==0?1.38:.91+.15*u));
        });
    }
    // Two concentric collars of pleated paper. Offset corners break the silhouette.
    for(int j=0;j<2;++j) for(int i=0;i<9;++i){
        double a=tau*i/9+.36*j;
        sheet(Wrap,25,20,[=](double t,double u){
            double angle=a+.431*u+.23*t;
            double fold=.115*cos(6*u+.55)+.052*sin(12*u-2*t+i);
            double r=.34+(1.59+.46*j)*t+fold*t+.18*t*u;
            double h=-2.75+(2.39-.48*j+.47*abs(u)+.32*u+.16*cos(4*i))*t;
            V c=blend({120,34,71},{252,167,190},.28+.44*t+.19*cos(6*u)+.1*j);
            if(t>.96 || abs(u)>.97) c={255,204,204};
            return Vertex(radial(angle)*r+vertical(h),c);
        });
    }
    sheet(Wrap,17,138,[](double t,double u){
        double a=pi*u;
        double flare=.42+.55*t+.113*sin(12*a+t)+.096*cos(7*a);
        V c=blend({139,42,83},{255,167,182},.48+.3*cos(12*a)+.19*t);
        return Vertex(radial(a+.16*t)*flare+vertical(-2.62-t*(1.92+.24*cos(7*a))),c);
    });
    sheet(Ribbon,5,54,[](double t,double u){
        return Vertex(radial(pi*u)*(.525+.025*sin(3*pi*t))+vertical(-2.87+.34*t),{250,191,170});
    });
    for(double sign:{-1.,1.}){
        sheet(Ribbon,36,7,[=](double t,double u){
            double a=t*tau;
            double r=sin(t*pi);
            V p={sign*(.06+1.18*r+.11*r*u),-2.71+.31*r+.27*sin(a)+.105*u*cos(a),.55+.36*r-.20*sin(a)+.12*u*sin(a)};
            return Vertex(p,blend({185,93,108},{255,230,201},.63+.3*cos(a)+.15*u));
        });
        sheet(Ribbon,30,8,[=](double t,double u){
            V p={sign*(.09+1.04*t+.21*sin(5*t)+.155*u*cos(t*7)),
                -2.73-1.57*t+.17*sign*t+.135*abs(u)*pow(t,8),
                .74+.21*t+.18*sin(5*t)+.12*u*sin(7*t)};
            return Vertex(p,blend({200,123,118},{255,237,213},.68+.25*sin(11*t)+.12*u));
        });
    }
    sheet(Ribbon,14,20,[](double t,double u){
        return Vertex({.225*sin(t*pi)*cos(pi*u),-2.68+.205*cos(t*pi),.77+.20*sin(t*pi)*sin(pi*u)},
            {255,218,184});
    });
}

// Small bitmap characters let the same code texture run without system fonts.
using Glyph = std::array<unsigned char,7>;
constexpr Glyph font[]={
    {0,0,0,0,0,0,0}, {12,4,4,4,4,4,14}, {4,0,12,4,4,4,14}, // space l i
    {0,0,17,17,15,1,14}, {16,16,30,17,17,17,30}, {0,0,14,17,17,17,14}, // y b o
    {0,0,30,17,17,17,30}, {0,0,14,17,31,16,14}, {0,0,22,25,16,16,16}, // p e r
    {0,0,14,16,14,1,30}, {0,0,14,1,15,17,15}, {6,8,8,28,8,8,8}, // s a f
    {2,4,8,8,8,4,2}, {8,4,2,2,2,4,8}, {0,0,17,17,21,21,10}, // ( ) w
    {0,0,30,17,17,17,17}, {0,0,26,21,21,21,21}, {0,14,17,21,17,14,0}, // n m 0
    {0,4,12,4,4,4,14}, {0,0,0,0,0,4,8}, {0,0,4,0,0,4,0}, // 1 , :
    {14,17,21,27,22,16,14}, {0,4,4,31,4,4,0}, {0,0,4,0,4,4,8} // @ + ;
};
constexpr const char* patterns[]={" ","\1\2\1\3\14\15\4\1\5\5\21","\10\5\11\7\14\15",
    "\1\7\12\13\24\27","\6\12\6\7\10\25","\10\2\4\4\5\20","\22\23","\26"};
int glyph(Part part,int x,int y) {
    constexpr int lengths[]={1,11,6,6,6,6,2,1};
    return patterns[part][(x+y*7)%lengths[part]];
}

struct Camera {
    V right,up,eye,center;
    double scale;
    Camera(double time,V focus) {
        // Accelerate only once, then loop with continuous angular velocity.
        double dt=std::max(0.,time-intro);
        double turn=(dt<.8 ? dt*dt/1.6 : dt-.4)/revolution;
        double phase=turn-std::floor(turn);
        double zoom=ease(.18,.43,phase)*(1-ease(.57,.83,phase));
        double a=.12+tau*phase+.68*sin(phase*tau);
        double elevation=.402+.134*zoom;
        eye=tilt(a,pi/2-elevation);
        right=radial(a+pi/2);
        up=cross(eye,right);
        center=blend(vertical(-1.14+.032*sin(time*1.51)),focus,zoom);
        scale=width/6.65*(1+1.07*zoom);
    }
    Screen project(V p,V color,V normal) const {
        V d=p-center;
        double z=dot(d,eye), k=scale/(1-z/24);
        double nx=dot(right,normal), ny=dot(up,normal), nz=dot(eye,normal);
        double light=.58+.58*abs(.71*nz-.41*nx+.57*ny)+.06*ny;
        return {{cols*.5+k*dot(right,d)/6,rows*.5-k*dot(up,d)/8,z},color*light};
    }
};
} // namespace



namespace {
// Coordinates for the butterfly and the particles are in display pixels.
V flight(double seconds) {
    double t=seconds/3.86;
    double angle=t*1.34*tau-.18;
    return {width*(.5+.267*sin(angle)*(.68+.32*sin(pi*t))),
            height*(.875-.985*t+.033*sin(angle*2)),0};
}

struct Spark {
    double start,finish;
    V origin,bend,tint;
    explicit Spark(unsigned id) {
        double wave=1.-double(id/cols)/rows;
        start=.03+2.74*wave+.31*random01(id+480);
        finish=start+.54+.39*random01(id+9301);
        origin=flight(start);
        bend={520*random01(id+312)-260,240*random01(id+7324)-165,0};
    }
};

// The depth buffer is one sample per character, independent of the OS font.
void triangle(Cell* cells,Screen a,Screen b,Screen c,Part part) {
    V u=b.p-a.p,v=c.p-a.p;
    double det=u.x*v.y-u.y*v.x;
    if(abs(det)<1.e-8) return;
    int left=std::max(0,int(std::ceil(std::min({a.p.x,b.p.x,c.p.x})-.5)));
    int top=std::max(0,int(std::ceil(std::min({a.p.y,b.p.y,c.p.y})-.5)));
    int right=std::min(cols-1,int(std::floor(std::max({a.p.x,b.p.x,c.p.x})-.5)));
    int bottom=std::min(rows-1,int(std::floor(std::max({a.p.y,b.p.y,c.p.y})-.5)));
    if(left>right || top>bottom) return;
    double inv=1/det;
    for(int y=top;y<=bottom;y++) {
        double dy=y+.5-a.p.y, dx=left+.5-a.p.x;
        double s=(dx*v.y-dy*v.x)*inv,t=(dy*u.x-dx*u.y)*inv;
        for(int x=left;x<=right;x++,s+=v.y*inv,t-=u.y*inv) {
            if(s< -1.e-7 || t< -1.e-7 || s+t>1.0000001) continue;
            Cell& cell=cells[y*cols+x];
            double depth=a.p.z+s*u.z+t*v.z;
            if(depth>cell.depth) {
                cell={depth,a.c+(b.c-a.c)*s+(c.c-a.c)*t,part};
            }
        }
    }
}

struct Canvas {
    std::vector<Pixel> pixels=std::vector<Pixel>(width*height);
    void light(int x,int y,V color) {
        if(unsigned(x)>=width || unsigned(y)>=height) return;
        auto& p=pixels[y*width+x];
        p=pixel(unpack(p)+color);
    }
    void glow(V p,double radius,V color) {
        int top=std::max(0,int(p.y-radius)), bottom=std::min(height-1,int(p.y+radius));
        int left=std::max(0,int(p.x-radius)), right=std::min(width-1,int(p.x+radius));
        double inv=1/(radius*radius);
        for(int y=top;y<=bottom;y++) for(int x=left;x<=right;x++) {
            double a=1-((x-p.x)*(x-p.x)+(y-p.y)*(y-p.y))*inv;
            if(a>0) light(x,y,color*(a*a*a));
        }
    }
    void letter(int x,int y,Part part,V color) {
        const auto& mark=font[glyph(part,x,y)];
        Pixel bright=pixel(color*1.58), mid=pixel(color*.66), dim=pixel(color*.32);
        Pixel* start=&pixels[y*8*width+x*6];
        for(int j=0;j<8;j++) {
            unsigned row=j<7?mark[j]:0;
            unsigned edge=(row<<1)|(row>>1)|(j?mark[j-1]:0)|(j<6?mark[j+1]:0);
            for(int i=0;i<6;i++) {
                unsigned bit=32u>>i;
                start[j*width+i]=(row&bit)?bright:((edge&bit)?mid:dim);
            }
        }
    }
    // Two pairs of curved wings, hinged at the thorax. Texture is evaluated
    // on the wing before foreshortening, so the veins move with it.
    void butterfly(double time) {
        V origin=flight(time);
        double angle=.46*cos(1.34*tau*time/3.86-.18);
        double ca=cos(angle),sa=sin(angle);
        double beat=.5-.5*cos(5.1*tau*time);
        double fold=.19+1.10*beat*beat;
        double size=138+15*sin(4.1*time);
        auto point=[&](double x,double y) {
            return origin+V{x*ca-y*sa,x*sa+y*ca,0}*size;
        };
        glow(origin,1.64*size,{4,20,40});
        for(int sign:{-1,1}) {
            double tilt=fold+sign*.10*sin(4*time);
            for(int wing=0;wing<2;wing++) {
                for(int i=0;i<=190;i++) {
                    double t=i/190.;
                    double r=(wing?1.03:.73)*t;
                    double center=wing?-.11-.55*t+.09*sin(pi*t):.08+.39*t;
                    double w=(wing?.387:.351)*pow(std::max(0.,sin(pi*t)),.54);
                    for(int j=-68;j<=68;j++) {
                        double v=j/68., y=center+w*v;
                        double arc=std::atan2(y,r+.015);
                        double stripe=sin((arc+.18*t*t)*(wing?17:14));
                        double rim=std::max(abs(v),t);
                        V ink=blend({25,60,197},{44,224,255},.45+.38*cos(5*t+v)+.16*stripe);
                        ink=blend(ink,{9,23,75},.85*ease(.79,.93,rim)+.36*(1-ease(.04,.13,abs(stripe))));
                        if(rim>.96) ink={85,170,255};
                        if(rim>.80 && rim<.90 && cos(39*arc-3*t)>.72) ink={214,252,255};
                        double x=sign*r*cos(tilt);
                        V p=point(x,y-.23*r*sin(tilt));
                        int px=int(p.x),py=int(p.y);
                        if(unsigned(px)<width && unsigned(py)<height)
                            pixels[py*width+px]=pixel(ink*(.78+.30*sin(tilt+2*t)));
                    }
                }
            }
            for(int j=0;j<=62;j++) {
                double t=j/62.;
                V p=point(sign*(.03+.165*t*t),-.19-.24*t);
                glow(p,2.1,{64,137,200});
                if(j==62) glow(p,5,{167,232,255});
            }
        }
        for(int j=-26;j<36;j++) {
            double t=j/36.;
            glow(point(0,.36*t),size*(.068-.036*t*t),{16,41,78});
        }
        glow(point(0,-.20),size*.079,{161,239,255});
    }
};
} // namespace

struct Bouquet::Scene {
    Model model;
    Canvas canvas;
    std::vector<Screen> projected=std::vector<Screen>(model.vertices.size());
    std::vector<Cell> cells=std::vector<Cell>(cols*rows);
    std::vector<Spark> sparks;
    explicit Scene(Arrangement kind) : model(kind) {
        sparks.reserve(cols*rows);
        for(unsigned i=0;i<cols*rows;i++) sparks.emplace_back(i);
        // Sample the receiving surface at arrival, so each particle keeps
        // its colour and path even while a bud moves behind another.
        for(int slice=0;slice<6;slice++) {
            geometry(2.30+.30*slice);
            for(size_t i=0;i<sparks.size();i++) {
                auto& s=sparks[i];
                if(std::clamp(int((s.finish-2.15)/.30),0,5)==slice)
                    s.tint=cells[i].color;
            }
        }
    }
    void geometry(double time) {
        Camera camera(time,model.focus);
        std::fill(cells.begin(),cells.end(),Cell{});
        for(size_t i=0;i<projected.size();i++) {
            auto& vertex=model.vertices[i];
            V p=vertex.point;
            if(vertex.bloom>=0 && time<intro)
                p=blend(vertex.closed,p,ease(vertex.bloom,1,time/intro));
            projected[i]=camera.project(p,vertex.color,vertex.normal);
        }
        for(const Face& f:model.faces)
            triangle(cells.data(),projected[f.a],projected[f.b],projected[f.c],f.part);
    }
    void paint(double time) {
        std::fill(canvas.pixels.begin(),canvas.pixels.end(),0xff06050au);
        for(int y=0;y<rows;y++) for(int x=0;x<cols;x++) {
            int i=y*cols+x;
            auto& cell=cells[i];
            if(cell.part==Air) continue;
            double arrival=sparks[i].finish;
            if(time<arrival) continue;
            double shade=1;
            if(x>0 && cells[i-1].depth>cell.depth+.09) shade*=.79;
            if(y>0 && cells[i-cols].depth>cell.depth+.09) shade*=.78;
            V c=cell.color*shade;
            if(cell.part==Dew) c=blend(c,{231,255,255},.76);
            if(time<arrival+.21) c=blend({255,228,247},c,ease(arrival,arrival+.21,time));
            canvas.letter(x,y,cell.part,c);
        }
        for(int i=0;i<cols*rows;i++) {
            if(cells[i].part!=Dew) continue;
            double t=time-sparks[i].finish;
            if(t<=0) continue;
            double flare=std::max(0.,sin(time*2.1+.27*(i%cols)+.38*(i/cols))-.70)/.30;
            V p={6.*(i%cols)+3,8.*(i/cols)+4,0};
            if(flare>0) canvas.glow(p,11+5*flare,V{115,176,214}*flare);
        }
    }
    void formation(double time) {
        for(int i=0;i<cols*rows;i++) {
            const auto& spark=sparks[i];
            if(time<spark.start || time>=spark.finish || spark.tint.x==0) continue;
            double t=(time-spark.start)/(spark.finish-spark.start);
            V dest={6.*(i%cols)+3,8.*(i/cols)+4,0};
            V p=blend(spark.origin,dest,ease(0,1,t))+spark.bend*(4*t*(1-t));
            V c=blend({61,164,255},spark.tint,ease(.10,.72,t));
            canvas.glow(p,2.9+2.8*random01(68+i),c*(.89+.33*t));
        }
        for(int i=0;i<230;i++){
            double age=random01(i+181)*.66;
            if(time<age) continue;
            V p=flight(time-age)+V{325*(random01(i+295)-.5),135*random01(i+661),0}*age;
            canvas.glow(p,2+9*random01(i+11),V{72,182,250}*(1-age/.66));
        }
        canvas.butterfly(time);
    }
    const Pixel* render(double time) {
        geometry(time);
        paint(time);
        if(time<intro) formation(time);
        return canvas.pixels.data();
    }
};

Bouquet::Bouquet(Arrangement kind):scene(std::make_unique<Scene>(kind)){}
Bouquet::~Bouquet()=default;
const Pixel* Bouquet::draw(double seconds) { return scene->render(std::max(0.,seconds)); }
} // namespace fro
