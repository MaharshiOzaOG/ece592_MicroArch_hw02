import pandas as pd
import matplotlib.pyplot as plt

# Load data from CSV file
df = pd.read_csv('prefetcher_benchmarks.csv')

# Extract columns
size_bytes = df['size_bytes']
streaming_cycles = df['streaming_cycles']
multi_stride_cycles = df['multi_stride_cycles']
random_stride_cycles = df['random_stride_cycles']
pointer_chase_cycles = df['pointer_chase_cycles']

# Plotting
plt.figure(figsize=(10, 6))
plt.plot(size_bytes, streaming_cycles, marker='o', label='Streaming Access')
plt.plot(size_bytes, multi_stride_cycles, marker='D', label='Multi-Stride Access')
plt.plot(size_bytes, random_stride_cycles, marker='s', label='Random Stride Access')
plt.plot(size_bytes, pointer_chase_cycles, marker='^', label='Pointer Chase Access')

# Log scale for x-axis
plt.xscale('log', base=2)
plt.xticks(size_bytes, labels=[str(s) for s in size_bytes], rotation=45)
plt.xlabel('Array Size (bytes, log scale)')
plt.ylabel('Cycles per Access')
plt.title('Memory Access Patterns vs Array Size')
plt.grid(True, which="both", linestyle='--', linewidth=0.5)
plt.legend()
plt.tight_layout()

# Save plot as PNG
plt.savefig('memory_access_patterns.png', dpi=300)  # High-res PNG

# Show plot
plt.show()
