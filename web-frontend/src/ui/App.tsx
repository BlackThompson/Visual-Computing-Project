import React from "react";
import { SketchPanel } from "./SketchPanel";
import { ContourPanel } from "./ContourPanel";
import { SimplificationPanel } from "./SimplificationPanel";
import { MeshPanel } from "./MeshPanel";
import { ExperimentsPanel } from "./ExperimentsPanel";
import { ThreeDView } from "./ThreeDView";

export const App: React.FC = () => {
  return (
    <div className="app-shell">
      <div className="left-panel">
        <SketchPanel />
        <ContourPanel />
        <SimplificationPanel />
        <MeshPanel />
        <ExperimentsPanel />
      </div>
      <div className="right-panel">
        <div className="viewport-header">
          <span>Sketch to 3D – Web frontend</span>
          <span className="badge-live">C++ service online</span>
        </div>
        <div className="viewport-canvas">
          <ThreeDView />
        </div>
      </div>
    </div>
  );
};


