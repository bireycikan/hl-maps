// Independent checker for the generated .map: validates brushes, simulates GoldSrc player
// movement (port of the relevant parts of pm_shared.c) and ray-traces preview images.
#define _USE_MATH_DEFINES   // M_PI on MSVC
#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <thread>
#include <atomic>
#include <functional>
using namespace std;
struct V{double x=0,y=0,z=0;double&operator[](int i){return i==0?x:i==1?y:z;}double operator[](int i)const{return i==0?x:i==1?y:z;}};
V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}V operator*(V a,double k){return{a.x*k,a.y*k,a.z*k};}V mul(V a,V b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}double len(V a){return sqrt(dot(a,a));}V nrm(V a){return a*(1/len(a));}
struct Img{int w=0,h=0;vector<unsigned char>d;};map<string,Img>texs;
struct Side{V n;double d;V u,v;double ou,ov,su,sv;string tex;Img*img;};
struct Brush{vector<Side>s;V lo,hi;int ent;vector<V>verts;bool sky=false,clip=false,trig=false;};
struct Ent{map<string,string>kv;vector<int>b;string c(){return kv["classname"];}V org(){V o;sscanf(kv["origin"].c_str(),"%lf %lf %lf",&o.x,&o.y,&o.z);return o;}};
vector<Ent>E;vector<Brush>B;int errors=0;
void err(const string&m){printf("  ERROR %s\n",m.c_str());errors++;}
string fileName(string n){string r;for(char c:n){if(c=='~')r+="T_";else if(c=='+')r+="P_";else if(c=='{')r+="M_";else r+=c;}return r;}
Img*loadTex(const string&dir,const string&n){auto it=texs.find(n);if(it!=texs.end())return&it->second;Img im;ifstream f(dir+"/"+fileName(n)+".ppm",ios::binary);if(!f){err("missing texture "+n);return&(texs[n]=im);}string m;int mx;f>>m>>im.w>>im.h>>mx;f.get();im.d.resize(im.w*im.h*3);f.read((char*)im.d.data(),im.d.size());return&(texs[n]=im);}
void parse(const char*p,const string&td){ifstream f(p);string l;int depth=0;while(getline(f,l)){if(l=="{"){depth++;if(depth==1)E.push_back({});else{B.push_back({});B.back().ent=E.size()-1;E.back().b.push_back(B.size()-1);}}
  else if(l=="}")depth--;else if(depth==1){size_t a=l.find('"',1),b=l.find('"',a+1),c=l.rfind('"');string k=l.substr(1,a-1),v=l.substr(b+1,c-b-1);if(E.back().kv.count(k))err("duplicate key "+k);E.back().kv[k]=v;}
  else{V q[3];Side s;char tx[64];double rot;int n=sscanf(l.c_str(),"( %lf %lf %lf ) ( %lf %lf %lf ) ( %lf %lf %lf ) %63s [ %lf %lf %lf %lf ] [ %lf %lf %lf %lf ] %lf %lf %lf",&q[0].x,&q[0].y,&q[0].z,&q[1].x,&q[1].y,&q[1].z,&q[2].x,&q[2].y,&q[2].z,tx,&s.u.x,&s.u.y,&s.u.z,&s.ou,&s.v.x,&s.v.y,&s.v.z,&s.ov,&rot,&s.su,&s.sv);
    if(n!=21){err("bad face line: "+l);continue;}s.n=nrm(cross(q[0]-q[1],q[2]-q[1]));s.d=dot(s.n,q[1]);s.tex=tx;s.img=loadTex(td,tx);if(fabs(dot(nrm(cross(s.u,s.v)),s.n))<.5)err("texture axis perpendicular to face "+l);B.back().s.push_back(s);}}}
