#![cfg_attr(target_os = "windows", windows_subsystem = "windows")]

use cadrum::{DVec3, Mesh, Solid};
use eframe::egui;
use std::path::{Path, PathBuf};
use std::process::Command;
use std::sync::mpsc::{self, Receiver};
use std::thread;

#[derive(Clone, Copy, PartialEq, Eq)]
enum RibbonTab {
    File,
    View,
    Drawing,
    Annotate,
    Export,
    Help,
}

#[derive(Clone, Copy)]
struct ViewCamera {
    yaw: f64,
    pitch: f64,
    zoom: f64,
    pan: egui::Vec2,
}

impl Default for ViewCamera {
    fn default() -> Self {
        Self { yaw: 0.65, pitch: 0.35, zoom: 1.0, pan: egui::Vec2::ZERO }
    }
}

struct ModelPreview {
    mesh: Mesh,
    center: DVec3,
    radius: f64,
}

struct OutputFile {
    name: String,
    path: PathBuf,
}

enum JobResult {
    ModelLoaded(PathBuf, Result<ModelPreview, String>),
    DrawingRendered(Result<Vec<OutputFile>, String>),
}

struct StudioApp {
    step_path: Option<PathBuf>,
    draftwright_exe: Option<PathBuf>,
    model_preview: Option<ModelPreview>,
    drawing_preview: Option<egui::TextureHandle>,
    outputs: Vec<OutputFile>,
    status: String,
    busy: bool,
    pending_job: Option<Receiver<JobResult>>,
    active_tab: RibbonTab,
    about_open: bool,
    camera: ViewCamera,
}

