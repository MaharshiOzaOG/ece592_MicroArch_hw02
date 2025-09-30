# import pandas as pd
# import matplotlib.pyplot as plt

# # Load the data
# df = pd.read_csv('tlb_capacity.csv')

# # Filter out rows where avg_cycles_per_access > 800
# df_filtered = df[df['avg_cycles_per_access'] <= 800]

# # Extract x and y values
# capacity_pages = df_filtered['capacity_test_pages']
# avg_cycles = df_filtered['avg_cycles_per_access']

# # Plotting
# plt.figure(figsize=(10, 6))
# plt.plot(capacity_pages, avg_cycles, marker='o', linestyle='-', color='blue', label='TLB Benchmark')

# plt.xscale('log', base=2)
# plt.xlabel('Number of Pages (log scale)')
# plt.ylabel('Average Cycles per Access')
# plt.title('TLB Benchmark: Avg Cycles vs Pages (Filtered = 800 cycles)')
# plt.grid(True, which="both", linestyle='--', linewidth=0.5)
# plt.legend()
# plt.tight_layout()

# # Save plot
# plt.savefig('tlb_capacity.png', dpi=300)

# # Show plot
# plt.show()


import pandas as pd
import matplotlib.pyplot as plt

# Load both datasets
df_capacity = pd.read_csv('tlb_capacity.csv')
df_assoc = pd.read_csv('tlb_associativity.csv')

# Filter out outliers (avg_cycles_per_access > 800)
df_capacity_filtered = df_capacity[df_capacity['avg_cycles_per_access'] <= 800]
df_assoc_filtered = df_assoc[df_assoc['avg_cycles_per_access'] <= 800]

### Plot 1: TLB Capacity Test ###
plt.figure(figsize=(10, 6))
plt.plot(
    df_capacity_filtered['capacity_test_pages'],
    df_capacity_filtered['avg_cycles_per_access'],
    marker='o', color='blue', label='TLB Capacity'
)
plt.xscale('log', base=2)
plt.xlabel('Number of Pages (log scale)')
plt.ylabel('Average Cycles per Access')
plt.title('TLB Capacity Benchmark (Filtered ≤ 800 cycles)')
plt.grid(True, which="both", linestyle='--', linewidth=0.5)
plt.legend()
plt.tight_layout()
plt.savefig('tlb_capacity.png', dpi=300)
plt.close()  # Close the figure to avoid overlap

### Plot 2: TLB Associativity Test ###
plt.figure(figsize=(10, 6))
plt.plot(
    df_assoc_filtered['associativity_test_ways'],
    df_assoc_filtered['avg_cycles_per_access'],
    marker='s', color='green', label='TLB Associativity'
)
plt.xlabel('Associativity Ways')
plt.ylabel('Average Cycles per Access')
plt.title('TLB Associativity Benchmark (Filtered ≤ 800 cycles)')
plt.grid(True, linestyle='--', linewidth=0.5)
plt.legend()
plt.tight_layout()
plt.savefig('tlb_associativity.png', dpi=300)
plt.close()
