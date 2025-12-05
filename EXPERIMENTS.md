## Experimental Setup for Sketch-to-3D Pipeline

This document describes the **full experimental settings** used to evaluate the sketch-to-3D pipeline.  
It is organized around the three experiments already implemented in the C++ backend and React frontend:

- **Experiment 1** – Contour extraction methods  
- **Experiment 2** – Contour simplification vs. quality and mesh complexity  
- **Experiment 3** – 3D reconstruction methods (extrusion vs. revolution)

Where screenshots are helpful, they are explicitly marked as:
**Screenshot needed: _description_**.

---

## Common Setup

- **Input sketches**
  - **Source**: hand-drawn sketches on the web canvas or uploaded PNG images.
  - **Resolution**: inputs are internally normalized to a consistent working resolution (e.g. \(512\times512\)) by the core library.
  - **Background**: dark lines on a light background (typical black-on-white sketches).

- **Software stack**
  - **Backend**: C++ service (`sketch3d_service`) exposing HTTP endpoints.
  - **Frontend**: React + TypeScript + `react-three-fiber` user interface.
  - **Image processing**: OpenCV (contour extraction, thresholding, etc.).
  - **3D mesh generation**: custom procedural generator (extrusion & surface of revolution).

- **Global workflow**
  1. Draw or upload a sketch in the **Sketch** panel.
  2. Configure contour extraction in the **Contour Extraction** panel.
  3. (For Experiments 2 & 3) Configure simplification and 3D generation.
  4. Trigger the corresponding experiment from the **Experiments** section or run the pipeline interactively and record metrics.

- **Randomness**
  - All algorithms used in these experiments are deterministic; no random seeds are required.

---

## Experiment 1 – Contour Extraction Methods

### Goal

Quantitatively and qualitatively compare different **contour extraction methods** on hand-drawn sketches, focusing on:

- **Completeness** of recovered strokes.  
- **Robustness** to noise and small gaps.  
- **Efficiency** (runtime).

### Methods Compared

- **Canny edge detection**  
- **Otsu global thresholding**  
- **Adaptive thresholding** (mean-based, local)

### Parameters

- **Shared preprocessing**
  - **Gaussian blur**: kernel size = 5, \(\sigma = 1.0\)  
    (matches default values used by the GUI and the C++ service).

- **Canny**
  - `method = canny`
  - `blurKernelSize = 5`
  - `cannyThreshold1 = 50`
  - `cannyThreshold2 = 150`
  - `adaptiveBlockSize` and `adaptiveC` ignored.

- **Otsu**
  - `method = otsu`
  - `blurKernelSize = 5`
  - Threshold automatically selected by Otsu's method.

- **Adaptive Threshold**
  - `method = adaptive`
  - `blurKernelSize = 0` or very small (optional smoothing only).
  - `adaptiveBlockSize = 11`
  - `adaptiveC = 2`

These parameters correspond to the ones used in the code (`ContourExtractionConfig`) and are logged to `experiment1_contour_methods.csv`.

### Metrics

For each method, the following metrics are recorded:

- **contourCount** – number of detected polylines.
- **averageLength** – mean contour length (in pixels).
- **processingTimeMs** – runtime in milliseconds.
- **derived measures (for analysis)**:
  - **Total contour length** = `contourCount × averageLength`.
  - **Qualitative continuity** – visual inspection of whether strokes are broken or over-fragmented.

### Procedure

1. Choose one or more representative test sketches:
   - Simple shapes (circle, square, cylinder-like object).
   - More complex object outline (e.g., chair, bottle, vase).
2. Load each sketch once, keep the sketch **fixed** for all methods.
3. For each method (`canny`, `otsu`, `adaptive`):
   - Configure the contour panel with the parameters above.
   - Run contour extraction through the frontend or via the `/api/contours/extract` endpoint.
   - Record the metrics from:
     - The frontend contour metrics panel, and/or
     - The CSV file `build/experiments/experiment1_contour_methods.csv`.

### Suggested screenshots

- **Screenshot needed: Contour extraction UI panel**  
  Show the **Contour Extraction** section with method selector and parameters.

- **Screenshot needed: Visual contour overlays**  
  For each method, show:
  - Original sketch.
  - Extracted contours overlaid on the sketch (from the Qt app or from a debug rendering).

- **Screenshot needed: Experiment 1 CSV preview**  
  Open `experiment1_contour_methods.csv` in a spreadsheet or text viewer, showing the recorded rows.

---

## Experiment 2 – Contour Simplification vs. Quality

### Goal

Study how contour simplification (mainly Douglas–Peucker) trades off between:

- **Geometric fidelity** (shape accuracy, measured by MSE).  
- **Data reduction** (fewer points).  
- **Impact on subsequent 3D mesh complexity**.

### Methods Compared

- **None** – no simplification (baseline).  
- **Douglas–Peucker** – error-bounded polyline simplification.  
- **Uniform resampling** – samples points at fixed arc-length intervals.

### Parameter Levels

The experiment uses five simplification levels, which correspond to the rows written by `runExperiment2` into `experiment2_simplification.csv`:

- **none**
  - `method = none`
  - `epsilon = 0.0`
  - `targetPointCount = 0` (ignored)

- **douglas_low**
  - `method = douglas`
  - `epsilon = 1.0`
  - `targetPointCount = 128`

- **douglas_medium**
  - `method = douglas`
  - `epsilon = 3.0`
  - `targetPointCount = 64`

- **douglas_high**
  - `method = douglas`
  - `epsilon = 6.0`
  - `targetPointCount = 32`

- **uniform_64**
  - `method = uniform`
  - `epsilon = 0.0` (not used)
  - `targetPointCount = 64`

