import React, { useMemo } from "react";
import { Canvas } from "@react-three/fiber";
import { OrbitControls, Grid, StatsGl } from "@react-three/drei";
import { useSketch3DStore } from "../state/store";
import * as THREE from "three";

const MeshGeometry: React.FC = () => {
  const mesh = useSketch3DStore((s) => s.mesh);
  const meshColor = useSketch3DStore((s) => s.meshColor);

  const geometry = useMemo(() => {
    if (!mesh) return null;

    const geom = new THREE.BufferGeometry();

    const positions = new Float32Array(mesh.positions);
    const indices = new Uint32Array(mesh.indices);

    geom.setAttribute(
      "position",
      new THREE.BufferAttribute(positions, 3)
    );
    geom.setIndex(new THREE.BufferAttribute(indices, 1));

    // Normals are computed again on the client side so lighting works even if
    // the backend did not send them.
    geom.computeVertexNormals();

    return geom;
  }, [mesh]);

  if (!mesh || !geometry) return null;

  return (
    <mesh geometry={geometry}>
      <meshStandardMaterial color={meshColor} />
    </mesh>
  );
};

export const ThreeDView: React.FC = () => {
  return (
    <Canvas camera={{ position: [2, 2, 3], fov: 45 }}>
      <color attach="background" args={["#101114"]} />
      <ambientLight intensity={0.4} />
      <directionalLight position={[5, 5, 5]} intensity={0.8} />
      <Grid args={[10, 10]} sectionColor="#3c4043" />
      <MeshGeometry />
      <OrbitControls enablePan enableRotate enableZoom />
      <StatsGl />
    </Canvas>
  );
};


