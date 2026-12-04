#include "planner.h"
#include "odometry.h"
#include "obstacles.h"
#include "navigation.h"
#include <ArduinoJson.h>
#include <vector>
#include <queue>
#include <math.h>
#include <algorithm>
#include <utility>

struct Node { int x,y; float g,f; int px,py; bool closed=false,open=false; };
struct Obs { float x,y,r; };

static bool occupied(int gx,int gy,int ox,int oy,float cell,const std::vector<Obs>& obs,float roverRadius){
  float wx = ox + gx*cell + cell/2, wy = oy + gy*cell + cell/2;
  for (auto &o: obs){ float dx=wx-o.x, dy=wy-o.y; float rr = o.r + roverRadius; if (dx*dx+dy*dy <= rr*rr) return true; }
  return false;
}

String planPathJson(float goalX, float goalY) {
  Pose p = getPose();
  const float cell = 100.0f;
  const int N = 41;
  int ox = (int)floorf(p.x/cell) - N/2;
  int oy = (int)floorf(p.y/cell) - N/2;
  auto toGrid = [&](float x,float y){ return std::pair<int,int>((int)floorf(x/cell)-ox,(int)floorf(y/cell)-oy); };
  auto [sx,sy]=toGrid(p.x,p.y); auto [gx,gy]=toGrid(goalX,goalY);
  sx=std::max(0,std::min(N-1,sx)); sy=std::max(0,std::min(N-1,sy));
  gx=std::max(0,std::min(N-1,gx)); gy=std::max(0,std::min(N-1,gy));

std::vector<Obs> obs;
  JsonDocument od; deserializeJson(od, getObstaclesJson());
  for (JsonVariant v: od["obs"].as<JsonArray>()) obs.push_back({v["x"].as<float>(), v["y"].as<float>(), v["r"].as<float>()});

  std::vector<Node> nodes(N*N);
  for(int y=0;y<N;y++) for(int x=0;x<N;x++){ auto &n=nodes[y*N+x]; n.x=x;n.y=y;n.g=1e9;n.f=1e9;n.px=-1;n.py=-1;n.closed=false;n.open=false; }
  auto h=[&](int x,int y){ return (float)(abs(x-gx)+abs(y-gy)); };
  struct Cmp{ std::vector<Node>*n; int N; bool operator()(int a,int b)const{ return (*n)[a].f > (*n)[b].f; } };
  std::priority_queue<int,std::vector<int>,Cmp> pq(Cmp{&nodes,N});
  int si=sy*N+sx; nodes[si].g=0; nodes[si].f=h(sx,sy); nodes[si].open=true; pq.push(si);
  const int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  bool found=false;
  while(!pq.empty()){
    int i=pq.top(); pq.pop();
    Node &c=nodes[i];
    if(c.closed) continue;
    c.closed=true;
    if(c.x==gx && c.y==gy){ found=true; break; }
    for(auto &d:dirs){
      int nx=c.x+d[0], ny=c.y+d[1];
      if(nx<0||ny<0||nx>=N||ny>=N) continue;
      if(occupied(nx,ny,ox,oy,cell,obs,120.0f)) continue;
      int ni=ny*N+nx; Node &n=nodes[ni];
      if(n.closed) continue;
      float ng=c.g+1;
      if(ng < n.g){ n.g=ng; n.f=ng+h(nx,ny); n.px=c.x; n.py=c.y; if(!n.open){n.open=true; pq.push(ni);} }
    }
  }

  JsonDocument out;
  JsonArray path = out["path"].to<JsonArray>();
  if(found){
    int cx=gx,cy=gy;
    std::vector<std::pair<int,int>> rev;
    while(!(cx==sx && cy==sy)){ rev.push_back({cx,cy}); Node &n=nodes[cy*N+cx]; int px=n.px,py=n.py; if(px<0) break; cx=px; cy=py; }
    for(auto it=rev.rbegin(); it!=rev.rend(); ++it){
      JsonObject o=path.add<JsonObject>();
      o["x"]=(ox+it->first)*cell + cell/2;
      o["y"]=(oy+it->second)*cell + cell/2;
    }
  }
  out["found"]=found;
  String s; serializeJson(out,s); return s;
}

bool planAndNavigate(float goalX, float goalY) {
  String js = planPathJson(goalX, goalY);
  JsonDocument doc; if (deserializeJson(doc, js)!=DeserializationError::Ok) return false;
  if(!doc["found"].as<bool>()) return false;
  clearWaypoints();
  for(JsonVariant v: doc["path"].as<JsonArray>()) addWaypoint(v["x"].as<float>(), v["y"].as<float>());
  return true;
}
