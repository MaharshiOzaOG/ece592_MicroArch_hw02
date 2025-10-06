# import pandas as pd
# import matplotlib.pyplot as plt
# import numpy as np
# from sklearn.linear_model import LinearRegression

# df = pd.read_csv("pipeline_depth.csv")
# x = df['chain_length'].values.reshape(-1,1)
# y = df['cycles_per_iter'].values
# # fit linear
# lr = LinearRegression().fit(x,y)
# slope = lr.coef_[0]
# intercept = lr.intercept_
# plt.figure()
# plt.plot(df['chain_length'], y, 'o', label='data')
# plt.plot(df['chain_length'], lr.predict(x), '-', label=f'fit: y={slope:.3f}x+{intercept:.3f}')
# plt.xlabel('Dependent chain length')
# plt.ylabel('Cycles per run (avg)')
# plt.title('Dependent chain latency')
# plt.legend()
# plt.grid(True)
# plt.savefig('pipeline_depth_fit.png', dpi=200)
# plt.show()
# print("Estimated per-inst latency (cycles) =", slope)
# print("Intercept (pipeline fill + overhead) =", intercept)

import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

df = pd.read_csv("pipeline_depth.csv")

x = df["chain_len"]
y = df["cycles_per_add"]

plt.figure()
plt.plot(x, y, marker='o', label="Measured")

# ---- Plateau Detection (last 20% of data or at least 5 points) ----
N = max(5, len(y) // 5)
plateau_value = np.median(y[-N:])

# ---- Draw horizontal line ----
plt.axhline(plateau_value, linestyle='--', linewidth=1, label=f'Plateau ≈ {plateau_value:.2f} cycles/op')

# ---- Annotate ----
plt.text(
    x[len(x)//2], plateau_value * 1.05,
    f'Plateau: {plateau_value:.2f} cycles/op',
    ha='center'
)

plt.xscale("log", base=2)
plt.xlabel("Chain Length (ADD instructions)")
plt.ylabel("Cycles per ADD")
plt.title("Pipeline Depth Estimation via Latency Saturation")
plt.grid(True)
plt.legend()
plt.savefig("pipeline_depth.png", dpi=200)
plt.show()

