import { useState } from 'react';
import { apiClient, type SimulationConfig } from '../api/client';
import { Play } from 'lucide-react';

export function AlgorithmComparison() {
  // Live comparison state
  const [config, setConfig] = useState<SimulationConfig>({
    worldWidth: 800,
    worldHeight: 600,
    objectCount: 2000,
    seed: 1337,
    distribution: 'Random',
    movementLevel: 'Medium',
    objectSize: 'Medium',
    algorithm: 'Adaptive',
    gridCellSize: 10.0,
    quadTreeCapacity: 32,
    quadTreeMaxDepth: 8,
  });
  const [liveResults, setLiveResults] = useState<any[]>([]);
  const [isRunning, setIsRunning] = useState(false);
  const [error, setError] = useState<string | null>(null);

  const handleConfigChange = (e: React.ChangeEvent<HTMLInputElement | HTMLSelectElement>) => {
    const { name, value, type } = e.target;
    setConfig(prev => ({ ...prev, [name]: type === 'number' ? Number(value) : value }));
  };

  const runLiveComparison = async () => {
    setIsRunning(true);
    setError(null);
    setLiveResults([]);
    const algorithms = ['BruteForce', 'SweepAndPrune', 'UniformGrid', 'QuadTree', 'Adaptive'];
    const results = [];

    for (const algo of algorithms) {
      if (algo === 'BruteForce' && config.objectCount > 5000) {
        results.push({ algorithm: algo, totalTime: 'INFEASIBLE', collisions: '-' });
        setLiveResults([...results]);
        continue;
      }
      try {
        const res = await apiClient.createSimulation({ ...config, algorithm: algo });
        let totalTime = 0;
        let actualCols = 0;
        // Warm up / Run 10 frames
        for (let i = 0; i < 10; i++) {
          const stepRes = await apiClient.stepSimulation(res.id, 0.016);
          if (stepRes.metrics) {
            totalTime += stepRes.metrics.buildTimeMs + stepRes.metrics.broadPhaseTimeMs + stepRes.metrics.narrowPhaseTimeMs;
            actualCols = stepRes.metrics.actualCollisions;
          }
        }
        await apiClient.deleteSimulation(res.id);
        results.push({ algorithm: algo, totalTime: (totalTime / 10).toFixed(3), collisions: actualCols });
        setLiveResults([...results]);
      } catch (e: any) {
        results.push({ algorithm: algo, totalTime: 'ERROR', collisions: '-' });
        setLiveResults([...results]);
      }
    }
    setIsRunning(false);
  };

  return (
    <div className="flex-col gap-6">
      <div className="flex gap-4 mb-4">
        <button className="btn-primary" type="button">
          Live C++ Comparison
        </button>
      </div>

      {error && <div style={{ color: 'var(--danger)', padding: '1rem', border: '1px solid var(--danger)' }}>{error}</div>}

      <div className="flex gap-6">
          <div className="panel flex-col gap-4" style={{ width: '320px', flexShrink: 0 }}>
            <h3>Live Settings</h3>
            <div className="flex-col gap-2">
              <label className="text-sm text-secondary">Object Count (N)</label>
              <input type="number" name="objectCount" min="100" max="10000" step="100" value={config.objectCount} onChange={handleConfigChange} className="w-full" />
            </div>
            <div className="flex-col gap-2">
              <label className="text-sm text-secondary">Distribution</label>
              <select name="distribution" value={config.distribution} onChange={handleConfigChange} className="w-full">
                <option value="Random">Random</option>
                <option value="Uniform">Uniform</option>
                <option value="SingleCluster">Single Cluster</option>
                <option value="MultipleClusters">Multiple Clusters</option>
              </select>
            </div>
            <button className="btn-primary mt-4 flex items-center justify-center gap-2" onClick={runLiveComparison} disabled={isRunning}>
              <Play size={18} /> {isRunning ? 'Running...' : 'Run Analysis'}
            </button>
            <p className="text-secondary text-sm mt-4">Note: This will execute 10 frames of each algorithm sequentially directly through the C++ executable.</p>
          </div>

          <div className="panel w-full">
            <h3>Live Benchmark Results</h3>
            {liveResults.length === 0 && !isRunning && <p className="text-secondary">Click "Run Analysis" to generate live results.</p>}
            {liveResults.length > 0 && (
              <table style={{ width: '100%', textAlign: 'left', marginTop: '1rem', borderCollapse: 'collapse' }}>
                <thead>
                  <tr style={{ borderBottom: '1px solid var(--border-color)' }}>
                    <th style={{ padding: '0.75rem 0' }}>Algorithm</th>
                    <th>Average Execution (ms)</th>
                    <th>Actual Collisions</th>
                  </tr>
                </thead>
                <tbody>
                  {liveResults.map((r, i) => (
                    <tr key={i} style={{ borderBottom: '1px solid var(--border-color)' }}>
                      <td style={{ padding: '0.75rem 0' }}>{r.algorithm}</td>
                      <td style={{ color: r.totalTime === 'INFEASIBLE' ? 'var(--warning)' : 'var(--accent-primary)' }}>{r.totalTime}</td>
                      <td>{r.collisions}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            )}
          </div>
        </div>
    </div>
  );
}
