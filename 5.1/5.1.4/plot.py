import csv
import matplotlib.pyplot as plt
import numpy as np

chains = []
avg_cycles = []

with open('pipeline.csv','r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        chains.append(int(row['chain_length']))
        avg_cycles.append(float(row['avg_cycles']))

mean_cycles = np.mean(avg_cycles)
min_cycles = np.min(avg_cycles)
max_cycles = np.max(avg_cycles)

plt.figure(figsize=(8,5))
plt.plot(chains, avg_cycles, marker='o', label='Avg cycles')
plt.axhline(mean_cycles, color='red', linestyle='--', 
            label=f'Mean={mean_cycles:.2f}, Min={min_cycles:.2f}, Max={max_cycles:.2f}')
plt.xlabel('Dependent instruction chain length')
plt.ylabel('Average cycles per iteration')
plt.title('Pipeline Serial vs Parallel Execution')
plt.grid(True, ls='--', lw=0.5)
plt.legend()
plt.tight_layout()
plt.savefig('pipeline_stats.png', dpi=200)
plt.show()