impl Default for StudioApp {
    fn default() -> Self {
        Self {
            step_path: None,
            draftwright_exe: None,
            model_preview: None,
            drawing_preview: None,
            outputs: Vec::new(),
            status: "打开 STEP 文件开始".into(),
            busy: false,
            pending_job: None,
            active_tab: RibbonTab::File,
            about_open: false,
            camera: ViewCamera::default(),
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
        self.status = format!("Cadrum 正在读取：{}", path.display());
        let (tx, rx) = mpsc::channel();
        self.pending_job = Some(rx);
        let repaint = ctx.clone();
        thread::spawn(move || {
            let result = load_cadrum_mesh(&path);
            let _ = tx.send(JobResult::ModelLoaded(path, result));
            repaint.request_repaint();
        });
    }

    fn generate_drawing(&mut self, ctx: &egui::Context) {
        let Some(path) = self.step_path.clone() else {
            self.status = "请先打开 STEP 文件".into();
            return;
        };

        self.busy = true;
        self.status = "Draftwright 正在分析特征、规划视图和生成工程图……".into();
        let executable = self.draftwright_exe.clone();
        let (tx, rx) = mpsc::channel();
        self.pending_job = Some(rx);
        let repaint = ctx.clone();
        thread::spawn(move || {
            let result = render_drawing(&path, executable.as_deref());
            let _ = tx.send(JobResult::DrawingRendered(result));
            repaint.request_repaint();
        });
    }

    fn poll_job(&mut self, ctx: &egui::Context) {
        let result = self.pending_job.as_ref().and_then(|rx| rx.try_recv().ok());
        let Some(result) = result else { return };
        self.pending_job = None;
        self.busy = false;

        match result {
            JobResult::ModelLoaded(path, Ok(model)) => {
                self.model_preview = Some(model);
                self.step_path = Some(path.clone());
                self.drawing_preview = None;
                self.outputs.clear();
                self.camera = ViewCamera::default();
                self.status = format!("模型已载入：{}", path.display());
            }
            JobResult::ModelLoaded(_, Err(error)) => {
                self.status = format!("模型载入失败：{error}");
            }
            JobResult::DrawingRendered(Ok(outputs)) => {
                self.drawing_preview = outputs
                    .iter()
                    .find(|file| file.path.extension().is_some_and(|ext| ext == "png"))
                    .and_then(|file| std::fs::read(&file.path).ok())
                    .and_then(|bytes| decode_texture(ctx, "draftwright-drawing-preview", &bytes));
                self.outputs = outputs;
                self.status = format!("工程图生成完成：{} 个输出文件", self.outputs.len());
            }
            JobResult::DrawingRendered(Err(error)) => {
                self.status = format!("工程图生成失败：{error}");
            }
        }
    }

    fn choose_draftwright(&mut self) {
        let mut dialog = rfd::FileDialog::new();
        #[cfg(target_os = "windows")]
        { dialog = dialog.add_filter("Draftwright executable", &["exe"]); }
        if let Some(path) = dialog.pick_file() {
            self.draftwright_exe = Some(path.clone());
            self.status = format!("Draftwright 引擎：{}", path.display());
        }
    }

    fn save_output(&mut self, index: usize) {
        let Some(output) = self.outputs.get(index) else { return };
        let Some(path) = rfd::FileDialog::new()
            .set_file_name(&output.name)
            .save_file()
        else {
            return;
        };
        match std::fs::copy(&output.path, &path) {
            Ok(_) => self.status = format!("已保存：{}", path.display()),
            Err(error) => self.status = format!("保存失败：{error}"),
        }
    }

    fn draw_ribbon(&mut self, ctx: &egui::Context) {
        egui::TopBottomPanel::top("ribbon").show(ctx, |ui| {
            ui.horizontal(|ui| {
                ui.heading("Cadrum Draftwright");
                ui.separator();
                for (tab, label) in [
                    (RibbonTab::File, "文件"),
                    (RibbonTab::View, "视图"),
                    (RibbonTab::Drawing, "工程图"),
                    (RibbonTab::Annotate, "标注"),
                    (RibbonTab::Export, "导出"),
                    (RibbonTab::Help, "帮助"),
                ] {
                    if ui.selectable_label(self.active_tab == tab, label).clicked() {
                        self.active_tab = tab;
                    }
                }
                ui.separator();
                if let Some(path) = &self.step_path {
                    ui.label(path.file_name().and_then(|s| s.to_str()).unwrap_or("STEP"));
                } else {
                    ui.label("未打开文档");
                }
            });
            ui.separator();
            ui.horizontal_wrapped(|ui| match self.active_tab {
                RibbonTab::File => {
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            if ui.add_enabled(!self.busy, egui::Button::new("📂 打开 STEP")).clicked() {
                                self.open_step(ctx);
                            }
                            ui.label("文件");
                        });
                    });
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            if ui.add_enabled(!self.busy, egui::Button::new("⚙ Draftwright 引擎")).clicked() {
                                self.choose_draftwright();
                            }
                            ui.label("引擎设置");
                        });
                    });
                }
                RibbonTab::View => {
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            if ui.button("适合窗口").clicked() {
                                self.camera = ViewCamera::default();
                            }
                            ui.label("模型视图");
                        });
                    });
                    ui.label("左键拖动旋转 · 滚轮缩放 · 中键拖动平移");
                }
                RibbonTab::Drawing => {
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            if ui.add_enabled(!self.busy && self.step_path.is_some(), egui::Button::new("📐 自动生成")).clicked() {
                                self.generate_drawing(ctx);
                            }
                            ui.label("自动工程图");
                        });
                    });
                    ui.label("STEP 特征识别 · 视图规划 · 尺寸与标注");
                }
                RibbonTab::Annotate => {
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            ui.add_enabled(false, egui::Button::new("标题栏"));
                            ui.label("图纸属性");
                        });
                    });
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            ui.add_enabled(false, egui::Button::new("尺寸编辑"));
                            ui.label("标注编辑");
                        });
                    });
                    ui.label("Spec 编辑和标注交互将在下一阶段接入");
                }
                RibbonTab::Export => {
                    if self.outputs.is_empty() {
                        ui.label("生成工程图后，可在此保存 PDF / SVG / DXF / PNG");
                    }
                    let mut save_index = None;
                    for (index, output) in self.outputs.iter().enumerate() {
                        ui.group(|ui| {
                            ui.vertical(|ui| {
                                if ui.button(format!("⬇ {}", output.name)).clicked() {
                                    save_index = Some(index);
                                }
                                ui.label(output.path.extension().and_then(|s| s.to_str()).unwrap_or("输出"));
                            });
                        });
                    }
                    if let Some(index) = save_index {
                        self.save_output(index);
                    }
                }
                RibbonTab::Help => {
                    ui.group(|ui| {
                        ui.vertical(|ui| {
                            if ui.button("关于 / 许可证").clicked() {
                                self.about_open = true;
                            }
                            ui.label("帮助");
                        });
                    });
                }
            });
        });
    }

    fn draw_model_viewport(&mut self, ui: &mut egui::Ui) {
        let available = ui.available_size().max(egui::Vec2::splat(1.0));
        let (rect, response) = ui.allocate_exact_size(available, egui::Sense::drag());
        let painter = ui.painter_at(rect);
        painter.rect_filled(rect, 2.0, egui::Color32::from_rgb(30, 34, 40));

        if response.dragged_by(egui::PointerButton::Primary) {
            let delta = ui.input(|input| input.pointer.delta());
            self.camera.yaw += delta.x as f64 * 0.008;
            self.camera.pitch = (self.camera.pitch + delta.y as f64 * 0.008).clamp(-1.45, 1.45);
        }
        if response.dragged_by(egui::PointerButton::Middle) {
            self.camera.pan += ui.input(|input| input.pointer.delta());
        }
        if response.hovered() {
            let scroll = ui.input(|input| input.smooth_scroll_delta.y);
            if scroll.abs() > 0.0 {
                self.camera.zoom = (self.camera.zoom * (scroll as f64 * 0.002).exp()).clamp(0.08, 30.0);
            }
        }

        if let Some(model) = &self.model_preview {
            paint_model(&painter, rect, model, self.camera);
        } else {
            painter.text(
                rect.center(),
                egui::Align2::CENTER_CENTER,
                "打开 STEP 文件后显示 Cadrum 模型",
                egui::FontId::proportional(15.0),
                egui::Color32::LIGHT_GRAY,
            );
        }
    }
}