void finish(){for(size_t i=0;i<B.size();i++){auto&b=B[i];for(size_t x=0;x<b.s.size();x++)for(size_t y=x+1;y<b.s.size();y++)for(size_t z=y+1;z<b.s.size();z++){V a=b.s[x].n,c=b.s[y].n,e=b.s[z].n;double D=dot(a,cross(c,e));if(fabs(D)<1e-6)continue;V p=(cross(c,e)*b.s[x].d+cross(e,a)*b.s[y].d+cross(a,c)*b.s[z].d)*(1/D);bool in=true;for(auto&s:b.s)if(dot(s.n,p)>s.d+.05)in=false;if(in)b.verts.push_back(p);}
  if(b.verts.size()<4){err("degenerate brush "+to_string(i)+" in "+E[b.ent].c()+" "+b.s[0].tex);continue;}
  b.lo=b.hi=b.verts[0];for(V p:b.verts)for(int k=0;k<3;k++){b.lo[k]=min(b.lo[k],p[k]);b.hi[k]=max(b.hi[k],p[k]);}
  for(auto&s:b.s){int c=0;for(V p:b.verts)if(fabs(dot(s.n,p)-s.d)<.05)c++;if(c<3)err("face without area "+s.tex);}
  for(int k=0;k<3;k++)if(b.hi[k]>4000||b.lo[k]<-4000)err("brush out of world");
  for(auto&s:b.s){if(s.tex=="sky")b.sky=true;if(s.tex=="CLIP")b.clip=true;if(s.tex=="AAATRIGGER")b.trig=true;}}}
bool isSolidEnt(Ent&e){string c=e.c();return c=="worldspawn"||c=="func_detail"||c=="func_wall"||c=="func_button"||c=="func_healthcharger"||c=="func_recharge"||(c=="func_wall_toggle"&&e.kv["spawnflags"]!="1");}
// ---------------------------------------------------------------- movement
struct Hull{vector<pair<V,double>>p;V lo,hi;};vector<Hull>H;const V EXT{16,16,36};
void buildHulls(bool field){H.clear();for(auto&b:B){if(b.trig||!isSolidEnt(E[b.ent]))continue;if(!field&&E[b.ent].c()=="func_wall_toggle")continue;Hull h;auto add=[&](V n,double d){h.p.push_back({n,d+fabs(n.x)*EXT.x+fabs(n.y)*EXT.y+fabs(n.z)*EXT.z});};for(auto&s:b.s)add(s.n,s.d);
   for(int k=0;k<3;k++){V n;n[k]=1;add(n,b.hi[k]);n[k]=-1;add(n,-b.lo[k]);}h.lo=b.lo-EXT;h.hi=b.hi+EXT;H.push_back(h);}}
struct Tr{double f=1;V end,n;bool start=false;};
Tr trace(V a,V b){Tr t;V d=b-a;for(auto&h:H){bool skip=false;for(int k=0;k<3;k++)if(max(a[k],b[k])<h.lo[k]-1||min(a[k],b[k])>h.hi[k]+1)skip=true;if(skip)continue;double in=-1,out=1;V n;bool so=true,miss=false;for(auto&p:h.p){double d1=dot(p.first,a)-p.second,d2=dot(p.first,b)-p.second;if(d1>0)so=false;if(d1>0&&d2>=d1){miss=true;break;}if(d1<=0&&d2<=0)continue;if(d1>d2){double f=(d1-.03125)/(d1-d2);if(f>in){in=f;n=p.first;}}else{double f=(d1+.03125)/(d1-d2);out=min(out,f);}}
   if(miss)continue;if(so){t.start=true;continue;}if(in<out&&in>-1&&in<t.f){t.f=max(0.,in);t.n=n;}}t.end=a+d*t.f;return t;}
