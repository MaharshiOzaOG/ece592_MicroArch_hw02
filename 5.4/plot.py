import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

# --- Capacity ---
cap = pd.read_csv("btb_capacity.csv")
plt.figure(figsize=(7,5))
plt.plot(cap["K"], cap["cycles_per_branch"], marker='o')
plt.xlabel("Number of distinct branches in ring (K)")
plt.ylabel("Cycles per branch")
plt.title("BTB Capacity Sweep")
plt.grid(True, ls='--', alpha=0.5)
plt.tight_layout()
plt.savefig("btb_capacity.png", dpi=200)
plt.show()

# Heuristic knee (first large jump)
d = np.diff(cap["cycles_per_branch"].values)
if len(d):
    knee_idx = np.argmax(d)
    print(f"[Capacity] Knee near K ≈ {cap['K'].iloc[knee_idx+1]} (BTB capacity ballpark)")

# --- Associativity ---
assoc = pd.read_csv("btb_assoc.csv")
plt.figure(figsize=(8,5))
for stride, grp in assoc.groupby("stride_bytes"):
    plt.plot(grp["K"], grp["cycles_per_branch"], label=f"stride={int(stride/1024)}KB")
plt.xlabel("K (branches sharing index ~ via stride)")
plt.ylabel("Cycles per branch")
plt.title("BTB Associativity Sweep")
plt.grid(True, ls='--', alpha=0.5)
plt.legend()
plt.tight_layout()
plt.savefig("btb_assoc.png", dpi=200)
plt.show()

# Rough estimate: for each stride curve, the K at which cycles jump most
for stride, grp in assoc.groupby("stride_bytes"):
    y = grp["cycles_per_branch"].values
    x = grp["K"].values
    if len(y) > 2:
        jump_at = x[1+np.argmax(np.diff(y))]
        print(f"[Assoc] stride {int(stride)}: knee ~ K={int(jump_at)} -> candidate ways")

# --- Tag bits ---
tag = pd.read_csv("btb_tagbits.csv")
plt.figure(figsize=(7,5))
plt.plot(tag["bit"], tag["cycles_per_branch"], marker='o')
plt.xlabel("Bit offset added to address (b)")
plt.ylabel("Cycles per branch (2-stub ping-pong)")
plt.title("BTB Tag-bit Probe")
plt.grid(True, ls='--', alpha=0.5)
plt.tight_layout()
plt.savefig("btb_tagbits.png", dpi=200)
plt.show()

# Interpretation hint: higher cycles => alias (conflict) => bit NOT in tag
# Look for transition where cycles drop to low (no alias) as b increases
high = np.median(tag["cycles_per_branch"].nlargest(5))
low  = np.median(tag["cycles_per_branch"].nsmallest(5))
print(f"[Tag] high≈{high:.2f} low≈{low:.2f}. Bits where value≈high likely NOT in tag; low likely IN tag.")
