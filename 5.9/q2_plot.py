import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

# ---- MODIFY THIS IF YOUR FILENAME IS DIFFERENT ----
csv_file = "pipeline_results.csv"   # e.g., output of your pipeline_check_csv.c

# Read the CSV
df = pd.read_csv(csv_file)

# Assuming the CSV has these column names:
# chain_length, avg_cycles, min_cycles, max_cycles
x = df['chain_length'].values
y = df['avg_cycles'].values

# Fit a 1st-degree polynomial (line): y = m*x + b
coeffs = np.polyfit(x, y, deg=1)
m, b = coeffs

# Create line for plotting
x_line = np.linspace(min(x), max(x), 200)
y_line = m * x_line + b

# Plot the data points
plt.figure(figsize=(8, 5))
plt.scatter(x, y, label="Measured Avg Cycles", marker='o')

# Plot the fitted line
plt.plot(x_line, y_line, label=f"Fit: y = {m:.2f}x + {b:.2f}", linestyle='--')

plt.title("Pipeline Dependency vs Cycles")
plt.xlabel("Chain Length (Dependent Ops)")
plt.ylabel("Average Cycles")
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.show()