bool stuck(V o){return trace(o,o).start;}
struct Trig{Hull h;string c;double val;V dir;};vector<Trig>TR;
struct P{V o,v;bool g=false;double grav=1;double push=0;V base;V lastBase;bool dead=false;double fall=0;};
void touch(P&p,bool breach){p.push=0;p.base=V{};for(auto&t:TR){bool in=true;for(auto&q:t.h.p)if(dot(q.first,p.o)>q.second){in=false;break;}if(!in)continue;if(t.c=="push"){if(t.dir.z>0)p.push+=t.val;else p.base=p.base+t.dir*t.val;}if(t.c=="bpush"&&breach)p.push+=t.val;if(t.c=="grav")p.grav=t.val;if(t.c=="void")p.dead=true;}}
void cat(P&p){if(p.v.z>180){p.g=false;return;}Tr t=trace(p.o,p.o-V{0,0,2});if(t.f==1||t.n.z<.7)p.g=false;else{p.g=true;if(!t.start)p.o=t.end;}}
void fly(P&p,double dt){double left=dt;V orig=p.v;vector<V>pl;for(int i=0;i<4&&len(p.v)>0;i++){Tr t=trace(p.o,p.o+p.v*left);if(t.f>0){p.o=t.end;}if(t.f==1)return;left-=left*t.f;pl.push_back(t.n);V v;bool ok=false;for(auto&n:pl){v=p.v-n*dot(p.v,n);ok=true;for(auto&m:pl)if(dot(v,m)<-1e-6)ok=false;if(ok)break;}if(!ok){if(pl.size()!=2){p.v={};return;}V d=cross(pl[0],pl[1]);double l=len(d);if(l<1e-6){p.v={};return;}d=d*(1/l);v=d*dot(d,p.v);}p.v=v;if(dot(p.v,orig)<=0){p.v={};return;}}}
void step(P&p,V wish,bool jump,bool breach){const double dt=.01;V bv=p.base;if(len(bv)==0&&len(p.lastBase)>0)p.v=p.v+p.lastBase;p.lastBase=bv;cat(p);V w{wish.x,wish.y,0};double ws=len(w)>0?270:0;if(ws)w=nrm(w);
  p.v.z-=p.grav*800*.5*dt;p.v.z+=p.push*dt;
  if(jump&&p.g){p.g=false;p.v.z=sqrt(2*800*45.);p.v.z-=p.grav*800*.5*dt;}
  auto acc=[&](double cap,double a){double add=min(ws,cap)-dot(p.v,w);if(add<=0||!ws)return;p.v=p.v+w*min(add,a*dt*ws);};
  if(p.g){p.v.z=0;double s=len(p.v);if(s>.1){double ns=max(0.,s-max(s,100.)*4*dt);p.v=p.v*(ns/s);}acc(1e9,10);p.v.z=0;V o=p.o,v=p.v;Tr t=trace(p.o,p.o+p.v*dt);if(t.f==1)p.o=t.end;else{P a=p;fly(a,dt);P b=p;Tr u=trace(b.o,b.o+V{0,0,18});b.o=u.end;fly(b,dt);Tr dn=trace(b.o,b.o-V{0,0,18});if(dn.f<1&&dn.n.z>=.7){b.o=dn.end;V da=a.o-o,db=b.o-o;p=(da.x*da.x+da.y*da.y>db.x*db.x+db.y*db.y)?a:b;}else p=a;}}
  else{acc(30,10);p.v=p.v+bv;fly(p,dt);p.v=p.v-bv;}
  bool was=p.g;double vz=p.v.z;cat(p);if(!p.g)p.v.z-=p.grav*800*.5*dt;else{if(!was)p.fall=max(p.fall,-vz);p.v.z=0;}touch(p,breach);}
