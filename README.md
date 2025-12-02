## Sketch-Based 3D Shape Generation (C++ core / React Web Frontend)

This project converts 2D sketches into 3D geometry using extrusion and surface-of-revolution techniques.
The core is written in modern C++ (C++17) with OpenCV for image and contour processing. Two frontends are
available:

- A legacy Qt Widgets desktop GUI.
- A new React + Three.js web frontend that talks to a lightweight C++ HTTP service.

The final application provides:
- A GUI (Qt Widgets) where you can:
  - Load or draw 2D sketches.
  - Extract and simplify contours using several methods.
  - Generate 3D meshes via extrusion or surface of revolution.
  - Run three experiments and log metrics for your report.

### 1. Dependencies and installation (Linux / WSL2)

1. Install basic tools:
   - `sudo apt update`
   - `sudo apt install build-essential cmake pkg-config git`
2. Install OpenCV, Qt, and OpenGL:
   - OpenCV:
     - `sudo apt install libopencv-dev`
   - Qt Widgets and OpenGL (Qt 5 example):
     - `sudo apt install qtbase5-dev`
   - OpenGL development headers and utilities:
     - `sudo apt install mesa-common-dev mesa-utils`

3. (Optional, for the React web frontend) Install Node.js and npm (v18+ recommended).

### 2. Building the project

1. From the project root:
   - `mkdir -p build`
   - `cd build`
   - `cmake ..`
   - `cmake --build .`
2. If CMake fails, check:
   - That `libopencv-dev`, `qtbase5-dev` (or equivalent Qt 6 packages), and Mesa packages are installed.

### 3. Running the legacy Qt GUI (optional)

From the `build` directory:

- `./src/sketch_to_3d`

You should see a Qt window with:
- A 3D viewport on the right.
- Control panels on the left for sketch input, contour extraction, simplification, 3D generation, and experiments.

If the window opens and you can interact with the GUI, the environment is correctly configured.

### 4. Running the C++ HTTP service + React web frontend

1. Start the C++ service (from `build/`):

   - `./src/sketch3d_service 5174`

   The service listens on `http://127.0.0.1:5174` and exposes endpoints under `/api/...`
   for contour extraction, mesh generation, OBJ export, and the three experiments.

2. In another terminal, start the React dev server:

   - `cd web-frontend`
   - `npm install` (first time only; you may need to run with `--legacy-peer-deps` on some setups)
   - `npm run dev`

3. Open the browser at the URL printed by Vite (typically `http://localhost:5173`).

The web UI provides:
- A left control panel for sketch path, contour extraction, simplification, 3D generation, and experiments.
- A right-hand 3D viewport implemented with react-three-fiber + Three.js.

Currently, the sketch is loaded from a file path on disk (e.g. `assets/example.png`) which is passed
directly to the C++ service. Future iterations can add in-browser drawing.

### 5. Using the legacy Qt GUI

- **Sketch input panel**:
  - **Load image**: enter a relative path (e.g., `assets/example.png`) and press
    `Load sketch image`. The image is loaded via OpenCV.
  - **Draw in canvas**: use the canvas area, hold the left mouse button and drag
    to draw strokes. Press `Clear canvas` to reset.
  - The current sketch is shown as a texture in this panel.

- **Contour extraction**:
  - Choose a method: `Canny`, `Otsu`, or `Adaptive`.
  - Adjust parameters (blur size, thresholds).
  - Press `Extract contours` to run the selected method on the current sketch.
  - Metrics (number of contours, average length, processing time) are shown in the panel.

- **Simplification**:
  - Choose a simplification strategy: `None`, `Douglas-Peucker`, or `Uniform resample`.
  - Adjust epsilon or target point count.
  - Press `Apply simplification` to simplify the longest contour.
  - The panel shows the original and simplified point counts, reduction ratio,
    and an approximate mean-squared error.

- **3D generation and OBJ export**:
  - Choose `Extrusion` or `Revolution`.
  - Set extrusion height or revolution segment count.
  - Press `Generate 3D mesh` to create a mesh from the current (simplified) contour.
  - The 3D view updates using an orbit camera; you can adjust distance, yaw,
    and pitch via sliders.
  - To export the mesh for external inspection, enter an OBJ path (for example
    `experiments/mesh.obj`) and press `Export current mesh as OBJ`.

### 6. Experiments for the report

All experiment logs are written as CSV files under the `experiments/` directory
(relative to the build directory). You can open them in Python, MATLAB, Excel,
or any plotting tool.

- **Experiment 1 – Contour extraction methods**:
  - In the GUI, make sure a sketch is loaded or drawn.
  - Press `Run Experiment 1 (contour methods)`.
  - The program runs all supported contour methods (Canny, Otsu, Adaptive)
    with the current parameter settings.
  - Results are appended to:
    - `experiments/experiment1_contour_methods.csv`
  - Columns include: method name, number of contours, average contour length,
    processing time, and key parameters (blur size, thresholds).

- **Experiment 2 – Effect of simplification on model quality**:
  - Fix the contour extraction configuration in the GUI.
  - Press `Run Experiment 2 (simplification vs quality)`.
  - The program generates several simplification levels (none / low / medium / high)
    for the longest contour and then builds a 3D mesh using the currently
    selected 3D generation method.
  - Results are appended to:
    - `experiments/experiment2_simplification.csv`
  - Columns include: chosen level, epsilon and target points, original and
    simplified point counts, reduction ratio, mean-squared error, and mesh
    vertex/triangle counts.

- **Experiment 3 – Comparison of 3D generation methods**:
  - Choose a contour extraction and simplification configuration in the GUI.
  - Press `Run Experiment 3 (3D methods)`.
  - The program builds both an extruded mesh and a revolved mesh from the
    same simplified contour.
  - Results are appended to:
    - `experiments/experiment3_3d_methods.csv`
  - Columns include: method name, vertex/triangle counts, and mesh build time.

These CSV files provide all the numbers you need to create plots and tables
for your project report.

