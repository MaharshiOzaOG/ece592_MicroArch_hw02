import pandas as pd
import seaborn as sns
import matplotlib.pyplot as plt

def create_plot(csv_filename, output_filename, resource_name):
    """
    Reads a given CSV file, creates a bar plot showing the contention
    results, and saves it to a specified output file.
    """
    print(f"Attempting to plot '{csv_filename}'...")
    try:
        # Read the specific CSV for this plot
        df = pd.read_csv(csv_filename)
    except FileNotFoundError:
        print(f"⚠️  Warning: '{csv_filename}' not found. Skipping this plot.")
        return

    # --- Create a new figure for the plot ---
    plt.figure(figsize=(8, 6))
    sns.set_theme(style="whitegrid")

    # --- Draw the bar plot ---
    ax = sns.barplot(
        data=df,
        x='Condition',
        y='Cycles',
        palette=['skyblue', 'salmon'],
        width=0.5
    )

    # --- Add Titles and Labels ---
    ax.set_title(f'Hyper-Threading Contention for {resource_name}', fontsize=16)
    ax.set_xlabel("Test Condition", fontsize=12)
    ax.set_ylabel("Execution Cycles", fontsize=12)
    ax.tick_params(axis='x', labelsize=12)


    # --- Calculate and Annotate the Slowdown ---
    # Use .str.contains('Alone') to robustly find the 'Alone' condition
    alone_cycles = df[df['Condition'].str.contains('Alone')]['Cycles'].iloc[0]
    contention_cycles = df[df['Condition'] == 'Contention']['Cycles'].iloc[0]

    if alone_cycles > 0:
        change_percent = ((contention_cycles - alone_cycles) / alone_cycles) * 100
        result_text = f'{change_percent:.1f}% Slowdown'
        bbox_color = 'lightcoral'
        
        # Add the annotation text box to the plot
        ax.text(0.5, 0.85, result_text, 
                transform=ax.transAxes, 
                ha='center', 
                fontsize=14,
                bbox=dict(boxstyle='round,pad=0.5', fc=bbox_color, alpha=0.6))

    # --- Save the plot to a file ---
    plt.tight_layout()
    plt.show()
    plt.savefig(output_filename, dpi=300)
    plt.close() # Close the plot to free memory before making the next one
    
    print(f"✅ Plot for {resource_name} saved to '{output_filename}'")


# --- Main script execution ---
if __name__ == "__main__":
    # Generate the plot for the ROB results
    create_plot(
        csv_filename='rob_results.csv',
        output_filename='rob_contention_plot.png',
        resource_name='Re-Order Buffer (ROB)'
    )

    print("-" * 30)

    # Generate the plot for the BTB results
    create_plot(
        csv_filename='btb_results.csv',
        output_filename='btb_contention_plot.png',
        resource_name='Branch Target Buffer (BTB)'
    )