typedef function<void(P&,double,V&,bool&)>Ctl;
P run(V s,double T,Ctl c,bool br=false,bool log=false){P p;p.o=s;touch(p,br);for(double t=0;t<T&&!p.dead;t+=.01){V w;bool j=false;c(p,t,w,j);step(p,w,j,br);if(log&&fmod(t,.1)<.01)printf("   t=%.2f  %.0f %.0f %.0f v=%.0f,%.0f,%.0f g=%d\n",t,p.o.x,p.o.y,p.o.z-36,p.v.x,p.v.y,p.v.z,p.g);}return p;}
void expect(const char*n,bool ok,P p){printf("  %-52s %s  (%.0f %.0f %.0f, fall %.0f)\n",n,ok?"ok":"FAIL",p.o.x,p.o.y,p.o.z-36,p.fall);if(!ok)errors++;}
void physics(){buildHulls(true);for(auto&b:B)if(b.trig){Ent&e=E[b.ent];Trig t;string c=e.c();Hull h;for(auto&s:b.s)h.p.push_back({s.n,s.d+fabs(s.n.x)*16+fabs(s.n.y)*16+fabs(s.n.z)*36});t.h=h;t.c=c=="trigger_gravity"?"grav":c=="trigger_push"?(e.kv.count("targetname")?"bpush":"push"):e.kv.count("targetname")?"":"void";if(e.kv.count("angles")){double a=0,y=0;sscanf(e.kv["angles"].c_str(),"%lf %lf",&a,&y);a*=M_PI/180;y*=M_PI/180;t.dir={cos(a)*cos(y),cos(a)*sin(y),-sin(a)};if(fabs(t.dir.z)<.01)t.dir.z=0;}t.val=atof(e.kv[c=="trigger_gravity"?"gravity":"speed"].c_str());TR.push_back(t);}
  puts("player movement:");auto steer=[](P&p,V t){V d=t-p.o;d.z=0;V w=d-V{p.v.x,p.v.y,0}*.35;w.z=0;return len(w)<3?V{}:w;};if(getenv("LOG"))run({450.,0,229},2.5,[&](P&p,double,V&w,bool&){w={1,0,0};},false,true);
  for(int s:{1,-1}){const char*n=s>0?"east":"west";char m[99];
    P p=run({s*450.,0,37},4,[&](P&p,double,V&w,bool&){w={p.o.z>384+37?-1.*s:1.*s,0,0};if(p.g&&p.o.z>400)w={};});snprintf(m,99,"lift %s: pit level -> upper deck",n);expect(m,p.g&&fabs(p.o.z-420)<3,p);
    p=run({s*450.,0,229},4,[&](P&p,double,V&w,bool&){w={p.o.z>384+37?-1.*s:1.*s,0,0};if(p.g&&p.o.z>400)w={};});snprintf(m,99,"lift %s: ring -> upper deck",n);expect(m,p.g&&fabs(p.o.z-420)<3,p);
    p=run({s*450.,0,37},4,[&](P&p,double,V&w,bool&){w={p.o.z>192+30?-1.*s:1.*s,0,0};if(p.g&&p.o.z>220)w={};});printf("  info: trying to leave lift %s at the ring level ends at z=%.0f (express lift by design)\n",n,p.o.z-36);
    p=run({s*496.,-s*250.,37},4,[&](P&p,double,V&w,bool&){w={0,-1.*s,0};});snprintf(m,99,"stairs %s: lower spine -> ring (no jumping)",n);expect(m,p.g&&fabs(p.o.z-228)<3,p);
    p=run({s*200.,824,229},4,[&](P&p,double,V&w,bool&j){w=steer(p,{0,824,0});j=p.o.x*s<142&&p.o.x*s>118;});snprintf(m,99,"EVA %s: jump to the gauss island",n);expect(m,!p.dead&&p.g&&fabs(p.o.x)<64&&fabs(p.o.z-228)<3,p);
    p=run({s*192.,824,229},5,[&](P&p,double,V&w,bool&){w={-1.*s,0,0};});snprintf(m,99,"EVA %s: walking off without jumping is fatal",n);expect(m,p.dead,p);
    int st=0;p=run({s*95.,95,37},9,[&](P&p,double t,V&w,bool&j){if(st==0&&p.g&&fabs(p.o.z-101)<3)st=1;if(st==1&&p.g&&p.o.z>220)st=2;if(st==0){w=steer(p,{s*172.,172,0});j=p.g&&t>.05;}else if(st==1){w={0,-1,0};j=p.g&&p.o.y<150;}else w=steer(p,{s*172.,0,0});});snprintf(m,99,"low-g %s: pit -> fuel cell -> bridge",n);expect(m,p.g&&fabs(p.o.z-228)<3,p);}
  P p=run({200,-568,229},4,[&](P&p,double,V&w,bool&){w={-1,0,0};if(p.o.x<-150)w={};});expect("stairs south: charger deck -> upper deck",p.g&&fabs(p.o.z-420)<3,p);
  p=run({0,-280,421},4,[&](P&p,double,V&w,bool&){w={1,1,0};});expect("drop from upper lip to pit, hull clear",!p.dead&&p.g,p);
  p=run({160,-440,229},4,[&](P&p,double,V&w,bool&j){w={0,1,0};j=p.o.y>-400&&p.o.y<-380;});printf("  info: jumping at a ring window ends at %.0f %.0f %.0f\n",p.o.x,p.o.y,p.o.z-36);
  p=run({200,60,229},3,[&](P&p,double,V&w,bool&){});touch(p,false);printf("  info: gravity standing on bridge edge = %.2f\n",p.grav);
  p=run({100,200,120},1.2,[&](P&p,double,V&,bool&){},true);expect("breach: airborne player is sucked up to the field",p.o.z>450,p);
  puts("spawns and items:");int n=0,sp=0;for(auto&e:E){string c=e.c();if(c.rfind("info_player",0)==0){V o=e.org();sp++;if(stuck(o))err("spawn stuck at "+e.kv["origin"]);Tr t=trace(o,o-V{0,0,8});if(t.f==1)err("spawn floating at "+e.kv["origin"]);}
    if(c.rfind("weapon_",0)==0||c.rfind("ammo_",0)==0||c.rfind("item_",0)==0){n++;V o=e.org()+V{0,0,37-16.};if(stuck(o))err(c+" cannot be reached (solid) at "+e.kv["origin"]);Tr t=trace(o,o-V{0,0,40});if(t.f==1)err(c+" has no floor at "+e.kv["origin"]);}}
  printf("  %d spawns, %d pickups checked\n",sp,n);
  for(auto&a:E)if(a.c().rfind("info_player_d",0)==0)for(auto&b:E)if(&a<&b&&b.c()=="info_player_deathmatch"&&len(a.org()-b.org())<100)err("spawns too close: "+a.kv["origin"]+" / "+b.kv["origin"]);
  // every target must exist
  map<string,int>names;for(auto&e:E)if(e.kv.count("targetname"))names[e.kv["targetname"]]++;
  for(auto&e:E){vector<string>t;if(e.kv.count("target"))t.push_back(e.kv["target"]);if(e.c()=="multi_manager"){int k=0;for(auto&kv:e.kv)if(kv.first!="classname"&&kv.first!="targetname"&&kv.first!="origin"){t.push_back(kv.first.substr(0,kv.first.find('#')));k++;}if(k>16)err("multi_manager with more than 16 targets");printf("  %s: %d targets\n",e.kv["targetname"].c_str(),k);}for(auto&x:t)if(!names.count(x))err("unknown target "+x);}}
