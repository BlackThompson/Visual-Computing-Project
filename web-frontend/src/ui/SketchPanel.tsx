import React, { useEffect, useRef, useState } from "react";
import { useSketch3DStore } from "../state/store";
import { apiUploadSketch } from "../api/client";

export const SketchPanel: React.FC = () => {
  const contourConfig = useSketch3DStore((s) => s.contourConfig);
  const setContourConfig = useSketch3DStore((s) => s.setContourConfig);

  const [uploadPreview, setUploadPreview] = useState<string | null>(null);
  const [activeSource, setActiveSource] = useState<"none" | "file" | "canvas">(
    "none"
  );
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const isDrawingRef = useRef(false);
  const lastPosRef = useRef<{ x: number; y: number } | null>(null);

  // Initialize the drawing canvas with a white background.
  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;
    ctx.fillStyle = "#ffffff";
    ctx.fillRect(0, 0, canvas.width, canvas.height);
  }, []);

  const handleFileChange = async (
    event: React.ChangeEvent<HTMLInputElement>
  ) => {
    const file = event.target.files?.[0];
    if (!file) return;

    const localUrl = URL.createObjectURL(file);
    setUploadPreview(localUrl);

    const reader = new FileReader();
    reader.onload = async () => {
      const result = reader.result;
      if (typeof result !== "string") return;
      try {
        const res = await apiUploadSketch(result, "file");
        setContourConfig({ imagePath: res.path });
        setActiveSource("file");
        // Reset canvas so there is a single clear source of truth.
        handleCanvasClear();
      } catch (err) {
        console.error(err);
        alert("Failed to upload image to the C++ service.");
      }
    };
    reader.readAsDataURL(file);
  };

  const handleCanvasMouseDown = (
    event: React.MouseEvent<HTMLCanvasElement>
  ) => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const rect = canvas.getBoundingClientRect();

    // Map mouse position in CSS pixels to the canvas's internal coordinate
    // system, which may differ due to borders, scaling, or device pixel ratio.
    const scaleX = canvas.width / rect.width;
    const scaleY = canvas.height / rect.height;
    const x = (event.clientX - rect.left) * scaleX;
    const y = (event.clientY - rect.top) * scaleY;

    isDrawingRef.current = true;
    lastPosRef.current = { x, y };
  };

  const handleCanvasMouseMove = (
    event: React.MouseEvent<HTMLCanvasElement>
  ) => {
    if (!isDrawingRef.current) return;
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    const rect = canvas.getBoundingClientRect();
    const scaleX = canvas.width / rect.width;
    const scaleY = canvas.height / rect.height;
    const x = (event.clientX - rect.left) * scaleX;
    const y = (event.clientY - rect.top) * scaleY;

    const last = lastPosRef.current;
    ctx.strokeStyle = "#000000";
    ctx.lineWidth = 6;
    ctx.lineCap = "round";
    ctx.lineJoin = "round";
    ctx.beginPath();
    if (last) {
      ctx.moveTo(last.x, last.y);
    } else {
      ctx.moveTo(x, y);
    }
    ctx.lineTo(x, y);
    ctx.stroke();

    lastPosRef.current = { x, y };
  };

  const handleCanvasMouseUp = () => {
    isDrawingRef.current = false;
    lastPosRef.current = null;
  };

  const handleCanvasClear = () => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;
    ctx.fillStyle = "#ffffff";
    ctx.fillRect(0, 0, canvas.width, canvas.height);
  };

  const handleCanvasUpload = async () => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const dataUrl = canvas.toDataURL("image/png");
    try {
      const res = await apiUploadSketch(dataUrl, "canvas");
      setContourConfig({ imagePath: res.path });
      setActiveSource("canvas");
      // Clear any previously uploaded image preview, since canvas is now active.
      setUploadPreview(null);
    } catch (err) {
      console.error(err);
      alert("Failed to upload canvas sketch to the C++ service.");
    }
  };

  return (
    <div className="group">
      <div className="group-title">Sketch Input</div>
      <div className="field">
        <label htmlFor="file-upload">Upload image</label>
        <input
          id="file-upload"
          type="file"
          accept="image/*"
          onChange={handleFileChange}
        />
      </div>
      {uploadPreview && (
        <div className="metrics">
          <img
            src={uploadPreview}
            alt="Uploaded preview"
            style={{ width: "100%", maxHeight: 160, objectFit: "contain" }}
          />
        </div>
      )}
      <div className="sketch-row" style={{ marginTop: 8 }}>
        <div className="sketch-canvas">
          <span className="metrics">Canvas drawing</span>
          <canvas
            ref={canvasRef}
            width={256}
            height={256}
            onMouseDown={handleCanvasMouseDown}
            onMouseMove={handleCanvasMouseMove}
            onMouseUp={handleCanvasMouseUp}
            onMouseLeave={handleCanvasMouseUp}
          />
          <div className="button-row">
            <button onClick={handleCanvasClear}>Clear</button>
            <button onClick={handleCanvasUpload}>Use this sketch</button>
          </div>
        </div>
      </div>
      <div className="metrics">
        Active sketch source:{" "}
        {activeSource === "file"
          ? "Uploaded image"
          : activeSource === "canvas"
          ? "Canvas drawing"
          : "None yet"}
        <br />
        Current image path used by the backend:{" "}
        {contourConfig.imagePath || "(none yet)"}
      </div>
    </div>
  );
};


