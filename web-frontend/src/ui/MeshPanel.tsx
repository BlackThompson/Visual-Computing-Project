import React from "react";
import { useSketch3DStore } from "../state/store";

export const MeshPanel: React.FC = () => {
  const meshConfig = useSketch3DStore((s) => s.meshConfig);
  const setMeshConfig = useSketch3DStore((s) => s.setMeshConfig);
  const mesh = useSketch3DStore((s) => s.mesh);
  const meshColor = useSketch3DStore((s) => s.meshColor);
  const setMeshColor = useSketch3DStore((s) => s.setMeshColor);

  return (
    <div className="group">
      <div className="group-title">3D Generation</div>
      <div className="field">
        <label>3D method</label>
        <select
          value={meshConfig.meshMethod}
          onChange={(e) =>
            setMeshConfig({
              meshMethod: e.target.value as typeof meshConfig.meshMethod
            })
          }
        >
          <option value="extrusion">Extrusion</option>
          <option value="revolution">Revolution</option>
        </select>
      </div>
      <div className="field">
        <label>Extrusion height</label>
        <input
          type="number"
          value={meshConfig.extrusionHeight}
          onChange={(e) =>
            setMeshConfig({
              extrusionHeight: Number(e.target.value) || 0.1
            })
          }
        />
      </div>
      <div className="field">
        <label>Revolution segments</label>
        <input
          type="number"
          value={meshConfig.revolveSegments}
          onChange={(e) =>
            setMeshConfig({
              revolveSegments: Number(e.target.value) || 8
            })
          }
        />
      </div>
      <div className="field">
        <label>Fill caps (both ends)</label>
        <input
          type="checkbox"
          checked={meshConfig.fillCaps}
          onChange={(e) =>
            setMeshConfig({
              fillCaps: e.target.checked
            })
          }
        />
      </div>
      <div className="field">
        <label>Mesh color</label>
        <input
          type="color"
          value={meshColor}
          onChange={(e) => setMeshColor(e.target.value)}
        />
      </div>
      <div className="metrics">
        {mesh
          ? `Vertices: ${mesh.stats.vertexCount} | Triangles: ${mesh.stats.triangleCount} | Build time: ${mesh.stats.buildTimeMs.toFixed(
              2
            )} ms`
          : "No mesh generated yet."}
      </div>
    </div>
  );
};


