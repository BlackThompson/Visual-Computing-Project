import React, { useState } from "react";
import { useSketch3DStore } from "../state/store";
import { apiExtractContours } from "../api/client";

export const ContourPanel: React.FC = () => {
  const contourConfig = useSketch3DStore((s) => s.contourConfig);
  const setContourConfig = useSketch3DStore((s) => s.setContourConfig);
  const contourMetrics = useSketch3DStore((s) => s.contourMetrics);
  const setContourMetrics = useSketch3DStore((s) => s.setContourMetrics);
  const simplificationConfig = useSketch3DStore((s) => s.simplificationConfig);
  const meshConfig = useSketch3DStore((s) => s.meshConfig);
  const [loading, setLoading] = useState(false);

  const disabled = !contourConfig.imagePath || loading;

  async function handleExtract() {
    try {
      setLoading(true);
      const res = await apiExtractContours({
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
        revolve_segments: meshConfig.revolveSegments
      });
      setContourMetrics(res);
    } catch (err) {
      console.error(err);
      alert("Failed to extract contours. See console for details.");
    } finally {
      setLoading(false);
    }
  }

  return (
    <div className="group">
      <div className="group-title">Contour Extraction</div>
      <div className="field">
        <label>Method</label>
        <select
          value={contourConfig.method}
          onChange={(e) =>
            setContourConfig({ method: e.target.value as typeof contourConfig.method })
          }
        >
          <option value="canny">Canny</option>
          <option value="otsu">Otsu</option>
          <option value="adaptive">Adaptive</option>
        </select>
      </div>
      <div className="field">
        <label>Blur kernel</label>
        <input
          type="number"
          value={contourConfig.blur}
          onChange={(e) =>
            setContourConfig({ blur: Number(e.target.value) || 0 })
          }
        />
      </div>
      <div className="field">
        <label>Canny T1</label>
        <input
          type="number"
          value={contourConfig.cannyT1}
          onChange={(e) =>
            setContourConfig({ cannyT1: Number(e.target.value) || 0 })
          }
        />
      </div>
      <div className="field">
        <label>Canny T2</label>
        <input
          type="number"
          value={contourConfig.cannyT2}
          onChange={(e) =>
            setContourConfig({ cannyT2: Number(e.target.value) || 0 })
          }
        />
      </div>
      <div className="field">
        <label>Adaptive block</label>
        <input
          type="number"
          value={contourConfig.adaptiveBlock}
          onChange={(e) =>
            setContourConfig({ adaptiveBlock: Number(e.target.value) || 3 })
          }
        />
      </div>
      <div className="field">
        <label>Adaptive C</label>
        <input
          type="number"
          value={contourConfig.adaptiveC}
          onChange={(e) =>
            setContourConfig({ adaptiveC: Number(e.target.value) || 0 })
          }
        />
      </div>
      <div className="button-row">
        <button onClick={handleExtract} disabled={disabled}>
          {loading ? "Extracting..." : "Extract contours"}
        </button>
      </div>
      <div className="metrics">
        {contourMetrics
          ? `Contours: ${contourMetrics.contourCount} | Avg length: ${contourMetrics.averageLength.toFixed(
              1
            )} px | Time: ${contourMetrics.processingTimeMs.toFixed(2)} ms`
          : "No contours extracted yet."}
      </div>
    </div>
  );
};


