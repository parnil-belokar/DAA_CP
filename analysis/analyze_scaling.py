import os
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

def run_analysis():
    os.makedirs('analysis/results', exist_ok=True)
    
    if not os.path.exists('benchmark_results.csv'):
        print("No benchmark_results.csv found.")
        return
        
    df = pd.read_csv('benchmark_results.csv')
    
    # Filter out INFEASIBLE and TIMEOUT
    df = df[df['correctness_status'] == 'Valid'].copy()
    
    # Clean string param "null" to actual NaN
    df['grid_cell_size'] = df['grid_cell_size'].replace('null', np.nan)
    df['quadtree_capacity'] = df['quadtree_capacity'].replace('null', np.nan)
    df['quadtree_max_depth'] = df['quadtree_max_depth'].replace('null', np.nan)

    # Full config strings
    df['FullAlgo'] = df['algorithm']
    mask_grid = df['algorithm'] == 'UniformGrid'
    df.loc[mask_grid, 'FullAlgo'] = 'Grid_' + df.loc[mask_grid, 'grid_cell_size'].astype(str)
    mask_qt = df['algorithm'] == 'QuadTree'
    df.loc[mask_qt, 'FullAlgo'] = 'QT_' + df.loc[mask_qt, 'quadtree_capacity'].astype(str) + '_' + df.loc[mask_qt, 'quadtree_max_depth'].astype(str)

    # ==========================================
    # 13. SCALING SUMMARY CSV
    # ==========================================
    summary_list = []
    
    for count, group in df.groupby('object_count'):
        fixed_group = group[group['algorithm'] != 'Adaptive'].sort_values('average_total_time_ms')
        adaptive_row = group[group['algorithm'] == 'Adaptive']
        
        if fixed_group.empty:
            continue
            
        # Best fixed algorithm overall
        fastest_fixed = fixed_group.iloc[0]
        
        adaptive_time = adaptive_row['average_total_time_ms'].values[0] if not adaptive_row.empty else float('nan')
        fixed_time = fastest_fixed['average_total_time_ms']
        
        # Calculate Speedup and Regret
        adaptive_speedup = fixed_time / adaptive_time if adaptive_time > 0 else float('nan')
        adaptive_regret = ((adaptive_time - fixed_time) / fixed_time) * 100 if fixed_time > 0 else float('nan')
        
        # Candidate pairs calculation
        bf_row = group[group['algorithm'] == 'BruteForce']
        bf_candidates = bf_row['candidate_pairs'].values[0] if not bf_row.empty else (count * (count - 1)) / 2
        
        best_candidates = fastest_fixed['candidate_pairs']
        red_ratio = bf_candidates / best_candidates if best_candidates > 0 else 0
        
        adaptive_selected_algo = 'Adaptive'
        
        summary_list.append({
            'object_count': count,
            'best_fixed_algorithm': fastest_fixed['algorithm'],
            'best_fixed_configuration': fastest_fixed['FullAlgo'],
            'best_fixed_time_ms': fixed_time,
            'adaptive_time_ms': adaptive_time,
            'adaptive_selected_algorithm': adaptive_selected_algo,
            'adaptive_speedup': adaptive_speedup,
            'adaptive_regret_percent': adaptive_regret,
            'bruteforce_candidate_pairs': bf_candidates,
            'best_fixed_candidate_pairs': best_candidates,
            'candidate_reduction_ratio': red_ratio,
            'correctness_status': fastest_fixed['correctness_status']
        })
        
    summary_df = pd.DataFrame(summary_list).sort_values('object_count')
    summary_df.to_csv('analysis/results/scaling_summary.csv', index=False)

    print("Crossover Analysis:")
    for idx, row in summary_df.iterrows():
        print(f"{row['object_count']} -> {row['best_fixed_algorithm']}")

    # ==========================================
    # 15. SCALING PLOTS
    # ==========================================

    def get_best_for_algo(algo_name):
        res = []
        for c, g in df[df['algorithm'] == algo_name].groupby('object_count'):
            best_idx = g['average_total_time_ms'].idxmin()
            res.append(g.loc[best_idx])
        return pd.DataFrame(res).sort_values('object_count')

    bf_df = get_best_for_algo('BruteForce')
    grid_df = get_best_for_algo('UniformGrid')
    qt_df = get_best_for_algo('QuadTree')
    sap_df = get_best_for_algo('SweepAndPrune')
    adapt_df = get_best_for_algo('Adaptive')

    # Plot A: Total execution time vs object count
    plt.figure(figsize=(10, 6))
    if not bf_df.empty: plt.plot(bf_df['object_count'], bf_df['average_total_time_ms'], marker='o', label='Brute Force', alpha=0.5)
    if not grid_df.empty: plt.plot(grid_df['object_count'], grid_df['average_total_time_ms'], marker='s', label='Best Grid', alpha=0.5)
    if not qt_df.empty: plt.plot(qt_df['object_count'], qt_df['average_total_time_ms'], marker='^', label='Best QuadTree', alpha=0.5)
    if not sap_df.empty: plt.plot(sap_df['object_count'], sap_df['average_total_time_ms'], marker='D', label='Sweep And Prune', alpha=0.5)
    if not adapt_df.empty: plt.plot(adapt_df['object_count'], adapt_df['average_total_time_ms'], marker='*', label='Adaptive Strategy', color='black', linewidth=2, markersize=10)
    
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Total Execution Time (ms) (Log)')
    plt.title('Total Execution Time vs Object Count')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_A_total_time_vs_n.png')
    plt.close()

    # Plot B: Broad-phase time vs object count
    plt.figure(figsize=(10, 6))
    if not bf_df.empty: plt.plot(bf_df['object_count'], bf_df['average_broad_phase_time_ms'], marker='o', label='Brute Force', alpha=0.5)
    if not grid_df.empty: plt.plot(grid_df['object_count'], grid_df['average_broad_phase_time_ms'], marker='s', label='Best Grid', alpha=0.5)
    if not qt_df.empty: plt.plot(qt_df['object_count'], qt_df['average_broad_phase_time_ms'], marker='^', label='Best QuadTree', alpha=0.5)
    if not sap_df.empty: plt.plot(sap_df['object_count'], sap_df['average_broad_phase_time_ms'], marker='D', label='Sweep And Prune', alpha=0.5)
    if not adapt_df.empty: plt.plot(adapt_df['object_count'], adapt_df['average_broad_phase_time_ms'], marker='*', label='Adaptive Strategy', color='black', linewidth=2, markersize=10)
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Broad-Phase Time (ms) (Log)')
    plt.title('Broad-Phase Time vs Object Count')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_B_broad_phase_vs_n.png')
    plt.close()

    # Plot C: Candidate pairs vs object count
    plt.figure(figsize=(10, 6))
    if not bf_df.empty: plt.plot(bf_df['object_count'], bf_df['candidate_pairs'], marker='o', label='Brute Force', alpha=0.5)
    if not grid_df.empty: plt.plot(grid_df['object_count'], grid_df['candidate_pairs'], marker='s', label='Best Grid', alpha=0.5)
    if not qt_df.empty: plt.plot(qt_df['object_count'], qt_df['candidate_pairs'], marker='^', label='Best QuadTree', alpha=0.5)
    if not sap_df.empty: plt.plot(sap_df['object_count'], sap_df['candidate_pairs'], marker='D', label='Sweep And Prune', alpha=0.5)
    if not adapt_df.empty: plt.plot(adapt_df['object_count'], adapt_df['candidate_pairs'], marker='*', label='Adaptive Strategy', color='black', linewidth=2, markersize=10)
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Candidate Pairs (Log)')
    plt.title('Candidate Pairs vs Object Count')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_C_candidates_vs_n.png')
    plt.close()


    # Plot E: Candidate-pair reduction vs object count
    plt.figure(figsize=(10, 6))
    plt.plot(summary_df['object_count'], summary_df['candidate_reduction_ratio'], marker='*', color='red', markersize=10)
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Reduction Ratio (BruteForce / Best) (Log)')
    plt.title('Candidate Pair Reduction Ratio vs Object Count')
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_E_reduction_ratio_vs_n.png')
    plt.close()

    # Plot F: Algorithm speedup relative to Brute Force
    plt.figure(figsize=(10, 6))
    for name, a_df in [('Best Grid', grid_df), ('Best QuadTree', qt_df), ('Sweep And Prune', sap_df)]:
        if not a_df.empty:
            merged = pd.merge(a_df, bf_df[['object_count', 'average_total_time_ms']], on='object_count', suffixes=('', '_bf'))
            speedup = merged['average_total_time_ms_bf'] / merged['average_total_time_ms']
            plt.plot(merged['object_count'], speedup, marker='o', label=name)
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Speedup (BF Time / Algo Time) (Log)')
    plt.title('Algorithm Speedup Relative to Brute Force')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_F_speedup_vs_n.png')
    plt.close()

    # Plot G: Best algorithm vs object count (Categorical)
    plt.figure(figsize=(10, 6))
    algo_map = {'BruteForce': 1, 'UniformGrid': 2, 'QuadTree': 3, 'SweepAndPrune': 4, 'Adaptive': 5}
    colors = {'BruteForce': 'red', 'UniformGrid': 'blue', 'QuadTree': 'green', 'SweepAndPrune': 'purple', 'Adaptive': 'black'}
    
    plt.scatter(summary_df['object_count'], [algo_map[a] for a in summary_df['best_fixed_algorithm']], 
                c=[colors[a] for a in summary_df['best_fixed_algorithm']], s=150, zorder=5)
    plt.plot(summary_df['object_count'], [algo_map[a] for a in summary_df['best_fixed_algorithm']], 
             color='gray', linestyle='--', zorder=4)
             
    plt.xscale('log')
    plt.yticks([1, 2, 3, 4, 5], ['BruteForce', 'UniformGrid', 'QuadTree', 'SweepAndPrune', 'Adaptive'])
    plt.xlabel('Object Count (Log)')
    plt.title('Best Algorithm vs Object Count (Crossover Detection)')
    plt.grid(True, axis='x', ls="--")
    plt.savefig('analysis/results/plot_G_best_algo_vs_n.png')
    plt.close()

    # Plot H: Grid configuration performance vs object count
    plt.figure(figsize=(10, 6))
    grid_all = df[df['algorithm'] == 'UniformGrid']
    for cfg, grp in grid_all.groupby('FullAlgo'):
        grp = grp.sort_values('object_count')
        plt.plot(grp['object_count'], grp['average_total_time_ms'], marker='o', label=cfg)
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Total Execution Time (ms) (Log)')
    plt.title('Uniform Grid Configurations vs Object Count')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_H_grid_configs_vs_n.png')
    plt.close()
    
    # Plot J: QuadTree configuration performance vs object count (previously Plot I)
    plt.figure(figsize=(10, 6))
    qt_all = df[df['algorithm'] == 'QuadTree']
    for cfg, grp in qt_all.groupby('FullAlgo'):
        grp = grp.sort_values('object_count')
        plt.plot(grp['object_count'], grp['average_total_time_ms'], marker='^', label=cfg)
    plt.xscale('log')
    plt.yscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Total Execution Time (ms) (Log)')
    plt.title('QuadTree Configurations vs Object Count')
    plt.legend(bbox_to_anchor=(1.05, 1), loc='upper left')
    plt.grid(True, which="both", ls="--")
    plt.tight_layout()
    plt.savefig('analysis/results/plot_J_qt_configs_vs_n.png')
    plt.close()

    # Plot K: Adaptive Speedup vs Best Fixed Strategy
    plt.figure(figsize=(10, 6))
    plt.plot(summary_df['object_count'], summary_df['adaptive_speedup'], marker='*', color='black', markersize=10, label='Adaptive Speedup')
    plt.axhline(y=1.0, color='r', linestyle='--', label='Parity (Speedup = 1.0)')
    plt.xscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Speedup (Best Fixed Time / Adaptive Time)')
    plt.title('Adaptive Strategy Speedup vs Best Fixed Algorithm')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_K_adaptive_speedup.png')
    plt.close()

    # Plot L: Adaptive Regret vs Object Count
    plt.figure(figsize=(10, 6))
    plt.plot(summary_df['object_count'], summary_df['adaptive_regret_percent'], marker='X', color='red', markersize=10, label='Adaptive Regret (%)')
    plt.axhline(y=0.0, color='black', linestyle='--', label='0% Regret')
    plt.xscale('log')
    plt.xlabel('Object Count (Log)')
    plt.ylabel('Regret (%)')
    plt.title('Adaptive Strategy Regret vs Best Fixed Algorithm')
    plt.legend()
    plt.grid(True, which="both", ls="--")
    plt.savefig('analysis/results/plot_L_adaptive_regret.png')
    plt.close()

    print("Phase 10 Analysis complete. Results saved in analysis/results/")

if __name__ == '__main__':
    run_analysis()
