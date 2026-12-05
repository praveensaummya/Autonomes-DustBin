from fastapi import FastAPI
from pydantic import BaseModel
from typing import List, Optional
import networkx as nx

app = FastAPI(title="Dustbin Rover Backend")

class Obstacle(BaseModel):
    x: float
    y: float
    w: float = 200
    h: float = 200
    d: float = 200

class Landmark(BaseModel):
    id: str
    type: str
    x: float
    y: float
    z: float = 0
    w: float = 500
    h: float = 800
    d: float = 500
    confidence: float = 1.0

class MapData(BaseModel):
    version: int = 3
    units: str = "mm"
    room: dict = {"width": 5000, "height": 5000}
    home: Optional[dict] = None
    path: List[dict] = []
    obstacles: List[Obstacle] = []
    landmarks: List[Landmark] = []

maps = {}

@app.get("/health")
def health():
    return {"status": "ok"}

@app.post("/maps/{name}")
def save_map(name: str, data: MapData):
    maps[name] = data.dict()
    return {"saved": name}

@app.get("/maps/{name}")
def get_map(name: str):
    return maps.get(name, {
        "version": 3,
        "units": "mm",
        "room": {"width": 5000, "height": 5000},
        "home": None,
        "path": [],
        "obstacles": [],
        "landmarks": [],
    })

@app.post("/plan")
def plan(start: dict, goal: dict, obstacles: List[Obstacle] = []):
    # simple grid A* using networkx
    cell = 100.0
    G = nx.grid_2d_graph(41, 41)
    # remove obstacle cells
    for o in obstacles:
        gx = int(o.x / cell)
        gy = int(o.y / cell)
        if 0 <= gx < 41 and 0 <= gy < 41:
            G.remove_node((gx, gy))
    sx, sy = int(start["x"]/cell), int(start["y"]/cell)
    gx, gy = int(goal["x"]/cell), int(goal["y"]/cell)
    try:
        route = nx.astar_path(G, (sx, sy), (gx, gy))
        path = [{"x": n[0]*cell, "y": n[1]*cell} for n in route]
        return {"found": True, "path": path}
    except nx.NetworkXNoPath:
        return {"found": False, "path": []}
