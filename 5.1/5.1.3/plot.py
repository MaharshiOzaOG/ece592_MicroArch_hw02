import csv
import matplotlib.pyplot as plt
import numpy as np

iters = []
pred_cycles = []
unpred_cycles = []

with open('branch_pred.csv','r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        iters.append(int(row['iter']))
        pred_cycles.append(float(row['predictable_cycles']))
        unpred_cycles.append(float(row['unpredictable_cycles']))

# compute statistics
pred_mean = np.mean(pred_cycles)
pred_min = np.min(pred_cycles)
pred_max = np.max(pred_cycles)

unpred_mean = np.mean(unpred_cycles)
unpred_min = np.min(unpred_cycles)
unpred_max = np.max(unpred_cycles)

plt.figure(figsize=(8,5))
plt.plot(iters, pred_cycles, label='Predictable')
plt.plot(iters, unpred_cycles, label='Unpredictable')
plt.axhline(pred_mean, color='blue', linestyle='--', 
            label=f'Predictable: mean={pred_mean:.2f}, min={pred_min:.2f}, max={pred_max:.2f}')
plt.axhline(unpred_mean, color='orange', linestyle='--', 
            label=f'Unpredictable: mean={unpred_mean:.2f}, min={unpred_min:.2f}, max={unpred_max:.2f}')
plt.xlabel('Iteration')
plt.ylabel('Cycles per branch')
plt.title('Branch Predictor Training')
plt.grid(True, ls='--', lw=0.5)
plt.legend()
plt.tight_layout()
plt.savefig('branch_pred_stats.png', dpi=200)
plt.show()

