import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
HEAP_SIZE = 4096

steps = [] #array of int array's
current = [] #array of int's

with open("heap_trace.txt") as f:
    for line in f:
        line = line.strip() #remove new line \n

        if line == "":
            if current:
                steps.append(current)
                current = []
        else:
            offset, size, alloc = map(int, line.split()) #split into strings, then convert to int's and assign to variables
            current.append((offset, size, alloc))
    
    if current: #last heap in trace
        steps.append(current)
        
figure, drawingArea = plt.subplots()

def draw(step_index):
    drawingArea.clear()
    
    heap = steps[step_index]
    for offset, size, alloc in heap:
        color = "red" if alloc else "green"
        drawingArea.barh(0, size, left=offset, height=1, color=color)


    
    drawingArea.set_title(f"Heap State {step_index}")
    drawingArea.set_xlabel("Heap Memory")
    
animation = FuncAnimation(figure, draw, frames = len(steps), interval = 800)
plt.show()       
            


