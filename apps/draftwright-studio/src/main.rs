#![cfg_attr(target_os = "windows", windows_subsystem = "windows")]

use cadrum::{SceneOption, Solid, DVec3};
use eframe::egui;
use std::path::{Path, PathBuf};

struct OutputFile {
    name: String,
    bytes: Vec<u8>,
}

struct StudioApp {
    step_path: Option<PathBuf>,
    model_preview: Option<egui::TextureHandle>,
    drawing_preview: Option<egui::TextureHandle>,
    outputs: Vec<OutputFile>,
    status: String,
    busy: bool,
}

impl Default for StudioApp {
    fn default() -> Self {
        Self {
            step_path: None,
            model_preview: None,
            drawing_preview: None,
            outputs: Vec::new(),
            status: "打开 STEP 文件开始".into(),
            busy: false,
        }
    }
}

impl StudioApp {
    fn open_step(&mut self, ctx: &egui::Context) {
        let Some(path) = rfd::FileDialog::new()
            .add_filter("STEP", &["step", "stp"])
            .pick_file()
        else {
            return;
        };

        self.busy = true;
        self.status = format!("正在由 Cadrum 读取：{}", path.display());
        ctx.request_repaint();

        match load_cadrum_preview(&path) {
            Ok(png) => {
                self.model_preview = decode_texture(ctx, "cadrum-model-preview", &png);
                self.step_path = Some(path.clone());
                self.drawing_preview = None;
                self.outputs.clear();
                self.status = format!("模型已载入：{}", path.display());
            }
            Err(error) => self.status = format!("模型载入失败：{error}"),
        }
        self.busy = false;
    }

    fn generate_drawing(&mut self, ctx: &egui::Context) {
        let Some(path) = self.step_path.clone() else {
            self.status = "请先打开 STEP 文件".into();
            return;
        };

        self.busy = true;
        self.status = "Draftwright 正在分析特征、规划视图和生成工程图……".into();
        ctx.request_repaint();

        match render_drawing(&path) {
            Ok(outputs) => {
                self.drawing_preview = outputs
                    .iter()
                    .find(|file| file.name.ends_with(".png") || file.name == "png")
                    .and_then(|file| decode_texture(ctx, "draftwright-drawing-preview", &file.bytes));
                self.outputs = outputs;
                self.status = format!("工程图生成完成：{} 个输出文件", self.outputs.len());
            }
            Err(error) => self.status = format!("工程图生成失败：{error}"),
        }
        self.busy = false;
    }

    fn save_output(&mut self, index: usize) {
        let Some(output) = self.outputs.get(index) else { return };
        let suggested = output.name.clone();
        let Some(path) = rfd::FileDialog::new().set_file_name(&suggested).save_file() else {
            return;
        };
        match std::fs::write(&path, &output.bytes) {
            Ok(()) => self.status = format!("已保存：{}", path.display()),
            Err(error) => self.status = format!("保存失败：{error}"),
        }
    }
}

