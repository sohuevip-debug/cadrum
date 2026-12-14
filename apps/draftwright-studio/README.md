# Draftwright Studio

A native desktop workbench that combines the Cadrum STEP viewer with the Draftwright technical-drawing engine.

## Architecture

- **Cadrum** reads the STEP file and provides the model preview through its OCCT-backed geometry pipeline.
- **Draftwright CLI** analyses the same STEP file and generates PNG, PDF, SVG and editable DXF drawings.
- **egui / eframe with the wgpu backend** provides the desktop application UI.
- The two geometry engines currently meet at the STEP file boundary. This app does not claim in-memory B-rep interoperability between Cadrum/OCCT and Draftwright/haecceity.

Draftwright is intentionally launched as a separate CLI process instead of being linked into Cadrum. Draftwright is AGPL-3.0; keep its licence and corresponding-source obligations in mind when distributing the CLI or an installer that bundles it. Cadrum remains a separate MIT-licensed library.

## Run

Install the Draftwright CLI and make `draftwright` available on PATH, or use **设置 Draftwright** in the app to select the executable.

From the repository root:

```sh
cargo run --manifest-path apps/draftwright-studio/Cargo.toml
```

Open a STEP/STP file, then choose **生成工程图**. Generated files are kept in a temporary job directory and can be saved individually from the output panel.

## Current scope

This first workbench slice provides STEP loading, a Cadrum model image, Draftwright CLI invocation, drawing preview and export-file saving. The model image is currently a rasterized Cadrum Scene2D preview; an interactive orbit/pan/zoom wgpu viewport, drawing-sheet editing, title-block controls and Spec editing are follow-up implementation steps.