// ---------------------------------------------------------------- renderer
struct Hit{double t=1e18;int b=-1,s=-1;};struct Node{V lo,hi;int l=-1,r=-1;vector<int>b;};vector<Node>N;vector<int>vis;
int build(vector<int>ix){Node n;n.lo={1e9,1e9,1e9};n.hi={-1e9,-1e9,-1e9};for(int i:ix)for(int k=0;k<3;k++){n.lo[k]=min(n.lo[k],B[i].lo[k]);n.hi[k]=max(n.hi[k],B[i].hi[k]);}int id=N.size();N.push_back(n);if(ix.size()<=3){N[id].b=ix;return id;}int ax=0;V d=n.hi-n.lo;if(d.y>d[ax])ax=1;if(d.z>d[ax])ax=2;sort(ix.begin(),ix.end(),[&](int a,int b){return B[a].lo[ax]+B[a].hi[ax]<B[b].lo[ax]+B[b].hi[ax];});int m=ix.size()/2;int l=build(vector<int>(ix.begin(),ix.begin()+m)),r=build(vector<int>(ix.begin()+m,ix.end()));N[id].l=l;N[id].r=r;return id;}
vector<char>breachVis;bool gBreach=false;
int kind(int b){Ent&e=E[B[b].ent];string c=e.c();if(c=="func_wall_toggle"||c=="func_illusionary"||(c=="func_wall"&&e.kv["rendermode"]=="2"))return 2;return 1;}vector<char>K;vector<double>AM;
void cast(V o,V d,Hit&h,bool trans,double tmin){V inv{1/d.x,1/d.y,1/d.z};int st[64],n=0;st[n++]=0;while(n){Node&q=N[st[--n]];double a=tmin,b=h.t;for(int k=0;k<3;k++){double t1=(q.lo[k]-.01-o[k])*inv[k],t2=(q.hi[k]+.01-o[k])*inv[k];if(t1>t2)swap(t1,t2);a=max(a,t1);b=min(b,t2);}if(a>b)continue;if(q.l>=0){st[n++]=q.l;st[n++]=q.r;continue;}
   for(int i:q.b){if((K[i]==2)!=trans)continue;double in=-1e18,out=1e18;int si=-1;bool miss=false;auto&S=B[i].s;for(size_t j=0;j<S.size();j++){double dn=dot(S[j].n,d),ds=S[j].d-dot(S[j].n,o);if(fabs(dn)<1e-12){if(ds<0){miss=true;break;}continue;}double t=ds/dn;if(dn<0){if(t>in){in=t;si=j;}}else out=min(out,t);}
     if(miss||in>out||in<=tmin||in>=h.t||si<0)continue;if(S[si].tex=="NULL"&&(trans||E[B[i].ent].c()=="func_wall"))continue;
     if(S[si].tex[0]=='{'){V p=o+d*in;int u=(int)floor(dot(p,S[si].u)/S[si].su+S[si].ou),v=(int)floor(dot(p,S[si].v)/S[si].sv+S[si].ov);Img*m=S[si].img;u=((u%m->w)+m->w)%m->w;v=((v%m->h)+m->h)%m->h;unsigned char*c=&m->d[(v*m->w+u)*3];if(c[2]>240&&c[0]<10)continue;}
     h.t=in;h.b=i;h.s=si;}}}