impl eframe::App for StudioApp {
    fn update(&mut self, ctx: &egui::Context, _frame: &mut eframe::Frame) {
        self.poll_job(ctx);
        self.draw_ribbon(ctx);

        egui::TopBottomPanel::bottom("status").show(ctx, |ui| {
            ui.horizontal(|ui| {
                ui.label(if self.busy { "处理中…" } else { "就绪" });
                ui.separator();
                ui.label(&self.status);
            });
        });

        egui::SidePanel::left("model_panel")
            .default_width(560.0)
            .resizable(true)
            .show(ctx, |ui| {
                ui.heading("模型视口");
                ui.label("Cadrum / OpenCASCADE");
                ui.separator();
                self.draw_model_viewport(ui);
            });

        egui::SidePanel::right("output_panel")
            .default_width(230.0)
            .resizable(true)
            .show(ctx, |ui| {
                ui.heading("输出文件");
                ui.separator();
                if self.outputs.is_empty() {
                    ui.label("暂无输出");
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
            ui.heading("工程图");
            ui.label("Draftwright 自动视图、尺寸与标注");
            ui.separator();
            if let Some(texture) = &self.drawing_preview {
                let size = fit_size(texture.size_vec2(), ui.available_size());
                ui.add(egui::Image::new((texture.id(), size)));
            } else {
                ui.centered_and_justified(|ui| {
                    ui.label("点击“工程图 → 自动生成”创建技术图纸");
                });
            }
        });

        if self.about_open {
            egui::Window::new("关于 Cadrum Draftwright")
                .open(&mut self.about_open)
                .resizable(false)
                .show(ctx, |ui| {
                    ui.label("Cadrum Draftwright Studio");
                    ui.label("桌面界面：egui / eframe（wgpu 后端）");
                    ui.label("几何读取与模型视口：Cadrum / OpenCASCADE");
                    ui.label("工程图生成：外部 Draftwright CLI");
                    ui.separator();
                    ui.label("Cadrum：MIT License");
                    ui.label("Draftwright CLI：AGPL-3.0；作为独立进程调用。");
                    ui.label("Draftwright 的源代码与许可证应随其分发方式提供。");
                });
        }
    }
}

fn fit_size(source: egui::Vec2, available: egui::Vec2) -> egui::Vec2 {
    if source.x <= 0.0 || source.y <= 0.0 || available.x <= 0.0 || available.y <= 0.0 {
        return source;
    }
    let scale = (available.x / source.x).min(available.y / source.y).min(1.0);
    source * scale
}

fn decode_texture(ctx: &egui::Context, name: &str, bytes: &[u8]) -> Option<egui::TextureHandle> {
    let image = image::load_from_memory(bytes).ok()?.to_rgba8();
    let size = [image.width() as usize, image.height() as usize];
    let color = egui::ColorImage::from_rgba_unmultiplied(size, image.as_raw());
    Some(ctx.load_texture(name, color, egui::TextureOptions::LINEAR))
}

fn load_cadrum_mesh(path: &Path) -> Result<ModelPreview, String> {
    let mut file = std::fs::File::open(path).map_err(|error| error.to_string())?;
    let solids = Solid::read_step(&mut file, Default::default())
        .map_err(|error| error.to_string())?;
    if solids.is_empty() {
        return Err("STEP 文件中没有可显示的实体".into());
    }
    let mesh = Solid::mesh(&solids, Default::default())
        .map_err(|error| error.to_string())?;
    let Some(first) = mesh.vertices.first().copied() else {
        return Err("Cadrum 没有从 STEP 生成三角网格".into());
    };
    let (min, max) = mesh.vertices.iter().fold((first, first), |(min, max), p| {
        (min.min(*p), max.max(*p))
    });
    let center = (min + max) * 0.5;
    let radius = ((max - min).length() * 0.5).max(1.0e-6);
    Ok(ModelPreview { mesh, center, radius })
}

fn paint_model(painter: &egui::Painter, rect: egui::Rect, model: &ModelPreview, camera: ViewCamera) {
    let (sin_yaw, cos_yaw) = camera.yaw.sin_cos();
    let (sin_pitch, cos_pitch) = camera.pitch.sin_cos();
    let scale = (rect.width().min(rect.height()) as f64 / (model.radius * 2.8)) * camera.zoom;
    let light = DVec3::new(-0.35, -0.55, 0.76).normalize();

    let project = |point: DVec3| {
        let p = point - model.center;
        let x = p.x * cos_yaw - p.y * sin_yaw;
        let y0 = p.x * sin_yaw + p.y * cos_yaw;
        let y = y0 * cos_pitch - p.z * sin_pitch;
        let z = y0 * sin_pitch + p.z * cos_pitch;
        let screen = egui::pos2(
            rect.center().x + (x * scale) as f32 + camera.pan.x,
            rect.center().y - (y * scale) as f32 + camera.pan.y,
        );
        (screen, z)
    };

    let mut triangles = Vec::with_capacity(model.mesh.indices.len() / 3);
    for indices in model.mesh.indices.chunks_exact(3) {
        let Some(a) = model.mesh.vertices.get(indices[0]).copied() else { continue };
        let Some(b) = model.mesh.vertices.get(indices[1]).copied() else { continue };
        let Some(c) = model.mesh.vertices.get(indices[2]).copied() else { continue };
        let (pa, za) = project(a);
        let (pb, zb) = project(b);
        let (pc, zc) = project(c);
        let normal = (b - a).cross(c - a).normalize_or_zero();
        let illumination = 0.42 + 0.58 * normal.dot(light).abs();
        let shade = (150.0 * illumination).clamp(55.0, 205.0) as u8;
        triangles.push(((za + zb + zc) / 3.0, [pa, pb, pc], shade));
    }
    triangles.sort_by(|a, b| a.0.total_cmp(&b.0));

    for (_, points, shade) in triangles {
        let fill = egui::Color32::from_rgb(shade, shade.saturating_add(5), shade.saturating_add(12));
        painter.add(egui::Shape::convex_polygon(
            points.to_vec(),
            fill,
            egui::Stroke::new(0.35, egui::Color32::from_rgb(25, 29, 34)),
        ));
    }
}

fn render_drawing(path: &Path, executable: Option<&Path>) -> Result<Vec<OutputFile>, String> {
    let output_dir = std::env::temp_dir()
        .join("draftwright-studio")
        .join(format!(
            "job-{}-{}",
            std::process::id(),
            std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map_err(|error| error.to_string())?
                .as_nanos()
        ));
    std::fs::create_dir_all(&output_dir).map_err(|error| error.to_string())?;
    let prefix = output_dir.join("drawing");
    let mut command = Command::new(executable.unwrap_or_else(|| Path::new("draftwright")));
    let result = command
        .arg("render")
        .arg(path)
        .arg("-o")
        .arg(&prefix)
        .arg("--formats")
        .arg("png,pdf,svg,dxf")
        .output()
        .map_err(|error| format!("无法启动 Draftwright CLI。请安装 draftwright 或在“文件 → Draftwright 引擎”中指定可执行文件：{error}"))?;

    if !result.status.success() {
        let stderr = String::from_utf8_lossy(&result.stderr);
        let stdout = String::from_utf8_lossy(&result.stdout);
        return Err(format!("Draftwright 返回错误：{}{}", stderr, stdout));
    }

    let mut outputs = Vec::new();
    for entry in std::fs::read_dir(&output_dir).map_err(|error| error.to_string())? {
        let entry = entry.map_err(|error| error.to_string())?;
        let path = entry.path();
        if path.is_file() {
            outputs.push(OutputFile {
                name: path.file_name().and_then(|name| name.to_str()).unwrap_or("drawing-output").to_string(),
                path,
            });
        }
    }
    outputs.sort_by(|a, b| a.name.cmp(&b.name));
    if outputs.is_empty() {
        return Err("Draftwright 成功退出，但没有生成输出文件".into());
    }
    Ok(outputs)
}

fn main() -> eframe::Result<()> {
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("Cadrum Draftwright Studio")
            .with_inner_size([1440.0, 900.0])
            .with_min_inner_size([1000.0, 650.0]),
        ..Default::default()
    };
    eframe::run_native(
        "Cadrum Draftwright Studio",
        options,
        Box::new(|_cc| Ok(Box::new(StudioApp::default()))),
    )
}
