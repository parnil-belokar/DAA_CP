import { useEffect, useRef, useState } from 'react';
import { apiClient, type SimulationConfig, type SimulationState } from '../api/client';
import { Play, Pause, RotateCcw, StepForward } from 'lucide-react';
import { ComplexitySection, type FrameHistoryPoint } from '../components/ComplexitySection';

export function LiveSimulation() {
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const [config, setConfig] = useState<SimulationConfig>({
    worldWidth: 800,
    worldHeight: 600,
    objectCount: 100,
    seed: 1337,
    distribution: 'Random',
    movementLevel: 'Medium',
    objectSize: 'Medium',
    algorithm: 'Adaptive',
    gridCellSize: 10.0,
    quadTreeCapacity: 32,
    quadTreeMaxDepth: 8,
  });

  const [simId, setSimId] = useState<string | null>(null);
  const [isPlaying, setIsPlaying] = useState(false);
  const [error, setError] = useState<string | null>(null);
  
  // We keep the state mutable in a ref to avoid expensive React re-renders on every frame.
  const stateRef = useRef<SimulationState | null>(null);
  
  // We keep a separate ref just for the metrics so React can display them in the side panel
  // We'll update the react state less frequently (e.g., every 10 frames)
  const [metrics, setMetrics] = useState<SimulationState['metrics']>();
  const [history, setHistory] = useState<FrameHistoryPoint[]>([]);
  const frameCountRef = useRef(0);
  const playRef = useRef(isPlaying);
  const loadingRef = useRef(false);

  useEffect(() => {
    playRef.current = isPlaying;
  }, [isPlaying]);

  const initSimulation = async (newConfig = config) => {
    if (loadingRef.current) return;
    loadingRef.current = true;
    try {
      if (simId) await apiClient.deleteSimulation(simId);
      const res = await apiClient.createSimulation(newConfig);
      setSimId(res.id);
      stateRef.current = res.state;
      setMetrics(res.state.metrics);
      frameCountRef.current = 0;
      setHistory([]);
      draw();
      setError(null);
    } catch (e: any) {
      setError(e.message || "Failed to initialize");
      setSimId(null);
      stateRef.current = null;
    } finally {
      loadingRef.current = false;
    }
  };

  const step = async () => {
    if (!simId || loadingRef.current) return;
    try {
      const res = await apiClient.stepSimulation(simId, 0.016);
      stateRef.current = res;
      frameCountRef.current += 1;

      if (res.metrics) {
        const activeN = res.objects?.length ?? config.objectCount;
        const baseline = Math.floor((activeN * (activeN - 1)) / 2);
        setHistory(prev => {
          const nextPoint: FrameHistoryPoint = {
            frame: frameCountRef.current,
            pairsChecked: res.metrics!.pairsChecked,
            actualCollisions: res.metrics!.actualCollisions,
            bruteForceBaseline: baseline,
            broadPhaseTimeMs: res.metrics!.broadPhaseTimeMs,
            narrowPhaseTimeMs: res.metrics!.narrowPhaseTimeMs,
          };
          const updated = [...prev, nextPoint];
          return updated.length > 30 ? updated.slice(updated.length - 30) : updated;
        });
      }

      // Only trigger React render occasionally for metrics unless paused
      if (!playRef.current || frameCountRef.current % 15 === 0) {
        setMetrics(res.metrics);
      }
      draw();
      setError(null);
    } catch (e: any) {
      setError(e.message || "Step failed");
      setIsPlaying(false);
    }
  };

  useEffect(() => {
    initSimulation();
    return () => {
      if (simId) apiClient.deleteSimulation(simId).catch(()=>null);
    };
    // eslint-disable-next-line
  }, []);

  useEffect(() => {
    let animationFrameId: number;
    let lastTime = performance.now();

    const loop = async (time: number) => {
      if (playRef.current && !loadingRef.current) {
        if (time - lastTime > 16) {
          await step();
          lastTime = time;
        }
      }
      animationFrameId = requestAnimationFrame(loop);
    };

    animationFrameId = requestAnimationFrame(loop);
    return () => cancelAnimationFrame(animationFrameId);
    // eslint-disable-next-line
  }, [simId]);

  const draw = () => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    ctx.clearRect(0, 0, canvas.width, canvas.height);

    const state = stateRef.current;
    if (!state || !state.objects) return;

    // Draw objects
    ctx.fillStyle = 'rgba(59, 130, 246, 0.6)'; // accent-primary transparent
    ctx.strokeStyle = '#3b82f6';
    ctx.lineWidth = 1;

    for (const obj of state.objects) {
      ctx.fillRect(obj.x, obj.y, obj.w, obj.h);
      ctx.strokeRect(obj.x, obj.y, obj.w, obj.h);
    }

    // Highlight collisions
    const collisions = new Set(state.collisions.flat());
    if (collisions.size > 0) {
      ctx.fillStyle = 'rgba(239, 68, 68, 0.6)'; // danger transparent
      ctx.strokeStyle = '#ef4444';
      ctx.lineWidth = 2;
      for (const obj of state.objects) {
        if (collisions.has(obj.id)) {
          ctx.fillRect(obj.x, obj.y, obj.w, obj.h);
          ctx.strokeRect(obj.x, obj.y, obj.w, obj.h);
        }
      }
    }
  };

  const handleConfigChange = (e: React.ChangeEvent<HTMLInputElement | HTMLSelectElement>) => {
    const { name, value, type } = e.target;
    setConfig(prev => ({
      ...prev,
      [name]: type === 'number' ? Number(value) : value,
    }));
  };

  const applyConfig = () => {
    setIsPlaying(false);
    initSimulation(config);
  };

  return (
    <div className="flex-col gap-6">
      {/* Upper Simulation Section: Controls Sidebar + Canvas */}
      <div className="flex gap-6" style={{ flexWrap: 'wrap' }}>
        {/* Controls Sidebar */}
        <div className="panel flex-col gap-4" style={{ width: '320px', flexShrink: 0 }}>
          <h3>Configuration</h3>
          {error && <div style={{ color: 'var(--danger)', fontSize: '0.875rem' }}>{error}</div>}
          
          <div className="flex-col gap-2">
            <label className="text-sm text-secondary">Algorithm</label>
            <select name="algorithm" value={config.algorithm} onChange={handleConfigChange} className="w-full">
              <option value="Adaptive">Adaptive</option>
              <option value="SweepAndPrune">Sweep and Prune</option>
              <option value="UniformGrid">Uniform Grid</option>
              <option value="QuadTree">QuadTree</option>
              <option value="BruteForce">Brute Force</option>
            </select>
          </div>

          <div className="flex-col gap-2">
            <label className="text-sm text-secondary">Object Count (N)</label>
            <input type="number" name="objectCount" min="10" max="25000" step="100" value={config.objectCount} onChange={handleConfigChange} className="w-full" />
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
          
          <div className="flex-col gap-2">
            <label className="text-sm text-secondary">Movement</label>
            <select name="movementLevel" value={config.movementLevel} onChange={handleConfigChange} className="w-full">
              <option value="Static">Static</option>
              <option value="Low">Low</option>
              <option value="Medium">Medium</option>
              <option value="High">High</option>
            </select>
          </div>

          <button className="btn-primary mt-4 w-full" onClick={applyConfig}>
            Restart with Config
          </button>

          <hr style={{ borderColor: 'var(--border-color)', margin: '1rem 0' }} />

          <h3>Metrics</h3>
          {metrics ? (
            <div className="flex-col gap-2 text-sm text-mono">
              <div className="flex justify-between"><span>Collisions:</span> <span style={{color: 'var(--danger)'}}>{metrics.actualCollisions}</span></div>
              <div className="flex justify-between"><span>Pairs Checked:</span> <span>{metrics.pairsChecked}</span></div>
              <div className="flex justify-between"><span>Build Time:</span> <span>{metrics.buildTimeMs.toFixed(3)} ms</span></div>
              <div className="flex justify-between"><span>Broad Phase:</span> <span>{metrics.broadPhaseTimeMs.toFixed(3)} ms</span></div>
              <div className="flex justify-between"><span>Narrow Phase:</span> <span>{metrics.narrowPhaseTimeMs.toFixed(3)} ms</span></div>
              <div className="flex justify-between"><span>Total C++ Time:</span> <span>{((metrics.buildTimeMs) + (metrics.broadPhaseTimeMs) + (metrics.narrowPhaseTimeMs)).toFixed(3)} ms</span></div>
            </div>
          ) : (
            <p className="text-sm text-secondary">No metrics yet.</p>
          )}
        </div>

        {/* Main Canvas Area */}
        <div className="flex-col gap-4" style={{ flex: 1, minWidth: '320px' }}>
          <div className="panel flex justify-between items-center" style={{ padding: '1rem 1.5rem' }}>
            <div className="flex gap-4">
              <button className="btn-primary flex items-center gap-2" onClick={() => setIsPlaying(!isPlaying)}>
                {isPlaying ? <Pause size={18} /> : <Play size={18} />} {isPlaying ? 'Pause' : 'Play'}
              </button>
              <button className="btn-secondary flex items-center gap-2" onClick={step} disabled={isPlaying}>
                <StepForward size={18} /> Step
              </button>
              <button className="btn-secondary flex items-center gap-2" onClick={() => initSimulation()}>
                <RotateCcw size={18} /> Reset
              </button>
            </div>
          </div>

          <div className="panel" style={{ padding: 0, overflow: 'hidden', display: 'flex', justifyContent: 'center', alignItems: 'center', backgroundColor: '#000' }}>
            <canvas
              ref={canvasRef}
              width={800}
              height={600}
              style={{ 
                maxWidth: '100%', 
                height: 'auto',
                border: '1px solid var(--border-color)',
                backgroundColor: '#000'
              }}
            />
          </div>
        </div>
      </div>

      {/* Complexity of Current Configuration Graph & Analysis Section */}
      <ComplexitySection
        algorithm={config.algorithm}
        objectCount={config.objectCount}
        distribution={config.distribution}
        movementLevel={config.movementLevel}
        metrics={metrics}
        history={history}
      />
    </div>
  );
}

