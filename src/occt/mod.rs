pub mod edge;
pub mod face;
// cxx bridge to the OCCT wrapper: src/ffi.rs sits beside ffi.h / ffi.cpp and is mounted here to stay crate-internal.
#[path = "../ffi.rs"]
mod ffi;
mod io;
pub mod solid;
pub mod shell;
pub mod wire;
pub mod vertex;
pub mod topology;
pub mod shape;
pub mod nurbs;
