import csv
import matplotlib.pyplot as plt
import numpy as np

iters = []
cycles = []

with open('cache_check.csv','r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        iters.append(int(row['iter']))
        cycles.append(float(row['cycles']))

mean_cycles = np.mean(cycles)
min_cycles=np.min(cycles);

plt.figure(figsize=(8,5))
plt.plot(iters, cycles, label='Per-access cycles', alpha=0.8)
plt.plot([],[], label=f'Minimum Cycles = {min_cycles:.2f}')
plt.axhline(mean_cycles, color='red', linestyle='--', label=f'Mean = {mean_cycles:.2f}')
#plt.axhline(min_cycles, label=f'Minimum Cycles = {min_cycles:.2f}')
plt.xlabel('Iteration')
plt.ylabel('Cycles (rdtsc)')
plt.title('Cache Warm-up with Mean')
plt.grid(True, ls='--', lw=0.5)
plt.legend()
plt.tight_layout()
plt.savefig('warmup_mean.png', dpi=200)
plt.show()