struct L{V p,c;double i;bool red;};vector<L>LS;V sunD;V sunC,skyC{.10,.13,.22};Img skyI[6];
V texel(Side&s,V p){double u=dot(p,s.u)/s.su+s.ou,v=dot(p,s.v)/s.sv+s.ov;Img*m=s.img;if(!m->w)return{1,0,1};u-=.5;v-=.5;int x=floor(u),y=floor(v);double fx=u-x,fy=v-y;V r;for(int k=0;k<4;k++){int X=(((x+(k&1))%m->w)+m->w)%m->w,Y=(((y+(k>>1))%m->h)+m->h)%m->h;unsigned char*c=&m->d[(Y*m->w+X)*3];double w=(k&1?fx:1-fx)*(k>>1?fy:1-fy);r=r+V{(double)c[0],(double)c[1],(double)c[2]}*(w/255);}return r;}
V sky(V d){double ax=fabs(d.x),ay=fabs(d.y),az=fabs(d.z);int f;V F,R,U;if(ax>=ay&&ax>=az){f=d.x>0?0:1;F={d.x>0?1.:-1.,0,0};R={0,d.x>0?-1.:1.,0};U={0,0,1};}else if(ay>=az){f=d.y>0?2:3;F={0,d.y>0?1.:-1.,0};R={d.y>0?1.:-1.,0,0};U={0,0,1};}else{f=d.z>0?4:5;F={0,0,d.z>0?1.:-1.};R={0,-1,0};U={d.z>0?-1.:1.,0,0};}
  double k=dot(d,F);double x=(dot(d,R)/k+1)/2*255,y=(1-dot(d,U)/k)/2*255;Img&m=skyI[f];int X=clamp((int)(x+.5),0,255),Y=clamp((int)(y+.5),0,255);unsigned char*c=&m.d[(Y*256+X)*3];return V{(double)c[0],(double)c[1],(double)c[2]}*(1/255.);}