impl eframe::App for StudioApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        egui::TopBottomPanel::top("ribbon").show(ctx, |ui| {
            ui.horizontal_wrapped(|ui| {
                ui.heading("Draftwright Studio");
                ui.separator();
                if ui.add_enabled(!self.busy, egui::Button::new("打开 STEP")).clicked() {
                    self.open_step(ctx);
                }
                if ui.add_enabled(!self.busy && self.step_path.is_some(), egui::Button::new("生成工程图")).clicked() {
                    self.generate_drawing(ctx);
                }
                if let Some(path) = &self.step_path {
                    ui.separator();
                    ui.label(path.file_name().and_then(|s| s.to_str()).unwrap_or("STEP"));
                }
            });
        });

        egui::TopBottomPanel::bottom("status").show(ctx, |ui| {
            ui.horizontal(|ui| {
                ui.label(if self.busy { "处理中…" } else { "就绪" });
                ui.separator();
                ui.label(&self.status);
            });
        });

        egui::SidePanel::left("model_panel")
            .default_width(420.0)
            .resizable(true)
            .show(ctx, |ui| {
                ui.heading("三维模型");
                ui.label("Cadrum / OpenCASCADE");
                ui.separator();
                if let Some(texture) = &self.model_preview {
                    let size = fit_size(texture.size_vec2(), ui.available_size());
                    ui.add(egui::Image::new((texture.id(), size)));
                } else {
                    ui.centered_and_justified(|ui| {
                        ui.label("打开 STEP 文件后显示模型预览");
                    });
                }
            });

        egui::SidePanel::right("output_panel")
            .default_width(230.0)
            .resizable(true)
            .show(ctx, |ui| {
                ui.heading("输出文件");
                ui.separator();
                if self.outputs.is_empty() {
                    ui.label("生成工程图后，可在此保存 PDF / SVG / DXF / PNG");
                }
                let mut save_index = None;
                for (index, output) in self.outputs.iter().enumerate() {
                    ui.horizontal(|ui| {
                        ui.label(&output.name);
                        if ui.small_button("另存为").clicked() {
                            save_index = Some(index);
                        }
                    });
                }
                if let Some(index) = save_index {
                    self.save_output(index);
                }
            });

        egui::CentralPanel::default().show(ctx, |ui| {
            ui.heading("工程图预览");
            ui.label("Draftwright 自动视图、尺寸与标注");
            ui.separator();
            if let Some(texture) = &self.drawing_preview {
                let size = fit_size(texture.size_vec2(), ui.available_size());
                ui.add(egui::Image::new((texture.id(), size)));
            } else {
                ui.centered_and_justified(|ui| {
                    ui.label("点击“生成工程图”创建技术图纸");
                });
            }
        });
    }
}

fn fit_size(source: egui::Vec2, available: egui::Vec2) -> egui::Vec2 {
    if source.x <= 0.0 || source.y <= 0.0 || available.x <= 0.0 || available.y <= 0.0 {
        return source;
    }
    let scale = (available.x / source.x).min(available.y / source.y).min(1.0);
    source * scale
}

fn decode_texture(
    ctx: &egui::Context,
    name: &str,
    bytes: &[u8],
) -> Option<egui::TextureHandle> {
    let image = image::load_from_memory(bytes).ok()?.to_rgba8();
    let size = [image.width() as usize, image.height() as usize];
    let color = egui::ColorImage::from_rgba_unmultiplied(size, image.as_raw());
    Some(ctx.load_texture(name, color, egui::TextureOptions::LINEAR))
}

fn load_cadrum_preview(path: &Path) -> Result<Vec<u8>, String> {
    let mut file = std::fs::File::open(path).map_err(|error| error.to_string())?;
    let solids = Solid::read_step(&mut file, Default::default())
        .map_err(|error| error.to_string())?;
    if solids.is_empty() {
        return Err("STEP 文件中没有可显示的实体".into());
    }
    let mesh = Solid::mesh(&solids, Default::default())
        .map_err(|error| error.to_string())?;
    let scene = mesh.scene(SceneOption {
        view: DVec3::new(1.0, 1.0, 1.0),
        hidden_edges: true,
        shading: true,
        ..Default::default()
    });
    let mut png = Vec::new();
    scene.write_png([1200, 900], &mut png)
        .map_err(|error| error.to_string())?;
    Ok(png)
}

fn render_drawing(path: &Path) -> Result<Vec<OutputFile>, String> {
    let spec = draftwright::model::Spec::default();
    let formats = ["png", "pdf", "svg", "dxf"];
    let (_plan, files) = draftwright::api::render(path, None, &spec, &formats)
        .map_err(|error| error.to_string())?;
    Ok(files.into_iter().map(|(name, bytes)| OutputFile {
        name: if name.starts_with('.') { format!("drawing{name}") } else { format!("drawing.{name}") },
        bytes,
    }).collect())
}

fn main() -> eframe::Result<()> {
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("Draftwright Studio")
            .with_inner_size([1440.0, 900.0])
            .with_min_inner_size([1000.0, 650.0]),
        ..Default::default()
    };
    eframe::run_native(
        "Draftwright Studio",
        options,
        Box::new(|_cc| Ok(Box::new(StudioApp::default()))),
    )
}
