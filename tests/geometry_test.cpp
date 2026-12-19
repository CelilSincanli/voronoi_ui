// Usage: geometry_test <writable temp dir>
// Independent checks: cells are compared with a brute-force nearest-site search.
#include "voronoi.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <random>
static int fails=0, checks=0;
#define CHECK(c,...) do{++checks; if(!(c)){++fails; if(fails<=12){printf("FAIL %s: ",name); printf(__VA_ARGS__); puts("");}}}while(0)
static double d2(const Point_2&a,double x,double y){double u=a.x()-x,v=a.y()-y;return u*u+v*v;}
static double cr(const Point_2&a,const Point_2&b,double x,double y){return (b.x()-a.x())*(y-a.y())-(b.y()-a.y())*(x-a.x());}
static void verify(const char*name,const std::vector<Point_2>&s,Box b){
  auto cells=ComputeClippedCells(s,b); double W=b.max_x-b.min_x,H=b.max_y-b.min_y,tot=0,eps=1e-9*std::max(W,H);
  std::vector<Point_2> u; for(auto&p:s){bool dup=false;for(auto&q:u)dup|=(p==q); if(!dup)u.push_back(p);}
  if(s.empty()){CHECK(cells.empty(),"no sites must give no cells, got %zu",cells.size());return;}
  CHECK(cells.size()<=u.size(),"%zu cells for %zu distinct sites",cells.size(),u.size());
  for(auto&c:cells){ auto&P=c.polygon; size_t n=P.size(); CHECK(n>=3,"site (%g,%g): polygon has %zu vertices",c.site.x(),c.site.y(),n); if(n<3)continue;
    double a=0; for(size_t i=0;i<n;i++){auto&p=P[i],&q=P[(i+1)%n],&r=P[(i+2)%n]; a+=cr(P[0],p,q.x(),q.y());
      CHECK(p.x()>=b.min_x-eps&&p.x()<=b.max_x+eps&&p.y()>=b.min_y-eps&&p.y()<=b.max_y+eps,"vertex (%g,%g) outside box",p.x(),p.y());
      CHECK(cr(p,q,r.x(),r.y())>=-eps*std::max(W,H),"site (%g,%g): not convex/CCW",c.site.x(),c.site.y());
      double m=1e300; for(auto&t:u)m=std::min(m,std::sqrt(d2(t,p.x(),p.y())));
      CHECK(std::sqrt(d2(c.site,p.x(),p.y()))<=m+1e-7*std::max(W,H),"site (%g,%g): vertex (%g,%g) is closer to another site",c.site.x(),c.site.y(),p.x(),p.y()); }
    CHECK(a>0,"site (%g,%g): area %g",c.site.x(),c.site.y(),a/2); tot+=a/2; }
  CHECK(std::fabs(tot-W*H)<=1e-8*W*H,"cell areas sum to %.10g, box area is %.10g",tot,W*H);
  std::mt19937 g(7); std::uniform_real_distribution<double> X(b.min_x,b.max_x),Y(b.min_y,b.max_y);
  for(int k=0;k<300;k++){double x=X(g),y=Y(g); double m=1e300,m2=1e300;Point_2 best; for(auto&t:u){double d=d2(t,x,y); if(d<m){m2=m;m=d;best=t;}else m2=std::min(m2,d);}
    if(m2-m<1e-9*W*W)continue; int in=0;Point_2 who; for(auto&c:cells){bool ok=c.polygon.size()>=3; for(size_t i=0;ok&&i<c.polygon.size();i++) ok=cr(c.polygon[i],c.polygon[(i+1)%c.polygon.size()],x,y)>=0; if(ok){++in;who=c.site;}}
    CHECK(in==1&&who==best,"query (%g,%g): in %d cells, nearest site (%g,%g)",x,y,in,best.x(),best.y());}
}
int main(int argc,char**argv){
  Box b{0,0,10,5}; std::mt19937 g(1); std::uniform_real_distribution<double> X(0,10),Y(0,5); std::normal_distribution<double> N(0,1e-3);
  verify("empty",{},b); verify("one site",{{3,2}},b); verify("two sites",{{3,2},{6,4}},b);
  verify("three on a diagonal line",{{1,1},{2,2},{4,4}},b); verify("five on a horizontal line",{{1,2},{2,2},{4,2},{7,2},{9,2}},b); verify("three on a vertical line",{{5,1},{5,2},{5,4}},b);
  verify("triangle",{{2,1},{8,1},{5,4}},b); verify("duplicates",{{2,1},{2,1},{8,1},{5,4},{5,4}},b); verify("only duplicates",{{2,1},{2,1}},b);
  verify("sample points",{{4.46,3.57},{3.36,1.88},{7.28,2.73},{7.78,3.90}},b);
  {std::vector<Point_2>s;for(int i=0;i<10;i++)for(int j=0;j<5;j++)s.push_back({i+.5,j+.5});verify("square grid",s,b);}
  {std::vector<Point_2>s;for(int i=0;i<12;i++)s.push_back({5+2*std::cos(i*M_PI/6),2.5+2*std::sin(i*M_PI/6)});verify("circle",s,b);}
  verify("sites outside box",{{-5,2},{15,2},{5,20},{5,2}},b); verify("all sites outside",{{-5,2},{-7,3},{-6,9}},b);
  verify("site on box corner",{{0,0},{10,5}},b);
  {std::vector<Point_2>s;for(int i=0;i<100;i++)s.push_back({5+N(g),2.5+N(g)});verify("tight cluster",s,b);}
  verify("shifted box",{{1001,-2002},{1003,-2001},{1002,-2004}},Box{1000,-2005,1004,-2000});
  for(int r=0;r<20;r++){std::vector<Point_2>s;for(int i=0;i<3+r*5;i++)s.push_back({X(g),Y(g)});verify("random",s,b);}
  verify("zoomed in, box 1e-7 wide",{{5,2.5},{5+4e-8,2.5},{5,2.5+3e-8},{1,1},{9,4}},Box{5-5e-8,2.5-5e-8,5+5e-8,2.5+5e-8});
  {std::vector<Point_2>s;for(int i=0;i<60;i++)s.push_back({1e7+X(g),-1e7+Y(g)});verify("far from the origin",s,Box{1e7,-1e7,1e7+10,-1e7+5});}
  std::vector<Point_2>s;for(int i=0;i<1000;i++)s.push_back({X(g),Y(g)}); verify("random 1000",s,b);
  {const char*name="save/load"; std::string f=std::string(argv[1])+"/p.txt"; std::vector<Point_2> t; s.push_back({1e-300,-kMaxCoordinate}); s.push_back({kMaxCoordinate,4.9e-324}); s.push_back({0.1,1.0/3});
   CHECK(SavePoints(f,s),"save failed"); CHECK(LoadPoints(f,t)&&t==s,"round trip differs"); CHECK(!SavePoints("/nonexistent/x",s),"save to bad path returned true");
   CHECK(!SavePoints("/dev/full",s),"save to a full disk returned true");
   auto keep=t; CHECK(!LoadPoints("/nonexistent/x",t)&&t==keep,"missing file"); CHECK(!LoadPoints(argv[1],t)&&t==keep,"a directory must not load");
   for(const char*bad:{"1 2\n3\n","1 2\nabc def\n","1 2 3\n","1 2x\n","nan 1\n","inf 1\n","1 2\n1e999 1\n","1 2\n1e16 0\n","0 -1e300\n","1.7e308 0\n"}){std::ofstream(f)<<bad; CHECK(!LoadPoints(f,t)&&t==keep,"malformed file accepted or points changed: %s",bad);}
   std::ofstream(f)<<"\n1 2\r\n\n 3\t4 \n"; CHECK(LoadPoints(f,t)&&t.size()==2&&t[1]==Point_2(3,4),"empty lines, tabs or CRLF rejected");
   std::ofstream(f)<<""; CHECK(SavePoints(f,{})&&LoadPoints(f,t)&&t.empty(),"empty set round trip"); }
  s.resize(1000); auto t0=std::chrono::steady_clock::now(); ComputeClippedCells(s,b); double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
  printf("%d checks, %d failed; 1000 sites in %.1f ms\n",checks,fails,ms); return fails!=0; }
