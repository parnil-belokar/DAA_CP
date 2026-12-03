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
    
    # Clean string param "null" to actual NaN or string representation
    df['grid_cell_size'] = df['grid_cell_size'].replace('null', np.nan)
    df['quadtree_capacity'] = df['quadtree_capacity'].replace('null', np.nan)
    df['quadtree_max_depth'] = df['quadtree_max_depth'].replace('null', np.nan)

    # Create Full Algo Name for grouping
    df['FullAlgo'] = df['algorithm']
    
    # Append params cleanly for legend
    mask_grid = df['algorithm'] == 'UniformGrid'
    df.loc[mask_grid, 'FullAlgo'] = 'Grid_' + df.loc[mask_grid, 'grid_cell_size'].astype(str)
    
    mask_qt = df['algorithm'] == 'QuadTree'
    df.loc[mask_qt, 'FullAlgo'] = 'QT_' + df.loc[mask_qt, 'quadtree_capacity'].astype(str) + '_' + df.loc[mask_qt, 'quadtree_max_depth'].astype(str)

    # ==========================================
    # 8. UPDATE FASTEST_ALGORITHMS.CSV
    # ==========================================
    workload_cols = ['experiment_id', 'random_seed', 'object_count', 'distribution', 'movement_level', 'object_size']
    
    summary_list = []
    
    for name, group in df.groupby(workload_cols):
        sorted_group = group.sort_values('average_total_time_ms')
        fastest = sorted_group.iloc[0]
        second = sorted_group.iloc[1] if len(sorted_group) > 1 else fastest
        
        perf_gap = 0.0
        if fastest['average_total_time_ms'] > 0:
            perf_gap = ((second['average_total_time_ms'] - fastest['average_total_time_ms']) / fastest['average_total_time_ms']) * 100
            
        summary_list.append({
            'experiment_id': name[0],
            'random_seed': name[1],
            'object_count': name[2],
            'distribution': name[3],
            'movement_level': name[4],
            'object_size': name[5],
            'best_algorithm': fastest['algorithm'],
            'best_configuration': fastest['FullAlgo'],
            'best_time_ms': fastest['average_total_time_ms'],
            'second_best_algorithm': second['algorithm'],
            'second_best_configuration': second['FullAlgo'],
            'second_best_time_ms': second['average_total_time_ms'],
            'performance_gap_percent': perf_gap
        })
        
    summary_df = pd.DataFrame(summary_list)
    summary_df.to_csv('analysis/results/fastest_algorithms.csv', index=False)
    
    # ==========================================
    # 10. NEW ANALYSIS PLOTS
    # ==========================================
    
    # Plotting helper to only plot best config of each algorithm
    def get_best_algos(data):
        best_rows = []
        for algo_name in ['BruteForce', 'UniformGrid', 'QuadTree', 'SweepAndPrune']:
            algo_data = data[data['algorithm'] == algo_name]
            if not algo_data.empty:
                best_rows.append(algo_data.loc[algo_data['average_total_time_ms'].idxmin()])
        return pd.DataFrame(best_rows)

    def plot_bar(data, title, filename, ylabel, val_col):
        plt.figure(figsize=(10, 6))
        
        # Prepare for grouped bar chart
        x_col = data.columns[0]
        categories = data[x_col].unique()
        
        algos = ['BruteForce', 'UniformGrid', 'QuadTree', 'SweepAndPrune']
        
        x = np.arange(len(categories))
        width = 0.2
        
        for i, algo in enumerate(algos):
            algo_vals = []
            for cat in categories:
                cat_data = data[data[x_col] == cat]
                cat_algo_data = cat_data[cat_data['algorithm'] == algo]
                if not cat_algo_data.empty:
                    val = cat_algo_data.loc[cat_algo_data['average_total_time_ms'].idxmin()][val_col]
                    algo_vals.append(val)
                else:
                    algo_vals.append(0)
            plt.bar(x + i*width, algo_vals, width, label=algo)
            
        plt.xlabel(x_col.replace('_', ' ').title())
        plt.ylabel(ylabel)
        plt.title(title)
        plt.xticks(x + width*1.5, categories)
        plt.legend(bbox_to_anchor=(1.05, 1), loc='upper left')
        plt.grid(True, axis='y')
        plt.tight_layout()
        plt.savefig(f'analysis/results/{filename}')
        plt.close()


    # Plot A: Algorithm performance vs movement (1000/Random/Med size)
    mask_a = (df['object_count'] == 1000) & (df['distribution'] == 'Random') & (df['object_size'] == 'Medium')
    df_a = df[mask_a]
    if not df_a.empty:
        df_a_ordered = df_a.copy()
        df_a_ordered['movement_level'] = pd.Categorical(df_a_ordered['movement_level'], categories=['Static', 'Low', 'Medium', 'High'], ordered=True)
        df_a_ordered = df_a_ordered.sort_values('movement_level')
        
        plot_bar(df_a_ordered[['movement_level', 'algorithm', 'average_total_time_ms', 'FullAlgo']], 
                 'Algorithm Performance vs Movement\n(N=1000, Random, Medium Size)', 
                 'plot_A_perf_vs_movement.png', 
                 'Avg Total Time (ms)', 
                 'average_total_time_ms')
                 
    # Plot B: Candidate pairs vs movement (1000/Random/Med size)
    if not df_a.empty:
        plot_bar(df_a_ordered[['movement_level', 'algorithm', 'average_total_time_ms', 'candidate_pairs', 'FullAlgo']], 
                 'Candidate Pairs vs Movement\n(N=1000, Random, Medium Size)', 
                 'plot_B_candidates_vs_movement.png', 
                 'Candidate Pairs', 
                 'candidate_pairs')

    # Plot C: Sweep and Prune performance vs movement
    if not df_a.empty:
        sap_data = df_a_ordered[df_a_ordered['algorithm'] == 'SweepAndPrune']
        plt.figure(figsize=(8, 5))
        plt.plot(sap_data['movement_level'], sap_data['average_total_time_ms'], marker='o', color='purple')
        plt.xlabel('Movement Level')
        plt.ylabel('Avg Total Time (ms)')
        plt.title('Sweep and Prune Performance vs Movement\n(N=1000, Random, Medium Size)')
        plt.grid(True)
        plt.tight_layout()
        plt.savefig('analysis/results/plot_C_sap_vs_movement.png')
        plt.close()

    # Plot D: Algorithm performance vs movement for MultipleClusters
    mask_d = (df['object_count'] == 1000) & (df['distribution'] == 'MultipleClusters') & (df['object_size'] == 'Medium')
    df_d = df[mask_d]
    if not df_d.empty:
        df_d_ordered = df_d.copy()
        df_d_ordered['movement_level'] = pd.Categorical(df_d_ordered['movement_level'], categories=['Static', 'Low', 'Medium', 'High'], ordered=True)
        df_d_ordered = df_d_ordered.sort_values('movement_level')
        plot_bar(df_d_ordered[['movement_level', 'algorithm', 'average_total_time_ms', 'FullAlgo']], 
                 'Algorithm Performance vs Movement\n(N=1000, MultipleClusters, Medium Size)', 
                 'plot_D_perf_vs_movement_clusters.png', 
                 'Avg Total Time (ms)', 
                 'average_total_time_ms')

    # Plot E: Algorithm performance vs object size
    mask_e = (df['object_count'] == 1000) & (df['distribution'] == 'Random') & (df['movement_level'] == 'Medium')
    df_e = df[mask_e]
    if not df_e.empty:
        df_e_ordered = df_e.copy()
        df_e_ordered['object_size'] = pd.Categorical(df_e_ordered['object_size'], categories=['Small', 'Medium', 'Large', 'Mixed'], ordered=True)
        df_e_ordered = df_e_ordered.sort_values('object_size')
        plot_bar(df_e_ordered[['object_size', 'algorithm', 'average_total_time_ms', 'FullAlgo']], 
                 'Algorithm Performance vs Object Size\n(N=1000, Random, Medium Move)', 
                 'plot_E_perf_vs_size.png', 
                 'Avg Total Time (ms)', 
                 'average_total_time_ms')

    # Plot F: Candidate pairs vs object size
    if not df_e.empty:
        plot_bar(df_e_ordered[['object_size', 'algorithm', 'average_total_time_ms', 'candidate_pairs', 'FullAlgo']], 
                 'Candidate Pairs vs Object Size\n(N=1000, Random, Medium Move)', 
                 'plot_F_candidates_vs_size.png', 
                 'Candidate Pairs', 
                 'candidate_pairs')

    # Plot G: Algorithm performance vs spatial distribution
    mask_g = (df['object_count'] == 1000) & (df['movement_level'] == 'Medium') & (df['object_size'] == 'Medium')
    df_g = df[mask_g]
    if not df_g.empty:
        df_g_ordered = df_g.copy()
        df_g_ordered['distribution'] = pd.Categorical(df_g_ordered['distribution'], categories=['Uniform', 'Random', 'SingleCluster', 'MultipleClusters'], ordered=True)
        df_g_ordered = df_g_ordered.sort_values('distribution')
        plot_bar(df_g_ordered[['distribution', 'algorithm', 'average_total_time_ms', 'FullAlgo']], 
                 'Algorithm Performance vs Spatial Distribution\n(N=1000, Medium Move, Medium Size)', 
                 'plot_G_perf_vs_distribution.png', 
                 'Avg Total Time (ms)', 
                 'average_total_time_ms')

    # Plot H: Best algorithm for each workload
    plt.figure(figsize=(12, 8))
    # We will make a scatter plot where x is distribution, y is movement, and color is winning algorithm
    # To represent multiple dimensions, we'll plot Distribution vs Movement, separated by Object Size as different markers
    if not summary_df.empty:
        algo_colors = {'BruteForce': 'red', 'UniformGrid': 'blue', 'QuadTree': 'green', 'SweepAndPrune': 'purple'}
        size_markers = {'Small': 'o', 'Medium': 's', 'Large': '^', 'Mixed': 'D'}
        
        dist_map = {'Uniform': 1, 'Random': 2, 'SingleCluster': 3, 'MultipleClusters': 4}
        move_map = {'Static': 1, 'Low': 2, 'Medium': 3, 'High': 4}
        
        for idx, row in summary_df.iterrows():
            plt.scatter(dist_map[row['distribution']], move_map[row['movement_level']], 
                        c=algo_colors.get(row['best_algorithm'], 'black'), 
                        marker=size_markers.get(row['object_size'], 'o'),
                        s=100, alpha=0.7)
            
        plt.xticks([1, 2, 3, 4], ['Uniform', 'Random', 'SingleCluster', 'MultipleClusters'])
        plt.yticks([1, 2, 3, 4], ['Static', 'Low', 'Medium', 'High'])
        plt.xlabel('Distribution')
        plt.ylabel('Movement Level')
        plt.title('Winning Algorithm Map')
        
        # Create custom legends
        from matplotlib.lines import Line2D
        custom_lines = [Line2D([0], [0], color=color, lw=4) for color in algo_colors.values()]
        l1 = plt.legend(custom_lines, algo_colors.keys(), loc='upper left', bbox_to_anchor=(1.05, 1), title="Winning Algorithm")
        
        marker_lines = [Line2D([0], [0], marker=m, color='black', linestyle='None', markersize=10) for m in size_markers.values()]
        l2 = plt.legend(marker_lines, size_markers.keys(), loc='lower left', bbox_to_anchor=(1.05, 0), title="Object Size")
        plt.gca().add_artist(l1)
        
        plt.grid(True)
        plt.tight_layout()
        plt.savefig('analysis/results/plot_H_winning_algorithm_map.png')
        plt.close()

    print("Phase 8C Analysis complete. Results saved in analysis/results/")

if __name__ == '__main__':
    run_analysis()