bool occl(V p,V q){V d=q-p;double l=len(d);Hit h;h.t=l-.5;cast(p,d*(1/l),h,false,.1);return h.b>=0&&!B[h.b].sky;}
V direct(V p,V n){V r;if(dot(n,sunD)>0){Hit h;cast(p,sunD,h,false,.1);if(h.b<0||B[h.b].sky)r=r+sunC*dot(n,sunD);}for(auto&l:LS){if(l.red&&!gBreach)continue;V d=l.p-p;double q=dot(d,d),k=sqrt(q);double c=dot(n,d)/k;if(c<=0)continue;double I=l.i*c/q*28;if(I<.004)continue;if(occl(p,l.p))continue;r=r+l.c*I;}return r;}
double rnd(unsigned&s){s^=s<<13;s^=s>>17;s^=s<<5;return s/4294967296.;}
bool emis(const string&t){return t[0]=='~'||t.rfind("+0ap_btn",0)==0;}
V shadeRay(V o,V d,unsigned&seed,int gi){Hit h;cast(o,d,h,false,.01);V c;if(h.b<0||B[h.b].sky||B[h.b].s[h.s].tex=="sky")c=sky(d);else{Side&s=B[h.b].s[h.s];V p=o+d*h.t+s.n*.2;V t=texel(s,p);V t2=mul(t,t);if(emis(s.tex))c=t*1.05;else{V l=direct(p,s.n);V g;for(int i=0;i<gi;i++){double a=6.2832*rnd(seed),z=sqrt(rnd(seed)),r=sqrt(1-z*z);V u=nrm(cross(fabs(s.n.x)>.5?V{0,1,0}:V{1,0,0},s.n)),v=cross(s.n,u);V q=u*(r*cos(a))+v*(r*sin(a))+s.n*z;Hit k;cast(p,q,k,false,.1);if(k.b<0||B[k.b].sky)g=g+skyC;else{Side&w=B[k.b].s[k.s];V hp=p+q*k.t+w.n*.2;V al=texel(w,hp);g=g+(emis(w.tex)?al*.9:mul(mul(al,al),direct(hp,w.n))*1.6);}}
      if(gi)l=l+g*(1.0/gi);l=l+V{.012,.014,.02};V x=mul(t2,l)*2.6;c={sqrt(min(1.,x.x)),sqrt(min(1.,x.y)),sqrt(min(1.,x.z))};}}
  V oo=o;double tm=.01;for(int i=0;i<6;i++){Hit q;q.t=h.t;cast(oo,d,q,true,tm);if(q.b<0)break;Side&s=B[q.b].s[q.s];Ent&e=E[B[q.b].ent];bool on=e.c()!="func_wall_toggle"||((e.kv["spawnflags"]=="1")==gBreach);if(on){V t=texel(s,oo+d*q.t);double a=atof(e.kv["renderamt"].c_str())/255;c=e.kv["rendermode"]=="5"?c+t*a:c*(1-a)+t*a;}tm=q.t+.5;}return c;}
