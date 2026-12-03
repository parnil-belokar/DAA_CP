import { useState, useMemo } from 'react';
import {
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  Legend,
  ResponsiveContainer,
  ReferenceLine,
} from 'recharts';
import {
  TrendingUp,
  Activity,
  Layers,
  Cpu,
  Clock,
  Zap,
  Info,
} from 'lucide-react';
import type { SimulationMetrics } from '../api/client';

export interface FrameHistoryPoint {
  frame: number;
  pairsChecked: number;
  actualCollisions: number;
  bruteForceBaseline: number;
  broadPhaseTimeMs: number;
  narrowPhaseTimeMs: number;
}

interface ComplexitySectionProps {
  algorithm: string;
  objectCount: number;
  distribution: string;
  movementLevel: string;
  metrics?: SimulationMetrics;
  history?: FrameHistoryPoint[];
}

interface AlgorithmMetadata {
  id: string;
  displayName: string;
  color: string;
  bestCase: string;
  averageCase: string;
  worstCase: string;
  spaceComplexity: string;
  paradigm: string;
  distributionBehavior: Record<string, string>;
  description: string;
}

const ALGORITHMS: Record<string, AlgorithmMetadata> = {
  Adaptive: {
    id: 'Adaptive',
    displayName: 'Adaptive Strategy',
    color: '#3b82f6', // blue
    bestCase: 'O(N)',
    averageCase: 'O(N) - O(N log N)',
    worstCase: 'O(N²)',
    spaceComplexity: 'O(N)',
    paradigm: 'Threshold-Based Hybrid (SAP + Grid + QuadTree)',
    distributionBehavior: {
      Random: 'Adapts to uniform low-density grid mode with O(N) linear performance.',
      Uniform: 'Locks into optimal grid resolution; near-zero broadphase overhead.',
      SingleCluster: 'Detects high spatial entropy and switches to hierarchical partition.',
      MultipleClusters: 'Isolates clusters using bounding hierarchy, pruning cross-cluster checks.',
    },
    description:
      'Dynamically monitors spatial entropy and particle dispersion per frame. Automatically routes between uniform hashing and hierarchical subdivision, avoiding pathological worst-cases.',
  },
  UniformGrid: {
    id: 'UniformGrid',
    displayName: 'Uniform Spatial Grid',
    color: '#10b981', // green
    bestCase: 'O(N)',
    averageCase: 'O(N)',
    worstCase: 'O(N²)',
    spaceComplexity: 'O(Cells + N)',
    paradigm: 'Spatial Hashing & Bucket Partitioning',
    distributionBehavior: {
      Random: 'High efficiency; objects evenly spread across grid buckets.',
      Uniform: 'Optimal operating regime; constant average objects per bucket.',
      SingleCluster: 'Severe degradation; all objects hash into 1-4 buckets, approaching O(N²).',
      MultipleClusters: 'Cluster buckets become hot-spots; intra-bucket checks spike.',
    },
    description:
      'Discretizes world coordinates into a fixed 2D grid matrix. Objects are indexed into grid cells in O(1). Ideal for uniform density, but sensitive to extreme spatial clustering.',
  },
  QuadTree: {
    id: 'QuadTree',
    displayName: 'Hierarchical QuadTree',
    color: '#f59e0b', // amber
    bestCase: 'O(N log N)',
    averageCase: 'O(N log N)',
    worstCase: 'O(N²)',
    spaceComplexity: 'O(N log N)',
    paradigm: 'Hierarchical Space Partitioning',
    distributionBehavior: {
      Random: 'Balanced tree depth (~log4 N); efficient multi-level spatial culling.',
      Uniform: 'Slightly higher overhead than Grid due to pointer chasing and recursion.',
      SingleCluster: 'Tree becomes unbalanced; deep narrow branch down to max-depth.',
      MultipleClusters: 'Naturally groups clusters into tree quadrants with minimal leak.',
    },
    description:
      'Recursively partitions the 2D plane into four quadrants. Excellent for non-uniform and clustered scenarios, but incurs pointer traversal and tree rebuild costs.',
  },
  SweepAndPrune: {
    id: 'SweepAndPrune',
    displayName: 'Sweep and Prune (1D/2D)',
    color: '#8b5cf6', // purple
    bestCase: 'O(N)',
    averageCase: 'O(N log N)',
    worstCase: 'O(N²)',
    spaceComplexity: 'O(N)',
    paradigm: 'Coordinate Sorting & Axis Projection',
    distributionBehavior: {
      Random: 'Standard sort overhead O(N log N); efficient 1D interval overlap test.',
      Uniform: 'Uniform intervals keep active intervals small; solid pruning ratio.',
      SingleCluster: 'Intervals overlap along sorting axis, generating O(N²) potential candidates.',
      MultipleClusters: 'Gaps between clusters cull broad swathes along projection axis.',
    },
    description:
      'Projects bounding intervals onto axes and sorts endpoints. Exploits frame-to-frame temporal coherence for O(N) updates, but axis overlap density dictates candidate checks.',
  },
  BruteForce: {
    id: 'BruteForce',
    displayName: 'Brute Force (All-Pairs)',
    color: '#ef4444', // red
    bestCase: 'O(N²)',
    averageCase: 'O(N²)',
    worstCase: 'O(N²)',
    spaceComplexity: 'O(1) aux',
    paradigm: 'Exhaustive Pairwise Comparison',
    distributionBehavior: {
      Random: 'Exactly N(N-1)/2 tests regardless of spatial layout.',
      Uniform: 'Exactly N(N-1)/2 tests regardless of spatial layout.',
      SingleCluster: 'Exactly N(N-1)/2 tests regardless of spatial layout.',
      MultipleClusters: 'Exactly N(N-1)/2 tests regardless of spatial layout.',
    },
    description:
      'Exhaustively tests every object against every other object without spatial culling. Deterministic N(N-1)/2 pairs, resulting in quadratic runtime explosion for N > 2,000.',
  },
};

