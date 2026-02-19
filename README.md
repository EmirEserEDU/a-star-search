# A* Search Algorithm Visualization

A visual implementation of the A* pathfinding algorithm in C using Raylib, featuring step-by-step visualization and interactive exploration of the algorithm's behavior.

## Building and Running

### Bootstrap the Build System

The project uses a custom build system written in C. To bootstrap it, compile the build tool once:

```bash
cc -o nob nob.c
```

### Build and Run

After bootstrapping, you can rebuild and run the project with a single command:

```bash
./nob -run
```

This will automatically:
- Recompile the build system if needed
- Build the main executable
- Launch the visualization

## Usage

### Controls

- **SPACE**: Execute one step of the A* algorithm
- Press SPACE repeatedly to watch the algorithm explore the grid step by step

### Visual Legend

The visualization uses color coding to represent different node states:

| Color | Meaning |
|-------|---------|
| **Green** | Start node - where pathfinding begins |
| **Red** | Goal node - the target destination |
| **Dark Gray** | Obstacle - impassable tiles |
| **Gray** | Open list - nodes queued for evaluation |
| **Sky Blue** | Visited nodes - already processed by the algorithm |
| **Blue** | Current node - actively being evaluated |
| **Orange path** | Final path - shown when goal is reached |

### Node Information Display

Each traversable node displays three values:
- **Top-left**: `f` value (total estimated cost: f = g + h)
- **Bottom-left**: `g` value (actual cost from start)
- **Bottom-right**: `h` value (heuristic cost to goal)

## Implementation Details

### Algorithm Overview

This implementation follows the standard A* pathfinding algorithm:

1. **Initialization**: The start node is added to the open list with g=0 and f=h
2. **Main Loop**:
   - Select the node with the lowest f value from the open list
   - Mark it as visited
   - Generate all valid neighbors (up to 8 directions)
   - For each neighbor:
     - Calculate tentative g value (current g + distance)
     - If this path is better (lower f), update the node and add to open list
   - If the goal is reached, reconstruct the path using parent pointers
3. **Termination**: Algorithm stops when goal is found or open list is empty

### Data Structures

#### Node Structure
```c
typedef struct Node {
    struct Node *parent;    // For path reconstruction
    bool walkable;          // Whether the node can be traversed
    bool visited;           // Whether already processed
    int x, y;               // Grid coordinates
    float f;                // Total cost (g + h)
    float g;                // Cost from start
    float h;                // Heuristic to goal
} Node;
```

#### Grid Management
- The grid is stored as a contiguous array for cache efficiency
- Access is provided via the `MAT_CELL(grid, x, y)` macro
- All nodes are pre-allocated and persist throughout execution

#### Open List Implementation
The open list is implemented as a **min-heap** (priority queue) where:
- The root always contains the node with the lowest f value
- `heap_push`: O(log n) - maintains heap property while inserting
- `heap_pop`: O(log n) - extracts minimum and reheapifies

This provides efficient O(log n) operations for both insertion and extraction, which is crucial for A* performance.

### Movement and Cost Calculation

The implementation supports **8-directional movement**:
- Cardinal directions (up, down, left, right): cost = 1.0
- Diagonal directions: cost ≈ 1.41 (√2)

#### Corner Cutting Prevention
Diagonal movement is blocked if either of the two adjacent cardinal tiles are obstacles, preventing unrealistic "corner cutting" behavior.

### Heuristic Function

The implementation uses the **Manhattan distance** heuristic:
```c
h = |current.x - goal.x| + |current.y - goal.y|
```

This heuristic is admissible (never overestimates) and consistent, guaranteeing that A* finds the optimal path.

### Path Reconstruction

When the goal is reached, the path is reconstructed by following parent pointers from the goal back to the start node. The visualization then draws this path in orange.

### Edge Cases Handled

- **No path exists**: Algorithm detects when open list is empty without reaching goal
- **Obstacles**: Non-walkable nodes are excluded from neighbor generation
- **Grid boundaries**: Neighbor generation validates coordinates are within bounds
- **Diagonal blocking**: Prevents movement through diagonal gaps between obstacles

## Technical Stack

- **Language**: C
- **Graphics Library**: Raylib 5.5
- **Data Structures**: [stb_ds](https://github.com/nothings/stb) for dynamic arrays and heap operations
- **Build System**: Custom C-based build tool (nob.c)

## Project Structure

```
.
├── main.c              # Main application and A* implementation
├── nob.c               # Build system implementation
├── nob.h               # Build system header
├── flag.h              # Command-line flag parsing
├── README.md           # This file
└── raylib-5.5_linux_amd64/  # Raylib library
```

## License

See LICENSE file for details.
