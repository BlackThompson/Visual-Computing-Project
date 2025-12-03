import React, { useState } from "react";
import { useSketch3DStore } from "../state/store";
import { apiRunExperiment } from "../api/client";

export const ExperimentsPanel: React.FC = () => {
  const contourConfig = useSketch3DStore((s) => s.contourConfig);
  const simplificationConfig = useSketch3DStore((s) => s.simplificationConfig);
  const meshConfig = useSketch3DStore((s) => s.meshConfig);
  const [status, setStatus] = useState<string>("No experiments run yet.");
  const [loadingId, setLoadingId] = useState<1 | 2 | 3 | null>(null);

  const disabled = !contourConfig.imagePath;

  async function run(id: 1 | 2 | 3) {
    if (disabled) return;
    try {
      setLoadingId(id);
      setStatus(`Running Experiment ${id}...`);
      await apiRunExperiment(id, {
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
      setStatus(`Experiment ${id} finished. CSV written under experiments/.`);
    } catch (err) {
      console.error(err);
      setStatus(`Experiment ${id} failed – see console for details.`);
    } finally {
      setLoadingId(null);
    }
  }

  return (
    <div className="group">
      <div className="group-title">Experiments</div>
      <div className="button-row">
        <button
          onClick={() => run(1)}
          disabled={disabled || loadingId === 1}
        >
          {loadingId === 1 ? "Running 1..." : "Experiment 1"}
        </button>
        <button
          onClick={() => run(2)}
          disabled={disabled || loadingId === 2}
        >
          {loadingId === 2 ? "Running 2..." : "Experiment 2"}
        </button>
        <button
          onClick={() => run(3)}
          disabled={disabled || loadingId === 3}
        >
          {loadingId === 3 ? "Running 3..." : "Experiment 3"}
        </button>
      </div>
      <div className="metrics">{status}</div>
    </div>
  );
};


