import React, { useState } from "react";
import { useSketch3DStore } from "../state/store";
import { apiGenerateMesh } from "../api/client";

export const SimplificationPanel: React.FC = () => {
  const contourConfig = useSketch3DStore((s) => s.contourConfig);
  const simplificationConfig = useSketch3DStore((s) => s.simplificationConfig);
  const setSimplificationConfig = useSketch3DStore(
    (s) => s.setSimplificationConfig
  );
  const meshConfig = useSketch3DStore((s) => s.meshConfig);
  const simplMetrics = useSketch3DStore((s) => s.simplificationMetrics);
  const setSimplMetrics = useSketch3DStore(
    (s) => s.setSimplificationMetrics
  );
  const setMesh = useSketch3DStore((s) => s.setMesh);
  const [loading, setLoading] = useState(false);

  const disabled = !contourConfig.imagePath || loading;

  async function handleApply() {
    try {
      setLoading(true);
      const mesh = await apiGenerateMesh({
        image_path: contourConfig.imagePath,
        contour_method: contourConfig.method,
        blur: contourConfig.blur,
        canny_t1: contourConfig.cannyT1,
        canny_t2: contourConfig.cannyT2,
        adaptive_block: contourConfig.adaptiveBlock,
        adaptive_c: contourConfig.adaptiveC,
        simpl_method: simplificationConfig.method,
        epsilon: simplificationConfig.epsilon,
        target_points: simplificationConfig.targetPoints,
        mesh_method: meshConfig.meshMethod,
        extrusion_height: meshConfig.extrusionHeight,
        revolve_segments: meshConfig.revolveSegments,
        fill_caps: meshConfig.fillCaps
      });

      if (mesh.simplification) {
        setSimplMetrics({
          originalPointCount: mesh.simplification.originalPointCount,
          simplifiedPointCount: mesh.simplification.simplifiedPointCount,
          reductionRatio: mesh.simplification.reductionRatio,
          meanSquaredError: mesh.simplification.meanSquaredError
        });
      } else {
        setSimplMetrics(null);
      }
      setMesh(mesh);
    } catch (err) {
      console.error(err);
      alert("Failed to apply simplification / generate mesh.");
    } finally {
      setLoading(false);
    }
  }

  return (
    <div className="group">
      <div className="group-title">Contour Simplification</div>
      <div className="field">
        <label>Method</label>
        <select
          value={simplificationConfig.method}
          onChange={(e) =>
            setSimplificationConfig({
              method: e.target.value as typeof simplificationConfig.method
            })
          }
        >
          <option value="none">None</option>
          <option value="douglas">Douglas-Peucker</option>
          <option value="uniform">Uniform resample</option>
        </select>
      </div>
      <div className="field">
        <label>Epsilon</label>
        <input
          type="number"
          value={simplificationConfig.epsilon}
          onChange={(e) =>
            setSimplificationConfig({
              epsilon: Number(e.target.value) || 0
            })
          }
        />
      </div>
      <div className="field">
        <label>Target points</label>
        <input
          type="number"
          value={simplificationConfig.targetPoints}
          onChange={(e) =>
            setSimplificationConfig({
              targetPoints: Number(e.target.value) || 4
            })
          }
        />
      </div>
      <div className="button-row">
        <button onClick={handleApply} disabled={disabled}>
          {loading ? "Running..." : "Apply & generate mesh"}
        </button>
      </div>
      <div className="metrics">
        {simplMetrics
          ? `Simplified points: ${simplMetrics.simplifiedPointCount} (ratio ${simplMetrics.reductionRatio.toFixed(
              2
            )}), MSE ${simplMetrics.meanSquaredError.toFixed(3)}`
          : "No simplification metrics yet."}
      </div>
    </div>
  );
};


