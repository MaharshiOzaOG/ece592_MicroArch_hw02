import pandas as pd
import matplotlib.pyplot as plt

# Load CSV
df = pd.read_csv("miss_latencies.csv")

# Bar plot
plt.figure(figsize=(7,5))
bars = plt.bar(df["Case"], df["Latency"])
plt.ylabel("Latency (cycles)")
plt.title("Cache Miss Latencies")

# Annotate bars
for bar in bars:
    height = bar.get_height()
    plt.text(bar.get_x() + bar.get_width()/2, height + 1,
             f"{height:.1f}", ha="center", va="bottom")

plt.tight_layout()
plt.savefig("miss_latencies.png", dpi=300)
plt.show()