void render(const string&out,V eye,V at,double fov,int W,int HH,int gi,int aa){V f=nrm(at-eye),r=nrm(cross(f,{0,0,1})),u=cross(r,f);double k=tan(fov*M_PI/360);vector<unsigned char>im(W*HH*3);atomic<int>row{0};vector<thread>th;for(unsigned t=0;t<thread::hardware_concurrency();t++)th.emplace_back([&]{int y;while((y=row++)<HH)for(int x=0;x<W;x++){unsigned s=(y*7919+x*104729+1)|1;V c;for(int a=0;a<aa;a++){double X=((x+rnd(s))/W*2-1)*k,Y=(1-(y+rnd(s))/HH*2)*k*HH/W;V q=shadeRay(eye,nrm(f+r*X+u*Y),s,gi);c=c+V{min(q.x,1.),min(q.y,1.),min(q.z,1.)};}c=c*(255./aa);for(int i=0;i<3;i++)im[(y*W+x)*3+i]=clamp(c[i],0.,255.);}});for(auto&t:th)t.join();FILE*o=fopen(out.c_str(),"wb");fprintf(o,"P6\n%d %d\n255\n",W,HH);fwrite(im.data(),1,im.size(),o);fclose(o);}
int main(int n,char**a){parse(a[1],a[2]);finish();int faces=0;for(auto&b:B)if(!b.trig&&!b.clip)for(auto&s:b.s)if(s.tex!="NULL"&&s.tex!="sky")faces++;printf("%zu entities, %zu brushes, %d drawable brush faces\n",E.size(),B.size(),faces);physics();printf(errors?"%d ERRORS\n":"all checks passed\n",errors);if(n<5)return errors!=0;
  for(int i=0;i<6;i++){const char*s[]={"rt","lf","bk","ft","up","dn"};ifstream f(string(a[3])+s[i]+".tga",ios::binary);f.seekg(18);Img&m=skyI[i];m.w=m.h=256;m.d.resize(256*256*3);for(int y=255;y>=0;y--)for(int x=0;x<256;x++){char c[3];f.read(c,3);for(int k=0;k<3;k++)m.d[(y*256+x)*3+k]=c[2-k];}}
  K.assign(B.size(),0);vector<int>ix;for(size_t i=0;i<B.size();i++){if(B[i].trig||B[i].clip)continue;K[i]=kind(i);ix.push_back(i);}build(ix);
  for(auto&e:E){if(e.c()=="light"){double r,g,b,i;sscanf(e.kv["_light"].c_str(),"%lf %lf %lf %lf",&r,&g,&b,&i);LS.push_back({e.org(),V{r*r,g*g,b*b}*(1/65025.),i,e.kv.count("targetname")>0});}}
  {double y=142*M_PI/180,p=55*M_PI/180;sunD=V{-cos(y)*cos(p),-sin(y)*cos(p),sin(p)};sunC=V{.80,.86,1}*1.15;}
  struct C{const char*n;V e,t;double f;bool b;};C cams[]={
   {"1_reaktor",{-290,-150,250},{140,60,170},95,false},{"2_cukur",{215,-215,50},{-60,60,170},100,false},{"3_kontrol",{250,590,262},{-60,400,225},95,false},
   {"4_uzay",{-232,690,262},{60,900,215},95,false},{"5_halka",{500,-340,256},{430,200,240},90,false},{"6_ustkat",{180,-560,452},{-30,-200,380},95,false},
   {"7_delinme",{-290,-150,250},{140,60,170},95,true},{"8_istasyon",{-420,1040,330},{120,640,200},95,false},{"9_altkat",{370,-200,52},{560,40,60},95,false}};
  int W=atoi(a[5]),aa=atoi(a[6]),gi=atoi(a[7]);for(auto&c:cams){if(n>8&&!strstr(c.n,a[8]))continue;gBreach=c.b;render(string(a[4])+"/"+c.n+".ppm",c.e,c.t,c.f,W,W*9/16,gi,aa);}
  return errors!=0;}
