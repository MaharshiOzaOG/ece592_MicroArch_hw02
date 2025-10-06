import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
df = pd.read_csv("superscalar_fetch.csv")
plt.figure()
plt.plot(df['k'], df['ipc'], marker='o')
plt.xlabel('k (independent adds)')
plt.ylabel('IPC (adds/cycle)')
plt.title('IPC vs independent instructions')
plt.grid(True)
plt.savefig('superscalar_ipc.png', dpi=200)
plt.show()
# print plateau
ipc = df['ipc'].values
k = df['k'].values
idx = np.argmax(np.diff(ipc)) if len(ipc)>1 else 0
print("IPC values:", ipc)
print("Estimated plateau (max observed IPC):", ipc.max())
