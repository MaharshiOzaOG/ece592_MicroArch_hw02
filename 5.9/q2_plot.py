import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
from sklearn.linear_model import LinearRegression

df = pd.read_csv("pipeline_depth.csv")
x = df['chain_length'].values.reshape(-1,1)
y = df['cycles_per_iter'].values
# fit linear
lr = LinearRegression().fit(x,y)
slope = lr.coef_[0]
intercept = lr.intercept_
plt.figure()
plt.plot(df['chain_length'], y, 'o', label='data')
plt.plot(df['chain_length'], lr.predict(x), '-', label=f'fit: y={slope:.3f}x+{intercept:.3f}')
plt.xlabel('Dependent chain length')
plt.ylabel('Cycles per run (avg)')
plt.title('Dependent chain latency')
plt.legend()
plt.grid(True)
plt.savefig('pipeline_depth_fit.png', dpi=200)
plt.show()
print("Estimated per-inst latency (cycles) =", slope)
print("Intercept (pipeline fill + overhead) =", intercept)
