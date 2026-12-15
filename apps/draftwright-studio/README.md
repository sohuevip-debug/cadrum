# Draftwright Studio

A native desktop engineering-drawing workbench combining the Cadrum geometry library, the Draftwright drawing engine, and an egui interface.

## Architecture

- **Cadrum** reads STEP through OCCT and supplies the model geometry and mesh.
- **Draftwright CLI** analyses the same STEP file and generates PNG, PDF, SVG and editable DXF drawings.
- **egui / eframe** provides the desktop interface. eframe is configured to use its **wgpu** renderer.
- The model viewport currently draws Cadrum's triangle mesh as interactive egui primitives (orbit, pan and zoom). A dedicated custom wgpu mesh pipeline is a later rendering optimization.
- The two geometry engines currently meet at the STEP file boundary. This app does not claim in-memory B-rep interoperability between Cadrum/OCCT and Draftwright/haecceity.

Draftwright is intentionally launched as a separate CLI process rather than linked into Cadrum. Draftwright is AGPL-3.0; retain its licence and meet its corresponding-source obligations when distributing the CLI or an installer that bundles it. Cadrum remains a separate MIT-licensed library. This architecture note is not legal advice.

## Run

Install the Draftwright CLI and make `draftwright` available on PATH, or use **文件 → Draftwright 引擎** to select its executable.

From the repository root:

```sh
cargo run --manifest-path apps/draftwright-studio/Cargo.toml
```

Open a STEP/STP file. The left viewport shows the Cadrum model; drag with the left mouse button to orbit, use the wheel to zoom, and drag with the middle mouse button to pan. Choose **工程图 → 自动生成** to invoke Draftwright. Generated PDF, SVG, DXF and PNG files can be saved from the output panel or the Export ribbon tab.

## Current scope

Implemented in this first slice: native application shell, Navifuse-style ribbon and dockable side panels, asynchronous STEP loading and drawing generation, interactive Cadrum mesh preview, Draftwright CLI configuration, drawing preview and output saving.

Next slices: dedicated wgpu mesh rendering, editable Draftwright Spec/title block controls, drawing-sheet interaction, dimension selection/editing, and assembly/BOM workflows.
