import pandas as pd
import matplotlib.pyplot as plt

# Load the CSV file
df = pd.read_csv('stride_benchmark_hot_cache_results.csv')  # Replace with the actual filename if different

# Extract columns
stride = df['stride_bytes']
cycles = df['min_cycles_per_access']

# Plotting
plt.figure(figsize=(12, 6))
plt.plot(stride, cycles, marker='o', linestyle='-', color='darkorange', label='Min Cycles per Access')

# Labels and title
plt.xlabel('Stride (Bytes)')
plt.ylabel('Minimum Cycles per Access')
plt.title('Minimum Cycles per Access vs Stride (TLB Study)')
plt.grid(True, linestyle='--', linewidth=0.5)
plt.legend()
plt.tight_layout()

# Save and show
plt.savefig('stride_vs_cycles_plot.png', dpi=300)
plt.show()

