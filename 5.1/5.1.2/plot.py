import csv
import matplotlib.pyplot as plt
import numpy as np

sizes = []
cycles = []

with open('cache_levels.csv','r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        sizes.append(int(row['size_bytes']))
        cycles.append(float(row['avg_cycles_per_line']))

mean_cycles = np.mean(cycles)
min_cycles = np.min(cycles)
max_cycles = np.max(cycles)

# labels = ["L1", "L2", "L3/LLC","Mem Req."]
# knee_sizes = [64*1024, 8*1024*1024, ,16*1024*1024]

plt.figure(figsize=(8,5))
plt.plot(sizes, cycles, marker='o', label='Avg cycles per line')
plt.axhline(mean_cycles, color='red', linestyle='--', label=f'Mean={mean_cycles:.2f}, Min={min_cycles:.2f}, Max={max_cycles:.2f}')
plt.xscale('log')
plt.xlabel('Working set size (Bytes)')
plt.ylabel('Average cycles per cache line')
plt.title('Cache Levels Detection')
plt.grid(True, which='both', ls='--', lw=0.5)
plt.legend()
plt.tight_layout()
# for i, s in enumerate(knee_sizes):
#     plt.axvline(s, color="red", linestyle="--", alpha=0.5)
#     plt.text(s, max(cycles)*0.9, labels[i], rotation=90,
#              va="bottom", ha="center", fontsize=10, color="red")
plt.savefig('cache_levels_stats.png', dpi=200)
plt.show()

