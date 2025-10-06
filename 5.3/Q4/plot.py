import csv
import numpy as np
import matplotlib.pyplot as plt

def plot_histogram(data, xlabel, ylabel, title, fname, bins=20):
    mean = np.mean(data)
    mn = np.min(data)
    mx = np.max(data)
    
    plt.figure(figsize=(8,5))
    plt.hist(data, bins=bins, color='skyblue', edgecolor='black', alpha=0.7)
    
    # Add vertical lines for mean, min, max
    plt.axvline(mean, color='red', linestyle='--', label=f'Mean={mean:.2f}')
    plt.axvline(mn, color='green', linestyle='--', label=f'Min={mn:.2f}')
    plt.axvline(mx, color='orange', linestyle='--', label=f'Max={mx:.2f}')
    
    plt.xlabel(xlabel)
    plt.ylabel(ylabel)
    plt.title(title)
    plt.grid(True, ls='--', lw=0.4)
    plt.legend()
    plt.tight_layout()
    plt.savefig(fname, dpi=200)
    plt.show()

# Read CSV
trials = []
post = []
try:
    with open('llc_incl.csv','r') as f:
        r = csv.DictReader(f)
        for row in r:
            trials.append(int(row['trial']))
            post.append(float(row['post_fill_cycles']))
    
    plot_histogram(post, 'Cycles', 'Frequency', 'LLC inclusivity: post-fill access cycles', 'llc_incl_hist.png')
    
    print(f"LLC post-fill: mean={np.mean(post):.2f}, min={np.min(post):.2f}, max={np.max(post):.2f}")
except FileNotFoundError:
    print("llc_incl.csv not found; skipping")
