import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

df = pd.read_csv("amx_bf16_zero_skip.csv")

plt.figure(figsize=(7,5))
plt.plot(df['sparsity_pct'], df['cycles_avg'], marker='o')
plt.xlabel('Sparsity (%)')
plt.ylabel('Avg cycles')
plt.title('AMX BF16: Runtime vs Sparsity')
plt.grid(True)
plt.savefig('amx_bf16_cycles_vs_sparsity.png', dpi=200)
plt.show()

nz = df['nonzero_macs'].values
nz = np.maximum(nz, 1)
cycles_per_mac = df['cycles_avg'].values / nz

plt.figure(figsize=(7,5))
plt.plot(df['sparsity_pct'], cycles_per_mac, marker='o')
plt.xlabel('Sparsity (%)')
plt.ylabel('Cycles per expected nonzero MAC')
plt.title('AMX BF16: Cycles per nonzero MAC vs Sparsity')
plt.grid(True)
plt.savefig('amx_bf16_cycles_per_mac_vs_sparsity.png', dpi=200)
plt.show()
