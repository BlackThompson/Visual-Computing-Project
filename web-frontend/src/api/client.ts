const API_BASE = import.meta.env.VITE_API_BASE ?? "http://127.0.0.1:5174";

type Params = Record<string, string | number | boolean | undefined>;

function toFormBody(params: Params): string {
  const usp = new URLSearchParams();
  Object.entries(params).forEach(([key, value]) => {
    if (value === undefined) return;
    usp.append(key, String(value));
  });
  return usp.toString();
}

async function postJson<T>(path: string, params: Params): Promise<T> {
  const res = await fetch(`${API_BASE}${path}`, {
    method: "POST",
    headers: {
      "Content-Type": "application/x-www-form-urlencoded"
    },
    body: toFormBody(params)
  });

  if (!res.ok) {
    const text = await res.text();
    throw new Error(`HTTP ${res.status}: ${text}`);
  }

  return (await res.json()) as T;
}

export type ContourMetricsDto = {
  contourCount: number;
  averageLength: number;
  processingTimeMs: number;
};

export type MeshResponseDto = {
  stats: {
    vertexCount: number;
    triangleCount: number;
    buildTimeMs: number;
  };
  simplification?: {
    originalPointCount: number;
    simplifiedPointCount: number;
    reductionRatio: number;
    meanSquaredError: number;
  };
  positions: number[];
  indices: number[];
};

export async function apiExtractContours(params: Params) {
  return postJson<ContourMetricsDto>("/api/contours/extract", params);
}

export async function apiGenerateMesh(params: Params) {
  return postJson<MeshResponseDto>("/api/mesh/generate", params);
}

export async function apiRunExperiment(id: 1 | 2 | 3, params: Params) {
  return postJson<{ ok: boolean; experiment: number }>(
    `/api/experiments/${id}`,
    params
  );
}

export type UploadResponseDto = {
  ok: boolean;
  path: string;
};

export async function apiUploadSketch(
  imageBase64: string,
  source: "file" | "canvas"
) {
  return postJson<UploadResponseDto>("/api/sketch/upload", {
    image_base64: imageBase64,
    source
  });
}