These values are encoded directly in the C++ implementation of `runExperiment2` and define a progression from almost no simplification to aggressive reduction, plus one uniform-resampling configuration at a medium contour complexity for direct comparison against Douglas–Peucker.

### Metrics

For each level, `runExperiment2` records:

- **orig_points** – original number of points on the longest contour.  
- **simp_points** – number of points after simplification.  
- **reduction_ratio** – `simp_points / orig_points`.  
- **mse** – mean squared geometric error in pixel².  
- **vertices** – vertex count of the resulting mesh (generated from the simplified contour).  
- **triangles** – triangle count of the resulting mesh.

### Procedure

1. Fix the **contour extraction method and parameters** to those chosen as best in Experiment 1 (typically Canny with blur 5, thresholds 50/150).
2. Run **Experiment 2** via:
   - The Experiment 2 button in the frontend, or  
   - Directly calling `/api/experiments/2` with the chosen image path and contour parameters.
3. Inspect the generated file `build/experiments/experiment2_simplification.csv`.
4. For qualitative comparison, additionally:
   - Use the **Simplification** panel to manually set `epsilon` to 1.0, 3.0, 6.0, generate meshes, and visually inspect:
     - Shape of the 2D contour (how polygonal it becomes).
     - Smoothness and detail of the 3D mesh.

### Suggested screenshots

- **Screenshot needed: Simplification UI panel**  
  Show the **Contour Simplification** section with `Method`, `Epsilon`, and `Target points` controls, plus the metrics line (simplified points, ratio, MSE).

- **Screenshot needed: 2D contour before vs. after simplification**  
  Overlay original and simplified contours for:
  - low
  - medium
  - high
  epsilon values.

- **Screenshot needed: 3D mesh comparison for different simplification levels**  
  Three side-by-side views of the resulting 3D meshes (same camera), corresponding to low, medium, and high simplification.

- **Screenshot needed: Experiment 2 CSV preview**  
  Open `experiment2_simplification.csv` showing `orig_points`, `simp_points`, `reduction_ratio`, and `mse` columns.

---

## Experiment 3 – 3D Reconstruction Methods

### Goal

Compare two procedural 3D reconstruction strategies from a single contour:

- **Extrusion** – linear sweep along the depth axis.  
- **Revolution** – rotational sweep around an axis (surface of revolution).

The focus is on **mesh complexity**, **runtime**, and **suitability** for different object types.

### Methods and Parameters

- **Extrusion**
  - `mesh_method = extrusion`
  - `extrusion.height = 1.0`
  - Generates a prism-like solid by extruding the 2D contour along the Z axis.

- **Revolution**
  - `mesh_method = revolution`
  - `revolution.radialSegments` controls angular sampling resolution.
  - Recommended segment counts:
    - `slices = 16` – coarse, low-poly result.
    - `slices = 32` – medium quality (default).
    - `slices = 64` – high quality, many triangles.

In `runExperiment3`, the revolution configuration typically uses a fixed number of segments (e.g. 64); you can optionally extend it to sweep over multiple values.

### Input Contour

- Use the **medium-simplified** contour from Experiment 2:
  - `method = douglas`
  - `epsilon = 3.0`
  - `targetPointCount = 64`

This ensures that the contour is sufficiently simplified to avoid excessive vertex counts, while still preserving overall shape.

### Metrics

For each 3D method, `runExperiment3` records:

- **vertices** – number of mesh vertices.  
- **triangles** – number of mesh triangles.  
- **build_time_ms** – mesh generation time in milliseconds.

These are stored in `build/experiments/experiment3_3d_methods.csv` with a `method` column that distinguishes `extrusion` vs `revolution`.

### Procedure

1. Fix contour extraction and simplification parameters as in Experiments 1 and 2.
2. Run **Experiment 3** via:
   - The Experiment 3 button in the frontend, or  
   - Directly calling `/api/experiments/3` with the same image path and config.
3. Inspect the generated `experiment3_3d_methods.csv` file to compare vertex/triangle counts and build times.
4. For qualitative inspection, in the frontend:
   - Switch between **Extrusion** and **Revolution** in the mesh panel.
   - Adjust `revolveSegments` (e.g., 16 / 32 / 64) and observe:
     - Smoothness of silhouettes.
     - Render performance and responsiveness when orbiting the camera.

### Suggested screenshots

- **Screenshot needed: Mesh configuration UI panel**  
  Capture the **Mesh** section showing:
  - Method selector (extrusion vs revolution),
  - `extrusionHeight` or `revolveSegments` fields,
  - Mesh statistics (vertex count, triangle count).

- **Screenshot needed: Extrusion vs. revolution visual comparison**  
  Side-by-side renders of:
  - Extruded mesh.
  - Revolved mesh (with the same input contour and similar perceived size).

- **Screenshot needed: Effect of radial segments on revolution**  
  Three views showing revolution with:
  - 16 segments,
  - 32 segments,
  - 64 segments.

- **Screenshot needed: Experiment 3 CSV preview**  
  Open `experiment3_3d_methods.csv` to show differences in vertex/triangle counts and build times.

---

## How to Reproduce All Experiments

- **Backend**
  - Build and run:
    - `cd build`
    - `cmake --build . --target sketch3d_service`
    - `./src/sketch3d_service`

- **Frontend**
  - Start the dev server:
    - `cd web-frontend`
    - `npm install` (first time only)
    - `npm run dev`
  - Open the browser at the displayed URL (e.g. `http://localhost:5173`).

- **Running experiments**
  - Use the **Experiments** section in the frontend to trigger:
    - Experiment 1 – contour methods.
    - Experiment 2 – simplification vs. quality.
    - Experiment 3 – 3D reconstruction methods.
  - CSV outputs are written under `build/experiments/` and can be directly imported into spreadsheet or plotting tools for analysis.


