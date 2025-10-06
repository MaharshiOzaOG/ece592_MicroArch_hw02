# plot_amx_int8_zero_skip.py
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

df = pd.read_csv("amx_int8_zero_skip.csv")

# Raw cycles vs sparsity
plt.figure(figsize=(7,5))
plt.plot(df['sparsity_pct'], df['cycles_avg'], marker='o')
plt.xlabel('Sparsity (%)')
plt.ylabel('Avg cycles')
plt.title('AMX INT8: Runtime vs Sparsity')
plt.grid(True)
plt.savefig('amx_int8_cycles_vs_sparsity.png', dpi=200)
plt.show()

# Cycles per expected nonzero MAC
nz = df['nonzero_macs'].values
nz = np.maximum(nz, 1)  # avoid div by zero
cycles_per_mac = df['cycles_avg'].values / nz

plt.figure(figsize=(7,5))
plt.plot(df['sparsity_pct'], cycles_per_mac, marker='o')
plt.xlabel('Sparsity (%)')
plt.ylabel('Cycles per expected nonzero MAC')
plt.title('AMX INT8: Cycles per nonzero MAC vs Sparsity')
plt.grid(True)
plt.savefig('amx_int8_cycles_per_mac_vs_sparsity.png', dpi=200)
plt.show()
