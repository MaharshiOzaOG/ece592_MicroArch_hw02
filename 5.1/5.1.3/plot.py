# import csv
# import matplotlib.pyplot as plt
# import numpy as np

# iters = []
# pred_cycles = []
# unpred_cycles = []

# with open('branch_pred.csv','r') as f:
#     reader = csv.DictReader(f)
#     for row in reader:
#         iters.append(int(row['iter']))
#         pred_cycles.append(float(row['predictable_cycles']))
#         unpred_cycles.append(float(row['unpredictable_cycles']))

# # compute statistics
# pred_mean = np.mean(pred_cycles)
# pred_min = np.min(pred_cycles)
# pred_max = np.max(pred_cycles)

# unpred_mean = np.mean(unpred_cycles)
# unpred_min = np.min(unpred_cycles)
# unpred_max = np.max(unpred_cycles)

# plt.figure(figsize=(8,5))
# plt.plot(iters, pred_cycles, label='Predictable')
# plt.plot(iters, unpred_cycles, label='Unpredictable')
# plt.axhline(pred_mean, color='blue', linestyle='--', 
#             label=f'Predictable: mean={pred_mean:.2f}, min={pred_min:.2f}, max={pred_max:.2f}')
# plt.axhline(unpred_mean, color='orange', linestyle='--', 
#             label=f'Unpredictable: mean={unpred_mean:.2f}, min={unpred_min:.2f}, max={unpred_max:.2f}')
# plt.xlabel('Iteration')
# plt.ylabel('Cycles per branch')
# plt.title('Branch Predictor Training')
# plt.grid(True, ls='--', lw=0.5)
# plt.legend()
# plt.tight_layout()
# plt.savefig('branch_pred_stats.png', dpi=200)
# plt.show()
import csv
import matplotlib.pyplot as plt
import numpy as np

# --- Configuration ---
CSV_FILENAME = "branch_pred.csv"
PLOT_FILENAME = "branch_pred_histogram_stats.png"
CHART_TITLE = "Distribution of Branch Execution Times"

try:
    # --- Data Loading ---
    pred_cycles = []
    unpred_cycles = []

    with open(CSV_FILENAME, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            pred_cycles.append(float(row['predictable_cycles']))
            unpred_cycles.append(float(row['unpredictable_cycles']))

    # --- Compute Full Statistics ---
    pred_mean = np.mean(pred_cycles)
    pred_min = np.min(pred_cycles)
    pred_max = np.max(pred_cycles)

    unpred_mean = np.mean(unpred_cycles)
    unpred_min = np.min(unpred_cycles)
    unpred_max = np.max(unpred_cycles)


    # --- Create the Plot ---
    plt.style.use('seaborn-v0_8-whitegrid')
    plt.figure(figsize=(12, 7)) # Made figure wider to accommodate legend

    # Plot histograms for both datasets
    plt.hist(pred_cycles, bins=50, alpha=0.7, label='Predictable Runs', color='blue')
    plt.hist(unpred_cycles, bins=50, alpha=0.7, label='Unpredictable Runs', color='orange')

    # Add vertical lines for the means, with new labels including min/max stats
    plt.axvline(pred_mean, color='blue', linestyle='--', linewidth=2,
                label=f'Predictable (Mean: {pred_mean:.2f}, Min: {pred_min:.2f}, Max: {pred_max:.2f})')
    plt.axvline(unpred_mean, color='orange', linestyle='--', linewidth=2,
                label=f'Unpredictable (Mean: {unpred_mean:.2f}, Min: {unpred_min:.2f}, Max: {unpred_max:.2f})')

    # --- Formatting ---
    plt.title(CHART_TITLE, fontsize=16, fontweight='bold')
    plt.xlabel("Cycles per Iteration", fontsize=12)
    plt.ylabel("Frequency (Number of Runs)", fontsize=12)
    plt.legend(fontsize=10) # The legend will now show the full stats
    plt.grid(True, which='both', linestyle='--', linewidth=0.5)

    # --- Save and Show ---
    plt.tight_layout()
    plt.savefig(PLOT_FILENAME, dpi=300)
    print(f"Histogram with full stats saved to {PLOT_FILENAME}")
    plt.show()

except FileNotFoundError:
    print(f"Error: The file '{CSV_FILENAME}' was not found.")
    print("Please run the C program first to generate the data file.")
except Exception as e:
    print(f"An error occurred: {e}")

