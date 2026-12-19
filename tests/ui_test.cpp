// Usage: ui_test <writable temp dir>   (needs an X display; on CI run it under xvfb-run)
// Drives the real UI in a hidden window with simulated input; renders to a texture for screenshots.
#define GL_GLEXT_PROTOTYPES
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <variant>
#include <vector>
#include <imgui.h>
#include <implot.h>
#include "voronoi.hpp"
#define private public
#include "voronoi_ui.hpp"
#undef private
#include <GL/gl.h>
#include <GL/glext.h>
static int fails=0; static VoronoiUI* ui; static GLuint fbo,tex; static std::string dir;
#define T(c,m) do{bool ok_=(c); printf("%s %s\n",ok_?"ok  ":"FAIL",m); fails+=!ok_;}while(0)
static ImPlotRect lim;
static void frame(int n=1){ while(n--){ glfwPollEvents(); ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame(); ui->RenderUI(); ImGui::Render();
  glBindFramebuffer(GL_FRAMEBUFFER,fbo); glViewport(0,0,1280,720); glClearColor(.45f,.55f,.6f,1); glClear(GL_COLOR_BUFFER_BIT); ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); } }
static void mv(float x,float y){ImGui::GetIO().AddMousePosEvent(x,y);frame(2);}
static void click(float x,float y,int b=0){mv(x,y);ImGui::GetIO().AddMouseButtonEvent(b,true);frame();ImGui::GetIO().AddMouseButtonEvent(b,false);frame(2);}
static void slow(){ for(int i=0;i<25;i++){frame();glfwWaitEventsTimeout(.015);} }
static void shot(const char*n){frame(2);std::vector<unsigned char>p(1280*720*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,1280,720,GL_RGB,GL_UNSIGNED_BYTE,p.data());
  std::ofstream f(dir+"/"+n+".ppm",std::ios::binary);f<<"P6\n1280 720\n255\n";for(int y=719;y>=0;y--)f.write((char*)&p[y*1280*3],1280*3);}
static std::string note(){return ui->notifications.empty()?"":ui->notifications.back().title+": "+ui->notifications.back().text;}
static bool covers(){double a=0;for(auto&c:ui->cells){auto&P=c.polygon;for(size_t i=2;i<P.size();i++)a+=((P[i-1].x()-P[0].x())*(P[i].y()-P[0].y())-(P[i].x()-P[0].x())*(P[i-1].y()-P[0].y()))/2;}
  auto&v=ui->cells_view;double A=(v.max_x-v.min_x)*(v.max_y-v.min_y);return std::abs(a-A)<1e-8*A;}
