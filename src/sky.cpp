// Skybox for aphelion: starfield, nebula band, fractured crescent moon, sun.
// Output: gfx/env/aphelion{rt,lf,ft,bk,up,dn}.tga (24-bit, uncompressed)
#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
struct V{double x,y,z;}; static V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static V operator*(V a,double k){return{a.x*k,a.y*k,a.z*k};}
static double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V nrm(V a){return a*(1/sqrt(dot(a,a)));}
static unsigned h3(int x,int y,int z){unsigned h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;h^=h>>16;h*=2246822519u;return h^(h>>13);}
static double rnd(int x,int y,int z){return h3(x,y,z)/4294967295.0;}
static double noise(V p){int X=floor(p.x),Y=floor(p.y),Z=floor(p.z);double fx=p.x-X,fy=p.y-Y,fz=p.z-Z;auto s=[](double t){return t*t*(3-2*t);};fx=s(fx);fy=s(fy);fz=s(fz);double r=0;
 for(int i=0;i<8;i++){int a=i&1,b=i>>1&1,c=i>>2&1;r+=rnd(X+a,Y+b,Z+c)*(a?fx:1-fx)*(b?fy:1-fy)*(c?fz:1-fz);}return r;}
static double fbm(V p,int o){double r=0,a=.5;while(o--){r+=a*noise(p);p=p*2.03+V{1.7,9.2,3.3};a*=.5;}return r;}
static V moonC=nrm({-.16,.93,.30}), sunD=nrm({.45,-.35,.82});
static V shade(V d){
  V c{2,3,7};
  V ax=nrm({.35,.25,.9}); double b=dot(d,ax), w=fbm(d*3+V{5,5,5},5);
  double band=exp(-pow((b+(w-.5)*.55)/.23,2)); double f=fbm(d*6+V{11,3,7},6);
  c=c+V{34,24,78}*(band*f*1.3)+V{14,58,84}*(band*pow(fbm(d*4+V{2,8,1},5),2)*2.1);
  c=c+V{80,30,66}*(band*pow(std::max(0.0,fbm(d*5+V{31,8,1},5)-.42),1.0)*1.7);
  for(int L=0;L<3;L++){double s=L==0?38:L==1?70:120;V p=d*s;int X=floor(p.x),Y=floor(p.y),Z=floor(p.z);
    for(int i=-1;i<2;i++)for(int j=-1;j<2;j++)for(int k=-1;k<2;k++){int a=X+i,bb=Y+j,e=Z+k;if(rnd(a+L*997,bb,e)>(.016+.03*band))continue;
      V q=nrm(V{a+rnd(a,bb+51,e),bb+rnd(a,bb,e+77),e+rnd(a+13,bb,e)});double ang=acos(std::min(1.0,dot(q,d)));double m=rnd(a+5,bb+6,e+7);
      double sz=(L==0?.0048:.0034);double I=exp(-ang*ang/(sz*sz)*1.6)*(L==0?330:L==1?190:120)*(.35+m*m);double t=rnd(a+9,bb,e);
      c=c+V{I*(t>.6?1:.8),I*.92,I*(t<.45?1.1:.78)};}}
  double sa=acos(std::min(1.0,dot(d,sunD)));c=c+V{255,244,226}*(sa<.035?1.4:0)+V{190,180,200}*(.9*exp(-sa*13))+V{70,74,110}*(.8*exp(-sa*3.6));
  // moon with a fracture and debris
  V u=nrm(cross(moonC,V{0,0,1})),v=cross(u,moonC);double R=.40;double mx=dot(d,u)/dot(d,moonC),my=dot(d,v)/dot(d,moonC);
  if(dot(d,moonC)>.5){auto body=[&](double cx,double cy,double r,double ph,bool main){double X=(mx-cx)/r,Y=(my-cy)/r,rr=X*X+Y*Y;if(rr>=1)return;
      if(main){double cut=X*.72+Y*.69-.50+(noise({X*5,Y*5,2})-.5)*.34;if(cut>0)return;}
      double Z=sqrt(1-rr);V n=nrm(V{X,Y,Z});V L=nrm({.80,.42,.30});double l=std::max(0.0,dot(n,L));
      V sp=n*3.1+V{ph,ph,ph};double t=fbm(sp,6),cr=fbm(sp*2.7,4);double alb=70+150*t-(cr>.55?36:0);
      double glow=0;if(main){double cut=X*.72+Y*.69-.50+(noise({X*5,Y*5,2})-.5)*.34;glow=exp(cut*16);}
      double k=pow(l,.8)*1.15+.035;double e=std::min(1.0,(1-rr)*r*60);
      V o{alb*k*.94+glow*255,alb*k*.97+glow*110,alb*k*1.05+glow*36};c=c*(1-e)+o*e;};
    body(0,0,R,3,true);
    for(int i=0;i<46;i++){double a=.765+(rnd(i,1,1)-.5)*1.9,dd=R*(.62+rnd(i,2,2)*1.15);body(cos(a)*dd,sin(a)*dd,R*(.012+.085*pow(rnd(i,3,3),3)),i*3.1,false);}
    double rr=sqrt(mx*mx+my*my)/R;if(rr>1)c=c+V{60,84,120}*(.35*exp(-(rr-1)*9)*std::max(0.0,.5+.5*(mx*.8+my*.5)/R));}
  return c;}
int main(int n,char**a){std::string out=a[1];const int S=256,SS=3;
  struct F{const char*s;V f,r,u;};F fs[6]={ // GoldSrc orientation
   {"rt",{1,0,0},{0,-1,0},{0,0,1}},{"lf",{-1,0,0},{0,1,0},{0,0,1}},{"bk",{0,1,0},{1,0,0},{0,0,1}},{"ft",{0,-1,0},{-1,0,0},{0,0,1}},
   {"up",{0,0,1},{0,-1,0},{-1,0,0}},{"dn",{0,0,-1},{0,-1,0},{1,0,0}}};
  for(auto&f:fs){std::vector<unsigned char>b;b.reserve(S*S*3);
    for(int y=S-1;y>=0;y--)for(int x=0;x<S;x++){V c{0,0,0};for(int i=0;i<SS*SS;i++){double X=(x+(i%SS+.5)/SS)/S*2-1,Y=1-(y+(i/SS+.5)/SS)/S*2;
        V q=shade(nrm(f.f+f.r*X+f.u*Y));c=c+V{std::min(q.x,255.),std::min(q.y,255.),std::min(q.z,255.)};}
      c=c*(1./(SS*SS));for(double v:{c.z,c.y,c.x})b.push_back((unsigned char)std::clamp(v,0.,255.));}
    unsigned char h[18]={0,0,2,0,0,0,0,0,0,0,0,0,(unsigned char)(S&255),(unsigned char)(S>>8),(unsigned char)(S&255),(unsigned char)(S>>8),24,0};
    FILE*o=fopen((out+f.s+".tga").c_str(),"wb");fwrite(h,1,18,o);fwrite(b.data(),1,b.size(),o);fclose(o);}
}
