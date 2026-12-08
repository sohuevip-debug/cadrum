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