int main(int c,char**v){ dir=v[1]; bool perf=c>2; glfwInit(); glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE); VoronoiUI U; ui=&U; if(!U.Initialize()){puts("init failed");return 2;} ImGui::GetIO().IniFilename=nullptr; glfwSwapInterval(0);
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,1280,720,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
 std::string f=dir+"/points.txt"; remove(f.c_str()); snprintf(U.file_path,256,"%s",f.c_str()); const float BX=1110,DRAW=103,SAVE=153,LOAD=203,ALIGN=657; frame(3); shot("1_start");
 // start screen: second button is Load Diagram, first is Create Diagram
 float by=(720-16-(30+20+40+20+40))*.5f+8; click(660,by+30+20+60+20); T(U.currentScreen==VoronoiUI::MAIN_SCREEN&&note().find("Error")==0,"Load on start screen without a file shows an error"); shot("2_start_error");
 click(660,by+30+20+20); T(U.currentScreen==VoronoiUI::NEW_DIAGRAM_SCREEN,"Create Diagram opens the diagram screen"); if(U.currentScreen!=VoronoiUI::NEW_DIAGRAM_SCREEN)return 1;
 U.notifications.clear(); click(BX,DRAW); T(note().find("at least one point")!=std::string::npos,"Draw without points shows an error");
 U.notifications.clear(); click(BX,SAVE); T(note().find("at least one point")!=std::string::npos&&U.sites.empty(),"Save without points shows an error and adds nothing");
 click(400,300,1); click(400,300,1); T(U.sites.empty(),"right-click with no points is safe"); U.notifications.clear();
 for(auto p:std::vector<std::array<float,2>>{{450,200},{330,420},{700,330},{760,180}}){click(p[0],p[1]);slow();} T(U.sites.size()==4&&U.cells.empty(),"4 clicks add 4 points, no cells before Draw"); shot("3_points");
 click(BX,DRAW); mv(1200,400); T(U.cells.size()==4&&covers(),"Draw makes 4 cells that fill the view"); shot("4_draw");
 click(500,500); T(U.cells.size()==5&&covers(),"adding a point updates the cells"); click(500,500,1); click(500,500,1); T(U.sites.size()==3&&U.cells.size()==3&&covers(),"right-click removes points and their cells");
 slow(); auto b=U.cells_view; click(420,350);click(424,352); frame(5); T(U.sites.size()==5&&U.cells_view.min_x==b.min_x&&U.cells_view.max_y==b.max_y,"two quick clicks do not move the view");
 auto S=U.sites; click(BX,SAVE); T(note().find("Saved: 5")==0,"Save reports 5 points"); for(int i=0;i<7;i++)click(400,300,1); T(U.sites.empty(),"all points removed"); mv(1200,400); shot("5_empty");
 click(BX,LOAD); frame(4); T(U.sites==S&&U.cells.size()==5&&covers(),"Load restores the same points and cells"); shot("6_loaded");
 b=U.cells_view; mv(400,300); ImGui::GetIO().AddMouseButtonEvent(2,true);frame(); for(int i=0;i<10;i++)mv(400+i*15,300); ImGui::GetIO().AddMouseButtonEvent(2,false);frame(3); T(U.cells_view.min_x<b.min_x&&covers(),"middle-drag pans and cells follow");
 b=U.cells_view; for(int i=0;i<8;i++){ImGui::GetIO().AddMouseWheelEvent(0,-1);frame(2);} T(U.cells_view.max_x-U.cells_view.min_x>b.max_x-b.min_x&&covers(),"wheel zooms out and cells follow"); for(int i=0;i<30;i++){ImGui::GetIO().AddMouseWheelEvent(0,1);frame(2);} T(covers(),"deep zoom in still fills the view");
 click(BX,ALIGN); frame(3); bool in=true; for(auto&p:U.sites)in&=p.x()>U.cells_view.min_x&&p.x()<U.cells_view.max_x&&p.y()>U.cells_view.min_y&&p.y()<U.cells_view.max_y; shot("6b_aligned"); T(in&&covers(),"Align Center brings all points into view"); b=U.cells_view; mv(400,300);ImGui::GetIO().AddMouseWheelEvent(0,-1);frame(3); T(U.cells_view.min_x!=b.min_x,"view is not locked after Align Center");
 {std::ofstream(f)<<"1 2\nbad\n";} S=U.sites; click(BX,LOAD); T(note().find("Error")==0&&U.sites==S,"a broken file is refused and points are kept");
 {std::ofstream o(f);for(int i=0;i<1001;i++)o<<i<<" "<<i*i<<"\n";} click(BX,LOAD); T(note().find("Error")==0&&U.sites==S,"a file with 1001 points is refused");
 auto inview=[&]{bool in=true; for(auto&p:U.sites)in&=p.x()>U.cells_view.min_x&&p.x()<U.cells_view.max_x&&p.y()>U.cells_view.min_y&&p.y()<U.cells_view.max_y; return in;};
 auto upp=[&]{return (U.cells_view.max_x-U.cells_view.min_x)/U.plot_px.x;};
 auto uppfit=[&]{double x0=1e300,x1=-1e300,y0=1e300,y1=-1e300; for(auto&q:U.sites){x0=std::min(x0,q.x());x1=std::max(x1,q.x());y0=std::min(y0,q.y());y1=std::max(y1,q.y());}
   double bw=x1-x0,bh=y1-y0; return (bw==0&&bh==0)?10.0/U.plot_px.x:std::max(1.2*bw/U.plot_px.x,1.2*bh/U.plot_px.y);};
 auto zoomtest=[&](const char*set){char m[200]; click(BX,ALIGN); frame(3); mv(400,300);
   for(int i=0;i<80;i++){ImGui::GetIO().AddMouseWheelEvent(0,1);frame(2);} frame(3); double in=uppfit()/upp();
   snprintf(m,200,"%s: wheel zoom in stops at 10x (got %.2fx)",set,in); T(std::abs(in/10-1)<0.03&&covers(),m);
   for(int i=0;i<160;i++){ImGui::GetIO().AddMouseWheelEvent(0,-1);frame(2);} frame(3); double out=upp()/uppfit();
   snprintf(m,200,"%s: wheel zoom out stops at 10x (got %.2fx)",set,out); T(std::abs(out/10-1)<0.03&&covers(),m);
   click(BX,ALIGN); frame(3); snprintf(m,200,"%s: Align Center after zooming shows every point",set); T(inview(),m);};
 {std::ofstream(f)<<"0 0\n1 100\n0.5 50\n1 0\n0 100\n";} click(BX,LOAD); frame(3); T(U.sites.size()==5&&inview()&&covers(),"tall point set: Load shows every point"); click(BX,ALIGN); frame(3); T(inview(),"tall point set: Align Center shows every point"); zoomtest("tall point set");
 {std::ofstream(f)<<"0 0\n100 1\n50 0.5\n100 0\n0 1\n";} click(BX,LOAD); frame(3); T(U.sites.size()==5&&inview()&&covers(),"wide point set: Load shows every point"); click(BX,ALIGN); frame(3); T(inview(),"wide point set: Align Center shows every point"); zoomtest("wide point set");
 {std::ofstream(f)<<"1 1\n2 1\n3 1\n";} click(BX,LOAD); frame(3); T(U.cells.size()==3&&covers(),"points on one line work"); {std::ofstream(f)<<"2 2\n";} click(BX,LOAD); frame(3); T(U.cells.size()==1&&covers(),"a single point works");
 {std::mt19937 g(3);std::uniform_real_distribution<double>X(0,10),Y(0,5);std::ofstream o(f);for(int i=0;i<1000;i++)o<<X(g)<<" "<<Y(g)<<"\n";} click(BX,LOAD); frame(3); T(U.cells.size()==1000&&covers(),"1000 points load and draw"); U.notifications.clear(); click(400,300); T(U.sites.size()==1000&&note().find("Maximum")!=std::string::npos,"point 1001 is refused"); shot("7_thousand");
 {bool ok=U.cell_colours.size()==U.cells.size(); for(size_t a=0;ok&&a<U.cells.size();a++)for(size_t b:U.cells[a].neighbours)ok&=b<U.cells.size()&&U.cell_colours[a]!=U.cell_colours[b];
  T(ok,"1000 points: neighbouring cells have different colours");
  auto before=U.site_colour; mv(400,300); ImGui::GetIO().AddMouseButtonEvent(2,true);frame(); for(int i=0;i<10;i++)mv(400+i*15,300); ImGui::GetIO().AddMouseButtonEvent(2,false);frame(3);
  size_t same=0,common=0; for(auto&kv:U.site_colour){auto it=before.find(kv.first); if(it!=before.end()){++common; same+=it->second==kv.second;}}
  T(common>0&&same==common,"colours stay the same while panning");}
 if(perf){auto t=std::chrono::steady_clock::now();int n=100;for(int i=0;i<n;i++){U.cells_outdated=true;frame();glFinish();}printf("1000 points, cells recomputed every frame: %.1f ms per frame\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count()/n);}
 click(33,30); T(U.currentScreen==VoronoiUI::MAIN_SCREEN,"back button returns to the start screen"); click(660,by+30+20+60+20); T(U.currentScreen==VoronoiUI::NEW_DIAGRAM_SCREEN,"Load on start screen opens the diagram"); 
 printf("%d failed\n",fails); return fails!=0; }
