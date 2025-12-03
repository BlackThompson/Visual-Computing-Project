import { create } from "zustand";

export type ContourExtractionConfig = {
  imagePath: string;
  method: "canny" | "otsu" | "adaptive";
  blur: number;
  cannyT1: number;
  cannyT2: number;
  adaptiveBlock: number;
  adaptiveC: number;
};

export type SimplificationConfig = {
  method: "none" | "douglas" | "uniform";
  epsilon: number;
  targetPoints: number;
};

export type MeshConfig = {
  meshMethod: "extrusion" | "revolution";
  extrusionHeight: number;
  revolveSegments: number;
  fillCaps: boolean;
};

export type ContourMetrics = {
  contourCount: number;
  averageLength: number;
  processingTimeMs: number;
};

export type SimplificationMetrics = {
  originalPointCount: number;
  simplifiedPointCount: number;
  reductionRatio: number;
  meanSquaredError: number;
};

export type MeshMetrics = {
  vertexCount: number;
  triangleCount: number;
  buildTimeMs: number;
};

export type MeshPayload = {
  stats: MeshMetrics;
  positions: number[];
  indices: number[];
} | null;

type StoreState = {
  contourConfig: ContourExtractionConfig;
  simplificationConfig: SimplificationConfig;
  meshConfig: MeshConfig;
  contourMetrics: ContourMetrics | null;
  simplificationMetrics: SimplificationMetrics | null;
  mesh: MeshPayload;
  meshColor: string;
  setContourConfig: (cfg: Partial<ContourExtractionConfig>) => void;
  setSimplificationConfig: (cfg: Partial<SimplificationConfig>) => void;
  setMeshConfig: (cfg: Partial<MeshConfig>) => void;
  setContourMetrics: (m: ContourMetrics | null) => void;
  setSimplificationMetrics: (m: SimplificationMetrics | null) => void;
  setMesh: (mesh: MeshPayload) => void;
  setMeshColor: (color: string) => void;
};

export const useSketch3DStore = create<StoreState>((set) => ({
  contourConfig: {
    imagePath: "",
    method: "canny",
    blur: 5,
    cannyT1: 50,
    cannyT2: 150,
    adaptiveBlock: 11,
    adaptiveC: 2
  },
  simplificationConfig: {
    method: "douglas",
    epsilon: 2,
    targetPoints: 64
  },
  meshConfig: {
    meshMethod: "extrusion",
    extrusionHeight: 1,
    revolveSegments: 64,
    fillCaps: true
  },
  contourMetrics: null,
  simplificationMetrics: null,
  mesh: null,
  meshColor: "#4fc3f7",
  setContourConfig: (cfg) =>
    set((state) => ({ contourConfig: { ...state.contourConfig, ...cfg } })),
  setSimplificationConfig: (cfg) =>
    set((state) => ({
      simplificationConfig: { ...state.simplificationConfig, ...cfg }
    })),
  setMeshConfig: (cfg) =>
    set((state) => ({ meshConfig: { ...state.meshConfig, ...cfg } })),
  setContourMetrics: (m) => set({ contourMetrics: m }),
  setSimplificationMetrics: (m) => set({ simplificationMetrics: m }),
  setMesh: (mesh) => set({ mesh }),
  setMeshColor: (meshColor) => set({ meshColor })
}));


