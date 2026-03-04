import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

# read heap trace
steps = []
current = []

with open("heap_trace.txt") as f:
    for line in f:
        line = line.strip()

        # blank line = new heap state
        if line == "":
            if current:
                steps.append(current)
                current = []
        else:
            offset, size, alloc = map(int, line.split())
            current.append((offset, size, alloc))

# last state
if current:
    steps.append(current)

# plotting
fig, ax = plt.subplots()

def draw(step_index):

    ax.clear()

    heap = steps[step_index]

    for offset, size, alloc in heap:
        color = "red" if alloc else "green"
        ax.barh(0, size, left=offset, height=1, color=color)

    ax.set_xlim(0, 4096)
    ax.set_ylim(-1, 1)
    ax.set_title(f"Heap State {step_index}")
    ax.set_xlabel("Heap Memory")

ani = FuncAnimation(fig, draw, frames=len(steps), interval=800)

plt.show()