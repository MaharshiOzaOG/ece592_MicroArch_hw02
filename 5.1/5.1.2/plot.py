# import csv
# import matplotlib.pyplot as plt
# import numpy as np

# sizes = []
# cycles = []

# with open('cache_levels.csv','r') as f:
#     reader = csv.DictReader(f)
#     for row in reader:
#         sizes.append(int(row['size_bytes']))
#         cycles.append(float(row['avg_cycles_per_line']))

# mean_cycles = np.mean(cycles)
# min_cycles = np.min(cycles)
# max_cycles = np.max(cycles)

# # labels = ["L1", "L2", "L3/LLC","Mem Req."]
# # knee_sizes = [64*1024, 8*1024*1024, ,16*1024*1024]

# plt.figure(figsize=(8,5))
# plt.plot(sizes, cycles, marker='o', label='Avg cycles per line')
# plt.axhline(mean_cycles, color='red', linestyle='--', label=f'Mean={mean_cycles:.2f}, Min={min_cycles:.2f}, Max={max_cycles:.2f}')
# plt.xscale('log')
# plt.xlabel('Working set size (Bytes)')
# plt.ylabel('Average cycles per cache line')
# plt.title('Cache Levels Detection')
# plt.grid(True, which='both', ls='--', lw=0.5)
# plt.legend()
# plt.tight_layout()
# # for i, s in enumerate(knee_sizes):
# #     plt.axvline(s, color="red", linestyle="--", alpha=0.5)
# #     plt.text(s, max(cycles)*0.9, labels[i], rotation=90,
# #              va="bottom", ha="center", fontsize=10, color="red")
# plt.savefig('cache_levels_stats.png', dpi=200)
# plt.show()
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

# --- Configuration ---
CSV_FILENAME = "cache_levels.csv"
PLOT_FILENAME = "cache_levels.png"
CHART_TITLE = "Memory Latency vs. Working Set Size"

try:
    # Read the data from the CSV file using pandas
    data = pd.read_csv(CSV_FILENAME)

    # --- Create the Plot ---
    plt.style.use('seaborn-v0_8-whitegrid')
    fig, ax = plt.subplots(figsize=(12, 7))

    # Plot the latency data
    ax.plot(
        data['working_set_kb'],
        data['avg_latency_cycles'],
        marker='o',
        linestyle='-',
        label='Measured Latency'
    )

    # --- Formatting ---
    ax.set_xscale('log', base=2) # Use a log scale for the x-axis to see power-of-2 sizes clearly
    ax.set_title(CHART_TITLE, fontsize=16, fontweight='bold')
    ax.set_xlabel("Working Set Size (KB)", fontsize=12)
    ax.set_ylabel("Average Latency per Access (Cycles)", fontsize=12)
    
    # Improve x-axis ticks for readability
    ax.xaxis.set_major_formatter(plt.FuncFormatter(lambda x, _: f'{int(x)}'))
    
    ax.grid(True, which='both', linestyle='--', linewidth=0.5)
    ax.legend()

    # --- Save and Show ---
    plt.tight_layout()
    plt.savefig(PLOT_FILENAME, dpi=300)
    print(f"Plot saved to {PLOT_FILENAME}")
    plt.show()

except FileNotFoundError:
    print(f"Error: The file '{CSV_FILENAME}' was not found.")
    print("Please run the C program first to generate the data file.")
except Exception as e:
    print(f"An error occurred: {e}")

