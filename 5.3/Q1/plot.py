#!/usr/bin/env python3
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import csv
import os

def plot_cache_levels(csv_file, output_file='cache_levels_detailed.png'):
    # Read data from CSV
    sizes_bytes = []
    cycles_per_access = []
    
    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            sizes_bytes.append(int(row['size_bytes']))
            cycles_per_access.append(float(row['cycles_per_access']))
    
    # Convert bytes to KB
    sizes_kb = [s/1024 for s in sizes_bytes]
    
    print("Data loaded successfully!")
    print(f"Number of data points: {len(sizes_kb)}")
    
    # Create the plot
    plt.figure(figsize=(12, 8))
    
    # Plot the data
    plt.plot(sizes_kb, cycles_per_access, 'bo-', linewidth=2, markersize=8, 
             label='Access Time', markerfacecolor='blue')
    
    # Detect cache boundaries
    boundaries = []
    cache_labels = ['L1 Cache', 'L2 Cache', 'L3 Cache', 'DRAM']
    colors = ['red', 'green', 'purple', 'orange']
    
    for i in range(1, len(cycles_per_access)):
        ratio = cycles_per_access[i] / cycles_per_access[i-1]
        increase = cycles_per_access[i] - cycles_per_access[i-1]
        
        # Detect significant jumps (cache boundaries)
        if ratio > 1.3 and increase > 2.0:
            boundary_kb = sizes_kb[i-1]
            boundaries.append(boundary_kb)
            
            # Add vertical line
            color_idx = min(len(boundaries)-1, len(colors)-1)
            plt.axvline(x=boundary_kb, color=colors[color_idx], 
                       linestyle='--', alpha=0.7, linewidth=2)
            
            # Add text annotation
            label = cache_labels[color_idx] if color_idx < len(cache_labels) else f'Cache L{color_idx+1}'
            plt.text(boundary_kb, max(cycles_per_access) * 0.8, 
                    f' {label}\n ~{boundary_kb:.0f} KB', 
                    rotation=90, verticalalignment='top', fontweight='bold',
                    bbox=dict(boxstyle="round,pad=0.3", facecolor="yellow", alpha=0.7))
    
    # Calculate statistics
    min_cycles = min(cycles_per_access)
    max_cycles = max(cycles_per_access)
    avg_cycles = sum(cycles_per_access) / len(cycles_per_access)
    
    # Customize the plot
    plt.xscale('log')
    plt.yscale('linear')
    plt.xlabel('Working Set Size (KB) - Log Scale', fontsize=12)
    plt.ylabel('Cycles per Access', fontsize=12)
    plt.title('Cache Hierarchy Analysis - Sunbird Server', fontsize=14, fontweight='bold')
    plt.grid(True, which="both", ls="-", alpha=0.2)
    
    # Add legend with statistics
    legend_text = f"""Access Time
--- Statistics ---
Min: {min_cycles:.2f} cycles
Max: {max_cycles:.2f} cycles
Avg: {avg_cycles:.2f} cycles"""
    
    plt.legend([legend_text], loc='upper left', framealpha=0.9, 
               fancybox=True, shadow=True, handlelength=0)
    
    # Annotate each data point with values
    for i, (size, cycles) in enumerate(zip(sizes_kb, cycles_per_access)):
        plt.annotate(f'{cycles:.1f}', (size, cycles), 
                    textcoords="offset points", xytext=(0,10), 
                    ha='center', fontsize=8, alpha=0.7)
    
    # Print analysis results
    print("\n" + "="*60)
    print("CACHE ANALYSIS RESULTS")
    print("="*60)
    
    print(f"Statistics:")
    print(f"  Min cycles: {min_cycles:.2f}")
    print(f"  Max cycles: {max_cycles:.2f}")
    print(f"  Avg cycles: {avg_cycles:.2f}")
    
    print(f"\nDetected {len(boundaries)} cache boundaries:")
    for i, boundary in enumerate(boundaries):
        cache_name = cache_labels[i] if i < len(cache_labels) else f'Level {i+1}'
        print(f"  {cache_name}: ~{boundary:.0f} KB")
    
    # Analyze the data in detail
    print(f"\nDetailed Analysis:")
    prev_cycles = cycles_per_access[0]
    for i, (size_kb, cycles) in enumerate(zip(sizes_kb, cycles_per_access)):
        ratio = cycles / prev_cycles if i > 0 else 1.0
        marker = " *** CACHE BOUNDARY ***" if ratio > 1.3 and i > 0 else ""
        print(f"  {size_kb:8.0f} KB: {cycles:5.2f} cycles (ratio: {ratio:5.2f}x){marker}")
        prev_cycles = cycles
    
    # Save the plot
    plt.tight_layout()
    plt.savefig(output_file, dpi=150, bbox_inches='tight')
    print(f"\nPlot saved as: {output_file}")
    
    return boundaries

def create_text_plot(csv_file):
    """Create a simple text-based visualization"""
    sizes_bytes = []
    cycles_per_access = []
    
    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            sizes_bytes.append(int(row['size_bytes']))
            cycles_per_access.append(float(row['cycles_per_access']))
    
    sizes_kb = [s/1024 for s in sizes_bytes]
    max_cycles = max(cycles_per_access)
    scale = 50 / max_cycles  # Scale to 50 characters width
    
    print("\n" + "="*70)
    print("TEXT-BASED CACHE VISUALIZATION")
    print("="*70)
    print(f"{'Size (KB)':>10} {'Cycles':>8} {'Visualization':<40} {'Analysis'}")
    print("-"*70)
    
    prev_cycles = cycles_per_access[0]
    for size_kb, cycles in zip(sizes_kb, cycles_per_access):
        bars = "█" * int(cycles * scale)
        ratio = cycles / prev_cycles if prev_cycles > 0 else 1.0
        
        analysis = ""
        if ratio > 1.3 and cycles - prev_cycles > 2.0:
            analysis = "🚀 CACHE BOUNDARY"
        
        print(f"{size_kb:>10.0f} {cycles:>8.2f} {bars:<40} {analysis}")
        prev_cycles = cycles

if __name__ == "__main__":
    csv_filename = "cache_levels.csv"
    
    if os.path.exists(csv_filename):
        # Create detailed plot
        boundaries = plot_cache_levels(csv_filename)
        
        # Create text-based visualization
        create_text_plot(csv_filename)
        
        print(f"\n" + "="*60)
        print("FINAL CACHE HIERARCHY DETECTION:")
        print("="*60)
        
        if boundaries:
            if len(boundaries) >= 1:
                print(f"L3 Cache Size: ~{boundaries[0]:.0f} KB ({boundaries[0]/1024:.1f} MB)")
            if len(boundaries) >= 2:
                print(f"L2 Cache Size: ~{boundaries[1]:.0f} KB")
            if len(boundaries) >= 3:
                print(f"L1 Cache Size: ~{boundaries[2]:.0f} KB")
        else:
            print("No clear cache boundaries detected.")
            print("This could mean:")
            print("- The working set sizes don't cross cache boundaries")
            print("- Prefetchers are hiding the boundaries")
            print("- Try testing smaller size ranges")
            
    else:
        print(f"Error: File '{csv_filename}' not found.")
        print("Files in current directory:")
        for file in os.listdir('.'):
            if file.endswith('.csv'):
                print(f"  - {file}")