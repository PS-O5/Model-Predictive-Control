import sys
import pandas as pd
import matplotlib.pyplot as plt

if len(sys.argv) != 3:
    print("Usage: python plot_gate1.py <input_csv> <output_png>")
    sys.exit(1)

input_csv = sys.argv[1]
output_png = sys.argv[2]

# Load the simulation data
df = pd.read_csv(input_csv)

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 8), sharex=True)

# Top Plot: Pendulum Angle
ax1.plot(df['t'], df['theta'], label='Pendulum Angle (rad)', color='#1f77b4', linewidth=2)
ax1.axhline(0.05, color='green', linestyle='--', label='Gate Condition (0.05 rad)')
ax1.axhline(-0.05, color='green', linestyle='--')
ax1.set_ylabel('Angle (rad)', fontsize=12)
ax1.set_title('Phase 1 Gate: Angle Stabilization', fontsize=14, fontweight='bold')
ax1.legend(loc='upper right')
ax1.grid(True, linestyle=':', alpha=0.7)

# Bottom Plot: Motor Torque (Constraint Verification)
ax2.plot(df['t'], df['u'], label='Applied Torque (Nm)', color='#d62728', linewidth=2)
ax2.axhline(0.5, color='black', linestyle='--', linewidth=2, label='Hard Constraint (+0.5 Nm)')
ax2.axhline(-0.5, color='black', linestyle='--', linewidth=2, label='Hard Constraint (-0.5 Nm)')
ax2.set_ylabel('Torque (Nm)', fontsize=12)
ax2.set_xlabel('Time (seconds)', fontsize=12)
ax2.set_title('Phase 1 Gate: Torque Constraint Saturation', fontsize=14, fontweight='bold')
ax2.legend(loc='upper right')
ax2.grid(True, linestyle=':', alpha=0.7)

plt.tight_layout()
plt.savefig(output_png, dpi=300)
print(f"Gate 1 plot successfully saved to {output_png}")
