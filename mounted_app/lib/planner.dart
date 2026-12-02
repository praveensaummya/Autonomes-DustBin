
class Point2 { final double x,y; Point2(this.x,this.y); }
class GridAStar {
  static List<Point2> plan({
    required Point2 start, required Point2 goal,
    required List<Point2> obstacles,
    double cell = 0.1, int size = 41, double obstacleRadius = 0.12,
  }) {
    int ox = (start.x / cell).floor() - size ~/ 2;
    int oy = (start.y / cell).floor() - size ~/ 2;
    int toGX(double v) => (v / cell).floor() - ox;
    int toGY(double v) => (v / cell).floor() - oy;
    int sx = toGX(start.x).clamp(0, size-1), sy = toGY(start.y).clamp(0, size-1);
    int gx = toGX(goal.x).clamp(0, size-1), gy = toGY(goal.y).clamp(0, size-1);
    bool blocked(int x,int y){
      final wx = (ox+x)*cell + cell/2, wy=(oy+y)*cell + cell/2;
      for (final o in obstacles){ final dx=wx-o.x, dy=wy-o.y; if (dx*dx+dy*dy <= obstacleRadius*obstacleRadius) return true; }
      return false;
    }
    final g = List<double>.filled(size*size, double.infinity);
    final f = List<double>.filled(size*size, double.infinity);
    final px = List<int>.filled(size*size, -1);
    final py = List<int>.filled(size*size, -1);
    final closed = List<bool>.filled(size*size, false);
    int idx(int x,int y)=>y*size+x;
    int h(int x,int y)=> (x-gx).abs() + (y-gy).abs();
    final open = <List<int>>[];
    void push(int x,int y,double fv){ open.add([x,y,fv.toInt()]); open.sort((a,b)=>a[2].compareTo(b[2])); }
    g[idx(sx,sy)] = 0; f[idx(sx,sy)] = h(sx,sy).toDouble(); push(sx,sy,f[idx(sx,sy)]);
    const dirs=[[1,0],[-1,0],[0,1],[0,-1]];
    bool found=false;
    while(open.isNotEmpty){
      final cur = open.removeAt(0);
      final x=cur[0], y=cur[1], i=idx(x,y);
      if (closed[i]) continue;
      closed[i]=true;
      if (x==gx && y==gy){ found=true; break; }
      for (final d in dirs){
        final nx=x+d[0], ny=y+d[1];
        if (nx<0||ny<0||nx>=size||ny>=size) continue;
        final ni=idx(nx,ny);
        if (closed[ni] || blocked(nx,ny)) continue;
        final ng=g[i]+1;
        if (ng < g[ni]){
          g[ni]=ng; f[ni]=ng+h(nx,ny); px[ni]=x; py[ni]=y; push(nx,ny,f[ni]);
        }
      }
    }
    if(!found) return [];
    final rev=<Point2>[];
    int cx=gx,cy=gy;
    while(!(cx==sx && cy==sy)){
      rev.add(Point2((ox+cx)*cell + cell/2, (oy+cy)*cell + cell/2));
      final i=idx(cx,cy); final pxi=px[i], pyi=py[i]; if(pxi<0) break; cx=pxi; cy=pyi;
    }
    return rev.reversed.toList();
  }
}