export function ComplexitySection({
  algorithm,
  objectCount,
  distribution,
  movementLevel,
  metrics,
  history = [],
}: ComplexitySectionProps) {
  const [viewMode, setViewMode] = useState<'curves' | 'history'>('curves');
  const [scaleMode, setScaleMode] = useState<'log' | 'linear'>('log');
  const [isolatedView, setIsolatedView] = useState(false);
  const [historyScaleMode, setHistoryScaleMode] = useState<'linear' | 'log'>('linear');
  const [showHistoryBaseline, setShowHistoryBaseline] = useState(false);

  const activeAlgo = ALGORITHMS[algorithm] || ALGORITHMS.Adaptive;

  // Compute baseline and expected operations at the current configuration
  const currentBaseline = useMemo(() => {
    return Math.floor((objectCount * (objectCount - 1)) / 2);
  }, [objectCount]);

  const currentExpectedOps = useMemo(() => {
    const n = objectCount;
    const log2n = Math.log2(Math.max(n, 2));
    switch (algorithm) {
      case 'UniformGrid':
        return Math.round(5.5 * n);
      case 'QuadTree':
        return Math.round(3.2 * n * log2n);
      case 'SweepAndPrune':
        return Math.round(1.5 * n * log2n + 2 * n);
      case 'Adaptive':
        return Math.round(2.2 * n * Math.pow(log2n, 0.65) + 3 * n);
      case 'BruteForce':
      default:
        return currentBaseline;
    }
  }, [algorithm, objectCount, currentBaseline]);

  const theoreticalPruningPercent = useMemo(() => {
    if (currentBaseline <= 0 || algorithm === 'BruteForce') return 0;
    return Math.max(0, ((1 - currentExpectedOps / currentBaseline) * 100));
  }, [currentBaseline, currentExpectedOps, algorithm]);

  const realizedPruningPercent = useMemo(() => {
    if (!metrics || currentBaseline <= 0) return null;
    return Math.max(0, ((1 - metrics.pairsChecked / currentBaseline) * 100));
  }, [metrics, currentBaseline]);

  // Generate curve datapoints covering N in [50, max(25000, objectCount)]
  const curveData = useMemo(() => {
    const basePoints = [50, 100, 250, 500, 1000, 2000, 3500, 5000, 7500, 10000, 15000, 20000, 25000];
    const pointsSet = new Set(basePoints);
    if (objectCount >= 2) {
      pointsSet.add(objectCount);
    }
    const sortedPoints = Array.from(pointsSet).sort((a, b) => a - b);

    return sortedPoints.map((n) => {
      const log2n = Math.log2(Math.max(n, 2));
      const bf = Math.floor((n * (n - 1)) / 2);
      const grid = Math.round(5.5 * n);
      const quad = Math.round(3.2 * n * log2n);
      const sap = Math.round(1.5 * n * log2n + 2 * n);
      const adaptive = Math.round(2.2 * n * Math.pow(log2n, 0.65) + 3 * n);

      if (scaleMode === 'log') {
        return {
          n,
          isCurrent: n === objectCount,
          BruteForce: Number(Math.log10(Math.max(bf, 1)).toFixed(3)),
          UniformGrid: Number(Math.log10(Math.max(grid, 1)).toFixed(3)),
          QuadTree: Number(Math.log10(Math.max(quad, 1)).toFixed(3)),
          SweepAndPrune: Number(Math.log10(Math.max(sap, 1)).toFixed(3)),
          Adaptive: Number(Math.log10(Math.max(adaptive, 1)).toFixed(3)),
          raw_BruteForce: bf,
          raw_UniformGrid: grid,
          raw_QuadTree: quad,
          raw_SweepAndPrune: sap,
          raw_Adaptive: adaptive,
        };
      }

      return {
        n,
        isCurrent: n === objectCount,
        BruteForce: bf,
        UniformGrid: grid,
        QuadTree: quad,
        SweepAndPrune: sap,
        Adaptive: adaptive,
        raw_BruteForce: bf,
        raw_UniformGrid: grid,
        raw_QuadTree: quad,
        raw_SweepAndPrune: sap,
        raw_Adaptive: adaptive,
      };
    });
  }, [objectCount, scaleMode]);

  const historyChartData = useMemo(() => {
    return history.map((pt) => {
      if (historyScaleMode === 'log') {
        return {
          frame: pt.frame,
          bruteForceBaseline: Number(Math.log10(Math.max(pt.bruteForceBaseline, 1)).toFixed(3)),
          pairsChecked: Number(Math.log10(Math.max(pt.pairsChecked, 1)).toFixed(3)),
          actualCollisions: Number(Math.log10(Math.max(pt.actualCollisions, 1)).toFixed(3)),
          raw_bruteForceBaseline: pt.bruteForceBaseline,
          raw_pairsChecked: pt.pairsChecked,
          raw_actualCollisions: pt.actualCollisions,
        };
      }
      return {
        ...pt,
        raw_bruteForceBaseline: pt.bruteForceBaseline,
        raw_pairsChecked: pt.pairsChecked,
        raw_actualCollisions: pt.actualCollisions,
      };
    });
  }, [history, historyScaleMode]);

  const historyMaxLog = useMemo(() => {
    if (historyChartData.length === 0) return 4;
    let maxVal = 1;
    for (const pt of historyChartData) {
      if (showHistoryBaseline && pt.bruteForceBaseline > maxVal) maxVal = pt.bruteForceBaseline;
      if (pt.pairsChecked > maxVal) maxVal = pt.pairsChecked;
      if (pt.actualCollisions > maxVal) maxVal = pt.actualCollisions;
    }
    return Math.max(1, Math.ceil(maxVal));
  }, [historyChartData, showHistoryBaseline]);

  return (
    <div className="panel flex-col gap-6" style={{ width: '100%' }}>
      {/* Section Header */}
      <div className="flex justify-between items-center flex-wrap gap-4">
        <div className="flex-col gap-1">
          <div className="flex items-center gap-2">
            <Activity size={20} style={{ color: activeAlgo.color }} />
            <h3 style={{ margin: 0 }}>Complexity of Current Configuration</h3>
            <span
              className="status-badge"
              style={{
                backgroundColor: `${activeAlgo.color}1a`,
                color: activeAlgo.color,
                border: `1px solid ${activeAlgo.color}40`,
              }}
            >
              {activeAlgo.displayName}
            </span>
          </div>
          <p className="text-secondary text-sm" style={{ margin: 0 }}>
            Theoretical scaling curves, space-time complexities, and empirical search-space pruning at{' '}
            <strong style={{ color: '#fff' }}>N = {objectCount.toLocaleString()}</strong> ({distribution} distribution).
          </p>
        </div>

        {/* View Mode Switcher */}
        <div className="flex gap-2">
          <button
            className={viewMode === 'curves' ? 'btn-primary' : 'btn-secondary'}
            onClick={() => setViewMode('curves')}
            style={{ fontSize: '0.85rem', padding: '0.4rem 0.8rem' }}
          >
            <TrendingUp size={15} style={{ display: 'inline', marginRight: '6px', verticalAlign: '-2px' }} />
            Theoretical Curves vs N
          </button>
          <button
            className={viewMode === 'history' ? 'btn-primary' : 'btn-secondary'}
            onClick={() => setViewMode('history')}
            style={{ fontSize: '0.85rem', padding: '0.4rem 0.8rem' }}
          >
            <Cpu size={15} style={{ display: 'inline', marginRight: '6px', verticalAlign: '-2px' }} />
            Live Frame Pruning ({history.length} frames)
          </button>
        </div>
      </div>

      {/* Top Cards: Complexity Profile */}
      <div
        style={{
          display: 'grid',
          gridTemplateColumns: 'repeat(auto-fit, minmax(220px, 1fr))',
          gap: '1rem',
        }}
      >
        {/* Card 1: Big-O */}
        <div
          style={{
            backgroundColor: '#0d1322',
            border: `1px solid ${activeAlgo.color}44`,
            borderRadius: '6px',
            padding: '1rem',
          }}
          className="flex-col gap-1"
        >
          <div className="flex justify-between items-center text-secondary text-sm">
            <span>Time Complexity</span>
            <Zap size={15} style={{ color: activeAlgo.color }} />
          </div>
          <div className="text-mono" style={{ fontSize: '1.35rem', fontWeight: 700, color: activeAlgo.color }}>
            {activeAlgo.averageCase}
          </div>
          <div className="text-secondary text-sm" style={{ fontSize: '0.78rem' }}>
            Worst: <span style={{ color: '#e5e7eb' }}>{activeAlgo.worstCase}</span> | Best: <span style={{ color: '#e5e7eb' }}>{activeAlgo.bestCase}</span>
          </div>
        </div>

        {/* Card 2: Space Complexity */}
        <div
          style={{
            backgroundColor: '#0d1322',
            border: '1px solid var(--border-color)',
            borderRadius: '6px',
            padding: '1rem',
          }}
          className="flex-col gap-1"
        >
          <div className="flex justify-between items-center text-secondary text-sm">
            <span>Space Complexity</span>
            <Layers size={15} style={{ color: 'var(--text-secondary)' }} />
          </div>
          <div className="text-mono" style={{ fontSize: '1.35rem', fontWeight: 700, color: '#e5e7eb' }}>
            {activeAlgo.spaceComplexity}
          </div>
          <div className="text-secondary text-sm" style={{ fontSize: '0.78rem' }}>
            Paradigm: <span style={{ color: '#cbd5e1' }}>{activeAlgo.paradigm.split('(')[0]}</span>
          </div>
        </div>

        {/* Card 3: Unpartitioned Baseline */}
        <div
          style={{
            backgroundColor: '#0d1322',
            border: '1px solid var(--border-color)',
            borderRadius: '6px',
            padding: '1rem',
          }}
          className="flex-col gap-1"
        >
          <div className="flex justify-between items-center text-secondary text-sm">
            <span>Brute-Force Baseline</span>
            <Clock size={15} style={{ color: 'var(--danger)' }} />
          </div>
          <div className="text-mono" style={{ fontSize: '1.35rem', fontWeight: 700, color: 'var(--danger)' }}>
            {currentBaseline.toLocaleString()}
          </div>
          <div className="text-secondary text-sm" style={{ fontSize: '0.78rem' }}>
            Unpartitioned N(N-1)/2 pairs at N={objectCount}
          </div>
        </div>

        {/* Card 4: Realized Pruning */}
        <div
          style={{
            backgroundColor: '#0d1322',
            border: '1px solid var(--border-color)',
            borderRadius: '6px',
            padding: '1rem',
          }}
          className="flex-col gap-1"
        >
          <div className="flex justify-between items-center text-secondary text-sm">
            <span>Pruning vs Baseline</span>
            <TrendingUp size={15} style={{ color: 'var(--success)' }} />
          </div>
          <div className="text-mono" style={{ fontSize: '1.35rem', fontWeight: 700, color: 'var(--success)' }}>
            {realizedPruningPercent !== null
              ? `${realizedPruningPercent.toFixed(2)}%`
              : `${theoreticalPruningPercent.toFixed(2)}% (est)`}
          </div>
          <div className="text-secondary text-sm" style={{ fontSize: '0.78rem' }}>
            {metrics
              ? `${metrics.pairsChecked.toLocaleString()} pairs tested in C++`
              : `~${currentExpectedOps.toLocaleString()} expected checks`}
          </div>
        </div>
      </div>

      {/* Main Chart Area */}
      <div
        style={{
          backgroundColor: '#090d16',
          border: '1px solid var(--border-color)',
          borderRadius: '8px',
          padding: '1.25rem',
        }}
        className="flex-col gap-4"
      >
        {viewMode === 'curves' ? (
          <>
            {/* Chart Sub-Controls */}
            <div className="flex justify-between items-center flex-wrap gap-3">
              <div className="flex items-center gap-2 text-sm text-secondary">
                <Info size={16} />
                <span>
                  Plotting operations growth across object scale <em>N</em>. Blue dashed line marks current{' '}
                  <strong style={{ color: '#fff' }}>N = {objectCount.toLocaleString()}</strong>.
                </span>
              </div>

              <div className="flex items-center gap-2">
                <button
                  className={isolatedView ? 'btn-primary' : 'btn-secondary'}
                  onClick={() => setIsolatedView(!isolatedView)}
                  style={{ fontSize: '0.78rem', padding: '0.3rem 0.6rem' }}
                >
                  {isolatedView ? 'Show All Algorithms' : `Isolate ${activeAlgo.displayName}`}
                </button>
                <div className="flex items-center gap-1" style={{ fontSize: '0.78rem' }}>
                  <span className="text-secondary">Y-Scale:</span>
                  <button
                    className={scaleMode === 'log' ? 'btn-primary' : 'btn-secondary'}
                    onClick={() => setScaleMode('log')}
                    style={{ fontSize: '0.75rem', padding: '0.25rem 0.5rem' }}
                  >
                    Log10
                  </button>
                  <button
                    className={scaleMode === 'linear' ? 'btn-primary' : 'btn-secondary'}
                    onClick={() => setScaleMode('linear')}
                    style={{ fontSize: '0.75rem', padding: '0.25rem 0.5rem' }}
                  >
                    Linear
                  </button>
                </div>
              </div>
            </div>

            {/* Recharts Container */}
            <div style={{ width: '100%', height: '360px' }}>
              <ResponsiveContainer width="100%" height="100%">
                <LineChart data={curveData} margin={{ top: 20, right: 30, left: 20, bottom: 25 }}>
                  <CartesianGrid strokeDasharray="3 3" stroke="#1f2937" />
                  <XAxis
                    dataKey="n"
                    type="number"
                    domain={[0, Math.max(25000, objectCount)]}
                    stroke="#9ca3af"
                    label={{
                      value: 'Object Count (N)',
                      position: 'bottom',
                      offset: 10,
                      fill: '#9ca3af',
                      fontSize: 12,
                    }}
                    tickFormatter={(v) => (v >= 1000 ? `${v / 1000}k` : `${v}`)}
                  />
                  <YAxis
                    stroke="#9ca3af"
                    width={75}
                    domain={scaleMode === 'log' ? [0, 9] : [0, 'auto']}
                    ticks={scaleMode === 'log' ? [0, 3, 6, 9] : undefined}
                    label={{
                      value: scaleMode === 'log' ? 'Complexity Log10(Ops)' : 'Theoretical Ops / Checks',
                      angle: -90,
                      position: 'insideLeft',
                      fill: '#9ca3af',
                      fontSize: 12,
                      offset: 5,
                      style: { textAnchor: 'middle' },
                    }}
                    tickFormatter={(v) => {
                      if (scaleMode === 'log') {
                        return Number.isInteger(v) ? `10^${v}` : `10^${Number(v).toFixed(1)}`;
                      }
                      if (v >= 1e6) return `${(v / 1e6).toFixed(1)}M`;
                      if (v >= 1e3) return `${(v / 1e3).toFixed(0)}k`;
                      return `${v}`;
                    }}
                  />
                  <Tooltip
                    contentStyle={{
                      backgroundColor: '#111827',
                      borderColor: '#374151',
                      borderRadius: '6px',
                      color: '#e5e7eb',
                      fontSize: '0.82rem',
                    }}
                    formatter={(val: any, name: any, item: any) => {
                      const rawKey = `raw_${item?.dataKey}`;
                      const rawVal = item?.payload?.[rawKey];
                      const formatted = rawVal !== undefined ? rawVal.toLocaleString() : val;
                      return [
                        scaleMode === 'log' ? `${formatted} ops (10^${Number(val).toFixed(2)})` : `${formatted} ops`,
                        name,
                      ];
                    }}
                    labelFormatter={(label) => `Object Count N = ${Number(label).toLocaleString()}`}
                  />
                  <Legend verticalAlign="top" height={36} wrapperStyle={{ fontSize: '0.8rem' }} />

                  {/* Reference line marking CURRENT CONFIGURATION N */}
                  <ReferenceLine
                    x={objectCount}
                    stroke="#60a5fa"
                    strokeDasharray="4 4"
                    strokeWidth={2}
                    label={{
                      value: `Current N=${objectCount.toLocaleString()}`,
                      position: objectCount < Math.max(25000, objectCount) / 2 ? 'insideTopLeft' : 'insideTopRight',
                      fill: '#93c5fd',
                      fontSize: 11,
                      dx: objectCount < Math.max(25000, objectCount) / 2 ? 6 : -6,
                    }}
                  />

                  {/* Brute Force (baseline) */}
                  <Line
                    type="monotone"
                    dataKey="BruteForce"
                    name="Brute Force O(N²)"
                    stroke="#ef4444"
                    strokeWidth={algorithm === 'BruteForce' ? 3.5 : 1.5}
                    strokeDasharray={algorithm === 'BruteForce' ? undefined : '4 2'}
                    dot={false}
                    opacity={isolatedView && algorithm !== 'BruteForce' ? 0.2 : 0.85}
                  />

                  {/* Sweep and Prune */}
                  {(!isolatedView || algorithm === 'SweepAndPrune') && (
                    <Line
                      type="monotone"
                      dataKey="SweepAndPrune"
                      name="Sweep and Prune O(N log N)"
                      stroke="#8b5cf6"
                      strokeWidth={algorithm === 'SweepAndPrune' ? 3.5 : 1.5}
                      dot={false}
                      opacity={isolatedView && algorithm !== 'SweepAndPrune' ? 0.2 : 0.85}
                    />
                  )}

                  {/* QuadTree */}
                  {(!isolatedView || algorithm === 'QuadTree') && (
                    <Line
                      type="monotone"
                      dataKey="QuadTree"
                      name="QuadTree O(N log N)"
                      stroke="#f59e0b"
                      strokeWidth={algorithm === 'QuadTree' ? 3.5 : 1.5}
                      dot={false}
                      opacity={isolatedView && algorithm !== 'QuadTree' ? 0.2 : 0.85}
                    />
                  )}

                  {/* Uniform Grid */}
                  {(!isolatedView || algorithm === 'UniformGrid') && (
                    <Line
                      type="monotone"
                      dataKey="UniformGrid"
                      name="Uniform Grid O(N)"
                      stroke="#10b981"
                      strokeWidth={algorithm === 'UniformGrid' ? 3.5 : 1.5}
                      dot={false}
                      opacity={isolatedView && algorithm !== 'UniformGrid' ? 0.2 : 0.85}
                    />
                  )}

                  {/* Adaptive */}
                  {(!isolatedView || algorithm === 'Adaptive') && (
                    <Line
                      type="monotone"
                      dataKey="Adaptive"
                      name="Adaptive O(N) ~ O(N log N)"
                      stroke="#3b82f6"
                      strokeWidth={algorithm === 'Adaptive' ? 3.5 : 1.5}
                      dot={false}
                      opacity={isolatedView && algorithm !== 'Adaptive' ? 0.2 : 1}
                    />
                  )}
                </LineChart>
              </ResponsiveContainer>
            </div>
          </>
        ) : (
          <>
            {/* Live History View */}
            <div className="flex justify-between items-center flex-wrap text-sm text-secondary" style={{ gap: '0.75rem' }}>
              <span>
                Real-time C++ narrowphase candidates evaluated per frame vs Brute-Force baseline (
                {currentBaseline.toLocaleString()} pairs).
              </span>
              <div className="flex items-center flex-wrap" style={{ gap: '0.75rem' }}>
                <button
                  className={showHistoryBaseline ? 'btn-primary' : 'btn-secondary'}
                  onClick={() => setShowHistoryBaseline(!showHistoryBaseline)}
                  style={{ fontSize: '0.78rem', padding: '0.3rem 0.6rem' }}
                >
                  {showHistoryBaseline ? 'Hide Brute-Force Baseline' : 'Show Brute-Force Baseline'}
                </button>
                <div className="flex items-center" style={{ fontSize: '0.78rem', gap: '0.35rem' }}>
                  <span className="text-secondary">Y-Scale:</span>
                  <button
                    className={historyScaleMode === 'log' ? 'btn-primary' : 'btn-secondary'}
                    onClick={() => setHistoryScaleMode('log')}
                    style={{ fontSize: '0.75rem', padding: '0.25rem 0.5rem' }}
                  >
                    Log10
                  </button>
                  <button
                    className={historyScaleMode === 'linear' ? 'btn-primary' : 'btn-secondary'}
                    onClick={() => setHistoryScaleMode('linear')}
                    style={{ fontSize: '0.75rem', padding: '0.25rem 0.5rem' }}
                  >
                    Linear
                  </button>
                </div>
                <span className="text-mono" style={{ color: 'var(--success)' }}>
                  {history.length} frames logged
                </span>
              </div>
            </div>

            {history.length === 0 ? (
              <div
                style={{
                  height: '320px',
                  display: 'flex',
                  alignItems: 'center',
                  justifyContent: 'center',
                  color: 'var(--text-secondary)',
                  fontSize: '0.9rem',
                }}
              >
                Press &quot;Play&quot; or &quot;Step&quot; above to capture real-time C++ frame execution history.
              </div>
            ) : (
              <div style={{ width: '100%', height: '360px' }}>
                <ResponsiveContainer width="100%" height="100%">
                  <LineChart data={historyChartData} margin={{ top: 20, right: 30, left: 20, bottom: 25 }}>
                    <CartesianGrid strokeDasharray="3 3" stroke="#1f2937" />
                    <XAxis
                      dataKey="frame"
                      stroke="#9ca3af"
                      label={{
                        value: 'Simulation Frame',
                        position: 'bottom',
                        offset: 10,
                        fill: '#9ca3af',
                        fontSize: 12,
                      }}
                    />
                    <YAxis
                      stroke="#9ca3af"
                      width={75}
                      domain={historyScaleMode === 'log' ? [0, historyMaxLog] : [0, 'auto']}
                      ticks={
                        historyScaleMode === 'log'
                          ? Array.from({ length: historyMaxLog + 1 }, (_, i) => i)
                          : undefined
                      }
                      label={{
                        value: historyScaleMode === 'log' ? 'Pairs Log10(Count)' : 'Candidate Pairs Evaluated',
                        angle: -90,
                        position: 'insideLeft',
                        fill: '#9ca3af',
                        fontSize: 12,
                        offset: 5,
                        style: { textAnchor: 'middle' },
                      }}
                      tickFormatter={(v) => {
                        if (historyScaleMode === 'log') {
                          return Number.isInteger(v) ? `10^${v}` : `10^${Number(v).toFixed(1)}`;
                        }
                        if (v >= 1e6) return `${(v / 1e6).toFixed(1)}M`;
                        if (v >= 1e3) return `${(v / 1e3).toFixed(1).replace(/\.0$/, '')}k`;
                        return `${v}`;
                      }}
                    />
                    <Tooltip
                      contentStyle={{
                        backgroundColor: '#111827',
                        borderColor: '#374151',
                        borderRadius: '6px',
                        color: '#e5e7eb',
                        fontSize: '0.82rem',
                      }}
                      labelFormatter={(label) => `Frame ${label}`}
                      formatter={(val: any, name: any, item: any) => {
                        const rawKey = `raw_${item?.dataKey}`;
                        const rawVal = item?.payload?.[rawKey];
                        const formatted = rawVal !== undefined ? rawVal.toLocaleString() : Number(val).toLocaleString();
                        return [
                          historyScaleMode === 'log' ? `${formatted} (10^${Number(val).toFixed(2)})` : formatted,
                          name,
                        ];
                      }}
                    />
                    <Legend verticalAlign="top" height={36} wrapperStyle={{ fontSize: '0.8rem' }} />

                    {/* Baseline reference (optional so live curves aren't squashed in linear mode) */}
                    {showHistoryBaseline && (
                      <Line
                        type="stepAfter"
                        dataKey="bruteForceBaseline"
                        name={`Brute Force Baseline (${currentBaseline.toLocaleString()})`}
                        stroke="#ef4444"
                        strokeDasharray="4 2"
                        strokeWidth={1.5}
                        dot={false}
                        isAnimationActive={false}
                      />
                    )}

                    {/* Measured Pairs Checked */}
                    <Line
                      type="monotone"
                      dataKey="pairsChecked"
                      name="Pairs Checked (Spatial Partitioned)"
                      stroke="#3b82f6"
                      strokeWidth={2.5}
                      dot={{ r: 2 }}
                      isAnimationActive={false}
                    />

                    {/* Actual Collisions */}
                    <Line
                      type="monotone"
                      dataKey="actualCollisions"
                      name="Actual Collisions (Intersecting)"
                      stroke="#10b981"
                      strokeWidth={2}
                      dot={{ r: 2 }}
                      isAnimationActive={false}
                    />
                  </LineChart>
                </ResponsiveContainer>
              </div>
            )}
          </>
        )}
      </div>

      {/* Behavioral Analysis & Dynamic Matrix */}
      <div
        style={{
          display: 'grid',
          gridTemplateColumns: '1fr 1fr',
          gap: '1.25rem',
        }}
      >
        {/* Left: Configuration Behavior Insight */}
        <div
          style={{
            backgroundColor: '#0d1322',
            border: '1px solid var(--border-color)',
            borderRadius: '6px',
            padding: '1.25rem',
          }}
          className="flex-col gap-3"
        >
          <h4 style={{ margin: 0, fontSize: '0.95rem', display: 'flex', alignItems: 'center', gap: '8px' }}>
            <span
              style={{
                width: '8px',
                height: '8px',
                borderRadius: '50%',
                backgroundColor: activeAlgo.color,
                display: 'inline-block',
              }}
            />
            {activeAlgo.displayName} under {distribution} Distribution
          </h4>
          <p className="text-secondary text-sm" style={{ margin: 0, lineHeight: 1.6 }}>
            {activeAlgo.distributionBehavior[distribution] ||
              'Standard operational regime under current spatial configuration.'}
          </p>
          <div
            style={{
              backgroundColor: '#111827',
              borderLeft: `3px solid ${activeAlgo.color}`,
              padding: '0.75rem',
              borderRadius: '0 4px 4px 0',
              fontSize: '0.82rem',
              color: '#cbd5e1',
            }}
          >
            <strong>Computational Dynamics:</strong> Movement level set to{' '}
            <span style={{ color: '#fff' }}>{movementLevel}</span>. Spatial indexing updates occur every timestep dt=0.016s.
            Pruning efficiency remains high as long as density variance matches partition granularity.
          </div>
        </div>

        {/* Right: Comparative Complexity Matrix */}
        <div
          style={{
            backgroundColor: '#0d1322',
            border: '1px solid var(--border-color)',
            borderRadius: '6px',
            padding: '1.25rem',
          }}
          className="flex-col gap-3"
        >
          <h4 style={{ margin: 0, fontSize: '0.95rem' }}>Complexity Reference (All Algorithms)</h4>
          <div style={{ overflowX: 'auto' }}>
            <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: '0.8rem' }}>
              <thead>
                <tr style={{ borderBottom: '1px solid var(--border-color)', color: 'var(--text-secondary)' }}>
                  <th style={{ textAlign: 'left', padding: '0.4rem 0.5rem' }}>Algorithm</th>
                  <th style={{ textAlign: 'left', padding: '0.4rem 0.5rem' }}>Average Time</th>
                  <th style={{ textAlign: 'left', padding: '0.4rem 0.5rem' }}>Worst Case</th>
                  <th style={{ textAlign: 'left', padding: '0.4rem 0.5rem' }}>Space</th>
                </tr>
              </thead>
              <tbody>
                {Object.values(ALGORITHMS).map((algo) => {
                  const isActive = algo.id === algorithm;
                  return (
                    <tr
                      key={algo.id}
                      style={{
                        borderBottom: '1px solid #1f2937',
                        backgroundColor: isActive ? `${algo.color}15` : 'transparent',
                        fontWeight: isActive ? 600 : 400,
                      }}
                    >
                      <td style={{ padding: '0.45rem 0.5rem', color: isActive ? algo.color : '#e5e7eb' }}>
                        {algo.displayName} {isActive && '◀'}
                      </td>
                      <td style={{ padding: '0.45rem 0.5rem', fontFamily: 'var(--font-mono)' }}>{algo.averageCase}</td>
                      <td style={{ padding: '0.45rem 0.5rem', fontFamily: 'var(--font-mono)' }}>{algo.worstCase}</td>
                      <td style={{ padding: '0.45rem 0.5rem', fontFamily: 'var(--font-mono)' }}>{algo.spaceComplexity}</td>
                    </tr>
                  );
                })}
              </tbody>
            </table>
          </div>
        </div>
      </div>
    </div>
  );
}
