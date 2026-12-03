export interface SimulationConfig {
  worldWidth: number;
  worldHeight: number;
  objectCount: number;
  seed: number;
  distribution: string;
  movementLevel: string;
  objectSize: string;
  algorithm: string;
  gridCellSize?: number;
  quadTreeCapacity?: number;
  quadTreeMaxDepth?: number;
}

export interface GameObject {
  id: number;
  x: number;
  y: number;
  w: number;
  h: number;
}

export interface SimulationMetrics {
  buildTimeMs: number;
  broadPhaseTimeMs: number;
  narrowPhaseTimeMs: number;
  sceneTimeMs: number;
  pairsChecked: number;
  actualCollisions: number;
}

export interface SimulationState {
  status: string;
  objects: GameObject[];
  collisions: [number, number][];
  metrics?: SimulationMetrics;
}

const API_BASE = import.meta.env.VITE_API_URL || 'http://localhost:8000/api/v1';

export const apiClient = {
  async checkHealth(): Promise<boolean> {
    try {
      const res = await fetch(`${API_BASE}/health`);
      if (!res.ok) return false;
      const data = await res.json();
      return data.status === 'ok';
    } catch {
      return false;
    }
  },

  async createSimulation(config: SimulationConfig): Promise<{ id: string; state: SimulationState }> {
    const res = await fetch(`${API_BASE}/simulations`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(config),
    });
    if (!res.ok) throw new Error(await res.text());
    return res.json();
  },

  async stepSimulation(id: string, dt: number = 0.016): Promise<SimulationState> {
    const res = await fetch(`${API_BASE}/simulations/${id}/step`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ dt }),
    });
    if (!res.ok) throw new Error(await res.text());
    return res.json();
  },

  async deleteSimulation(id: string): Promise<void> {
    await fetch(`${API_BASE}/simulations/${id}`, { method: 'DELETE' });
  },

  async getResearchData(): Promise<any[]> {
    const res = await fetch(`${API_BASE}/research/data`);
    if (!res.ok) throw new Error(await res.text());
    const data = await res.json();
    return data.data;
  }
};
