import pandas as pd
import matplotlib.pyplot as plt

# Load the CSV file
df = pd.read_csv('rob_size.csv')  # Replace with the actual filename if different

# Extract columns
ops = df['NOPs']
cycles = df['Avg_Ticks']

# Plotting
plt.figure(figsize=(12, 6))
plt.plot(ops, cycles, marker='o', linestyle='-', color='darkorange', label='Total Cycles')

# Labels and title
plt.xlabel('Number of Independent Operations')
plt.ylabel('Total Cycles')
plt.title('Total Cycles vs Independent Operations (ROB Size Study)')
plt.grid(True, linestyle='--', linewidth=0.5)
plt.legend()
plt.tight_layout()

# Save and show
plt.savefig('rob_total_cycles_plot.png', dpi=300)
plt.show()
