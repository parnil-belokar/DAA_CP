import os
import json
import subprocess
import threading
import uuid
import time
from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel
from typing import Optional, Dict

app = FastAPI(title="Collision Engine API")

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

class EngineProcess:
    def __init__(self, exe_path: str):
        self.process = subprocess.Popen(
            [exe_path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            bufsize=1
        )
        self.lock = threading.Lock()
        self.last_accessed = time.time()
        
    def send_command(self, payload: dict) -> dict:
        with self.lock:
            self.last_accessed = time.time()
            try:
                msg = json.dumps(payload) + "\n"
                self.process.stdin.write(msg)
                self.process.stdin.flush()
                response = self.process.stdout.readline()
                if not response:
                    raise RuntimeError("Engine process died unexpectedly.")
                return json.loads(response)
            except Exception as e:
                raise RuntimeError(f"Engine communication failed: {str(e)}")
                
    def terminate(self):
        self.process.terminate()

# Global state for simulations
simulations: Dict[str, EngineProcess] = {}
SIMULATION_TIMEOUT = 300 # 5 minutes

def cleanup_stale_simulations():
    current_time = time.time()
    stale_keys = [k for k, v in simulations.items() if current_time - v.last_accessed > SIMULATION_TIMEOUT]
    for k in stale_keys:
        try:
            simulations[k].terminate()
        except:
            pass
        del simulations[k]

class SimulationConfig(BaseModel):
    worldWidth: float = 800.0
    worldHeight: float = 600.0
    objectCount: int = 100
    seed: int = 1337
    distribution: str = "Random"
    movementLevel: str = "Medium"
    objectSize: str = "Medium"
    algorithm: str = "Adaptive"
    gridCellSize: Optional[float] = 10.0
    quadTreeCapacity: Optional[int] = 32
    quadTreeMaxDepth: Optional[int] = 8

class StepConfig(BaseModel):
    dt: float = 0.0166667 # 1/60

@app.get("/api/v1/health")
def health():
    return {"status": "ok", "engine": "available"}

@app.post("/api/v1/simulations")
def create_simulation(config: SimulationConfig):
    cleanup_stale_simulations()
    
    # Locate the executable based on where backend is run from
    exe_path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "CollisionAPI.exe")
    if not os.path.exists(exe_path):
        raise HTTPException(status_code=500, detail=f"CollisionAPI.exe not found at {exe_path}")
        
    engine = EngineProcess(exe_path)
    
    payload = {
        "action": "init",
        "width": config.worldWidth,
        "height": config.worldHeight,
        "objectCount": config.objectCount,
        "seed": config.seed,
        "distribution": config.distribution,
        "movementLevel": config.movementLevel,
        "objectSize": config.objectSize,
        "algorithm": config.algorithm,
        "gridCellSize": config.gridCellSize,
        "quadTreeCapacity": config.quadTreeCapacity,
        "quadTreeMaxDepth": config.quadTreeMaxDepth
    }
    
    try:
        res = engine.send_command(payload)
        if "error" in res:
            engine.terminate()
            raise HTTPException(status_code=400, detail=res["error"])
    except Exception as e:
        engine.terminate()
        raise HTTPException(status_code=500, detail=str(e))
        
    sim_id = str(uuid.uuid4())
    simulations[sim_id] = engine
    
    # We step once with dt=0 to get the initial state
    res = engine.send_command({"action": "step", "dt": 0.0})
    return {"id": sim_id, "state": res}

@app.post("/api/v1/simulations/{sim_id}/step")
def step_simulation(sim_id: str, step_config: StepConfig):
    if sim_id not in simulations:
        raise HTTPException(status_code=404, detail="Simulation not found or expired")
        
    engine = simulations[sim_id]
    try:
        res = engine.send_command({"action": "step", "dt": step_config.dt})
        if "error" in res:
            raise HTTPException(status_code=400, detail=res["error"])
        return res
    except Exception as e:
        engine.terminate()
        del simulations[sim_id]
        raise HTTPException(status_code=500, detail=str(e))

@app.delete("/api/v1/simulations/{sim_id}")
def delete_simulation(sim_id: str):
    if sim_id in simulations:
        simulations[sim_id].terminate()
        del simulations[sim_id]
    return {"status": "deleted"}

@app.get("/api/v1/research/data")
def get_research_data():
    try:
        import pandas as pd
        csv_path = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "analysis", "results", "scaling_summary.csv")
        if not os.path.exists(csv_path):
            raise HTTPException(status_code=404, detail="Scaling summary CSV not found")
        df = pd.read_csv(csv_path)
        return {"data": df.to_dict(orient="records")}
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))
    
if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=8000)
