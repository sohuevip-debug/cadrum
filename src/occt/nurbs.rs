use super::ffi;
use glam::DVec3;

/// Exact rational or non-rational B-spline curve basis extracted from OCCT.
#[derive(Clone, Debug)]
pub struct NurbsCurveData {
    pub control_points: Vec<DVec3>,
    pub weights: Vec<f64>,
    pub knots: Vec<f64>,
    pub multiplicities: Vec<i32>,
    pub degree: u32,
    pub periodic: bool,
    pub reversed: bool,
    pub first: f64,
    pub last: f64,
}

/// Exact OCCT edge topology flags and parametric range.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct EdgeTopologyData {
    /// Geometric tolerance stored on the edge, in model units.
    pub tolerance: f64,
    /// First parameter of the 3D curve's stored range.
    pub first: f64,
    /// Last parameter of the 3D curve's stored range.
    pub last: f64,
    /// True for a degenerate edge (for example, a sphere pole).
    pub degenerated: bool,
    /// Whether the 3D curve and its p-curve are marked same-parameter.
    pub same_parameter: bool,
    /// Whether the 3D curve and its p-curve are marked same-range.
    pub same_range: bool,
}

impl From<ffi::EdgeTopologyData> for EdgeTopologyData {
    fn from(raw: ffi::EdgeTopologyData) -> Self {
        Self { tolerance: raw.tolerance, first: raw.first, last: raw.last,
            degenerated: raw.degenerated, same_parameter: raw.same_parameter, same_range: raw.same_range }
    }
}

impl From<ffi::NurbsCurveData> for NurbsCurveData {
    fn from(raw: ffi::NurbsCurveData) -> Self {
        let control_points = raw.poles.chunks_exact(3)
            .map(|p| DVec3::new(p[0], p[1], p[2])).collect();
        Self {
            control_points, weights: raw.weights, knots: raw.knots,
            multiplicities: raw.multiplicities, degree: raw.degree,
            periodic: raw.periodic, reversed: raw.reversed,
            first: raw.first, last: raw.last,
        }
    }
}

/// Exact tensor-product B-spline surface basis extracted from an OCCT face.
/// Control points and weights are row-major (U first, then V), matching Face::nurbs_surface.
#[derive(Clone, Debug)]
pub struct NurbsSurfaceData {
    pub control_points: Vec<DVec3>,
    pub weights: Vec<f64>,
    pub nu: u32,
    pub nv: u32,
    pub u_knots: Vec<f64>,
    pub u_multiplicities: Vec<i32>,
    pub v_knots: Vec<f64>,
    pub v_multiplicities: Vec<i32>,
    pub u_degree: u32,
    pub v_degree: u32,
    pub u_periodic: bool,
    pub v_periodic: bool,
    pub reversed: bool,
    pub u_trim: [f64; 2],
    pub v_trim: [f64; 2],
}

/// Sampled UV-space representation of one edge p-curve on a face.
/// This is intentionally a sampled view, not an exact analytic/NURBS basis.
#[derive(Clone, Debug, PartialEq)]
pub struct PCurveData {
    /// OCCT representation rank on the edge (seam curves have separate ranks).
    pub index: u32,
    /// Original edge parameter range for this p-curve.
    pub first: f64,
    pub last: f64,
    pub reversed: bool,
    /// Optional visualization/inspection samples in surface UV coordinates.
    pub points: Vec<glam::DVec2>,
    /// Native analytic conic coefficients [cx,cy,ax,ay,bx,by] for
    /// C + A cos(t) + B sin(t). Empty unless the original curve is a conic.
    pub conic_coefficients: Vec<f64>,
    /// Whether an exact B-spline basis was recovered or exactly converted.
    pub nurbs_found: bool,
    pub rational: bool,
    pub periodic: bool,
    pub degree: u32,
    /// Parameter range of the returned NURBS basis; may differ from edge range
    /// when OCCT exactly converts an analytic bounded curve.
    pub basis_first: f64,
    pub basis_last: f64,
    /// 2D poles stored as (u, v) pairs.
    pub control_points: Vec<glam::DVec2>,
    pub weights: Vec<f64>,
    pub knots: Vec<f64>,
    pub multiplicities: Vec<i32>,
}

impl From<ffi::PCurveData> for PCurveData {
    fn from(raw: ffi::PCurveData) -> Self {
        let points = raw.uv.chunks_exact(2).map(|p| glam::DVec2::new(p[0], p[1])).collect();
        let control_points = raw.poles.chunks_exact(2)
            .map(|p| glam::DVec2::new(p[0], p[1])).collect();
        Self {
            index: raw.index, first: raw.first, last: raw.last, reversed: raw.reversed, points,
            conic_coefficients: raw.conic_coefficients,
            nurbs_found: raw.nurbs_found, rational: raw.rational, periodic: raw.periodic,
            degree: raw.degree, basis_first: raw.basis_first, basis_last: raw.basis_last,
            control_points, weights: raw.weights, knots: raw.knots,
            multiplicities: raw.multiplicities,
        }
    }
}

impl From<ffi::NurbsSurfaceData> for NurbsSurfaceData {
    fn from(raw: ffi::NurbsSurfaceData) -> Self {
        let control_points = raw.poles.chunks_exact(3)
            .map(|p| DVec3::new(p[0], p[1], p[2])).collect();
        Self {
            control_points, weights: raw.weights, nu: raw.nu, nv: raw.nv,
            u_knots: raw.u_knots, u_multiplicities: raw.u_multiplicities,
            v_knots: raw.v_knots, v_multiplicities: raw.v_multiplicities,
            u_degree: raw.u_degree, v_degree: raw.v_degree,
            u_periodic: raw.u_periodic, v_periodic: raw.v_periodic,
            reversed: raw.reversed,
            u_trim: [raw.u_first, raw.u_last],
            v_trim: [raw.v_first, raw.v_last],
        }
    }
}
