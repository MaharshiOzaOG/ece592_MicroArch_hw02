import csv, math
import numpy as np
import matplotlib.pyplot as plt

def plot_csv(x, y, xlabel, ylabel, title, fname, logx=False):
    mean = np.mean(y); mn = np.min(y); mx = np.max(y)
    plt.figure(figsize=(8,5))
    plt.plot(x, y, marker='o', label='data')
    plt.axhline(mean, color='red', linestyle='--', label=f'Mean={mean:.2f}, Min={mn:.2f}, Max={mx:.2f}')
    if logx: plt.xscale('log')
    plt.xlabel(xlabel); plt.ylabel(ylabel); plt.title(title)
    plt.grid(True, which='both', ls='--', lw=0.4)
    plt.legend()
    plt.tight_layout()
    plt.savefig(fname, dpi=200)
    plt.show()

# cache_line_size.csv
strides = []; cycles = []
with open('cache_line_size.csv','r') as f:
    r = csv.DictReader(f)
    for row in r:
        strides.append(int(row['stride_bytes']))
        cycles.append(float(row['cycles_per_access']))
if strides:
    plot_csv(strides, cycles, 'Stride (bytes)', 'Cycles/access', 'Stride sweep (detect cache line size)', 'cache_line_stride.png', logx=True)
