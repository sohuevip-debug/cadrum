#include "cadrum/src/ffi.rs.h"

// ==================== OCCT headers (impl only — not exposed via wrapper.h) ====================
//
// Grouped by responsibility. Anything used in wrapper.h is included there;
// here we only pull in what the implementations need.

// --- Standard / exceptions ---
#include <Standard_Failure.hxx>
#include <Precision.hxx>
#include <stdexcept>

// --- Topology types & navigation ---
#include <TopoDS.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Compound.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <HLRBRep_Algo.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <HLRBRep_Data.hxx>
#include <HLRAlgo_Projector.hxx>
#include <cmath>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <TopLoc_Location.hxx>
#include <NCollection_IndexedMap.hxx>
#include <NCollection_List.hxx>
#include <TopTools_ShapeMapHasher.hxx>

// --- Geometry primitives (gp / Geom / 2d) ---
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <GeomConvert.hxx>
#include <gp_Cone.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>
#include <gp_Sphere.hxx>
#include <gp_Torus.hxx>
#include <gp_Trsf.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2dConvert.hxx>
#include <GC_MakeArcOfCircle.hxx>

// --- BRep builders (faces / wires / edges / solid primitives) ---
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepLib.hxx>
#include <BRepLib_ToolTriangulatedShape.hxx>
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <ShapeFix_Edge.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Dir2d.hxx>
#include <ShapeFix_Face.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepExtrema_ExtPF.hxx>
#include <BRepLProp_SLProps.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeHalfSpace.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>

// --- Boolean operations & shape cleanup ---
#include <BOPAlgo_CellsBuilder.hxx>
#include <BRepAlgoAPI_Section.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <BRepTools_History.hxx>

// --- Sweep / pipe / loft ---
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepOffset_MakeOffset.hxx>
#include <BRepOffset_Mode.hxx>
#include <GeomAbs_JoinType.hxx>
#include <GeomAbs_SurfaceType.hxx>

// --- Mesh, classification, mass / surface properties ---
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepTools.hxx>
#include <Poly_Triangulation.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>

// --- Curve adaptation / approximation ---
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_CompCurve.hxx>
#include <GCPnts_TangentialDeflection.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <Extrema_ExtPC.hxx>
#include <Geom_BSplineCurve.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include <TColgp_Array2OfPnt.hxx>
#include <TColStd_Array2OfReal.hxx>
#include <TColStd_Array1OfReal.hxx>
#include <TColStd_Array1OfInteger.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_HArray1.hxx>
#include <Precision.hxx>

// --- I/O (BREP / STEP / progress) ---
#include <BinTools.hxx>
#include <STEPControl_Reader.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <TDocStd_Document.hxx>
#include <TDF_Label.hxx>
#include <TDF_LabelSequence.hxx>
#include <TDataStd_Name.hxx>
#include <TCollection_ExtendedString.hxx>
#include <STEPControl_Writer.hxx>
#include <UnitsMethods.hxx>
#include <Message_ProgressRange.hxx>
#include <Message.hxx>

// --- C++ standard library ---
#include <istream>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <limits>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <array>

namespace cadrum {

// OCCT defaults to a stdout printer that emits "Statistics on Transfer" banners on STEP read/write.
// Clear all printers at load time per the documented recommendation.
// ******        Statistics on Transfer (Write)                 ******
static const int _silence_occt_default_printer = []() {
    Message::DefaultMessenger()->ChangePrinters().Clear();
    return 0;
}();

// ==================== Solid <-> TopoDS_Shape narrowing ====================

// Narrow to the SOLID the bridge promises; a container yields its first solid.
static std::unique_ptr<TopoDS_Solid> to_solid(const TopoDS_Shape& shape) {
    if (!shape.IsNull() && shape.ShapeType() == TopAbs_SOLID) return std::make_unique<TopoDS_Solid>(TopoDS::Solid(shape));
    if (!shape.IsNull()) {
        TopExp_Explorer ex(shape, TopAbs_SOLID);
        if (ex.More()) return std::make_unique<TopoDS_Solid>(TopoDS::Solid(ex.Current()));
    }
    throw std::runtime_error("result contains no solid");
}

// The solid under `shape`, or its one closed shell upgraded to a positively oriented
// solid. Face handles are kept, so face history computed on `shape` stays valid.
static std::unique_ptr<TopoDS_Solid> solid_from_shell(const TopoDS_Shape& shape) {
    if (TopExp_Explorer(shape, TopAbs_SOLID).More()) return to_solid(shape);
    TopExp_Explorer ex(shape, TopAbs_SHELL);
    if (!ex.More()) throw std::runtime_error("result contains no shell");
    TopoDS_Shell shell = TopoDS::Shell(ex.Current());
    ex.Next();
    if (ex.More()) throw std::runtime_error("result contains more than one shell");
    if (!BRep_Tool::IsClosed(shell)) throw std::runtime_error("the shell is not closed");
    shell.Closed(true);
    BRepBuilderAPI_MakeSolid solid_maker(shell);
    if (!solid_maker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeSolid did not complete");
    TopoDS_Solid solid = solid_maker.Solid();
    BRepLib::OrientClosedSolid(solid);
    return std::make_unique<TopoDS_Solid>(solid);
}

// Every SOLID under `shape` as shallow handle copies; anything else is dropped.
static std::unique_ptr<std::vector<TopoDS_Solid>> solids_of(const TopoDS_Shape& shape) {
    auto out = std::make_unique<std::vector<TopoDS_Solid>>();
    // TopExp_Explorer visits descendants, not the root itself.
    if (shape.ShapeType() == TopAbs_SOLID) {
        out->push_back(TopoDS::Solid(shape));
        return out;
    }
    for (TopExp_Explorer ex(shape, TopAbs_SOLID); ex.More(); ex.Next()) {
        out->push_back(TopoDS::Solid(ex.Current()));
    }
    return out;
}

// The compound OCCT's writers and mesher take in place of a list of solids.
static TopoDS_Compound compound_of(const std::vector<TopoDS_Solid>& solids) {
    BRep_Builder builder;
    TopoDS_Compound compound;
    builder.MakeCompound(compound);
    for (const auto& s : solids) builder.Add(compound, s);
    return compound;
}

static TopoDS_Compound shell_compound_of(const std::vector<TopoDS_Shell>& shells) {
    BRep_Builder builder;
    TopoDS_Compound compound;
    builder.MakeCompound(compound);
    for (const auto& shell : shells) builder.Add(compound, shell);
    return compound;
}

// ==================== Shape Constructors ====================

std::unique_ptr<TopoDS_Solid> make_half_space(
    double ox, double oy, double oz,
    double nx, double ny, double nz)
{
    double len = std::sqrt(nx*nx + ny*ny + nz*nz);
    if (len < Precision::Confusion()) return nullptr;
    gp_Pnt origin(ox, oy, oz);
    gp_Dir normal(nx, ny, nz);
    gp_Pln plane(origin, normal);

    BRepBuilderAPI_MakeFace face_maker(plane);
    TopoDS_Face face = face_maker.Face();

    // Reference point is on the SAME side as the normal.
    // BRepPrimAPI_MakeHalfSpace fills the ref_point side,
    // so the solid occupies the half-space where the normal points.
    gp_Pnt ref_point(ox + nx/len, oy + ny/len, oz + nz/len);

    try {
        BRepPrimAPI_MakeHalfSpace maker(face, ref_point);
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

std::unique_ptr<TopoDS_Face> make_nurbs_face(
    rust::Slice<const double> poles, rust::Slice<const double> weights,
    uint32_t nu, uint32_t nv,
    rust::Slice<const double> u_knots, rust::Slice<const int32_t> u_mults,
    rust::Slice<const double> v_knots, rust::Slice<const int32_t> v_mults,
    uint32_t u_degree, uint32_t v_degree, bool u_periodic, bool v_periodic,
    const std::vector<TopoDS_Wire>& wires)
{
    if (nu < 2 || nv < 2 || u_degree < 1 || v_degree < 1 || u_degree >= nu || v_degree >= nv)
        throw std::runtime_error("invalid NURBS surface pole dimensions or degree");
    const size_t count = static_cast<size_t>(nu) * nv;
    if (poles.size() != count * 3 || (!weights.empty() && weights.size() != count))
        throw std::runtime_error("NURBS surface poles/weights must match nu*nv");
    auto validate = [](rust::Slice<const double> k, rust::Slice<const int32_t> m, uint32_t n, uint32_t degree, bool periodic, const char* axis) {
        if (k.size() < 2 || k.size() != m.size()) throw std::runtime_error(std::string("invalid NURBS ") + axis + " knot arrays");
        double previous = -std::numeric_limits<double>::infinity(); int sum = 0;
        for (size_t i = 0; i < k.size(); ++i) {
            if (!std::isfinite(k[i]) || k[i] <= previous || m[i] < 1 || m[i] > static_cast<int32_t>(degree + 1))
                throw std::runtime_error(std::string("invalid NURBS ") + axis + " knot basis");
            previous = k[i]; sum += m[i];
        }
        if (sum != static_cast<int>(n + degree + (periodic ? 0 : 1)))
            throw std::runtime_error(std::string("NURBS ") + axis + " multiplicity sum mismatch");
    };
    validate(u_knots, u_mults, nu, u_degree, u_periodic, "U");
    validate(v_knots, v_mults, nv, v_degree, v_periodic, "V");
    TColgp_Array2OfPnt pa(1, static_cast<int>(nu), 1, static_cast<int>(nv));
    TColStd_Array2OfReal wa(1, static_cast<int>(nu), 1, static_cast<int>(nv));
    for (uint32_t u = 0; u < nu; ++u) for (uint32_t v = 0; v < nv; ++v) {
        const size_t i = static_cast<size_t>(u) * nv + v;
        gp_Pnt p(poles[i*3], poles[i*3+1], poles[i*3+2]);
        if (!std::isfinite(p.X()) || !std::isfinite(p.Y()) || !std::isfinite(p.Z())) throw std::runtime_error("NURBS surface poles must be finite");
        const double w = weights.empty() ? 1.0 : weights[i];
        if (!std::isfinite(w) || w <= 0.0) throw std::runtime_error("NURBS surface weights must be positive and finite");
        pa.SetValue(static_cast<int>(u+1), static_cast<int>(v+1), p);
        wa.SetValue(static_cast<int>(u+1), static_cast<int>(v+1), w);
    }
    TColStd_Array1OfReal uk(1, static_cast<int>(u_knots.size())), vk(1, static_cast<int>(v_knots.size()));
    TColStd_Array1OfInteger um(1, static_cast<int>(u_mults.size())), vm(1, static_cast<int>(v_mults.size()));
    for (size_t i=0;i<u_knots.size();++i) { uk.SetValue(static_cast<int>(i+1),u_knots[i]); um.SetValue(static_cast<int>(i+1),u_mults[i]); }
    for (size_t i=0;i<v_knots.size();++i) { vk.SetValue(static_cast<int>(i+1),v_knots[i]); vm.SetValue(static_cast<int>(i+1),v_mults[i]); }
    Handle(Geom_BSplineSurface) surface = new Geom_BSplineSurface(pa, wa, uk, vk, um, vm,
        static_cast<int>(u_degree), static_cast<int>(v_degree), u_periodic, v_periodic);
    TopoDS_Face bare; BRep_Builder builder; builder.MakeFace(bare, surface, Precision::Confusion());
    for (const TopoDS_Wire& wire : wires) {
        if (!BRep_Tool::IsClosed(wire)) throw std::runtime_error("NURBS boundary wire is open");
        builder.Add(bare, wire);
    }
    ShapeFix_Edge edge_fixer;
    for (TopExp_Explorer ex(bare, TopAbs_EDGE); ex.More(); ex.Next())
        edge_fixer.FixAddPCurve(TopoDS::Edge(ex.Current()), bare, false);
    ShapeFix_Face fixer(bare); fixer.FixMissingSeam(); fixer.FixOrientationMode() = 0; fixer.Perform();
    TopoDS_Shape fixed = fixer.Result();
    if (fixed.IsNull() || fixed.ShapeType() != TopAbs_FACE) throw std::runtime_error("NURBS boundary loops do not bound a single face");
    TopoDS_Face face = TopoDS::Face(fixed); GProp_GProps props; BRepGProp::SurfaceProperties(face, props);
    if (!(props.Mass() > Precision::Confusion()) || !BRepCheck_Analyzer(face).IsValid())
        throw std::runtime_error("NURBS face is degenerate or invalid");
    if (BRep_Tool::MaxTolerance(face, TopAbs_EDGE) > 1.0e-4) throw std::runtime_error("NURBS face boundary exceeds surface tolerance");
    return std::make_unique<TopoDS_Face>(face);
}

static Handle(Geom_Surface) surface_of(uint32_t kind, double ox, double oy, double oz, double zx, double zy, double zz, double xx, double xy, double xz, double p1, double p2);

std::unique_ptr<TopoDS_Face> make_face(
    uint32_t kind,
    double ox, double oy, double oz,
    double zx, double zy, double zz,
    double xx, double xy, double xz,
    double p1, double p2,
    const std::vector<TopoDS_Wire>& wires)
{
    Handle(Geom_Surface) surface = surface_of(kind, ox, oy, oz, zx, zy, zz, xx, xy, xz, p1, p2);
    if (!wires.empty() && !BRep_Tool::IsClosed(wires.back())) throw std::runtime_error("trailing edges do not close a loop");
    if (wires.empty()) {
        // Only a sphere or torus closes on itself without a boundary.
        if (kind != 4 && kind != 5) throw std::runtime_error("empty profile on an unbounded surface");
        return std::make_unique<TopoDS_Face>(BRepBuilderAPI_MakeFace(surface, Precision::Confusion()).Face());
    }
    BRep_Builder builder;
    TopoDS_Face bare;
    builder.MakeFace(bare, surface, Precision::Confusion());
    for (const TopoDS_Wire& w : wires) builder.Add(bare, w);
    ShapeFix_Edge edge_fixer;
    for (TopExp_Explorer x(bare, TopAbs_EDGE); x.More(); x.Next()) edge_fixer.FixAddPCurve(TopoDS::Edge(x.Current()), bare, false);
    if (kind == 3) {
        // A single ring round a cone closes at the apex, which ShapeFix does not
        // add as it does a sphere's pole: give it a degenerate edge there.
        int rings = 0;
        for (const TopoDS_Wire& w : wires) {
            double du = 0;
            for (TopExp_Explorer x(w, TopAbs_EDGE); x.More(); x.Next()) {
                double f, l;
                Handle(Geom2d_Curve) c = BRep_Tool::CurveOnSurface(TopoDS::Edge(x.Current()), bare, f, l);
                du += c->Value(l).X() - c->Value(f).X();
            }
            if (std::abs(std::abs(du) - 2 * M_PI) < 0.1) ++rings;
        }
        if (rings == 1) {
            Handle(Geom_ConicalSurface) cone = Handle(Geom_ConicalSurface)::DownCast(surface);
            TopoDS_Edge apex;
            builder.MakeEdge(apex);
            builder.Degenerated(apex, true);
            builder.UpdateEdge(apex, new Geom2d_Line(gp_Pnt2d(0, -cone->RefRadius() / std::sin(cone->SemiAngle())), gp_Dir2d(1, 0)), bare, Precision::Confusion());
            builder.Range(apex, bare, 0, 2 * M_PI);
            TopoDS_Vertex v;
            builder.MakeVertex(v, cone->Apex(), Precision::Confusion());
            builder.Add(apex, v.Oriented(TopAbs_FORWARD));
            builder.Add(apex, v.Oriented(TopAbs_REVERSED));
            TopoDS_Wire w;
            builder.MakeWire(w);
            builder.Add(w, apex);
            builder.Add(bare, w);
        }
    }
    // A loop round a periodic direction needs a seam, and Perform alters the
    // wires so that FixMissingSeam no longer recognises them; seam first.
    ShapeFix_Face fixer(bare);
    fixer.FixMissingSeam();
    // As in STEP, the face lies left of each loop seen from the surface normal.
    fixer.FixOrientationMode() = 0;
    fixer.Perform();
    TopoDS_Shape fixed = fixer.Result();
    if (fixed.IsNull() || fixed.ShapeType() != TopAbs_FACE) throw std::runtime_error("loops bound no single region");
    const TopoDS_Face& face = TopoDS::Face(fixed);
    GProp_GProps props;
    BRepGProp::SurfaceProperties(face, props);
    if (!(props.Mass() > 0) || !BRepCheck_Analyzer(face).IsValid()) throw std::runtime_error("loops bound no finite region: wind each loop counterclockwise about the surface normal round the face, so holes run clockwise");
    // The fix widens an edge's tolerance to cover its distance from the surface.
    if (BRep_Tool::MaxTolerance(face, TopAbs_EDGE) > 1.0e-4) throw std::runtime_error("profile does not lie on the surface");
    return std::make_unique<TopoDS_Face>(face);
}

// Same placement and kind codes as face_surface, so a face round-trips through it.
static Handle(Geom_Surface) surface_of(
    uint32_t kind,
    double ox, double oy, double oz,
    double zx, double zy, double zz,
    double xx, double xy, double xz,
    double p1, double p2)
{
    // OCCT only rejects negative radii; a zero one gives a face with no area.
    const bool has_radius = kind != 1 && kind != 3;
    if (has_radius && !(p1 > Precision::Confusion())) throw std::runtime_error("radius must be positive");
    if (kind == 5 && !(p2 > Precision::Confusion())) throw std::runtime_error("minor radius must be positive");
    const gp_Ax3 pos(gp_Pnt(ox, oy, oz), gp_Dir(zx, zy, zz), gp_Dir(xx, xy, xz));
    switch (kind) {
        case 1: return new Geom_Plane(pos);
        case 2: return new Geom_CylindricalSurface(pos, p1);
        case 3: return new Geom_ConicalSurface(pos, p2, p1);
        case 4: return new Geom_SphericalSurface(pos, p1);
        case 5: return new Geom_ToroidalSurface(pos, p1, p2);
        default: throw std::runtime_error("unknown surface kind");
    }
}

std::unique_ptr<TopoDS_Solid> make_box(
    double x1, double y1, double z1,
    double x2, double y2, double z2)
{
    double minx = std::min(x1, x2);
    double miny = std::min(y1, y2);
    double minz = std::min(z1, z2);
    double maxx = std::max(x1, x2);
    double maxy = std::max(y1, y2);
    double maxz = std::max(z1, z2);

    gp_Pnt p_min(minx, miny, minz);
    double dx = maxx - minx;
    double dy = maxy - miny;
    double dz = maxz - minz;

    // Degenerate or extreme inputs make BRepPrimAPI_MakeBox raise
    // Standard_Failure. Null propagates to Rust; shape_is_valid(null) is
    // false, so callers treat the solid as invalid instead of aborting.
    try {
        BRepPrimAPI_MakeBox maker(p_min, dx, dy, dz);
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

std::unique_ptr<TopoDS_Solid> make_cylinder(
    double px, double py, double pz,
    double dx, double dy, double dz,
    double radius, double height)
{
    gp_Pnt center(px, py, pz);
    gp_Dir direction(dx, dy, dz);
    gp_Ax2 axis(center, direction);

    try {
        BRepPrimAPI_MakeCylinder maker(axis, radius, height);
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

std::unique_ptr<TopoDS_Solid> make_sphere(
    double cx, double cy, double cz,
    double radius)
{
    gp_Pnt center(cx, cy, cz);
    try {
        BRepPrimAPI_MakeSphere maker(center, radius);
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

std::unique_ptr<TopoDS_Solid> make_cone(
    double px, double py, double pz,
    double dx, double dy, double dz,
    double r1, double r2, double height)
{
    gp_Pnt center(px, py, pz);
    gp_Dir direction(dx, dy, dz);
    gp_Ax2 axis(center, direction);
    // A cone with equal end radii is exactly a cylinder. BRepPrimAPI_MakeCone
    // constructs a gp_Cone whose semi-angle is atan2(height, r1 - r2), so
    // r1 == r2 raises Standard_ConstructionError (division by a zero span)
    // even though the shape itself is perfectly valid. Route it to the
    // cylinder primitive instead of letting the exception escape the FFI
    // boundary (a foreign exception aborts the Rust host).
    if (std::abs(r1 - r2) <= Precision::Confusion()) {
        return make_cylinder(px, py, pz, dx, dy, dz, r1, height);
    }
    try {
        BRepPrimAPI_MakeCone maker(axis, r1, r2, height);
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

std::unique_ptr<TopoDS_Solid> make_torus(
    double px, double py, double pz,
    double dx, double dy, double dz,
    double r1, double r2)
{
    gp_Pnt center(px, py, pz);
    gp_Dir direction(dx, dy, dz);
    gp_Ax2 axis(center, direction);
    try {
        BRepPrimAPI_MakeTorus maker(axis, r1, r2);
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

std::unique_ptr<TopoDS_Solid> deep_copy(const TopoDS_Solid& shape) {
    try {
        BRepBuilderAPI_Copy copier(shape, true, false);
        return to_solid(copier.Shape());
    } catch (const Standard_Failure&) {
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

// ==================== STEP read post-processing ====================

// Recover Solids from a STEP-read Compound that has disjoint shells / loose
// faces (multi-color export from SolveSpace etc.). Returns the original
// compound if no orphan faces are found (= valid STEP, zero overhead).
//
// If `colorMap` is non-null, remaps its keys for faces whose TShape* changed
// during sewing (only applicable when called from the color path).
//
// See #129 for the reproducer and root-cause analysis.
//
// Design notes:
//   - has_orphans を残す理由: SewedShape().IsNull() でも判定可能だが、
//     (a) 空入力 Perform() を回避、(b) 「sewing 不要」と「sewing 失敗」を区別、
//     の 2 点で明示フラグ優位。
//   - Solid 配下の face を sewer に入れない理由: 既存 valid Solid の face は
//     TShape* preserve したい (colormap キー保持 + 既存挙動互換)。
//   - TopoDS_Iterator (immediate children) ではなく TopExp_Explorer (再帰) を
//     使う理由: STEP のツリー構造で valid Solid が深い所に埋まり、その兄弟に
//     orphan face がある混在ケース (例: Compound { sub { Solid + face×6 } })
//     を救うため。
//   - tolerance = Precision::Confusion(): 重複 EDGE_CURVE は座標完全一致なので
//     最厳設定で十分。緩めると意図しない縫合リスクが増す。
static TopoDS_Shape try_sew_orphan_faces(
    const TopoDS_Shape& compound,
    std::unordered_map<uint64_t, std::array<float, 3>>* colorMap)
{
    // 1. 既存 Solid と配下 face TShape* 集合を回収
    std::unordered_set<const TopoDS_TShape*> in_solid;
    std::vector<TopoDS_Shape> existing_solids;
    for (TopExp_Explorer sx(compound, TopAbs_SOLID); sx.More(); sx.Next()) {
        existing_solids.push_back(sx.Current());
        for (TopExp_Explorer fx(sx.Current(), TopAbs_FACE); fx.More(); fx.Next()) {
            in_solid.insert(fx.Current().TShape().get());
        }
    }

    // 2. 孤立 face を Sewing に投入
    BRepBuilderAPI_Sewing sewer(Precision::Confusion());
    bool has_orphans = false;
    std::vector<TopoDS_Shape> orphan_faces;  // color remap 用に保持
    for (TopExp_Explorer fx(compound, TopAbs_FACE); fx.More(); fx.Next()) {
        if (in_solid.count(fx.Current().TShape().get()) == 0) {
            sewer.Add(fx.Current());
            orphan_faces.push_back(fx.Current());
            has_orphans = true;
        }
    }

    // 3. 正常 STEP は素通し (= zero-overhead)
    if (!has_orphans) return compound;

    // 4. 縫合 → Shell ごとに MakeSolid → 新 compound 構築
    sewer.Perform();
    TopoDS_Shape sewn = sewer.SewedShape();

    BRep_Builder bb;
    TopoDS_Compound new_compound;
    bb.MakeCompound(new_compound);
    for (const auto& s : existing_solids) bb.Add(new_compound, s);
    for (TopExp_Explorer sx(sewn, TopAbs_SHELL); sx.More(); sx.Next()) {
        BRepBuilderAPI_MakeSolid mk(TopoDS::Shell(sx.Current()));
        if (mk.IsDone()) bb.Add(new_compound, mk.Solid());
    }

    // 5. colormap キー remap (color path のみ)
    if (colorMap) {
        for (const auto& old_face : orphan_faces) {
            uint64_t old_id = reinterpret_cast<uint64_t>(old_face.TShape().get());
            auto it = colorMap->find(old_id);
            if (it == colorMap->end()) continue;
            if (sewer.IsModified(old_face)) {
                uint64_t new_id = reinterpret_cast<uint64_t>(
                    sewer.Modified(old_face).TShape().get());
                (*colorMap)[new_id] = it->second;
            }
        }
    }

    return new_compound;
}

// ==================== Builders (solid → solid with history) ====================
//
// Boolean/copy-based builders compose relay maps through relay_from_builder,
// relay_from_pair and relay_into_history. Shell/Fillet/Chamfer use the direct
// append_builder_subshape_history path below so face, edge and vertex ancestry
// (including many-to-one result ancestry) is preserved without map collisions.

// Emit exact [result TShape, source TShape] lineage for every unique descendant.
// A result shape may have multiple source ancestors, so use a vector rather than
// a result→source map; downstream consumers can reject many-to-one ambiguity.
template <typename Builder>
static void append_builder_subshape_history(
    Builder& builder,
    const TopoDS_Shape& src,
    const TopoDS_Shape& dest,
    TopAbs_ShapeEnum result_kind,
    rust::Vec<uint64_t>& out)
{
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> dest_shapes;
    TopExp::MapShapes(dest, result_kind, dest_shapes);
    const TopAbs_ShapeEnum source_kinds[] = { TopAbs_FACE, TopAbs_EDGE, TopAbs_VERTEX };
    for (TopAbs_ShapeEnum source_kind : source_kinds) {
        NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> source_shapes;
        TopExp::MapShapes(src, source_kind, source_shapes);
        for (int source_index = 1; source_index <= source_shapes.Extent(); ++source_index) {
            const TopoDS_Shape& source_shape = source_shapes(source_index);
            const uint64_t source_id = reinterpret_cast<uint64_t>(source_shape.TShape().get());
            std::unordered_set<uint64_t> emitted;
            if (source_kind == result_kind && dest_shapes.Contains(source_shape) && emitted.insert(source_id).second) {
                out.push_back(source_id);
                out.push_back(source_id);
            }
            auto append_images = [&](const NCollection_List<TopoDS_Shape>& images) {
                for (NCollection_List<TopoDS_Shape>::Iterator it(images); it.More(); it.Next()) {
                    if (it.Value().ShapeType() != result_kind || !dest_shapes.Contains(it.Value())) continue;
                    const uint64_t result_id = reinterpret_cast<uint64_t>(it.Value().TShape().get());
                    if (emitted.insert(result_id).second) {
                        out.push_back(result_id);
                        out.push_back(source_id);
                    }
                }
            };
            append_images(builder.Modified(source_shape));
            append_images(builder.Generated(source_shape));
        }
    }
}

static void append_identity_subshape_history(
    const TopoDS_Shape& source,
    const TopoDS_Shape& result,
    TopAbs_ShapeEnum kind,
    rust::Vec<uint64_t>& out)
{
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> source_shapes, result_shapes;
    TopExp::MapShapes(source, kind, source_shapes);
    TopExp::MapShapes(result, kind, result_shapes);
    for (int source_index = 1; source_index <= source_shapes.Extent(); ++source_index) {
        const TopoDS_Shape& shape = source_shapes(source_index);
        if (!result_shapes.Contains(shape)) continue;
        const uint64_t id = reinterpret_cast<uint64_t>(shape.TShape().get());
        out.push_back(id);
        out.push_back(id);
    }
}

// Transfer all OCCT BRepTools_History descendants for one subshape kind.
// Unchanged TShapes are emitted as identity pairs; removed shapes have no target.
static void append_brep_history_subshape_history(
    const Handle(BRepTools_History)& history,
    const TopoDS_Shape& source,
    const TopoDS_Shape& result,
    TopAbs_ShapeEnum kind,
    rust::Vec<uint64_t>& out)
{
    if (history.IsNull()) {
        append_identity_subshape_history(source, result, kind, out);
        return;
    }
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> source_shapes, result_shapes;
    TopExp::MapShapes(source, kind, source_shapes);
    TopExp::MapShapes(result, kind, result_shapes);
    for (int i = 1; i <= source_shapes.Extent(); ++i) {
        const TopoDS_Shape& source_shape = source_shapes(i);
        const uint64_t source_id = reinterpret_cast<uint64_t>(source_shape.TShape().get());
        std::unordered_set<uint64_t> emitted;
        if (result_shapes.Contains(source_shape) && emitted.insert(source_id).second) {
            out.push_back(source_id);
            out.push_back(source_id);
        }
        auto append_images = [&](const NCollection_List<TopoDS_Shape>& images) {
            for (NCollection_List<TopoDS_Shape>::Iterator it(images); it.More(); it.Next()) {
                if (!result_shapes.Contains(it.Value())) continue;
                const uint64_t result_id = reinterpret_cast<uint64_t>(it.Value().TShape().get());
                if (emitted.insert(result_id).second) {
                    out.push_back(result_id);
                    out.push_back(source_id);
                }
            }
        };
        append_images(history->Modified(source_shape));
        append_images(history->Generated(source_shape));
    }
}

// BRepBuilderAPI_Copy preserves subshape traversal order. Emit exact post→pre
// TShape pairs for a copy, independently for each topology kind.
static void append_copy_subshape_history(
    const TopoDS_Shape& source,
    const TopoDS_Shape& result,
    TopAbs_ShapeEnum kind,
    rust::Vec<uint64_t>& out)
{
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> source_shapes, result_shapes;
    TopExp::MapShapes(source, kind, source_shapes);
    TopExp::MapShapes(result, kind, result_shapes);
    if (source_shapes.Extent() != result_shapes.Extent()) {
        throw std::runtime_error("OCCT copy changed subshape count; refusing positional history mapping");
    }
    for (int i = 1; i <= source_shapes.Extent(); ++i) {
        const uint64_t source_id = reinterpret_cast<uint64_t>(source_shapes(i).TShape().get());
        const uint64_t result_id = reinterpret_cast<uint64_t>(result_shapes(i).TShape().get());
        out.push_back(result_id);
        out.push_back(source_id);
    }
}

// Compose builder ancestry with the subsequent deep-copy operation. Keep every
// source ancestor for a result TShape; the RAi resolver rejects many-to-one
// ancestry rather than silently selecting the first source.
static void append_copy_composed_subshape_history(
    const TopoDS_Shape& pre_copy,
    const TopoDS_Shape& post_copy,
    TopAbs_ShapeEnum kind,
    const rust::Vec<uint64_t>& builder_history,
    rust::Vec<uint64_t>& out)
{
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> pre_shapes, post_shapes;
    TopExp::MapShapes(pre_copy, kind, pre_shapes);
    TopExp::MapShapes(post_copy, kind, post_shapes);
    if (pre_shapes.Extent() != post_shapes.Extent()) {
        throw std::runtime_error("OCCT result copy changed subshape count; refusing positional history composition");
    }
    std::unordered_multimap<uint64_t, uint64_t> ancestors_by_intermediate;
    ancestors_by_intermediate.reserve(builder_history.size() / 2);
    for (size_t pair = 0; pair + 1 < builder_history.size(); pair += 2) {
        ancestors_by_intermediate.emplace(builder_history[pair], builder_history[pair + 1]);
    }
    for (int i = 1; i <= pre_shapes.Extent(); ++i) {
        const uint64_t pre_id = reinterpret_cast<uint64_t>(pre_shapes(i).TShape().get());
        const uint64_t post_id = reinterpret_cast<uint64_t>(post_shapes(i).TShape().get());
        const auto range = ancestors_by_intermediate.equal_range(pre_id);
        for (auto ancestor = range.first; ancestor != range.second; ++ancestor) {
            out.push_back(post_id);
            out.push_back(ancestor->second);
        }
    }
}

// Evaluate any boolean expression in DNF on N solids via BOPAlgo_CellsBuilder.
// 1 回の Perform() で全交差を計算し、clause ごとに AddToResult を呼ぶ。
std::unique_ptr<std::vector<TopoDS_Solid>> builder_cells(
    const std::vector<TopoDS_Solid>& solids,
    rust::Slice<const int64_t> clauses,
    rust::Vec<uint64_t>& out_history)
{
    if (solids.empty() || clauses.size() == 0) throw std::runtime_error("no solids or clauses");

    // BOPAlgo_CellsBuilder は引数 N≥2 を想定するため、単一 solid の場合は
    // deep copy のみで返す (DNF clause が `[+1, 0]` の単純ケース)。
    if (solids.size() == 1 && clauses.size() == 2 && clauses[0] == 1 && clauses[1] == 0) {
        BRepBuilderAPI_Copy copier(solids[0], true, false);
        // No builder: preserve all subshape identities across the deep copy.
        append_copy_subshape_history(solids[0], copier.Shape(), TopAbs_FACE, out_history);
        append_copy_subshape_history(solids[0], copier.Shape(), TopAbs_EDGE, out_history);
        append_copy_subshape_history(solids[0], copier.Shape(), TopAbs_VERTEX, out_history);
        return solids_of(copier.Shape());
    }

    BOPAlgo_CellsBuilder cb;
    NCollection_List<TopoDS_Shape> args;
    for (const auto& s : solids) args.Append(s);
    cb.SetArguments(args);
    cb.Perform();
    if (cb.HasErrors()) throw std::runtime_error("BOPAlgo_CellsBuilder reported errors");

    const int material = 1;
    NCollection_List<TopoDS_Shape> take, avoid;
    for (size_t i = 0; i < clauses.size(); ++i) {
        int64_t lit = clauses[i];
        if (lit == 0) {
            if (!take.IsEmpty()) {
                cb.AddToResult(take, avoid, material);
            }
            take.Clear();
            avoid.Clear();
            continue;
        }
        int64_t idx = (lit > 0 ? lit : -lit) - 1;
        if (idx < 0 || idx >= static_cast<int64_t>(solids.size())) throw std::runtime_error("clause literal out of range");
        if (lit > 0) take.Append(solids[static_cast<size_t>(idx)]);
        else         avoid.Append(solids[static_cast<size_t>(idx)]);
    }
    cb.RemoveInternalBoundaries();

    const TopoDS_Compound source_compound = compound_of(solids);
    rust::Vec<uint64_t> builder_history;
    // Capture ancestry for every subshape kind before the deep copy.
    append_builder_subshape_history(cb, source_compound, cb.Shape(), TopAbs_FACE, builder_history);
    append_builder_subshape_history(cb, source_compound, cb.Shape(), TopAbs_EDGE, builder_history);
    append_builder_subshape_history(cb, source_compound, cb.Shape(), TopAbs_VERTEX, builder_history);

    BRepBuilderAPI_Copy copier(cb.Shape(), true, false);
    append_copy_composed_subshape_history(cb.Shape(), copier.Shape(), TopAbs_FACE, builder_history, out_history);
    append_copy_composed_subshape_history(cb.Shape(), copier.Shape(), TopAbs_EDGE, builder_history, out_history);
    append_copy_composed_subshape_history(cb.Shape(), copier.Shape(), TopAbs_VERTEX, builder_history, out_history);
    return solids_of(copier.Shape());
}

// Unify shared faces / collinear edges. `out_history` is populated with
// flat [new_id, old_id, ...] pairs covering every surviving face, edge and
// vertex (unchanged or merged/generated descendants); same layout as the
// builder Boolean and modifier history streams.
std::unique_ptr<TopoDS_Solid> builder_clean(
    const TopoDS_Solid& shape,
    rust::Vec<uint64_t>& out_history)
{
    ShapeUpgrade_UnifySameDomain unifier(shape, true, true, true);
    unifier.AllowInternalEdges(false);
    unifier.Build();

    auto result = to_solid(unifier.Shape());

    Handle(BRepTools_History) history = unifier.History();
    append_brep_history_subshape_history(history, shape, unifier.Shape(), TopAbs_FACE, out_history);
    append_brep_history_subshape_history(history, shape, unifier.Shape(), TopAbs_EDGE, out_history);
    append_brep_history_subshape_history(history, shape, unifier.Shape(), TopAbs_VERTEX, out_history);
    return result;
}

// ==================== Transforms (solid → solid, no history) ====================

std::unique_ptr<TopoDS_Solid> transform_translate(
    const TopoDS_Solid& shape,
    double tx, double ty, double tz)
{
    if (shape.IsNull()) return nullptr;
    gp_Trsf trsf;
    trsf.SetTranslation(gp_Vec(tx, ty, tz));
    return to_solid(shape.Moved(TopLoc_Location(trsf)));
}

std::unique_ptr<TopoDS_Solid> transform_rotate(
    const TopoDS_Solid& shape,
    double ox, double oy, double oz,
    double dx, double dy, double dz,
    double angle)
{
    gp_Trsf trsf;
    trsf.SetRotation(gp_Ax1(gp_Pnt(ox, oy, oz), gp_Dir(dx, dy, dz)), angle);
    return to_solid(shape.Moved(TopLoc_Location(trsf)));
}

std::unique_ptr<TopoDS_Solid> transform_scale(
    const TopoDS_Solid& shape,
    double cx, double cy, double cz,
    double factor)
{
    gp_Trsf trsf;
    trsf.SetScale(gp_Pnt(cx, cy, cz), factor);
    BRepBuilderAPI_Transform transform(shape, trsf, true);
    return to_solid(transform.Shape());
}

std::unique_ptr<TopoDS_Solid> transform_mirror(
    const TopoDS_Solid& shape,
    double ox, double oy, double oz,
    double nx, double ny, double nz)
{
    gp_Trsf trsf;
    trsf.SetMirror(gp_Ax2(gp_Pnt(ox, oy, oz), gp_Dir(nx, ny, nz)));
    BRepBuilderAPI_Transform transform(shape, trsf, true);
    return to_solid(transform.Shape());
}

// ==================== Shape Queries ====================

bool shape_is_valid(const TopoDS_Solid& shape) {
    // A null solid reaches here when a guarded constructor failed; treat it
    // as invalid instead of letting OCCT raise on the empty shape.
    if (shape.IsNull()) return false;
    try {
        return BRepCheck_Analyzer(shape, true).IsValid();
    } catch (const Standard_Failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

double shape_volume(const TopoDS_Solid& shape) {
    if (shape.IsNull()) return 0.0;
    GProp_GProps props;
    BRepGProp::VolumeProperties(shape, props);
    return props.Mass();
}

void shape_center_of_mass(const TopoDS_Solid& shape,
    double& x, double& y, double& z)
{
    if (shape.IsNull()) { x = y = z = 0.0; return; }
    GProp_GProps props;
    BRepGProp::VolumeProperties(shape, props);
    gp_Pnt com = props.CentreOfMass();
    x = com.X(); y = com.Y(); z = com.Z();
}

void shape_inertia_tensor(const TopoDS_Solid& shape,
    double& m00, double& m01, double& m02,
    double& m10, double& m11, double& m12,
    double& m20, double& m21, double& m22)
{
    // OCCT's MatrixOfInertia() is expressed about the center of mass, but the
    // Rust-side API returns the tensor about the world origin so collections
    // can aggregate by plain matrix sum (parallel-axis theorem is already
    // folded in). Shift here with I_world = I_com + m·(|d|² I - d⊗d),
    // where d = COM vector from world origin, m = volume (uniform density).
    if (shape.IsNull()) {
        m00 = m01 = m02 = m10 = m11 = m12 = m20 = m21 = m22 = 0.0;
        return;
    }
    GProp_GProps props;
    BRepGProp::VolumeProperties(shape, props);
    gp_Mat ic = props.MatrixOfInertia();
    gp_Pnt com = props.CentreOfMass();
    double mass = props.Mass();
    double dx = com.X(), dy = com.Y(), dz = com.Z();
    double d2 = dx*dx + dy*dy + dz*dz;
    m00 = ic.Value(1,1) + mass * (d2 - dx*dx);
    m11 = ic.Value(2,2) + mass * (d2 - dy*dy);
    m22 = ic.Value(3,3) + mass * (d2 - dz*dz);
    m01 = ic.Value(1,2) - mass * dx * dy;
    m02 = ic.Value(1,3) - mass * dx * dz;
    m12 = ic.Value(2,3) - mass * dy * dz;
    m10 = m01; m20 = m02; m21 = m12;
}

bool shape_contains_point(const TopoDS_Solid& shape, double x, double y, double z) {
    if (shape.IsNull()) return false;
    BRepClass3d_SolidClassifier classifier(shape, gp_Pnt(x, y, z), 1e-6);
    return classifier.State() == TopAbs_IN;
}

void shape_bounding_box(const TopoDS_Solid& shape,
    double& xmin, double& ymin, double& zmin,
    double& xmax, double& ymax, double& zmax)
{
    if (shape.IsNull()) {
        xmin = ymin = zmin = xmax = ymax = zmax = 0.0;
        return;
    }
    Bnd_Box box;
    BRepBndLib::Add(shape, box);
    box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
}

// ==================== Meshing ====================

MeshData mesh_shape(const std::vector<TopoDS_Solid>& solids, double linear, double angular, bool relative, bool parallel) {
    MeshData result;
    result.success = false;
    // BRepMesh_IncrementalMesh raises Standard_Failure on pathological
    // shapes; report failure through the MeshData flag instead of letting
    // the exception cross the FFI boundary (which aborts the Rust host).
    try {
        TopoDS_Compound shape = compound_of(solids);

    // BRepMesh_IncrementalMesh(shape, linDeflection, isRelative, angDeflection, isInParallel)
    BRepMesh_IncrementalMesh mesher(shape, linear, relative, angular, parallel);
    if (!mesher.IsDone()) {
        return result;
    }

    uint32_t global_vertex_offset = 0;

    for (TopExp_Explorer explorer(shape, TopAbs_FACE); explorer.More(); explorer.Next()) {
        TopoDS_Face face = TopoDS::Face(explorer.Current());
        TopLoc_Location location;
        Handle(Poly_Triangulation) triangulation = BRep_Tool::Triangulation(face, location);

        // Nodal normals, taken from the underlying surface (GeomLib::NormEstim at
        // each UV node) rather than averaged from the triangles, so curved faces
        // carry their exact normal. OCCT falls back to averaging adjacent triangle
        // normals at singular nodes (cone apex, sphere pole) and on faces without
        // UV nodes. NOT Poly_Triangulation::ComputeNormals, which only averages
        // triangle normals and would throw the surface away.
        //
        // Safe on a null handle, and every other path allocates the array, so the
        // guard below rejects exactly the faces with nothing to emit: no
        // triangulation at all, or a triangulation with no nodes.
        BRepLib_ToolTriangulatedShape::ComputeNormals(face, triangulation);
        if (triangulation.IsNull() || !triangulation->HasNormals()) {
            continue;
        }

        int nb_nodes = triangulation->NbNodes();
        int nb_triangles = triangulation->NbTriangles();

        // Shared by the nodal normals and the index winding below.
        bool reversed = (face.Orientation() == TopAbs_REVERSED);

        // Position and normal of every node in one pass.
        for (int i = 1; i <= nb_nodes; i++) {
            gp_Pnt p = triangulation->Node(i);
            p.Transform(location.Transformation());
            result.vertices.push_back(p.X());
            result.vertices.push_back(p.Y());
            result.vertices.push_back(p.Z());

            // ComputeNormals ignores face orientation and works in the
            // triangulation's local frame, so apply the location and the REVERSED
            // flip here — the same rule the index winding below uses.
            gp_Dir n = triangulation->Normal(i);
            n.Transform(location.Transformation());
            if (reversed) n.Reverse();
            result.normals.push_back(n.X());
            result.normals.push_back(n.Y());
            result.normals.push_back(n.Z());
        }

        // Indices
        uint64_t face_id = reinterpret_cast<uint64_t>(face.TShape().get());
        for (int i = 1; i <= nb_triangles; i++) {
            const Poly_Triangle& tri = triangulation->Triangle(i);

            int n1, n2, n3;
            tri.Get(n1, n2, n3);

            // OCC indices are 1-based, convert to 0-based + global offset
            if (reversed) {
                result.indices.push_back(global_vertex_offset + n1 - 1);
                result.indices.push_back(global_vertex_offset + n3 - 1);
                result.indices.push_back(global_vertex_offset + n2 - 1);
            } else {
                result.indices.push_back(global_vertex_offset + n1 - 1);
                result.indices.push_back(global_vertex_offset + n2 - 1);
                result.indices.push_back(global_vertex_offset + n3 - 1);
            }
            result.face_tshape_ids.push_back(face_id);
        }

        global_vertex_offset += nb_nodes;
    }

    // BRepMesh stores its triangulation in the caller's faces; drop it so no later call sees it.
    BRepTools::Clean(shape);
    result.success = true;
    return result;
    } catch (const Standard_Failure&) {
        return result;
    } catch (const std::exception&) {
        return result;
    }
}

// ==================== Topology enumeration ====================

std::unique_ptr<std::vector<TopoDS_Edge>> solid_edges(const TopoDS_Solid& shape) {
    // TopExp_Explorer visits shared edges once per adjacent face.
    // NCollection_IndexedMap collapses those into unique edges.
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> edgeMap;
    TopExp::MapShapes(shape, TopAbs_EDGE, edgeMap);
    auto out = std::make_unique<std::vector<TopoDS_Edge>>();
    out->reserve(edgeMap.Extent());
    for (int i = 1; i <= edgeMap.Extent(); i++) {
        out->push_back(TopoDS::Edge(edgeMap(i)));
    }
    return out;
}

std::unique_ptr<std::vector<TopoDS_Face>> solid_faces(const TopoDS_Solid& shape) {
    // Faces in a valid shape are already unique under TopExp_Explorer.
    auto out = std::make_unique<std::vector<TopoDS_Face>>();
    for (TopExp_Explorer ex(shape, TopAbs_FACE); ex.More(); ex.Next()) {
        out->push_back(TopoDS::Face(ex.Current()));
    }
    return out;
}

std::unique_ptr<std::vector<TopoDS_Vertex>> solid_vertices(const TopoDS_Solid& shape) {
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> vertex_map;
    TopExp::MapShapes(shape, TopAbs_VERTEX, vertex_map);
    auto out = std::make_unique<std::vector<TopoDS_Vertex>>();
    out->reserve(vertex_map.Extent());
    for (int i = 1; i <= vertex_map.Extent(); ++i) {
        out->push_back(TopoDS::Vertex(vertex_map(i)));
    }
    return out;
}

std::unique_ptr<std::vector<TopoDS_Edge>> face_edges(const TopoDS_Face& face) {
    // A face's outer wire and (optional) inner wires can share edges; collapse
    // them into unique edges with the same IndexedMap trick used in solid_edges.
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> edgeMap;
    TopExp::MapShapes(face, TopAbs_EDGE, edgeMap);
    auto out = std::make_unique<std::vector<TopoDS_Edge>>();
    out->reserve(edgeMap.Extent());
    for (int i = 1; i <= edgeMap.Extent(); i++) {
        out->push_back(TopoDS::Edge(edgeMap(i)));
    }
    return out;
}

std::unique_ptr<TopoDS_Solid> clone_solid_handle(const TopoDS_Solid& solid) {
    return std::make_unique<TopoDS_Solid>(solid);
}

std::unique_ptr<TopoDS_Edge> clone_edge_handle(const TopoDS_Edge& edge) {
    return std::make_unique<TopoDS_Edge>(edge);
}

std::unique_ptr<TopoDS_Face> clone_face_handle(const TopoDS_Face& face) {
    return std::make_unique<TopoDS_Face>(face);
}

// ==================== Face Methods ====================

uint64_t shell_tshape_id(const TopoDS_Shell& shell) {
    return reinterpret_cast<uint64_t>(shell.TShape().get());
}
bool shell_is_valid(const TopoDS_Shell& shell) {
    return !shell.IsNull() && BRepCheck_Analyzer(shell).IsValid();
}
std::unique_ptr<std::vector<TopoDS_Face>> shell_faces(const TopoDS_Shell& shell) {
    auto out = std::make_unique<std::vector<TopoDS_Face>>();
    for (TopExp_Explorer ex(shell, TopAbs_FACE); ex.More(); ex.Next()) out->push_back(TopoDS::Face(ex.Current()));
    return out;
}
std::unique_ptr<TopoDS_Shell> clone_shell_handle(const TopoDS_Shell& shell) {
    return std::make_unique<TopoDS_Shell>(shell);
}
uint64_t wire_tshape_id(const TopoDS_Wire& wire) { return reinterpret_cast<uint64_t>(wire.TShape().get()); }
bool wire_is_valid(const TopoDS_Wire& wire) { return !wire.IsNull() && BRepCheck_Analyzer(wire).IsValid(); }
std::unique_ptr<std::vector<TopoDS_Edge>> wire_edges(const TopoDS_Wire& wire) {
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> mapped;
    TopExp::MapShapes(wire, TopAbs_EDGE, mapped);
    auto out = std::make_unique<std::vector<TopoDS_Edge>>();
    out->reserve(mapped.Extent());
    for (int i = 1; i <= mapped.Extent(); ++i) out->push_back(TopoDS::Edge(mapped(i)));
    return out;
}
std::unique_ptr<TopoDS_Wire> clone_wire_handle(const TopoDS_Wire& wire) { return std::make_unique<TopoDS_Wire>(wire); }
uint64_t vertex_tshape_id(const TopoDS_Vertex& vertex) { return reinterpret_cast<uint64_t>(vertex.TShape().get()); }
void vertex_point(const TopoDS_Vertex& vertex, double& x, double& y, double& z) {
    const gp_Pnt p = BRep_Tool::Pnt(vertex);
    x = p.X(); y = p.Y(); z = p.Z();
}
double vertex_tolerance(const TopoDS_Vertex& vertex) {
    return vertex.IsNull() ? 0.0 : BRep_Tool::Tolerance(vertex);
}
bool vertex_parameter_on_edge(const TopoDS_Vertex& vertex, const TopoDS_Edge& edge, double& parameter) {
    parameter = 0.0;
    return !vertex.IsNull() && !edge.IsNull() && BRep_Tool::Parameter(vertex, edge, parameter);
}
std::unique_ptr<TopoDS_Vertex> clone_vertex_handle(const TopoDS_Vertex& vertex) {
    return std::make_unique<TopoDS_Vertex>(vertex);
}


rust::Vec<PCurveData> face_edge_pcurves(const TopoDS_Face& face, const TopoDS_Edge& edge, uint32_t samples) {
    rust::Vec<PCurveData> out;
    if (face.IsNull() || edge.IsNull() || samples < 2) return out;
    TopLoc_Location location;
    Handle(Geom_Surface) surface = BRep_Tool::Surface(face, location);
    if (surface.IsNull()) return out;
    // CurveOnSurface ranks every representation stored on the edge, not only
    // those on this face. Scan the rank list and retain only this face surface
    // and placement; this also preserves both p-curves of a seam edge.
    for (int index = 1; index <= 128; ++index) {
        Handle(Geom2d_Curve) curve;
        Handle(Geom_Surface) curve_surface;
        TopLoc_Location curve_location;
        Standard_Real first = 0.0, last = 0.0;
        BRep_Tool::CurveOnSurface(edge, curve, curve_surface, curve_location, first, last, index);
        if (curve.IsNull() && curve_surface.IsNull()) break;
        if (curve.IsNull() || curve_surface.IsNull()) continue;
        if (curve_surface != surface || curve_location != location) continue;
        PCurveData data;
        data.index = static_cast<uint32_t>(index);
        data.first = first;
        data.last = last;
        data.reversed = edge.Orientation() == TopAbs_REVERSED;
        data.uv.reserve(static_cast<size_t>(samples) * 2);
        for (uint32_t i = 0; i < samples; ++i) {
            const double alpha = static_cast<double>(i) / static_cast<double>(samples - 1);
            const gp_Pnt2d point = curve->Value(first + (last - first) * alpha);
            data.uv.push_back(point.X());
            data.uv.push_back(point.Y());
        }

        // Preserve the original angular law of directly stored analytic
        // conics. A rational NURBS conversion preserves the locus, but not
        // necessarily the same angle parameterization. Dynamic type proves
        // this harmonic form; the three evaluations extract its coefficients.
        if (!Handle(Geom2d_Circle)::DownCast(curve).IsNull() ||
            !Handle(Geom2d_Ellipse)::DownCast(curve).IsNull()) {
            const double pi = std::acos(-1.0);
            const gp_Pnt2d p0 = curve->Value(0.0);
            const gp_Pnt2d p1 = curve->Value(pi);
            const gp_Pnt2d p2 = curve->Value(pi / 2.0);
            const double cx = (p0.X() + p1.X()) / 2.0;
            const double cy = (p0.Y() + p1.Y()) / 2.0;
            const double coefficients[] = {cx, cy, p0.X() - cx, p0.Y() - cy,
                                           p2.X() - cx, p2.Y() - cy};
            for (double value : coefficients) {
                data.conic_coefficients.push_back(value);
            }
        }

        // Preserve an exact 2D NURBS basis as well as the optional samples.
        // Existing BSplines retain their original parameterization. Bounded
        // analytic curves are converted by OCCT's exact conic/line conversion;
        // the resulting basis range is stored separately from the edge range.
        Handle(Geom2d_BSplineCurve) spline =
            Handle(Geom2d_BSplineCurve)::DownCast(curve);
        if (spline.IsNull()) {
            try {
                Handle(Geom2d_TrimmedCurve) bounded =
                    new Geom2d_TrimmedCurve(curve, first, last);
                spline = Geom2dConvert::CurveToBSplineCurve(bounded);
            } catch (const Standard_Failure&) {
                spline.Nullify();
            }
        }
        if (!spline.IsNull()) {
            data.nurbs_found = true;
            data.rational = spline->IsRational();
            data.periodic = spline->IsPeriodic();
            data.degree = static_cast<uint32_t>(spline->Degree());
            data.basis_first = spline->FirstParameter();
            data.basis_last = spline->LastParameter();
            data.poles.reserve(static_cast<size_t>(spline->NbPoles()) * 2);
            for (int pole = 1; pole <= spline->NbPoles(); ++pole) {
                const gp_Pnt2d& point = spline->Pole(pole);
                data.poles.push_back(point.X());
                data.poles.push_back(point.Y());
                if (data.rational) data.weights.push_back(spline->Weight(pole));
            }
            for (int knot = 1; knot <= spline->NbKnots(); ++knot) {
                data.knots.push_back(spline->Knot(knot));
                data.multiplicities.push_back(spline->Multiplicity(knot));
            }
        }
        out.push_back(std::move(data));
    }
    return out;
}

NurbsSurfaceData face_nurbs_surface_data(const TopoDS_Face& face) {
    NurbsSurfaceData out;
    if (face.IsNull()) return out;
    TopLoc_Location location;
    Handle(Geom_Surface) base = BRep_Tool::Surface(face, location);
    Handle(Geom_BSplineSurface) spline = Handle(Geom_BSplineSurface)::DownCast(base);
    if (spline.IsNull()) return out;
    Handle(Geom_BSplineSurface) world = Handle(Geom_BSplineSurface)::DownCast(spline->Copy());
    if (!location.IsIdentity()) world->Transform(location.Transformation());
    out.found = true;
    out.rational = world->IsURational() || world->IsVRational();
    out.u_periodic = world->IsUPeriodic();
    out.v_periodic = world->IsVPeriodic();
    out.reversed = face.Orientation() == TopAbs_REVERSED;
    out.nu = static_cast<uint32_t>(world->NbUPoles());
    out.nv = static_cast<uint32_t>(world->NbVPoles());
    out.u_degree = static_cast<uint32_t>(world->UDegree());
    out.v_degree = static_cast<uint32_t>(world->VDegree());
    BRepTools::UVBounds(face, out.u_first, out.u_last, out.v_first, out.v_last);
    out.poles.reserve(static_cast<size_t>(out.nu) * out.nv * 3);
    for (int i = 1; i <= world->NbUPoles(); ++i) {
        for (int j = 1; j <= world->NbVPoles(); ++j) {
            const gp_Pnt& p = world->Pole(i, j);
            out.poles.push_back(p.X()); out.poles.push_back(p.Y()); out.poles.push_back(p.Z());
            if (out.rational) out.weights.push_back(world->Weight(i, j));
        }
    }
    for (int i = 1; i <= world->NbUKnots(); ++i) {
        out.u_knots.push_back(world->UKnot(i));
        out.u_multiplicities.push_back(world->UMultiplicity(i));
    }
    for (int i = 1; i <= world->NbVKnots(); ++i) {
        out.v_knots.push_back(world->VKnot(i));
        out.v_multiplicities.push_back(world->VMultiplicity(i));
    }
    return out;
}

std::unique_ptr<TopoDS_Face> reverse_face(const TopoDS_Face& face) {
    if (face.IsNull()) throw std::runtime_error("cannot reverse a null face");
    return std::make_unique<TopoDS_Face>(TopoDS::Face(face.Reversed()));
}

uint64_t face_tshape_id(const TopoDS_Face& face) {
    return reinterpret_cast<uint64_t>(face.TShape().get());
}

uint64_t solid_tshape_id(const TopoDS_Solid& shape) {
    return reinterpret_cast<uint64_t>(shape.TShape().get());
}

NurbsCurveData edge_nurbs_curve_data(const TopoDS_Edge& edge) {
    NurbsCurveData out;
    if (edge.IsNull()) return out;
    TopLoc_Location location;
    Standard_Real first = 0.0, last = 0.0;
    Handle(Geom_Curve) base = BRep_Tool::Curve(edge, location, first, last);
    Handle(Geom_BSplineCurve) spline = Handle(Geom_BSplineCurve)::DownCast(base);
    const bool was_bspline = !spline.IsNull();
    if (!was_bspline) {
        // Restrict conversion to curve families with exact OCCT basis
        // conversions. In particular, do not route Offset/Other through
        // ShapeConstruct_Curve, whose fallback may approximate.
        if (base.IsNull()) return out;
        BRepAdaptor_Curve adaptor(edge);
        switch (adaptor.GetType()) {
            case GeomAbs_Line:
            case GeomAbs_Circle:
            case GeomAbs_Ellipse:
            case GeomAbs_Hyperbola:
            case GeomAbs_Parabola:
            case GeomAbs_BezierCurve:
                break;
            default:
                return out;
        }
        try {
            // BRep_Tool returns the unbounded basis for lines and conics;
            // GeomConvert requires a bounded curve. Trimming first also makes
            // the converted B-spline's parameter range explicit and exact.
            Handle(Geom_TrimmedCurve) bounded = new Geom_TrimmedCurve(base, first, last);
            spline = GeomConvert::CurveToBSplineCurve(bounded);
        } catch (const Standard_Failure&) {
            return out;
        }
    }
    if (spline.IsNull()) return out;
    Handle(Geom_BSplineCurve) world = Handle(Geom_BSplineCurve)::DownCast(spline->Copy());
    if (was_bspline) {
        // An edge may reference only a trimmed interval of its underlying
        // B-spline. Segment() performs exact knot insertion/trimming, ensuring
        // downstream SPLINE entities reproduce the edge rather than its
        // untrimmed support curve.
        try {
            if (first > world->FirstParameter() + Precision::PConfusion()
                || last < world->LastParameter() - Precision::PConfusion())
                world->Segment(first, last, Precision::PConfusion());
        } catch (const Standard_Failure&) {
            return out;
        }
    }
    if (!location.IsIdentity()) world->Transform(location.Transformation());
    out.found = true;
    out.rational = world->IsRational();
    out.periodic = world->IsPeriodic();
    out.reversed = edge.Orientation() == TopAbs_REVERSED;
    out.degree = static_cast<uint32_t>(world->Degree());
    out.first = world->FirstParameter();
    out.last = world->LastParameter();
    out.poles.reserve(static_cast<size_t>(world->NbPoles()) * 3);
    for (int i = 1; i <= world->NbPoles(); ++i) {
        const gp_Pnt& p = world->Pole(i);
        out.poles.push_back(p.X()); out.poles.push_back(p.Y()); out.poles.push_back(p.Z());
        if (out.rational) out.weights.push_back(world->Weight(i));
    }
    for (int i = 1; i <= world->NbKnots(); ++i) {
        out.knots.push_back(world->Knot(i));
        out.multiplicities.push_back(world->Multiplicity(i));
    }
    return out;
}

uint64_t edge_tshape_id(const TopoDS_Edge& edge) {
    return reinterpret_cast<uint64_t>(edge.TShape().get());
}

bool edge_is_same(const TopoDS_Edge& a, const TopoDS_Edge& b) {
    return !a.IsNull() && !b.IsNull() && a.IsSame(b);
}

EdgeTopologyData edge_topology_data(const TopoDS_Edge& edge) {
    EdgeTopologyData out{};
    if (edge.IsNull()) return out;
    out.tolerance = BRep_Tool::Tolerance(edge);
    BRep_Tool::Range(edge, out.first, out.last);
    out.degenerated = BRep_Tool::Degenerated(edge);
    out.same_parameter = BRep_Tool::SameParameter(edge);
    out.same_range = BRep_Tool::SameRange(edge);
    return out;
}

bool edge_is_closed(const TopoDS_Edge& edge) {
    return !edge.IsNull() && BRep_Tool::IsClosed(edge);
}

bool edge_is_seam_on_face(const TopoDS_Edge& edge, const TopoDS_Face& face) {
    return !edge.IsNull() && !face.IsNull() && BRep_Tool::IsClosed(edge, face);
}

double face_surface_area(const TopoDS_Face& face) {
    GProp_GProps props;
    BRepGProp::SurfaceProperties(face, props);
    return props.Mass();
}

uint32_t face_surface(const TopoDS_Face& face,
    double& ox, double& oy, double& oz,
    double& zx, double& zy, double& zz,
    double& xx, double& xy, double& xz,
    double& p1, double& p2)
{
    uint32_t kind = 0;
    gp_Ax3 pos;
    p1 = 0.0; p2 = 0.0;
    try {
        BRepAdaptor_Surface surf(face);
        switch (surf.GetType()) {
            case GeomAbs_Plane: {
                kind = 1; pos = surf.Plane().Position();
                break;
            }
            case GeomAbs_Cylinder: {
                const gp_Cylinder cyl = surf.Cylinder();
                kind = 2; pos = cyl.Position(); p1 = cyl.Radius();
                break;
            }
            case GeomAbs_Cone: {
                const gp_Cone cone = surf.Cone();
                kind = 3; pos = cone.Position();
                p1 = cone.RefRadius(); p2 = cone.SemiAngle();
                break;
            }
            case GeomAbs_Sphere: {
                const gp_Sphere sph = surf.Sphere();
                kind = 4; pos = sph.Position(); p1 = sph.Radius();
                break;
            }
            case GeomAbs_Torus: {
                const gp_Torus tor = surf.Torus();
                kind = 5; pos = tor.Position();
                p1 = tor.MajorRadius(); p2 = tor.MinorRadius();
                break;
            }
            default: break;
        }
    } catch (const Standard_Failure&) {
        return 0;
    }
    const gp_Pnt origin = pos.Location();
    const gp_Dir axis = pos.Direction();
    gp_Dir x = pos.XDirection();
    // Normalise a mirrored placement, so axis x X is always its Y direction.
    if (!pos.Direct()) x.Reverse();
    ox = origin.X(); oy = origin.Y(); oz = origin.Z();
    zx = axis.X(); zy = axis.Y(); zz = axis.Z();
    xx = x.X(); xy = x.Y(); xz = x.Z();
    return kind;
}

void face_center_of_mass(const TopoDS_Face& face,
    double& x, double& y, double& z)
{
    GProp_GProps props;
    BRepGProp::SurfaceProperties(face, props);
    gp_Pnt center = props.CentreOfMass();
    x = center.X(); y = center.Y(); z = center.Z();
}

bool face_project_point(const TopoDS_Face& face,
    double px, double py, double pz,
    double& cpx, double& cpy, double& cpz,
    double& nx, double& ny, double& nz)
{
    // Default normal = zero. Returned when BRepLProp can't define a normal
    // at the closest hit (e.g. degenerate surface point or zero first
    // derivative). Caller can detect via `normal.length() == 0`.
    nx = 0.0; ny = 0.0; nz = 0.0;

    try {
        const gp_Pnt target(px, py, pz);
        bool has_uv = false;
        double best_d2 = Precision::Infinite(), bu = 0.0, bv = 0.0;
        gp_Pnt best_p;

        // Orthogonal projections onto the face interior. BRepExtrema_ExtPF
        // respects the trim: it keeps only extrema classified inside the face.
        TopoDS_Vertex vert = BRepBuilderAPI_MakeVertex(target);
        BRepExtrema_ExtPF ext(vert, face);
        if (ext.IsDone()) {
            for (int i = 1; i <= ext.NbExt(); ++i) {
                const double d2 = ext.SquareDistance(i);
                if (d2 >= best_d2) continue;
                best_d2 = d2;
                best_p = ext.Point(i);
                ext.Parameter(i, bu, bv);
                has_uv = true;
            }
        }

        // Nearest points on the boundary wires. An interior extremum can be
        // farther than the boundary (a 270° cylindrical face keeps only the far
        // wall), and outside the trim there is no interior extremum at all, so
        // both sets must be compared rather than one used as a fallback.
        for (TopExp_Explorer it(face, TopAbs_EDGE); it.More(); it.Next()) {
            const TopoDS_Edge& edge = TopoDS::Edge(it.Current());
            BRepAdaptor_Curve curve(edge);
            const double first = curve.FirstParameter();
            const double last = curve.LastParameter();
            Extrema_ExtPC extrema(target, curve, first, last);
            double u = first;
            if (extrema.IsDone() && extrema.NbExt() > 0) {
                int k = 1;
                for (int i = 2; i <= extrema.NbExt(); ++i) {
                    if (extrema.SquareDistance(i) < extrema.SquareDistance(k)) k = i;
                }
                u = extrema.Point(k).Parameter();
            }
            // The endpoints are candidates too: an interior extremum of the
            // curve can be farther than either end.
            double pf = 0.0, pl = 0.0;
            Handle(Geom2d_Curve) pcurve = BRep_Tool::CurveOnSurface(edge, face, pf, pl);
            for (const double t : {u, first, last}) {
                const gp_Pnt p = curve.Value(t);
                const double d2 = target.SquareDistance(p);
                if (d2 >= best_d2) continue;
                best_d2 = d2;
                best_p = p;
                // The edge shares its parameter with its pcurve, so the same t
                // gives the (u, v) the normal needs.
                has_uv = !pcurve.IsNull();
                if (has_uv) {
                    const gp_Pnt2d uv = pcurve->Value(t);
                    bu = uv.X();
                    bv = uv.Y();
                }
            }
        }

        if (Precision::IsInfinite(best_d2)) return false;  // no interior extremum and no boundary
        cpx = best_p.X();
        cpy = best_p.Y();
        cpz = best_p.Z();
        if (!has_uv) return true;  // cp valid, normal stays 0.

        BRepAdaptor_Surface surf(face);
        BRepLProp_SLProps props(surf, bu, bv, /*derivOrder=*/1, Precision::Confusion());
        if (!props.IsNormalDefined()) return true;  // cp valid, normal stays 0.

        gp_Dir n = props.Normal();
        // BRepLProp returns the surface-orientation normal; flip when the
        // face is REVERSED in its enclosing shell so the caller always
        // sees an outward-pointing direction.
        if (face.Orientation() == TopAbs_REVERSED) n.Reverse();
        nx = n.X();
        ny = n.Y();
        nz = n.Z();
        return true;
    } catch (const Standard_Failure&) {
        return false;
    }
}

// ==================== Edge Methods ====================

rust::Vec<double> edge_approximation_segments(
    const TopoDS_Edge& edge, double linear, double angular, bool relative)
{
    rust::Vec<double> out;
    try {
        // Mirror mesh_shape's relative semantics: when relative, scale the chord
        // by the edge's bounding-box max dimension (OCCT BRepMesh convention).
        double eff_chord = linear;
        if (relative) {
            Bnd_Box box;
            BRepBndLib::Add(edge, box);
            if (!box.IsVoid()) {
                double xmin, ymin, zmin, xmax, ymax, zmax;
                box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
                eff_chord = linear * std::max(xmax - xmin, std::max(ymax - ymin, zmax - zmin));
            }
        }
        BRepAdaptor_Curve curve(edge);
        GCPnts_TangentialDeflection approx(curve, angular, eff_chord);

        int nb_points = approx.NbPoints();
        for (int i = 1; i <= nb_points; i++) {
            gp_Pnt p = approx.Value(i);
            out.push_back(p.X());
            out.push_back(p.Y());
            out.push_back(p.Z());
        }
    } catch (const Standard_Failure&) {
        out.clear();
    }
    return out;
}

std::unique_ptr<TopoDS_Edge> make_helix_edge(
    double ax, double ay, double az,
    double xrx, double xry, double xrz,
    double radius, double pitch, double height)
{
    if (radius < Precision::Confusion()) throw std::runtime_error("radius must be positive");
    if (pitch < Precision::Confusion()) throw std::runtime_error("pitch must be positive");
    if (height < Precision::Confusion()) throw std::runtime_error("height must be positive");

    // Build a deterministic local frame: the cylinder's local +X is the
    // user-supplied x_ref (orthogonalized against axis by gp_Ax2). The
    // helix then starts at (radius, 0, 0) in this frame, which is
    // origin + radius * normalize(x_ref ⊥ axis) in world coordinates.
    gp_Dir axis_dir(ax, ay, az);
    gp_Dir x_ref(xrx, xry, xrz);
    if (axis_dir.IsParallel(x_ref, Precision::Angular())) throw std::runtime_error("x_ref is parallel to the axis");
    gp_Ax2 ax2(gp_Pnt(0.0, 0.0, 0.0), axis_dir, x_ref);
    Handle(Geom_CylindricalSurface) cylinder =
        new Geom_CylindricalSurface(ax2, radius);

    double turns = height / pitch;
    double total_angle = turns * 2.0 * M_PI;
    gp_Pnt2d line_origin(0.0, 0.0);
    gp_Dir2d line_dir(total_angle, height);
    Handle(Geom2d_Line) line2d = new Geom2d_Line(line_origin, line_dir);

    double param_end = std::sqrt(total_angle * total_angle + height * height);

    BRepBuilderAPI_MakeEdge edgeMaker(line2d, cylinder, 0.0, param_end);
    if (!edgeMaker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge did not complete");
    TopoDS_Edge edge = edgeMaker.Edge();
    BRepLib::BuildCurve3d(edge);
    return std::make_unique<TopoDS_Edge>(edge);
}

std::unique_ptr<std::vector<TopoDS_Edge>> make_polygon_edges(rust::Slice<const double> coords) {
    if (coords.size() < 9 || coords.size() % 3 != 0) throw std::runtime_error("need at least 3 points");
    BRepBuilderAPI_MakePolygon poly;
    for (size_t i = 0; i + 2 < coords.size(); i += 3) {
        poly.Add(gp_Pnt(coords[i], coords[i + 1], coords[i + 2]));
    }
    poly.Close();
    if (!poly.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakePolygon did not complete");
    auto out = std::make_unique<std::vector<TopoDS_Edge>>();
    for (TopExp_Explorer ex(poly.Wire(), TopAbs_EDGE); ex.More(); ex.Next()) {
        out->push_back(TopoDS::Edge(ex.Current()));
    }
    return out;
}

std::unique_ptr<TopoDS_Edge> make_circle_edge(
    double ax, double ay, double az, double radius)
{
    if (radius < Precision::Confusion()) throw std::runtime_error("radius must be positive");
    gp_Dir axis_dir(ax, ay, az);
    // Single-arg gp_Ax2(origin, N): OCCT picks an arbitrary X direction
    // orthogonal to the normal. The circle's parametric start is then at
    // (radius, 0, 0) in that implicit local frame. Callers that need a
    // specific start direction should rotate the result into place.
    gp_Ax2 ax2(gp_Pnt(0.0, 0.0, 0.0), axis_dir);
    gp_Circ circ(ax2, radius);
    BRepBuilderAPI_MakeEdge edgeMaker(circ);
    if (!edgeMaker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge did not complete");
    return std::make_unique<TopoDS_Edge>(edgeMaker.Edge());
}

std::unique_ptr<TopoDS_Edge> make_line_edge(
    double ax, double ay, double az,
    double bx, double by, double bz)
{
    gp_Pnt a(ax, ay, az);
    gp_Pnt b(bx, by, bz);
    if (a.Distance(b) < Precision::Confusion()) throw std::runtime_error("zero-length segment");
    BRepBuilderAPI_MakeEdge edgeMaker(a, b);
    if (!edgeMaker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge did not complete");
    return std::make_unique<TopoDS_Edge>(edgeMaker.Edge());
}

std::unique_ptr<TopoDS_Edge> make_arc_edge(
    double sx, double sy, double sz,
    double mx, double my, double mz,
    double ex, double ey, double ez)
{
    gp_Pnt p_start(sx, sy, sz);
    gp_Pnt p_mid(mx, my, mz);
    gp_Pnt p_end(ex, ey, ez);
    // false: do not wrap around; the arc goes from start through
    // mid to end on the unique circle defined by those three points.
    GC_MakeArcOfCircle maker(p_start, p_mid, p_end);
    if (!maker.IsDone()) throw std::runtime_error("GC_MakeArcOfCircle did not complete (collinear or coincident points)");
    BRepBuilderAPI_MakeEdge edgeMaker(maker.Value());
    if (!edgeMaker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge did not complete");
    return std::make_unique<TopoDS_Edge>(edgeMaker.Edge());
}

std::unique_ptr<TopoDS_Edge> make_ellipse_arc_edge(
    double cx, double cy, double cz,
    double nx, double ny, double nz,
    double ax, double ay, double az,
    double major_radius, double minor_radius,
    double start, double end)
{
    if (!std::isfinite(major_radius) || !std::isfinite(minor_radius)
        || !std::isfinite(start) || !std::isfinite(end)
        || major_radius < minor_radius || minor_radius <= Precision::Confusion()
        || std::abs(end - start) <= Precision::Angular()) {
        throw std::runtime_error("ellipse arc requires major_radius >= minor_radius > confusion and distinct finite parameters");
    }
    gp_Dir normal(nx, ny, nz);
    gp_Dir major_axis(ax, ay, az);
    if (std::abs(normal.Dot(major_axis)) > 1.0e-8) {
        throw std::runtime_error("ellipse major axis must be perpendicular to its normal");
    }
    gp_Ax2 placement(gp_Pnt(cx, cy, cz), normal, major_axis);
    gp_Elips ellipse(placement, major_radius, minor_radius);
    const double first = std::min(start, end);
    const double last = std::max(start, end);
    BRepBuilderAPI_MakeEdge edgeMaker(ellipse, first, last);
    if (!edgeMaker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge ellipse arc did not complete");
    TopoDS_Edge edge = edgeMaker.Edge();
    if (end < start) edge.Reverse();
    return std::make_unique<TopoDS_Edge>(edge);
}

// Cubic B-spline edge interpolating the given data points.
//
// `coords` is a flat array of xyz triples (length must be a multiple of 3
// and ≥ 6). Each (x, y, z) triple is one interpolation target — the
// resulting curve passes through every input point.
//
// `end_kind` selects the end-condition variant of `Boundary`:
//   0 = Periodic — wraps around with C² continuity. Periodic is encoded
//       in the basis; the caller must NOT duplicate the first point at
//       the end. Needs ≥ 3 points (Rust side validates).
//   1 = NotAKnot — open curve, OCCT default end condition (the boundary
//       cubic is fit to 3 data points instead of being constrained by
//       an artificial derivative). Needs ≥ 2 points.
//   2 = Clamped — open curve with explicit start/end tangent vectors
//       passed in (sx, sy, sz) and (ex, ey, ez). Needs ≥ 2 points.
//
// For end_kind 0 and 1, the tangent arguments are ignored.
//
// Returns null on any failure (out-of-range end_kind, OCCT internal
// failure, degenerate point distribution).
std::unique_ptr<TopoDS_Edge> make_bspline_edge(
    rust::Slice<const double> coords,
    uint32_t end_kind,
    double sx, double sy, double sz,
    double ex, double ey, double ez)
{
    if (coords.size() < 6 || coords.size() % 3 != 0) throw std::runtime_error("need at least 2 points");
    // Local alias: `Handle(NCollection_HArray1<gp_Pnt>)` は Handle マクロが
    // template 内のカンマで引数を分割してしまうので、using alias を噛ませて
    // 単一トークン化する(コミット a72e330 で deprecated 型に戻した時の回避策)。
    using HPntArray = NCollection_HArray1<gp_Pnt>;
    const int n = static_cast<int>(coords.size() / 3);
    Handle(HPntArray) pts = new HPntArray(1, n);
    for (int i = 0; i < n; ++i) {
        pts->SetValue(i + 1, gp_Pnt(coords[i * 3], coords[i * 3 + 1], coords[i * 3 + 2]));
    }

    const bool periodic = (end_kind == 0) ? true : false;
    GeomAPI_Interpolate interp(pts, periodic, Precision::Confusion());

    if (end_kind == 2) {
        // Clamped: load explicit start and end tangent vectors.
        // Scale = true lets OCCT scale the tangent magnitude
        // by the chord length, which usually gives more intuitive
        // pull strength than the raw vector magnitude.
        gp_Vec start_tan(sx, sy, sz);
        gp_Vec end_tan(ex, ey, ez);
        interp.Load(start_tan, end_tan, true);
    } else if (end_kind != 0 && end_kind != 1) {
        // Unknown end_kind; fail rather than silently picking a default.
        throw std::runtime_error("unknown end kind");
    }

    interp.Perform();
    if (!interp.IsDone()) throw std::runtime_error("GeomAPI_Interpolate did not complete");

    Handle(Geom_BSplineCurve) curve = interp.Curve();
    if (curve.IsNull()) throw std::runtime_error("GeomAPI_Interpolate produced no curve");

    BRepBuilderAPI_MakeEdge edgeMaker(curve);
    if (!edgeMaker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge did not complete");
    return std::make_unique<TopoDS_Edge>(edgeMaker.Edge());
}

// Build a NURBS edge without interpolation or polygonal approximation.
std::unique_ptr<TopoDS_Edge> make_nurbs_edge(
    rust::Slice<const double> poles, rust::Slice<const double> weights,
    rust::Slice<const double> knots, rust::Slice<const int32_t> multiplicities,
    uint32_t degree, bool periodic, double first, double last)
{
    if (poles.size() < 6 || poles.size() % 3 != 0) throw std::runtime_error("NURBS poles must contain at least two xyz points");
    const int pole_count = static_cast<int>(poles.size() / 3);
    const int knot_count = static_cast<int>(knots.size());
    if (degree < 1 || degree >= static_cast<uint32_t>(pole_count)) throw std::runtime_error("NURBS degree must be in [1, pole_count-1]");
    if (knot_count < 2 || multiplicities.size() != knots.size()) throw std::runtime_error("NURBS knots and multiplicities must have the same length >= 2");
    if (!weights.empty() && weights.size() != static_cast<size_t>(pole_count)) throw std::runtime_error("NURBS weights must be empty or match the pole count");
    if (!std::isfinite(first) || !std::isfinite(last) || !(last > first)) throw std::runtime_error("NURBS trim interval must be finite and increasing");
    TColgp_Array1OfPnt poles_array(1, pole_count);
    for (int i = 0; i < pole_count; ++i) {
        const double x = poles[i * 3], y = poles[i * 3 + 1], z = poles[i * 3 + 2];
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) throw std::runtime_error("NURBS poles must be finite");
        poles_array.SetValue(i + 1, gp_Pnt(x, y, z));
    }
    TColStd_Array1OfReal knots_array(1, knot_count);
    TColStd_Array1OfInteger mults_array(1, knot_count);
    double previous = -std::numeric_limits<double>::infinity();
    int multiplicity_sum = 0;
    for (int i = 0; i < knot_count; ++i) {
        const double knot = knots[i];
        const int32_t mult = multiplicities[i];
        if (!std::isfinite(knot) || !(knot > previous)) throw std::runtime_error("NURBS knot values must be finite and strictly increasing");
        if (mult < 1 || mult > static_cast<int32_t>(degree + 1)) throw std::runtime_error("NURBS knot multiplicity is outside [1, degree+1]");
        knots_array.SetValue(i + 1, knot);
        mults_array.SetValue(i + 1, mult);
        previous = knot;
        multiplicity_sum += mult;
    }
    const int expected_multiplicity_sum = pole_count + static_cast<int>(degree) + (periodic ? 0 : 1);
    if (multiplicity_sum != expected_multiplicity_sum)
        throw std::runtime_error("NURBS multiplicity sum is inconsistent with pole count, degree and periodicity");
    Handle(Geom_BSplineCurve) curve;
    if (weights.empty()) {
        curve = new Geom_BSplineCurve(poles_array, knots_array, mults_array, static_cast<int>(degree), periodic);
    } else {
        TColStd_Array1OfReal weights_array(1, pole_count);
        for (int i = 0; i < pole_count; ++i) {
            if (!std::isfinite(weights[i]) || !(weights[i] > 0.0)) throw std::runtime_error("NURBS weights must be finite and positive");
            weights_array.SetValue(i + 1, weights[i]);
        }
        curve = new Geom_BSplineCurve(poles_array, weights_array, knots_array, mults_array, static_cast<int>(degree), periodic);
    }
    if (first < curve->FirstParameter() - Precision::PConfusion() ||
        last > curve->LastParameter() + Precision::PConfusion())
        throw std::runtime_error("NURBS trim interval lies outside the curve parameter domain");
    BRepBuilderAPI_MakeEdge maker(curve, first, last);
    if (!maker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeEdge could not build the trimmed NURBS edge");
    return std::make_unique<TopoDS_Edge>(maker.Edge());
}

std::unique_ptr<TopoDS_Edge> reverse_edge(const TopoDS_Edge& edge) {
    if (edge.IsNull()) throw std::runtime_error("cannot reverse a null edge");
    return std::make_unique<TopoDS_Edge>(TopoDS::Edge(edge.Reversed()));
}

void edge_endpoints(const TopoDS_Edge& edge,
    double& sx, double& sy, double& sz,
    double& ex, double& ey, double& ez)
{
    sx = 0.0; sy = 0.0; sz = 0.0;
    ex = 0.0; ey = 0.0; ez = 0.0;
    try {
        // Pole/apex edges have no usable 3D curve. Their exact endpoints
        // are topological vertices, not the default (0,0,0) on curve failure.
        if (BRep_Tool::Degenerated(edge)) {
            TopoDS_Vertex first, last;
            TopExp::Vertices(edge, first, last);
            if (first.IsNull()) first = last;
            if (last.IsNull()) last = first;
            if (!first.IsNull() && !last.IsNull()) {
                const gp_Pnt start = BRep_Tool::Pnt(first);
                const gp_Pnt end = BRep_Tool::Pnt(last);
                sx = start.X(); sy = start.Y(); sz = start.Z();
                ex = end.X(); ey = end.Y(); ez = end.Z();
            }
            return;
        }
        BRepAdaptor_Curve curve(edge);
        gp_Pnt start = curve.Value(curve.FirstParameter());
        gp_Pnt end = curve.Value(curve.LastParameter());
        sx = start.X(); sy = start.Y(); sz = start.Z();
        ex = end.X();   ey = end.Y();   ez = end.Z();
    } catch (const Standard_Failure&) {}
}

void edge_tangents(const TopoDS_Edge& edge,
    double& sx, double& sy, double& sz,
    double& ex, double& ey, double& ez)
{
    sx = 0.0; sy = 0.0; sz = 0.0;
    ex = 0.0; ey = 0.0; ez = 0.0;
    try {
        BRepAdaptor_Curve curve(edge);
        gp_Pnt p;
        gp_Vec vs, ve;
        curve.D1(curve.FirstParameter(), p, vs);
        curve.D1(curve.LastParameter(), p, ve);
        if (vs.Magnitude() > Precision::Confusion()) {
            vs.Normalize();
            sx = vs.X(); sy = vs.Y(); sz = vs.Z();
        }
        if (ve.Magnitude() > Precision::Confusion()) {
            ve.Normalize();
            ex = ve.X(); ey = ve.Y(); ez = ve.Z();
        }
    } catch (const Standard_Failure&) {}
}

double precision_confusion() {
    return Precision::Confusion();
}

bool edge_project_point(const TopoDS_Edge& edge,
    double px, double py, double pz,
    double& cpx, double& cpy, double& cpz,
    double& tx, double& ty, double& tz)
{
    cpx = 0.0; cpy = 0.0; cpz = 0.0;
    tx = 0.0; ty = 0.0; tz = 0.0;
    try {
        // BRepAdaptor_Curve は 3D 曲線を持たない縮退エッジ (球の極・円錐の頂点) でも
        // pcurve + サーフェス経由で評価できる。BRep_Tool::Curve を直接引くと null で
        // 落ちるので使わない。ファイル内の他の edge_* 関数もこのアダプタ経由。
        BRepAdaptor_Curve curve(edge);
        const double first = curve.FirstParameter();
        const double last = curve.LastParameter();
        gp_Pnt target(px, py, pz);
        Extrema_ExtPC extrema(target, curve, first, last);
        double u;
        if (extrema.IsDone() && extrema.NbExt() > 0) {
            int best = 1;
            for (int i = 2; i <= extrema.NbExt(); i++) {
                if (extrema.SquareDistance(i) < extrema.SquareDistance(best)) best = i;
            }
            u = extrema.Point(best).Parameter();
        } else {
            // 区間内に極値なし — 距離が単調 (端点の外側にある線分など)。近い端点にクランプ。
            double d_first = target.Distance(curve.Value(first));
            double d_last  = target.Distance(curve.Value(last));
            u = (d_first <= d_last) ? first : last;
        }
        gp_Pnt p;
        gp_Vec v;
        curve.D1(u, p, v);
        cpx = p.X(); cpy = p.Y(); cpz = p.Z();
        if (v.Magnitude() > Precision::Confusion()) {
            v.Normalize();
            tx = v.X(); ty = v.Y(); tz = v.Z();
        }
        return true;
    } catch (const Standard_Failure&) {
        return false;
    }
}

std::unique_ptr<TopoDS_Edge> deep_copy_edge(const TopoDS_Edge& edge) {
    BRepBuilderAPI_Copy copier(edge);
    return std::make_unique<TopoDS_Edge>(TopoDS::Edge(copier.Shape()));
}

// Helper: apply a gp_Trsf to an edge via BRepBuilderAPI_Transform.
// Used for scale_edge / mirror_edge; translate/rotate keep the TShape via Moved().
static std::unique_ptr<TopoDS_Edge> transform_edge_impl(
    const TopoDS_Edge& edge, const gp_Trsf& trsf)
{
    BRepBuilderAPI_Transform transform(edge, trsf, true);
    return std::make_unique<TopoDS_Edge>(TopoDS::Edge(transform.Shape()));
}

std::unique_ptr<TopoDS_Edge> translate_edge(
    const TopoDS_Edge& edge, double tx, double ty, double tz)
{
    gp_Trsf trsf;
    trsf.SetTranslation(gp_Vec(tx, ty, tz));
    return std::make_unique<TopoDS_Edge>(TopoDS::Edge(edge.Moved(TopLoc_Location(trsf))));
}

std::unique_ptr<TopoDS_Edge> rotate_edge(
    const TopoDS_Edge& edge,
    double ox, double oy, double oz,
    double dx, double dy, double dz,
    double angle)
{
    gp_Trsf trsf;
    trsf.SetRotation(gp_Ax1(gp_Pnt(ox, oy, oz), gp_Dir(dx, dy, dz)), angle);
    return std::make_unique<TopoDS_Edge>(TopoDS::Edge(edge.Moved(TopLoc_Location(trsf))));
}

std::unique_ptr<TopoDS_Edge> scale_edge(
    const TopoDS_Edge& edge,
    double cx, double cy, double cz,
    double factor)
{
    gp_Trsf trsf;
    trsf.SetScale(gp_Pnt(cx, cy, cz), factor);
    return transform_edge_impl(edge, trsf);
}

std::unique_ptr<TopoDS_Edge> mirror_edge(
    const TopoDS_Edge& edge,
    double ox, double oy, double oz,
    double nx, double ny, double nz)
{
    gp_Trsf trsf;
    trsf.SetMirror(gp_Ax2(gp_Pnt(ox, oy, oz), gp_Dir(nx, ny, nz)));
    return transform_edge_impl(edge, trsf);
}

std::unique_ptr<std::vector<TopoDS_Edge>> edge_vec_new() {
    return std::make_unique<std::vector<TopoDS_Edge>>();
}


void edge_vec_push(std::vector<TopoDS_Edge>& v, const TopoDS_Edge& e) {
    v.push_back(e);
}

std::unique_ptr<std::vector<TopoDS_Face>> face_vec_new() {
    return std::make_unique<std::vector<TopoDS_Face>>();
}

void face_vec_push(std::vector<TopoDS_Face>& v, const TopoDS_Face& f) {
    v.push_back(f);
}

std::unique_ptr<std::vector<TopoDS_Shell>> shell_vec_new() {
    return std::make_unique<std::vector<TopoDS_Shell>>();
}

void shell_vec_push(std::vector<TopoDS_Shell>& v, const TopoDS_Shell& shell) {
    v.push_back(shell);
}

std::unique_ptr<std::vector<TopoDS_Solid>> shape_vec_new() {
    return std::make_unique<std::vector<TopoDS_Solid>>();
}

void shape_vec_push(std::vector<TopoDS_Solid>& v, const TopoDS_Solid& s) {
    v.push_back(s);
}

std::unique_ptr<TopoDS_Solid> builder_thick_solid(
    const TopoDS_Solid& solid,
    const std::vector<TopoDS_Face>& open_faces,
    double thickness,
    rust::Vec<uint64_t>& out_history)
{
    // Empty open_faces: MakeThickSolidByJoin degenerates to a plain offset
    // shape (no cavity) because it needs at least one removed face to
    // build the first wall W1. Instead, build the solid explicitly as
    // outer_shell + reversed inner_shell so the result is a sealed solid
    // with an internal void (OCCT permits multi-shell solids).
    if (open_faces.empty()) {
        BRepOffsetAPI_MakeOffsetShape offset;
        offset.PerformByJoin(
            solid, thickness,
            /*tolerance=*/ 1.0e-6,
            /*mode=*/ BRepOffset_Skin,
            /*intersection=*/ false,
            /*selfInter=*/ false,
            /*join=*/ GeomAbs_Arc);
        if (!offset.IsDone()) throw std::runtime_error("BRepOffsetAPI_MakeOffsetShape did not complete");
        TopoDS_Shape offset_shape = offset.Shape();

        // A negative thickness shrinks inward, so the original shell stays outer.
        TopoDS_Shell original_shell = TopoDS::Shell(TopoDS_Iterator(solid).Value());
        TopoDS_Shell offset_shell = TopoDS::Shell(TopoDS_Iterator(*to_solid(offset_shape)).Value());
        TopoDS_Shell outer = thickness < 0.0 ? original_shell : offset_shell;
        TopoDS_Shell inner = thickness < 0.0 ? offset_shell : original_shell;

        BRepBuilderAPI_MakeSolid solid_maker(outer);
        solid_maker.Add(TopoDS::Shell(inner.Reversed()));
        if (!solid_maker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeSolid did not complete");
        // Sealed case: original faces are retained as identity; offset walls
        // are Generated (src is an edge) and intentionally absent.
        const TopoDS_Solid result = solid_maker.Solid();
        append_identity_subshape_history(solid, result, TopAbs_FACE, out_history);
        append_identity_subshape_history(solid, result, TopAbs_EDGE, out_history);
        append_identity_subshape_history(solid, result, TopAbs_VERTEX, out_history);
        return std::make_unique<TopoDS_Solid>(result);
    }

    NCollection_List<TopoDS_Shape> faces_to_remove;
    for (const auto& f : open_faces) faces_to_remove.Append(f);

    BRepOffsetAPI_MakeThickSolid builder;
    builder.MakeThickSolidByJoin(
        solid, faces_to_remove, thickness,
        /*tolerance=*/ 1.0e-6,
        /*mode=*/ BRepOffset_Skin,
        /*intersection=*/ false,
        /*selfInter=*/ false,
        /*join=*/ GeomAbs_Arc);
    builder.Build();
    if (!builder.IsDone()) throw std::runtime_error("BRepOffsetAPI_MakeThickSolid did not complete");
    // No copy, so relay keys are final faces.
    append_builder_subshape_history(builder, solid, builder.Shape(), TopAbs_FACE, out_history);
    append_builder_subshape_history(builder, solid, builder.Shape(), TopAbs_EDGE, out_history);
    append_builder_subshape_history(builder, solid, builder.Shape(), TopAbs_VERTEX, out_history);
    return to_solid(builder.Shape());
}

std::unique_ptr<TopoDS_Solid> builder_fillet(
    const TopoDS_Solid& solid,
    const std::vector<TopoDS_Edge>& edges,
    double radius,
    rust::Vec<uint64_t>& out_history)
{
    if (edges.empty()) {
        // No-op: shallow copy; every face is identity.
        append_identity_subshape_history(solid, solid, TopAbs_FACE, out_history);
        append_identity_subshape_history(solid, solid, TopAbs_EDGE, out_history);
        append_identity_subshape_history(solid, solid, TopAbs_VERTEX, out_history);
        return std::make_unique<TopoDS_Solid>(solid);
    }
    BRepFilletAPI_MakeFillet mk(solid);
    for (const TopoDS_Edge& e : edges) {
        if (e.IsNull()) continue;
        mk.Add(radius, e);
    }
    mk.Build();
    if (!mk.IsDone()) throw std::runtime_error("BRepFilletAPI_MakeFillet did not complete");
    TopoDS_Shape result = mk.Shape();
    if (result.IsNull()) throw std::runtime_error("BRepFilletAPI_MakeFillet produced no shape");
    // MakeFillet can wrap the solid in a compound even if it contains only one solid.
    auto out = to_solid(result);
    // No copy, so relay keys are final faces (identity for untouched).
    append_builder_subshape_history(mk, solid, result, TopAbs_FACE, out_history);
    append_builder_subshape_history(mk, solid, result, TopAbs_EDGE, out_history);
    append_builder_subshape_history(mk, solid, result, TopAbs_VERTEX, out_history);
    return out;
}

std::unique_ptr<TopoDS_Solid> builder_chamfer(
    const TopoDS_Solid& solid,
    const std::vector<TopoDS_Edge>& edges,
    double distance,
    rust::Vec<uint64_t>& out_history)
{
    if (edges.empty()) {
        // No-op: shallow copy; every face is identity.
        append_identity_subshape_history(solid, solid, TopAbs_FACE, out_history);
        append_identity_subshape_history(solid, solid, TopAbs_EDGE, out_history);
        append_identity_subshape_history(solid, solid, TopAbs_VERTEX, out_history);
        return std::make_unique<TopoDS_Solid>(solid);
    }
    BRepFilletAPI_MakeChamfer mk(solid);
    for (const TopoDS_Edge& e : edges) {
        if (e.IsNull()) continue;
        mk.Add(distance, e);
    }
    mk.Build();
    if (!mk.IsDone()) throw std::runtime_error("BRepFilletAPI_MakeChamfer did not complete");
    TopoDS_Shape result = mk.Shape();
    if (result.IsNull()) throw std::runtime_error("BRepFilletAPI_MakeChamfer produced no shape");
    // Like MakeFillet, MakeChamfer may wrap the result in a compound even if it contains only one solid.
    auto out = to_solid(result);
    // No copy, so relay keys are final faces (identity for untouched).
    append_builder_subshape_history(mk, solid, result, TopAbs_FACE, out_history);
    append_builder_subshape_history(mk, solid, result, TopAbs_EDGE, out_history);
    append_builder_subshape_history(mk, solid, result, TopAbs_VERTEX, out_history);
    return out;
}

std::unique_ptr<std::vector<TopoDS_Wire>> wires_from_edges(const std::vector<TopoDS_Edge>& edges, double tolerance)
{
    auto near = [tolerance](const gp_Pnt& p, const gp_Pnt& q) { return p.Distance(q) <= tolerance; };
    auto wires = std::make_unique<std::vector<TopoDS_Wire>>();
    std::vector<TopoDS_Edge> chain;
    gp_Pnt start, end;
    auto flush = [&]() {
        BRepBuilderAPI_MakeWire maker;
        for (const TopoDS_Edge& e : chain) maker.Add(e);
        if (!maker.IsDone()) throw std::runtime_error("edges do not connect into a wire");
        wires->push_back(maker.Wire());
        chain.clear();
    };
    for (const TopoDS_Edge& edge : edges) {
        // Edge::start_point reads the curve whatever the orientation, so orient from the curve.
        BRepAdaptor_Curve curve(edge);
        const gp_Pnt a = curve.Value(curve.FirstParameter()), b = curve.Value(curve.LastParameter());
        TopoDS_Edge e = TopoDS::Edge(edge.Oriented(TopAbs_FORWARD));
        if (chain.empty()) {
            start = a;
            end = b;
        } else {
            // The first edge's direction is settled by the second.
            if (chain.size() == 1 && !near(end, a) && !near(end, b) && (near(start, a) || near(start, b))) {
                chain.front().Reverse();
                std::swap(start, end);
            }
            if (near(end, a)) {
                end = b;
            } else if (near(end, b)) {
                e.Reverse();
                end = a;
            } else {
                throw std::runtime_error("an edge meets neither end of the previous one");
            }
        }
        chain.push_back(e);
        if (near(end, start)) flush();
    }
    if (!chain.empty()) flush();
    return wires;
}

// Build the profile face shared by make_extrude and make_revolve from closed
// loops; the first is the outer boundary.
static TopoDS_Face face_from_loops(const std::vector<TopoDS_Wire>& wires)
{
    if (wires.empty()) throw std::runtime_error("empty profile");
    if (!wires.empty() && !BRep_Tool::IsClosed(wires.back())) throw std::runtime_error("trailing edges do not close a loop");

    auto face_area = [](const TopoDS_Face& f) {
        GProp_GProps props;
        BRepGProp::SurfaceProperties(f, props);
        return props.Mass();
    };
    BRepBuilderAPI_MakeFace outer_only(wires.front());
    if (!outer_only.IsDone()) throw std::runtime_error("outer loop is not planar");
    const double outer_area = face_area(outer_only.Face());

    BRepBuilderAPI_MakeFace face_maker(wires.front());
    if (!face_maker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeFace did not complete");
    // A hole must wind against the outer loop or its area adds instead of
    // subtracting, and MakeFace::Add takes the wire as given. Rather than demand a
    // winding from the caller, add whichever orientation removes material.
    for (size_t i = 1; i < wires.size(); ++i) {
        BRepBuilderAPI_MakeFace trial(wires.front());
        trial.Add(wires[i]);
        if (!trial.IsDone()) throw std::runtime_error("hole loop is not planar");
        face_maker.Add(face_area(trial.Face()) < outer_area ? wires[i] : TopoDS::Wire(wires[i].Reversed()));
    }
    if (!face_maker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeFace did not complete");
    TopoDS_Face face = face_maker.Face();

    if (wires.size() > 1) {
        // Nothing above checks that a hole lies inside the outer loop; ShapeFix_Face
        // returns a Shell rather than a Face when the loops bound disjoint areas.
        ShapeFix_Face fixer(face);
        fixer.FixAddNaturalBoundMode() = 0;
        fixer.Perform();
        TopoDS_Shape fixed = fixer.Result();
        if (fixed.IsNull() || fixed.ShapeType() != TopAbs_FACE) throw std::runtime_error("a hole lies outside the outer loop");
        face = TopoDS::Face(fixed);
    }
    return face;
}

std::unique_ptr<TopoDS_Solid> make_extrude(
    const std::vector<TopoDS_Wire>& wires,
    double dx, double dy, double dz)
{
    // MakePrism accepts a zero vector and returns a degenerate solid.
    const gp_Vec dir(dx, dy, dz);
    if (dir.Magnitude() < Precision::Confusion()) throw std::runtime_error("direction is zero-length");
    TopoDS_Face face = face_from_loops(wires);
    BRepPrimAPI_MakePrism prism(face, dir);
    prism.Build();
    if (!prism.IsDone()) throw std::runtime_error("BRepPrimAPI_MakePrism did not complete");
    return to_solid(prism.Shape());
}

std::unique_ptr<TopoDS_Solid> make_revolve(
    const std::vector<TopoDS_Wire>& wires,
    double ox, double oy, double oz,
    double dx, double dy, double dz,
    double angle)
{
    const gp_Vec axis_vec(dx, dy, dz);
    if (axis_vec.Magnitude() < Precision::Confusion()) throw std::runtime_error("axis is zero-length");
    // MakeRevol takes an angle in [0, 2pi]; a negative angle turns the other way.
    if (std::abs(angle) < Precision::Angular() || std::abs(angle) > 2.0 * M_PI + Precision::Angular()) throw std::runtime_error("angle must be within (0, 2pi]");
    TopoDS_Face face = face_from_loops(wires);
    gp_Ax1 axis(gp_Pnt(ox, oy, oz), gp_Dir(axis_vec));
    if (angle < 0.0) axis.Reverse();
    BRepPrimAPI_MakeRevol revol(face, axis, std::abs(angle));
    revol.Build();
    if (!revol.IsDone()) throw std::runtime_error("BRepPrimAPI_MakeRevol did not complete");
    return to_solid(revol.Shape());
}

// Unified MakePipeShell wrapper.  Handles both single-profile sweep and
// multi-profile morphing sweep: each wire of `profile` is a section.
// `spine_wires` and, when orient == 3 (Auxiliary), `aux_spine` hold one wire.
std::unique_ptr<TopoDS_Solid> make_pipe_shell(
    const std::vector<TopoDS_Wire>& profile,
    const std::vector<TopoDS_Wire>& spine_wires,
    uint32_t orient,
    double ux, double uy, double uz,
    const std::vector<TopoDS_Wire>& aux_spine)
{
    if (profile.empty()) throw std::runtime_error("empty profile");
    if (spine_wires.size() != 1) throw std::runtime_error("spine edges do not connect into one wire");
    const TopoDS_Wire& spine = spine_wires.front();

    BRepOffsetAPI_MakePipeShell shell(spine);

    // Configure trihedron law.
    switch (orient) {
        case 0: {
            // Fixed: lock the trihedron to the spine-start frame.
            BRepAdaptor_CompCurve curve(spine);
            gp_Pnt start_pnt;
            gp_Vec start_tan;
            curve.D1(curve.FirstParameter(), start_pnt, start_tan);
            if (start_tan.Magnitude() < Precision::Confusion()) throw std::runtime_error("spine has no tangent at its start");
            gp_Dir tdir(start_tan);
            gp_Dir xref = (std::abs(tdir.X()) < 0.9) ? gp_Dir(1, 0, 0) : gp_Dir(0, 1, 0);
            gp_Ax2 fixed_ax2(start_pnt, tdir, xref);
            shell.SetMode(fixed_ax2);
            break;
        }
        case 1: {
            // Torsion: raw Frenet.
            shell.SetMode(true);
            break;
        }
        case 2: {
            // Up(v): fix the binormal direction.
            gp_Vec up_vec(ux, uy, uz);
            if (up_vec.Magnitude() < Precision::Confusion()) throw std::runtime_error("up vector is zero-length");
            shell.SetMode(gp_Dir(up_vec));
            break;
        }
        case 3: {
            // Auxiliary: build aux spine wire and use it for twist control.
            if (aux_spine.size() != 1) throw std::runtime_error("auxiliary spine edges do not connect into one wire");
            shell.SetMode(aux_spine.front(), true);
            break;
        }
        default: {
            shell.SetMode(true);
            break;
        }
    }

    for (const TopoDS_Wire& w : profile) shell.Add(w, false, false);

    shell.Build();
    if (!shell.IsDone()) throw std::runtime_error("BRepOffsetAPI_MakePipeShell did not complete");
    if (!shell.MakeSolid()) throw std::runtime_error("profile is not closed, so the sweep is a shell rather than a solid");
    return to_solid(shell.Shape());
}

// Loft (skin) a solid through a sequence of cross-section wires.
//
// `wires` are the sections; ≥2 required. Built via
// BRepOffsetAPI_ThruSections with isSolid=true (cap open ends with planar
// faces). `ruled=false` gives B-spline / C² smoothed interpolation through
// all sections; `ruled=true` gives per-panel ruled (straight-line) surfaces
// between adjacent sections. Both pass through every section wire exactly.
std::unique_ptr<TopoDS_Solid> make_loft(
    const std::vector<TopoDS_Wire>& wires,
    bool ruled)
{
    BRepOffsetAPI_ThruSections loft(
        /*isSolid=*/true,
        /*isRuled=*/ruled,
        Precision::Confusion());

    if (wires.size() < 2) throw std::runtime_error("need at least 2 sections");
    for (const TopoDS_Wire& w : wires) loft.AddWire(w);

    loft.Build();
    if (!loft.IsDone()) throw std::runtime_error("BRepOffsetAPI_ThruSections did not complete");
    return to_solid(loft.Shape());
}

// Sew (stitch) free faces into a single closed shell and upgrade it to a
// solid. BRepBuilderAPI_Sewing merges boundary edges that coincide within
// `tolerance`; the sewn result must contain exactly one closed shell —
// gaps (open shell), leftover free faces, or multiple disconnected shells
// all return nullptr. The solid is oriented with BRepLib::OrientClosedSolid
// so the enclosed volume is positive regardless of input face orientation.
// Sew faces into one shell without requiring it to be closed. Free boundary
// edges are retained; disconnected shells and stray faces are rejected.
std::unique_ptr<TopoDS_Shell> make_sewn_shell(
    const std::vector<TopoDS_Face>& faces, double tolerance)
{
    if (faces.empty()) throw std::runtime_error("no faces");
    if (!std::isfinite(tolerance) || tolerance <= 0.0) throw std::runtime_error("sewing tolerance must be positive and finite");
    BRepBuilderAPI_Sewing sewing(tolerance);
    for (const auto& face : faces) sewing.Add(face);
    sewing.Perform();
    const TopoDS_Shape& sewn = sewing.SewedShape();
    if (sewn.IsNull()) throw std::runtime_error("BRepBuilderAPI_Sewing produced no shape");
    TopoDS_Shell result;
    int shell_count = 0;
    for (TopExp_Explorer ex(sewn, TopAbs_SHELL); ex.More(); ex.Next()) {
        result = TopoDS::Shell(ex.Current());
        ++shell_count;
    }
    if (shell_count != 1) throw std::runtime_error("sewing must produce exactly one shell");
    int face_count = 0;
    for (TopExp_Explorer ex(sewn, TopAbs_FACE); ex.More(); ex.Next()) ++face_count;
    int shell_face_count = 0;
    for (TopExp_Explorer ex(result, TopAbs_FACE); ex.More(); ex.Next()) ++shell_face_count;
    if (face_count != shell_face_count) throw std::runtime_error("sewing produced stray faces outside the shell");
    if (!BRepCheck_Analyzer(result).IsValid()) throw std::runtime_error("sewn shell failed BRepCheck_Analyzer");
    return std::make_unique<TopoDS_Shell>(result);
}

std::unique_ptr<TopoDS_Solid> make_sewn_solid(
    const std::vector<TopoDS_Face>& faces,
    double tolerance)
{
    if (faces.empty()) throw std::runtime_error("no faces");
    BRepBuilderAPI_Sewing sewing(tolerance);
    for (const auto& f : faces) sewing.Add(f);
    sewing.Perform();
    const TopoDS_Shape& sewn = sewing.SewedShape();
    if (sewn.IsNull()) throw std::runtime_error("BRepBuilderAPI_Sewing produced no shape");
    // Partial sewing leaves stray faces beside the shell; requiring one closed shell rejects them.
    return solid_from_shell(sewn);
}

// Offset the given faces of `shape` by signed `offset` along their normals; a
// SHELL/compound result is upgraded so Rust always receives a TopAbs_SOLID.
std::unique_ptr<TopoDS_Solid> make_offset(
    const TopoDS_Solid& shape,
    const std::vector<TopoDS_Face>& faces,
    double offset,
    double tolerance,
    rust::Vec<uint64_t>& out_history)
{
    // Per-face offsets need the Intersection join; Arc rejects them.
    BRepOffset_MakeOffset offsetter;
    offsetter.Initialize(
        shape, /*offset=*/ 0.0, tolerance,
        /*mode=*/ BRepOffset_Skin,
        /*intersection=*/ true,
        /*selfInter=*/ false,
        /*join=*/ GeomAbs_Intersection);
    for (const TopoDS_Face& f : faces) offsetter.SetOffsetOnFace(f, offset);
    offsetter.MakeOffsetShape();
    if (!offsetter.IsDone()) throw std::runtime_error("BRepOffset_MakeOffset did not complete");
    TopoDS_Shape result = offsetter.Shape();
    if (result.IsNull()) throw std::runtime_error("BRepOffset_MakeOffset produced no shape");
    append_builder_subshape_history(offsetter, shape, result, TopAbs_FACE, out_history);
    append_builder_subshape_history(offsetter, shape, result, TopAbs_EDGE, out_history);
    append_builder_subshape_history(offsetter, shape, result, TopAbs_VERTEX, out_history);
    return solid_from_shell(result);
}

// Interpolate each column of `points` along its first index at uniform
// parameters and return the poles transposed, so applying this twice yields the
// tensor-product pole grid of a surface interpolating the grid in both
// directions. GeomAPI_Interpolate's periodic solve gives C^(degree-1) seams;
// the non-periodic interpolator picks independent end derivatives, so wrapping
// an open interpolation with SetUPeriodic would leave a C^0 seam.
static NCollection_Array2<gp_Pnt> interpolate_columns(
    const NCollection_Array2<gp_Pnt>& points, bool periodic, Handle(Geom_BSplineCurve)& sample)
{
    const int n = points.NbRows(), m = points.NbColumns();
    Handle(NCollection_HArray1<double>) params = new NCollection_HArray1<double>(1, n + periodic);
    for (int k = 1; k <= params->Length(); ++k) params->SetValue(k, double(k - 1) / n);
    NCollection_Array2<gp_Pnt> poles;
    for (int j = 1; j <= m; ++j) {
        Handle(NCollection_HArray1<gp_Pnt>) column = new NCollection_HArray1<gp_Pnt>(1, n);
        for (int i = 1; i <= n; ++i) column->SetValue(i, points(i, j));
        GeomAPI_Interpolate interp(column, params, periodic, Precision::Confusion());
        interp.Perform();
        if (!interp.IsDone()) throw std::runtime_error("GeomAPI_Interpolate did not complete");
        sample = interp.Curve();
        if (j == 1) poles.Resize(1, m, 1, sample->NbPoles(), false);
        for (int i = 1; i <= sample->NbPoles(); ++i) poles.SetValue(j, i, sample->Pole(i));
    }
    return poles;
}

std::unique_ptr<TopoDS_Solid> make_bspline_solid(
    rust::Slice<const double> coords,
    uint32_t nu, uint32_t nv,
    bool u_periodic, bool v_periodic)
{
    if (u_periodic && !v_periodic) throw std::runtime_error("a U-periodic grid needs a periodic V; only open U ends are capped");

    NCollection_Array2<gp_Pnt> grid(1, nu, 1, nv);
    for (int i = 1; i <= int(nu); ++i) {
        for (int j = 1; j <= int(nv); ++j) {
            const double* p = &coords[(size_t(i - 1) * nv + (j - 1)) * 3];
            grid.SetValue(i, j, gp_Pnt(p[0], p[1], p[2]));
        }
    }
    Handle(Geom_BSplineCurve) u_sample, v_sample;
    NCollection_Array2<gp_Pnt> poles = interpolate_columns(interpolate_columns(grid, u_periodic, u_sample), v_periodic, v_sample);
    Handle(Geom_BSplineSurface) surface = new Geom_BSplineSurface(
        poles, u_sample->Knots(), v_sample->Knots(), u_sample->Multiplicities(), v_sample->Multiplicities(),
        u_sample->Degree(), v_sample->Degree(), u_periodic, v_periodic);

    BRepBuilderAPI_MakeFace face_maker(surface, Precision::Confusion());
    if (!face_maker.IsDone()) throw std::runtime_error("BRepBuilderAPI_MakeFace did not complete");
    TopoDS_Face side = face_maker.Face();

    // Open in both directions: the solid is the side the normal du x dv points to.
    if (!u_periodic && !v_periodic) {
        double u1, u2, v1, v2;
        surface->Bounds(u1, u2, v1, v2);
        gp_Pnt p;
        gp_Vec du, dv;
        surface->D1((u1 + u2) / 2, (v1 + v2) / 2, p, du, dv);
        gp_Vec n = du.Crossed(dv);
        if (n.Magnitude() < Precision::Confusion()) throw std::runtime_error("degenerate normal at the middle of the surface");
        Bnd_Box box;
        BRepBndLib::Add(side, box);
        BRepPrimAPI_MakeHalfSpace maker(side, p.Translated(n.Normalized() * (1e-3 * std::sqrt(box.SquareExtent()))));
        return std::make_unique<TopoDS_Solid>(maker.Solid());
    }

    // Cap each open U end with a plane on the side face's own boundary edge; the
    // seam edges are skipped, so a torus is the side face alone.
    BRep_Builder builder;
    TopoDS_Shell shell;
    builder.MakeShell(shell);
    builder.Add(shell, side);
    for (TopExp_Explorer ex(side, TopAbs_EDGE); ex.More(); ex.Next()) {
        const TopoDS_Edge& edge = TopoDS::Edge(ex.Current());
        if (BRep_Tool::IsClosed(edge, side)) continue;
        BRepBuilderAPI_MakeFace cap_maker(BRepBuilderAPI_MakeWire(edge).Wire(), /*OnlyPlane=*/true);
        if (!cap_maker.IsDone()) throw std::runtime_error("could not cap the U boundaries");
        TopoDS_Face cap = cap_maker.Face();
        // The shared edge must run opposite ways in the two faces.
        if (TopExp_Explorer(cap, TopAbs_EDGE).Current().Orientation() == edge.Orientation()) cap.Reverse();
        builder.Add(shell, cap);
    }
    return solid_from_shell(shell);
}


// ==================== Exact OCCT HLR ====================
// One algorithm pass computes all edge classes for a drawing view.
static void append_hlr_edges(TopoDS_Shape compound, std::vector<TopoDS_Edge>& edges, double tolerance)
{
    if (compound.IsNull()) return;
    if (!BRepLib::BuildCurves3d(compound, tolerance))
        throw std::runtime_error("OCCT HLR result could not reconstruct exact 3D edge curves");
    for (TopExp_Explorer it(compound, TopAbs_EDGE); it.More(); it.Next())
        edges.push_back(TopoDS::Edge(it.Current()));
}
void solid_section(
    const TopoDS_Solid& solid,
    double ox,double oy,double oz,
    double nx,double ny,double nz,
    double tolerance,
    std::vector<TopoDS_Edge>& edges)
{
    if (solid.IsNull()) throw std::runtime_error("section input solid is null");
    if (!std::isfinite(tolerance) || tolerance <= 0.0)
        throw std::runtime_error("section tolerance must be finite and positive");
    if (!std::isfinite(ox) || !std::isfinite(oy) || !std::isfinite(oz)
        || !std::isfinite(nx) || !std::isfinite(ny) || !std::isfinite(nz))
        throw std::runtime_error("section plane must be finite");
    gp_Pln plane(gp_Pnt(ox,oy,oz), gp_Dir(nx,ny,nz));
    BRepAlgoAPI_Section section(solid, plane, Standard_False);
    section.SetFuzzyValue(tolerance);
    section.Approximation(Standard_False);
    section.ComputePCurveOn1(Standard_False);
    section.Build();
    if (!section.IsDone())
        throw std::runtime_error("OCCT BRepAlgoAPI_Section did not complete");
    if (section.Shape().IsNull()) return;
    for (TopExp_Explorer it(section.Shape(), TopAbs_EDGE); it.More(); it.Next()) {
        TopoDS_Edge edge = TopoDS::Edge(it.Current());
        if (!BRepLib::BuildCurve3d(edge, tolerance))
            throw std::runtime_error("OCCT section edge has no reconstructable exact 3D curve");
        edges.push_back(edge);
    }
}

void solid_hlr(
    const TopoDS_Solid& solid,
    double ox,double oy,double oz,
    double dx,double dy,double dz,
    double rx,double ry,double rz,
    double tolerance,
    std::vector<TopoDS_Edge>& visible,
    std::vector<TopoDS_Edge>& hidden,
    std::vector<TopoDS_Edge>& outline)
{
    if (solid.IsNull()) throw std::runtime_error("HLR input solid is null");
    if (!std::isfinite(tolerance) || tolerance <= 0.0) throw std::runtime_error("HLR tolerance must be finite and positive");
    gp_Dir direction(dx,dy,dz);
    gp_Dir right(rx,ry,rz);
    if (std::abs(direction.Dot(right)) > 1.0e-8)
        throw std::runtime_error("HLR right vector must be perpendicular to view direction");
    gp_Ax2 projection(gp_Pnt(ox,oy,oz), direction, right);
    HLRAlgo_Projector projector(projection);
    occ::handle<HLRBRep_Algo> algorithm = new HLRBRep_Algo();
    algorithm->Add(solid);
    algorithm->Projector(projector);
    algorithm->Update();
    algorithm->DataStructure()->Tolerance(static_cast<float>(tolerance));
    algorithm->Hide();
    HLRBRep_HLRToShape result(algorithm);
    append_hlr_edges(result.VCompound(), visible, tolerance);
    append_hlr_edges(result.Rg1LineVCompound(), visible, tolerance);
    append_hlr_edges(result.RgNLineVCompound(), visible, tolerance);
    append_hlr_edges(result.HCompound(), hidden, tolerance);
    append_hlr_edges(result.Rg1LineHCompound(), hidden, tolerance);
    append_hlr_edges(result.RgNLineHCompound(), hidden, tolerance);
    append_hlr_edges(result.OutLineHCompound(), hidden, tolerance);
    append_hlr_edges(result.OutLineVCompound(), outline, tolerance);
}

// ==================== Streambuf bridges (ffi.cpp-internal) ====================

// std::streambuf subclass that reads from a Rust `dyn Read` via FFI callback
class RustReadStreambuf : public std::streambuf {
public:
    explicit RustReadStreambuf(RustReader& reader) : reader_(reader) {}

protected:
    int_type underflow() override {
        rust::Slice<uint8_t> slice(
            reinterpret_cast<uint8_t*>(buf_), sizeof(buf_));
        size_t n = rust_reader_read(reader_, slice);
        if (n == 0) return traits_type::eof();
        setg(buf_, buf_, buf_ + n);
        return traits_type::to_int_type(*gptr());
    }

    // Override to keep the vtable slot resolved within this TU instead of
    // referencing `std::basic_streambuf<char>::seekpos`, whose mangling depends
    // on `std::fpos<mbstate_t>` — and `mbstate_t` is a typedef to the internal
    // `_Mbstatet` on gcc 15 mingw but a different name on gcc 14, so the
    // external symbol fails to resolve when the prebuilt ships gcc 14
    // libstdc++.a but downstream links with gcc 15.
    pos_type seekpos(pos_type, std::ios_base::openmode = std::ios_base::in | std::ios_base::out) override {
        return pos_type(off_type(-1));
    }

private:
    RustReader& reader_;
    char buf_[8192];
};

// std::streambuf subclass that writes to a Rust `dyn Write` via FFI callback
class RustWriteStreambuf : public std::streambuf {
public:
    explicit RustWriteStreambuf(RustWriter& writer) : writer_(writer) {}

    ~RustWriteStreambuf() override {
        sync();
    }

protected:
    int_type overflow(int_type ch) override {
        if (ch != traits_type::eof()) {
            buf_[pos_++] = static_cast<char>(ch);
            if (pos_ >= sizeof(buf_)) {
                if (!flush_buf()) return traits_type::eof();
            }
        }
        return ch;
    }

    std::streamsize xsputn(const char* s, std::streamsize count) override {
        std::streamsize written = 0;
        while (written < count) {
            std::streamsize space = sizeof(buf_) - pos_;
            std::streamsize chunk = std::min(count - written, space);
            std::memcpy(buf_ + pos_, s + written, chunk);
            pos_ += static_cast<size_t>(chunk);
            written += chunk;
            if (pos_ >= sizeof(buf_)) {
                if (!flush_buf()) return written;
            }
        }
        return written;
    }

    int sync() override {
        return flush_buf() ? 0 : -1;
    }

    // See RustReadStreambuf::seekpos — same gcc 14/15 `_Mbstatet` mangling fix.
    pos_type seekpos(pos_type, std::ios_base::openmode = std::ios_base::in | std::ios_base::out) override {
        return pos_type(off_type(-1));
    }

private:
    bool flush_buf() {
        if (pos_ == 0) return true;
        rust::Slice<const uint8_t> slice(
            reinterpret_cast<const uint8_t*>(buf_), pos_);
        size_t n = rust_writer_write(writer_, slice);
        if (n < pos_) return false;
        pos_ = 0;
        return true;
    }

    RustWriter& writer_;
    char buf_[8192];
    size_t pos_ = 0;
};



static std::unique_ptr<std::vector<TopoDS_Shell>> shells_of(const TopoDS_Shape& shape) {
    auto out = std::make_unique<std::vector<TopoDS_Shell>>();
    // TopExp_Explorer enumerates sub-shapes; explicitly retain the root when
    // the BREP document itself is a shell.
    if (shape.ShapeType() == TopAbs_SHELL) {
        out->push_back(TopoDS::Shell(shape));
        return out;
    }
    for (TopExp_Explorer ex(shape, TopAbs_SHELL); ex.More(); ex.Next()) {
        out->push_back(TopoDS::Shell(ex.Current()));
    }
    return out;
}

std::unique_ptr<std::vector<TopoDS_Shell>> read_brep_shell_stream(
    rust::Slice<const uint8_t> data)
{
    // BinTools::Read seeks backwards to resolve shared sub-shapes.
    std::istringstream iss(
        std::string(reinterpret_cast<const char*>(data.data()), data.size()));
    TopoDS_Shape shape;
    try {
        BinTools::Read(shape, iss);
    } catch (const Standard_Failure& f) {
        throw std::runtime_error(std::string("BinTools::Read failed: ") + f.what());
    }
    if (shape.IsNull()) throw std::runtime_error("BinTools::Read produced no shape");
    auto shells = shells_of(shape);
    if (shells->empty()) throw std::runtime_error("BREP contains no shells");
    return shells;
}

static TopoDS_Shape read_brep_shape_for_topology(rust::Slice<const uint8_t> data) {
    std::istringstream iss(std::string(reinterpret_cast<const char*>(data.data()), data.size()));
    TopoDS_Shape shape;
    try { BinTools::Read(shape, iss); }
    catch (const Standard_Failure& f) {
        throw std::runtime_error(std::string("BinTools::Read failed: ") + f.what());
    }
    if (shape.IsNull()) throw std::runtime_error("BinTools::Read produced no shape");
    return shape;
}
static void map_topology_with_root(
    const TopoDS_Shape& root, TopAbs_ShapeEnum kind,
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>& mapped)
{
    if (root.ShapeType() == kind) mapped.Add(root);
    TopExp::MapShapes(root, kind, mapped);
}
std::unique_ptr<TopoDS_Shape> shape_from_solid(const TopoDS_Solid& solid) {
    if (solid.IsNull()) throw std::runtime_error("cannot wrap a null solid");
    return std::make_unique<TopoDS_Shape>(solid);
}
std::unique_ptr<TopoDS_Shape> shape_from_shell(const TopoDS_Shell& shell) {
    if (shell.IsNull()) throw std::runtime_error("cannot wrap a null shell");
    return std::make_unique<TopoDS_Shape>(shell);
}
std::unique_ptr<TopoDS_Shape> shape_from_face(const TopoDS_Face& face) {
    if (face.IsNull()) throw std::runtime_error("cannot wrap a null face");
    return std::make_unique<TopoDS_Shape>(face);
}
std::unique_ptr<TopoDS_Shape> shape_from_wire(const TopoDS_Wire& wire) {
    if (wire.IsNull()) throw std::runtime_error("cannot wrap a null wire");
    return std::make_unique<TopoDS_Shape>(wire);
}
std::unique_ptr<TopoDS_Shape> shape_from_edge(const TopoDS_Edge& edge) {
    if (edge.IsNull()) throw std::runtime_error("cannot wrap a null edge");
    return std::make_unique<TopoDS_Shape>(edge);
}
std::unique_ptr<TopoDS_Shape> shape_from_vertex(const TopoDS_Vertex& vertex) {
    if (vertex.IsNull()) throw std::runtime_error("cannot wrap a null vertex");
    return std::make_unique<TopoDS_Shape>(vertex);
}
std::unique_ptr<TopoDS_Shape> read_brep_root(rust::Slice<const uint8_t> data) {
    return std::make_unique<TopoDS_Shape>(read_brep_shape_for_topology(data));
}
std::unique_ptr<std::vector<TopoDS_Shape>> shape_children(const TopoDS_Shape& shape) {
    auto out = std::make_unique<std::vector<TopoDS_Shape>>();
    for (TopoDS_Iterator it(shape, Standard_True, Standard_True); it.More(); it.Next()) {
        out->push_back(it.Value());
    }
    return out;
}
int32_t generic_shape_kind(const TopoDS_Shape& shape) {
    return static_cast<int32_t>(shape.ShapeType());
}
uint64_t generic_shape_tshape_id(const TopoDS_Shape& shape) {
    return shape.IsNull() ? 0 : reinterpret_cast<uint64_t>(shape.TShape().get());
}
int32_t generic_shape_orientation(const TopoDS_Shape& shape) {
    return shape.IsNull() ? -1 : static_cast<int32_t>(shape.Orientation());
}
rust::Vec<double> generic_shape_location(const TopoDS_Shape& shape) {
    rust::Vec<double> out;
    if (shape.IsNull()) return out;
    const gp_Trsf transform = shape.Location().Transformation();
    for (int row = 1; row <= 3; ++row) {
        for (int column = 1; column <= 4; ++column) {
            out.push_back(transform.Value(row, column));
        }
    }
    return out;
}
bool generic_shape_is_valid(const TopoDS_Shape& shape) {
    return !shape.IsNull() && BRepCheck_Analyzer(shape).IsValid();
}
std::unique_ptr<TopoDS_Shape> clone_shape_handle(const TopoDS_Shape& shape) {
    return std::make_unique<TopoDS_Shape>(shape);
}
static void require_shape_kind(const TopoDS_Shape& shape, TopAbs_ShapeEnum expected, const char* label) {
    if (shape.IsNull() || shape.ShapeType() != expected) {
        throw std::runtime_error(std::string("shape is not a ") + label);
    }
}
std::unique_ptr<TopoDS_Solid> shape_as_solid(const TopoDS_Shape& shape) {
    require_shape_kind(shape, TopAbs_SOLID, "solid");
    return std::make_unique<TopoDS_Solid>(TopoDS::Solid(shape));
}
std::unique_ptr<TopoDS_Shell> shape_as_shell(const TopoDS_Shape& shape) {
    require_shape_kind(shape, TopAbs_SHELL, "shell");
    return std::make_unique<TopoDS_Shell>(TopoDS::Shell(shape));
}
std::unique_ptr<TopoDS_Face> shape_as_face(const TopoDS_Shape& shape) {
    require_shape_kind(shape, TopAbs_FACE, "face");
    return std::make_unique<TopoDS_Face>(TopoDS::Face(shape));
}
std::unique_ptr<TopoDS_Wire> shape_as_wire(const TopoDS_Shape& shape) {
    require_shape_kind(shape, TopAbs_WIRE, "wire");
    return std::make_unique<TopoDS_Wire>(TopoDS::Wire(shape));
}
std::unique_ptr<TopoDS_Edge> shape_as_edge(const TopoDS_Shape& shape) {
    require_shape_kind(shape, TopAbs_EDGE, "edge");
    return std::make_unique<TopoDS_Edge>(TopoDS::Edge(shape));
}
std::unique_ptr<TopoDS_Vertex> shape_as_vertex(const TopoDS_Shape& shape) {
    require_shape_kind(shape, TopAbs_VERTEX, "vertex");
    return std::make_unique<TopoDS_Vertex>(TopoDS::Vertex(shape));
}

void write_brep_shape(const TopoDS_Shape& shape, RustWriter& writer) {
    if (shape.IsNull()) throw std::runtime_error("cannot write a null OCCT shape");
    RustWriteStreambuf sbuf(writer);
    std::ostream os(&sbuf);
    BinTools::Write(shape, os, false, false, BinTools_FormatVersion_CURRENT);
    if (!os.good()) throw std::runtime_error("generic BREP stream write failed");
}

std::unique_ptr<std::vector<TopoDS_Face>> read_brep_face_stream(rust::Slice<const uint8_t> data) {
    const TopoDS_Shape shape = read_brep_shape_for_topology(data);
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> mapped;
    map_topology_with_root(shape, TopAbs_FACE, mapped);
    auto out = std::make_unique<std::vector<TopoDS_Face>>();
    out->reserve(mapped.Extent());
    for (int i = 1; i <= mapped.Extent(); ++i) out->push_back(TopoDS::Face(mapped(i)));
    if (out->empty()) throw std::runtime_error("BREP contains no faces");
    return out;
}
std::unique_ptr<std::vector<TopoDS_Edge>> read_brep_edge_stream(rust::Slice<const uint8_t> data) {
    const TopoDS_Shape shape = read_brep_shape_for_topology(data);
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> mapped;
    map_topology_with_root(shape, TopAbs_EDGE, mapped);
    auto out = std::make_unique<std::vector<TopoDS_Edge>>();
    out->reserve(mapped.Extent());
    for (int i = 1; i <= mapped.Extent(); ++i) out->push_back(TopoDS::Edge(mapped(i)));
    if (out->empty()) throw std::runtime_error("BREP contains no edges");
    return out;
}
std::unique_ptr<std::vector<TopoDS_Wire>> read_brep_wire_stream(rust::Slice<const uint8_t> data) {
    const TopoDS_Shape shape = read_brep_shape_for_topology(data);
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> mapped;
    map_topology_with_root(shape, TopAbs_WIRE, mapped);
    auto out = std::make_unique<std::vector<TopoDS_Wire>>();
    out->reserve(mapped.Extent());
    for (int i = 1; i <= mapped.Extent(); ++i) out->push_back(TopoDS::Wire(mapped(i)));
    if (out->empty()) throw std::runtime_error("BREP contains no wires");
    return out;
}
std::unique_ptr<std::vector<TopoDS_Vertex>> read_brep_vertex_stream(rust::Slice<const uint8_t> data) {
    const TopoDS_Shape shape = read_brep_shape_for_topology(data);
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> mapped;
    map_topology_with_root(shape, TopAbs_VERTEX, mapped);
    auto out = std::make_unique<std::vector<TopoDS_Vertex>>();
    out->reserve(mapped.Extent());
    for (int i = 1; i <= mapped.Extent(); ++i) out->push_back(TopoDS::Vertex(mapped(i)));
    if (out->empty()) throw std::runtime_error("BREP contains no vertices");
    return out;
}

rust::Vec<double> read_brep_vertex_points(rust::Slice<const uint8_t> data) {
    const TopoDS_Shape shape = read_brep_shape_for_topology(data);
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> mapped;
    map_topology_with_root(shape, TopAbs_VERTEX, mapped);
    rust::Vec<double> points;
    points.reserve(static_cast<size_t>(mapped.Extent()) * 3);
    for (int i = 1; i <= mapped.Extent(); ++i) {
        const gp_Pnt p = BRep_Tool::Pnt(TopoDS::Vertex(mapped(i)));
        points.push_back(p.X()); points.push_back(p.Y()); points.push_back(p.Z());
    }
    if (points.empty()) throw std::runtime_error("BREP contains no vertices");
    return points;
}
std::unique_ptr<std::vector<TopoDS_Solid>> read_brep_stream(
    rust::Slice<const uint8_t> data, size_t& out_consumed)
{
    // istringstream because BinTools::Read seeks backwards to shared sub-shapes.
    std::istringstream iss(
        std::string(reinterpret_cast<const char*>(data.data()), data.size()));

    TopoDS_Shape shape;
    try {
        BinTools::Read(shape, iss);
    } catch (const Standard_Failure& f) {
        // OCCT raises this one without a message; out_consumed stays untouched.
        throw std::runtime_error(std::string("BinTools::Read failed: ") + f.what());
    }
    if (shape.IsNull()) throw std::runtime_error("BinTools::Read produced no shape");

    // clear() is load-bearing: a payload read to its last byte leaves eofbit set, and
    // tellg()'s sentry then turns that into failbit and returns -1.
    iss.clear();
    out_consumed = static_cast<size_t>(iss.tellg());
    return solids_of(shape);
}

void write_brep_stream(const std::vector<TopoDS_Solid>& solids, RustWriter& writer) {
    RustWriteStreambuf sbuf(writer);
    std::ostream os(&sbuf);
    // Without triangles: a stored triangulation tightens BRepBndLib boxes after a read.
    BinTools::Write(compound_of(solids), os, false, false, BinTools_FormatVersion_CURRENT);
    if (!os.good()) throw std::runtime_error("stream write failed");
}

void write_brep_shell_stream(const std::vector<TopoDS_Shell>& shells, RustWriter& writer) {
    if (shells.empty()) throw std::runtime_error("cannot write an empty shell collection");
    RustWriteStreambuf sbuf(writer);
    std::ostream os(&sbuf);
    BinTools::Write(shell_compound_of(shells), os, false, false, BinTools_FormatVersion_CURRENT);
    if (!os.good()) throw std::runtime_error("shell stream write failed");
}

} // namespace cadrum

#include <StepVisual_OverRidingStyledItem.hxx>
#include <StepShape_ShapeRepresentation.hxx>
#include <Transfer_TransientProcess.hxx>
#include <Interface_Graph.hxx>
#include <Interface_EntityIterator.hxx>
#include <Quantity_Color.hxx>
#include <NCollection_Sequence.hxx>
#include <STEPConstruct.hxx>
#include <STEPConstruct_Styles.hxx>
#include <STEPConstruct_RenderingProperties.hxx>
#include <StepVisual_MechanicalDesignGeometricPresentationRepresentation.hxx>
#include <StepVisual_StyledItem.hxx>
#include <StepVisual_Colour.hxx>
#include <StepVisual_ColourRgb.hxx>
#include <StepRepr_RepresentationContext.hxx>
#include <StepData_StepModel.hxx>
#include <Transfer_FinderProcess.hxx>
#include <Transfer_TransientListBinder.hxx>
#include <TransferBRep.hxx>
#include <TransferBRep_ShapeMapper.hxx>
#include <XSControl_WorkSession.hxx>
#include <XSControl_TransferWriter.hxx>
#include <StepShape_ShapeDefinitionRepresentation.hxx>
#include <StepRepr_PropertyDefinition.hxx>
#include <StepBasic_ProductDefinition.hxx>
#include <StepBasic_ProductDefinitionFormation.hxx>
#include <StepBasic_Product.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <NCollection_Map.hxx>
#include <NCollection_DataMap.hxx>
#include <TCollection_AsciiString.hxx>
#include <optional>

namespace cadrum {

// IsOverriden in STEPCAFControl_Reader.cxx: a root style yields only to another root style.
static bool is_overridden(const Interface_Graph& graph, const Handle(StepVisual_StyledItem)& style, bool root)
{
    for (Interface_EntityIterator it = graph.Sharings(style); it.More(); it.Next()) {
        Handle(StepVisual_OverRidingStyledItem) over = Handle(StepVisual_OverRidingStyledItem)::DownCast(it.Value());
        if (over.IsNull()) continue;
        if (!root) return true;
        Handle(Standard_Transient) item = over->ItemAP242().Value();
        if (!item.IsNull() && item->IsKind(STANDARD_TYPE(StepShape_ShapeRepresentation))) return true;
    }
    return false;
}

// SetStyle in STEPCAFControl_Reader.cxx reduced to surface colors, the only ones cadrum keeps.
// Instances share their TShape with the part, so component styles need no instance lookup.
static void paint(const STEPConstruct_Styles& styles, const Handle(StepVisual_StyledItem)& style,
                  std::vector<std::pair<TopoDS_Shape, Quantity_Color>>& painted)
{
    if (style.IsNull()) return;
    Handle(StepVisual_OverRidingStyledItem) over = Handle(StepVisual_OverRidingStyledItem)::DownCast(style);
    if (!over.IsNull()) paint(styles, over->OverRiddenStyle(), painted);

    Handle(StepVisual_Colour) surf, bound, curve;
    STEPConstruct_RenderingProperties props;
    bool component = false;
    styles.GetColors(style, surf, bound, curve, props, component);
    // Quantity_Color holds sRGB as stored, bypassing DecodeColor's sRGB-to-linear step.
    Quantity_Color color;
    Handle(StepVisual_ColourRgb) rgb = Handle(StepVisual_ColourRgb)::DownCast(surf);
    if (!rgb.IsNull()) {
        color.SetValues(rgb->Red(), rgb->Green(), rgb->Blue(), Quantity_TOC_RGB);
    } else {
        if (!surf.IsNull()) STEPConstruct_Styles::DecodeColor(surf, color);
        else if (props.IsDefined()) color = props.GetRGBAColor().GetRGB();
        else return;
        double r, g, b;
        color.Values(r, g, b, Quantity_TOC_sRGB);
        color.SetValues(r, g, b, Quantity_TOC_RGB);
    }

    const Handle(Transfer_TransientProcess)& tp = styles.TransientProcess();
    int index = tp->MapIndex(style->ItemAP242().Value());
    if (index <= 0) return;
    TopoDS_Shape shape = TransferBRep::ShapeResult(tp->MapItem(index));
    if (!shape.IsNull()) painted.emplace_back(shape, color);
}

// Face and solid keys share one map: a TShape* is unique across shape types. A color on a
// compound reaches its solids unless a solid has its own; it is not expanded onto faces.
static void collect_colors(
    const std::vector<std::pair<TopoDS_Shape, Quantity_Color>>& painted,
    std::unordered_map<uint64_t, std::array<float, 3>>& colorMap)
{
    std::unordered_map<uint64_t, std::array<float, 3>> inherited;
    for (const auto& [shape, color] : painted) {
        std::array<float, 3> rgb = {(float)color.Red(), (float)color.Green(), (float)color.Blue()};
        TopAbs_ShapeEnum type = shape.ShapeType();
        if (type == TopAbs_FACE || type == TopAbs_SOLID) {
            colorMap[reinterpret_cast<uint64_t>(shape.TShape().get())] = rgb;
            continue;
        }
        for (TopExp_Explorer ex(shape, TopAbs_SOLID); ex.More(); ex.Next()) {
            inherited[reinterpret_cast<uint64_t>(ex.Current().TShape().get())] = rgb;
        }
    }
    colorMap.insert(inherited.begin(), inherited.end());
}

// Size of one `unit` (a UnitsMethods_LengthUnit) in millimetres, OCCT's base length.
static double millimetres_per(uint8_t unit) {
    return UnitsMethods::GetLengthUnitScale(static_cast<UnitsMethods_LengthUnit>(unit), UnitsMethods_LengthUnit_Millimeter);
}

// Raw STEP topology transfer: no orphan sewing, no solid-only filtering.
std::unique_ptr<TopoDS_Shape> read_step_root(RustReader& reader, uint8_t unit) {
    STEPControl_Reader step_reader;
    RustReadStreambuf sbuf(reader);
    std::istream is(&sbuf);
    if (step_reader.ReadStream("stream", is) != IFSelect_RetDone)
        throw std::runtime_error("STEPControl_Reader could not read the stream");
    step_reader.SetSystemLengthUnit(millimetres_per(unit));
    if (step_reader.TransferRoots(Message_ProgressRange()) <= 0)
        throw std::runtime_error("STEP transfer produced no roots");
    TopoDS_Shape result = step_reader.OneShape();
    if (result.IsNull()) throw std::runtime_error("STEP transfer produced null topology");
    return std::make_unique<TopoDS_Shape>(result);
}

std::unique_ptr<TopoDS_Shell> wrap_step_face_as_shell(const TopoDS_Face& face) {
    if (face.IsNull()) throw std::runtime_error("cannot wrap null face");
    BRep_Builder builder;
    TopoDS_Shell shell;
    builder.MakeShell(shell);
    builder.Add(shell, face);
    if (!BRepCheck_Analyzer(shell).IsValid())
        throw std::runtime_error("single-face shell failed BRepCheck");
    return std::make_unique<TopoDS_Shell>(shell);
}

std::unique_ptr<std::vector<TopoDS_Solid>> read_step_color_stream(
    RustReader&          reader,
    uint8_t              unit,
    rust::Vec<uint64_t>& out_ids,
    rust::Vec<float>&    out_rgb)
{
    STEPControl_Reader step_reader;
    RustReadStreambuf sbuf(reader);
    std::istream is(&sbuf);
    if (step_reader.ReadStream("stream", is) != IFSelect_RetDone) throw std::runtime_error("STEPControl_Reader could not read the stream");
    step_reader.SetSystemLengthUnit(millimetres_per(unit));
    step_reader.TransferRoots(Message_ProgressRange());

    BRep_Builder builder;
    TopoDS_Compound compound;
    builder.MakeCompound(compound);
    for (int i = 1; i <= step_reader.NbShapes(); i++) {
        builder.Add(compound, step_reader.Shape(i));
    }

    // Root styles first, as leaf styles override them; a later style wins on the same shape.
    std::vector<std::pair<TopoDS_Shape, Quantity_Color>> painted;
    STEPConstruct_Styles styles(step_reader.WS());
    if (styles.LoadStyles()) {
        const Interface_Graph& graph = styles.Graph();
        for (int i = 1; i <= styles.NbRootStyles(); i++) {
            if (!is_overridden(graph, styles.RootStyle(i), true)) paint(styles, styles.RootStyle(i), painted);
        }
        for (int i = 1; i <= styles.NbStyles(); i++) {
            if (!is_overridden(graph, styles.Style(i), false)) paint(styles, styles.Style(i), painted);
        }
    }

    std::unordered_map<uint64_t, std::array<float, 3>> colorMap;
    collect_colors(painted, colorMap);

    // Recover Solids from disjoint shells / loose faces (#129); also remaps
    // colorMap keys for faces whose TShape* changed during sewing.
    TopoDS_Shape post = try_sew_orphan_faces(compound, &colorMap);

    // Walk the POST-processed shape so sewing's new TShape* are picked up, and
    // entries it no longer holds are dropped by not being reached.
    auto emit = [&](const TopoDS_Shape& sub) {
        uint64_t id = reinterpret_cast<uint64_t>(sub.TShape().get());
        auto it = colorMap.find(id);
        if (it == colorMap.end()) return;
        out_ids.push_back(id);
        out_rgb.push_back(it->second[0]);
        out_rgb.push_back(it->second[1]);
        out_rgb.push_back(it->second[2]);
    };
    for (TopExp_Explorer ex(post, TopAbs_FACE); ex.More(); ex.Next()) {
        emit(ex.Current());
    }
    for (TopExp_Explorer ex(post, TopAbs_SOLID); ex.More(); ex.Next()) {
        emit(ex.Current());
    }

    return solids_of(post);
}

// Convert XDE names to UTF-8 without passing through the process locale.
static std::string xde_label_name(const TDF_Label& label) {
    Handle(TDataStd_Name) name_attribute;
    if (!label.FindAttribute(TDataStd_Name::GetID(), name_attribute)) return {};
    const TCollection_ExtendedString& extended = name_attribute->Get();
    std::vector<char> utf8(static_cast<size_t>(extended.LengthOfCString()) + 1, '\0');
    Standard_PCharacter buffer = utf8.data();
    extended.ToUTF8CString(buffer);
    return std::string(utf8.data());
}

static bool find_xde_color(
    const TopoDS_Shape& shape,
    const Handle(XCAFDoc_ColorTool)& color_tool,
    Quantity_Color& color)
{
    // An occurrence-level style overrides the referred part definition.
    return color_tool->GetInstanceColor(shape, XCAFDoc_ColorSurf, color)
        || color_tool->GetInstanceColor(shape, XCAFDoc_ColorGen, color)
        || color_tool->GetColor(shape, XCAFDoc_ColorSurf, color)
        || color_tool->GetColor(shape, XCAFDoc_ColorGen, color);
}

// Read the color from the placed source shape, but key it by the independent
// copied instance shape. Reused XDE definitions can have different placements
// (and instance colors), so a shared definition TShape must never be the key.
static void emit_xde_color(
    const TopoDS_Shape& source_shape,
    const TopoDS_Shape& instance_shape,
    const Handle(XCAFDoc_ColorTool)& color_tool,
    rust::Vec<uint64_t>& out_color_ids,
    rust::Vec<float>& out_rgb)
{
    Quantity_Color color;
    if (!find_xde_color(source_shape, color_tool, color)) return;
    out_color_ids.push_back(reinterpret_cast<uint64_t>(instance_shape.TShape().get()));
    out_rgb.push_back(static_cast<float>(color.Red()));
    out_rgb.push_back(static_cast<float>(color.Green()));
    out_rgb.push_back(static_cast<float>(color.Blue()));
}

static uint32_t append_step_assembly_node(
    const TDF_Label& source_label,
    uint32_t parent_index,
    const TopLoc_Location& parent_location,
    bool is_component,
    const Handle(XCAFDoc_ColorTool)& color_tool,
    rust::Vec<StepAssemblyNodeData>& out_nodes,
    rust::Vec<uint32_t>& out_geometry_node_indices,
    rust::Vec<uint64_t>& out_color_ids,
    rust::Vec<float>& out_rgb,
    std::vector<TopoDS_Solid>& out_solids,
    std::vector<TDF_Label>& assembly_stack)
{
    TDF_Label definition_label = source_label;
    TopLoc_Location world_location = parent_location;
    if (is_component) {
        TDF_Label referred_label;
        if (!XCAFDoc_ShapeTool::GetReferredShape(source_label, referred_label) || referred_label.IsNull()) {
            throw std::runtime_error("STEP XDE assembly component has no referred definition");
        }
        definition_label = referred_label;
        // Component locations are relative to their containing assembly. Compose
        // each level exactly once while descending the occurrence tree.
        world_location = parent_location * XCAFDoc_ShapeTool::GetLocation(source_label);
    }

    const bool is_assembly = XCAFDoc_ShapeTool::IsAssembly(definition_label);
    if (is_assembly && std::any_of(assembly_stack.begin(), assembly_stack.end(),
            [&](const TDF_Label& ancestor) { return ancestor.IsEqual(definition_label); })) {
        throw std::runtime_error("STEP XDE contains a cyclic nested assembly reference");
    }

    std::string name = xde_label_name(source_label);
    if (name.empty() && is_component) name = xde_label_name(definition_label);
    if (name.empty()) name = is_assembly ? "Assembly" : "Part";

    const uint32_t node_index = static_cast<uint32_t>(out_nodes.size());
    StepAssemblyNodeData node;
    node.name = rust::String(name);
    node.parent_index = parent_index;
    node.is_assembly = is_assembly;
    out_nodes.push_back(std::move(node));

    if (is_assembly) {
        assembly_stack.push_back(definition_label);
        TDF_LabelSequence components;
        if (!XCAFDoc_ShapeTool::GetComponents(definition_label, components, false)) {
            assembly_stack.pop_back();
            throw std::runtime_error("STEP XDE assembly has no readable component sequence");
        }
        for (int index = 1; index <= components.Length(); ++index) {
            append_step_assembly_node(
                components.Value(index), node_index, world_location, true,
                color_tool, out_nodes, out_geometry_node_indices, out_color_ids, out_rgb, out_solids,
                assembly_stack);
        }
        assembly_stack.pop_back();
        return node_index;
    }

    TopoDS_Shape shape = XCAFDoc_ShapeTool::GetShape(definition_label);
    if (shape.IsNull()) return node_index;
    shape = shape.Moved(world_location);
    // Match the existing STEP reader's orphan-shell recovery for each part,
    // while keeping every recovered solid associated with its source part node.
    TopoDS_Shape recovered = try_sew_orphan_faces(shape, nullptr);
    for (TopExp_Explorer explorer(recovered, TopAbs_SOLID); explorer.More(); explorer.Next()) {
        const TopoDS_Solid source_solid = TopoDS::Solid(explorer.Current());

        // A component occurrence is a distinct model instance even when it
        // references the same XDE definition. Copy after placement so every
        // occurrence receives unique solid/face TShape identities while
        // retaining its world location.
        BRepBuilderAPI_Copy copier(source_solid, true, false);
        const TopoDS_Shape copied_shape = copier.Shape();
        if (copied_shape.IsNull() || copied_shape.ShapeType() != TopAbs_SOLID) {
            throw std::runtime_error("could not create an independent STEP component instance");
        }
        const TopoDS_Solid instance_solid = TopoDS::Solid(copied_shape);
        out_solids.push_back(instance_solid);
        out_geometry_node_indices.push_back(node_index);

        // Resolve colors against the placed source occurrence (so instance
        // overrides remain visible), then attach them to the copied topology.
        emit_xde_color(source_solid, instance_solid, color_tool, out_color_ids, out_rgb);
        std::vector<TopoDS_Face> source_faces;
        std::vector<TopoDS_Face> instance_faces;
        for (TopExp_Explorer face_explorer(source_solid, TopAbs_FACE); face_explorer.More(); face_explorer.Next()) {
            source_faces.push_back(TopoDS::Face(face_explorer.Current()));
        }
        for (TopExp_Explorer face_explorer(instance_solid, TopAbs_FACE); face_explorer.More(); face_explorer.Next()) {
            instance_faces.push_back(TopoDS::Face(face_explorer.Current()));
        }
        if (source_faces.size() != instance_faces.size()) {
            throw std::runtime_error("STEP component copy changed face topology ordering");
        }
        for (size_t face_index = 0; face_index < source_faces.size(); ++face_index) {
            emit_xde_color(source_faces[face_index], instance_faces[face_index],
                color_tool, out_color_ids, out_rgb);
        }
    }
    return node_index;
}

std::unique_ptr<std::vector<TopoDS_Solid>> read_step_assembly_stream(
    RustReader& reader,
    rust::Vec<StepAssemblyNodeData>& out_nodes,
    rust::Vec<uint32_t>& out_geometry_node_indices,
    rust::Vec<uint64_t>& out_color_ids,
    rust::Vec<float>& out_rgb)
{
    STEPCAFControl_Reader step_reader;
    step_reader.SetNameMode(true);
    step_reader.SetColorMode(true);
    RustReadStreambuf sbuf(reader);
    std::istream input(&sbuf);
    if (step_reader.ReadStream("stream", input) != IFSelect_RetDone) {
        throw std::runtime_error("STEPCAFControl_Reader could not read the stream");
    }

    Handle(TDocStd_Document) document;
    Handle(XCAFApp_Application) application = XCAFApp_Application::GetApplication();
    application->NewDocument("MDTV-XCAF", document);
    if (document.IsNull() || !step_reader.Transfer(document)) {
        throw std::runtime_error("STEPCAFControl_Reader could not transfer the XDE document");
    }

    Handle(XCAFDoc_ShapeTool) shape_tool = XCAFDoc_DocumentTool::ShapeTool(document->Main());
    Handle(XCAFDoc_ColorTool) color_tool = XCAFDoc_DocumentTool::ColorTool(document->Main());
    if (shape_tool.IsNull()) throw std::runtime_error("XDE document has no shape tool");
    if (color_tool.IsNull()) throw std::runtime_error("XDE document has no color tool");

    TDF_LabelSequence free_shapes;
    shape_tool->GetFreeShapes(free_shapes);
    if (free_shapes.IsEmpty()) throw std::runtime_error("STEP file contains no free XDE shapes");

    auto solids = std::make_unique<std::vector<TopoDS_Solid>>();
    const TopLoc_Location identity;
    const uint32_t no_parent = std::numeric_limits<uint32_t>::max();
    std::vector<TDF_Label> assembly_stack;
    for (int index = 1; index <= free_shapes.Length(); ++index) {
        append_step_assembly_node(
            free_shapes.Value(index), no_parent, identity, false, color_tool,
            out_nodes, out_geometry_node_indices, out_color_ids, out_rgb, *solids, assembly_stack);
    }
    return solids;
}

static void append_location_matrix(
    const TopLoc_Location& location,
    rust::Vec<double>& values)
{
    const gp_Trsf& transform = location.Transformation();
    for (int row = 1; row <= 3; ++row) {
        for (int column = 1; column <= 4; ++column) {
            values.push_back(transform.Value(row, column));
        }
    }
}

static uint32_t find_step_definition(
    const TDF_Label& label,
    const std::vector<TDF_Label>& definitions)
{
    for (size_t index = 0; index < definitions.size(); ++index) {
        if (definitions[index].IsEqual(label)) return static_cast<uint32_t>(index);
    }
    return std::numeric_limits<uint32_t>::max();
}

static void collect_xde_definition_color(
    const TopoDS_Shape& shape,
    const Handle(XCAFDoc_ColorTool)& color_tool,
    std::unordered_map<uint64_t, std::array<float, 3>>& colors)
{
    Quantity_Color color;
    if (!color_tool->GetColor(shape, XCAFDoc_ColorSurf, color)
        && !color_tool->GetColor(shape, XCAFDoc_ColorGen, color)) return;
    colors[reinterpret_cast<uint64_t>(shape.TShape().get())] = {
        static_cast<float>(color.Red()),
        static_cast<float>(color.Green()),
        static_cast<float>(color.Blue())
    };
}

static void emit_xde_definition_color(
    const TopoDS_Shape& shape,
    const std::unordered_map<uint64_t, std::array<float, 3>>& colors,
    rust::Vec<uint64_t>& out_color_ids,
    rust::Vec<float>& out_rgb)
{
    const uint64_t id = reinterpret_cast<uint64_t>(shape.TShape().get());
    const auto it = colors.find(id);
    if (it == colors.end()) return;
    out_color_ids.push_back(id);
    out_rgb.push_back(it->second[0]);
    out_rgb.push_back(it->second[1]);
    out_rgb.push_back(it->second[2]);
}

static void emit_xde_instance_color(
    const TopoDS_Shape& local_shape,
    const TopLoc_Location& world_location,
    uint32_t occurrence_index,
    const Handle(XCAFDoc_ColorTool)& color_tool,
    rust::Vec<StepAssemblyOccurrenceColorData>& out_colors)
{
    const TopoDS_Shape placed_shape = local_shape.Moved(world_location);
    Quantity_Color color;
    if (!color_tool->GetInstanceColor(placed_shape, XCAFDoc_ColorSurf, color)
        && !color_tool->GetInstanceColor(placed_shape, XCAFDoc_ColorGen, color)) return;
    StepAssemblyOccurrenceColorData entry;
    entry.occurrence_index = occurrence_index;
    entry.topology_id = reinterpret_cast<uint64_t>(local_shape.TShape().get());
    entry.r = static_cast<float>(color.Red());
    entry.g = static_cast<float>(color.Green());
    entry.b = static_cast<float>(color.Blue());
    out_colors.push_back(std::move(entry));
}

static uint32_t append_step_assembly_instance_node(
    const TDF_Label& source_label,
    uint32_t parent_index,
    const TopLoc_Location& parent_location,
    bool is_component,
    const Handle(XCAFDoc_ColorTool)& color_tool,
    rust::Vec<StepAssemblyDefinitionData>& out_definitions,
    rust::Vec<StepAssemblyOccurrenceData>& out_occurrences,
    rust::Vec<StepAssemblyOccurrenceColorData>& out_occurrence_colors,
    rust::Vec<uint64_t>& out_color_ids,
    rust::Vec<float>& out_rgb,
    std::vector<TopoDS_Solid>& out_solids,
    std::vector<TDF_Label>& definition_labels,
    std::vector<TopLoc_Location>& definition_locations,
    std::vector<TDF_Label>& assembly_stack)
{
    TDF_Label definition_label = source_label;
    TopLoc_Location world_location = parent_location;
    if (is_component) {
        TDF_Label referred_label;
        if (!XCAFDoc_ShapeTool::GetReferredShape(source_label, referred_label) || referred_label.IsNull()) {
            throw std::runtime_error("STEP XDE assembly component has no referred definition");
        }
        definition_label = referred_label;
        world_location = parent_location * XCAFDoc_ShapeTool::GetLocation(source_label);
    }

    const bool is_assembly = XCAFDoc_ShapeTool::IsAssembly(definition_label);
    if (is_assembly && std::any_of(assembly_stack.begin(), assembly_stack.end(),
            [&](const TDF_Label& ancestor) { return ancestor.IsEqual(definition_label); })) {
        throw std::runtime_error("STEP XDE contains a cyclic nested assembly reference");
    }

    std::string name = xde_label_name(source_label);
    if (name.empty() && is_component) name = xde_label_name(definition_label);
    if (name.empty()) name = is_assembly ? "Assembly" : "Part";

    StepAssemblyOccurrenceData occurrence;
    occurrence.name = rust::String(name);
    occurrence.parent_index = parent_index;
    occurrence.definition_id = std::numeric_limits<uint32_t>::max();
    occurrence.is_assembly = is_assembly;

    const uint32_t node_index = static_cast<uint32_t>(out_occurrences.size());

    if (is_assembly) {
        TopoDS_Shape assembly_shape = XCAFDoc_ShapeTool::GetShape(definition_label);
        if (!assembly_shape.IsNull()) {
            world_location = world_location * assembly_shape.Location();
        }
        append_location_matrix(world_location, occurrence.transform);
        out_occurrences.push_back(std::move(occurrence));

        assembly_stack.push_back(definition_label);
        TDF_LabelSequence components;
        if (!XCAFDoc_ShapeTool::GetComponents(definition_label, components, false)) {
            assembly_stack.pop_back();
            throw std::runtime_error("STEP XDE assembly has no readable component sequence");
        }
        for (int index = 1; index <= components.Length(); ++index) {
            append_step_assembly_instance_node(
                components.Value(index), node_index, world_location, true,
                color_tool, out_definitions, out_occurrences, out_occurrence_colors, out_color_ids, out_rgb,
                out_solids, definition_labels, definition_locations, assembly_stack);
        }
        assembly_stack.pop_back();
        return node_index;
    }

    TopoDS_Shape definition_shape = XCAFDoc_ShapeTool::GetShape(definition_label);
    if (definition_shape.IsNull()) {
        append_location_matrix(world_location, occurrence.transform);
        out_occurrences.push_back(std::move(occurrence));
        return node_index;
    }

    uint32_t definition_id = find_step_definition(definition_label, definition_labels);
    if (definition_id == std::numeric_limits<uint32_t>::max()) {
        const TopLoc_Location definition_location = definition_shape.Location();
        definition_shape.Location(TopLoc_Location());

        // Capture definition styles before sewing: Sewing can replace orphan
        // face TShapes, so carry their colors through its topology remap.
        std::unordered_map<uint64_t, std::array<float, 3>> definition_colors;
        for (TopExp_Explorer explorer(definition_shape, TopAbs_SOLID); explorer.More(); explorer.Next()) {
            collect_xde_definition_color(explorer.Current(), color_tool, definition_colors);
        }
        for (TopExp_Explorer explorer(definition_shape, TopAbs_FACE); explorer.More(); explorer.Next()) {
            collect_xde_definition_color(explorer.Current(), color_tool, definition_colors);
        }

        // Keep the original local B-Rep; no occurrence placement is baked into it.
        TopoDS_Shape recovered = try_sew_orphan_faces(definition_shape, &definition_colors);
        const uint32_t solid_start = static_cast<uint32_t>(out_solids.size());
        for (TopExp_Explorer explorer(recovered, TopAbs_SOLID); explorer.More(); explorer.Next()) {
            const TopoDS_Solid local_solid = TopoDS::Solid(explorer.Current());
            out_solids.push_back(local_solid);

            emit_xde_definition_color(local_solid, definition_colors, out_color_ids, out_rgb);
            for (TopExp_Explorer face_explorer(local_solid, TopAbs_FACE); face_explorer.More(); face_explorer.Next()) {
                const TopoDS_Face& face = TopoDS::Face(face_explorer.Current());
                emit_xde_definition_color(face, definition_colors, out_color_ids, out_rgb);
            }
        }

        StepAssemblyDefinitionData definition;
        std::string definition_name = xde_label_name(definition_label);
        if (definition_name.empty()) definition_name = name;
        definition.name = rust::String(definition_name);
        definition.solid_start = solid_start;
        definition.solid_count = static_cast<uint32_t>(out_solids.size()) - solid_start;
        definition_id = static_cast<uint32_t>(out_definitions.size());
        out_definitions.push_back(std::move(definition));
        definition_labels.push_back(definition_label);
        definition_locations.push_back(definition_location);
    }

    occurrence.definition_id = definition_id;
    world_location = world_location * definition_locations[definition_id];
    const StepAssemblyDefinitionData& definition = out_definitions[definition_id];
    for (uint32_t solid_index = definition.solid_start;
         solid_index < definition.solid_start + definition.solid_count; ++solid_index) {
        const TopoDS_Solid& local_solid = out_solids[solid_index];
        emit_xde_instance_color(local_solid, world_location, node_index, color_tool, out_occurrence_colors);
        for (TopExp_Explorer face_explorer(local_solid, TopAbs_FACE); face_explorer.More(); face_explorer.Next()) {
            emit_xde_instance_color(face_explorer.Current(), world_location, node_index, color_tool, out_occurrence_colors);
        }
    }
    append_location_matrix(world_location, occurrence.transform);
    out_occurrences.push_back(std::move(occurrence));
    return node_index;
}

std::unique_ptr<std::vector<TopoDS_Solid>> read_step_assembly_instances_stream(
    RustReader& reader,
    rust::Vec<StepAssemblyDefinitionData>& out_definitions,
    rust::Vec<StepAssemblyOccurrenceData>& out_occurrences,
    rust::Vec<StepAssemblyOccurrenceColorData>& out_occurrence_colors,
    rust::Vec<uint64_t>& out_color_ids,
    rust::Vec<float>& out_rgb)
{
    STEPCAFControl_Reader step_reader;
    step_reader.SetNameMode(true);
    step_reader.SetColorMode(true);
    RustReadStreambuf sbuf(reader);
    std::istream input(&sbuf);
    if (step_reader.ReadStream("stream", input) != IFSelect_RetDone) {
        throw std::runtime_error("STEPCAFControl_Reader could not read the stream");
    }

    Handle(TDocStd_Document) document;
    Handle(XCAFApp_Application) application = XCAFApp_Application::GetApplication();
    application->NewDocument("MDTV-XCAF", document);
    if (document.IsNull() || !step_reader.Transfer(document)) {
        throw std::runtime_error("STEPCAFControl_Reader could not transfer the XDE document");
    }

    Handle(XCAFDoc_ShapeTool) shape_tool = XCAFDoc_DocumentTool::ShapeTool(document->Main());
    Handle(XCAFDoc_ColorTool) color_tool = XCAFDoc_DocumentTool::ColorTool(document->Main());
    if (shape_tool.IsNull()) throw std::runtime_error("XDE document has no shape tool");
    if (color_tool.IsNull()) throw std::runtime_error("XDE document has no color tool");

    TDF_LabelSequence free_shapes;
    shape_tool->GetFreeShapes(free_shapes);
    if (free_shapes.IsEmpty()) throw std::runtime_error("STEP file contains no free XDE shapes");

    auto solids = std::make_unique<std::vector<TopoDS_Solid>>();
    std::vector<TDF_Label> definition_labels;
    std::vector<TopLoc_Location> definition_locations;
    std::vector<TDF_Label> assembly_stack;
    const TopLoc_Location identity;
    const uint32_t no_parent = std::numeric_limits<uint32_t>::max();
    for (int index = 1; index <= free_shapes.Length(); ++index) {
        append_step_assembly_instance_node(
            free_shapes.Value(index), no_parent, identity, false,
            color_tool, out_definitions, out_occurrences, out_occurrence_colors, out_color_ids, out_rgb,
            *solids, definition_labels, definition_locations, assembly_stack);
    }
    return solids;
}



// Copy of FindEntities in STEPCAFControl_Writer.cxx: falls back to the pieces a
// shape was split into during shape processing.
static void find_entities(const Handle(Transfer_FinderProcess)& fp, const TopoDS_Shape& shape,
                          NCollection_Sequence<Handle(StepRepr_RepresentationItem)>& items)
{
    TopLoc_Location loc;
    Handle(StepRepr_RepresentationItem) item = STEPConstruct::FindEntity(fp, shape, loc);
    if (!item.IsNull()) {
        items.Append(item);
        return;
    }
    Handle(Transfer_Binder) binder = fp->Find(TransferBRep::ShapeMapper(fp, shape));
    if (binder.IsNull()) return;
    Handle(Transfer_TransientListBinder) list = Handle(Transfer_TransientListBinder)::DownCast(binder);
    if (list.IsNull()) {
        for (TopoDS_Iterator it(shape); it.More(); it.Next()) {
            Handle(StepRepr_RepresentationItem) sub = STEPConstruct::FindEntity(fp, it.Value(), loc);
            if (!sub.IsNull()) items.Append(sub);
        }
        return;
    }
    for (int i = 1; i <= list->NbTransients(); i++) {
        Handle(StepRepr_RepresentationItem) sub = Handle(StepRepr_RepresentationItem)::DownCast(list->Transient(i));
        if (!sub.IsNull()) items.Append(sub);
    }
}

struct StyleWriter {
    STEPConstruct_Styles& styles;
    const std::unordered_map<uint64_t, Quantity_Color>& colors;
    NCollection_Map<TopoDS_Shape, TopTools_ShapeMapHasher> seen;
    // Instances of one definition resolve to the same item, which takes one style.
    NCollection_Map<Handle(Standard_Transient)> styled;
    NCollection_DataMap<TCollection_AsciiString, Handle(Standard_Transient)> dpdcs;
    NCollection_DataMap<gp_Pnt, Handle(Standard_Transient)> rgbs;

    // MakeSTEPStyles in STEPCAFControl_Writer.cxx for a visible, non-component shape
    // with surface colors only: a style on a solid overrides into its faces.
    void walk(const TopoDS_Shape& shape, const Handle(StepVisual_StyledItem)& over, const Quantity_Color* inherit) {
        if (!seen.Add(shape)) return;
        std::optional<Quantity_Color> color;
        if (inherit) color = *inherit;
        TopAbs_ShapeEnum type = shape.ShapeType();
        if (type == TopAbs_SOLID || type == TopAbs_FACE) {
            auto it = colors.find(reinterpret_cast<uint64_t>(shape.TShape().get()));
            if (it != colors.end()) color = it->second;
        }
        Handle(StepVisual_StyledItem) style = over;
        bool own = color.has_value();
        if (own && type != TopAbs_COMPOUND) {
            // EncodeColor gamma-shifts COLOUR_RGB, so it only writes 0/1 colors: the eight
            // pre-defined ones, which gamma leaves unchanged.
            gp_Pnt key(color->Red(), color->Green(), color->Blue());
            auto unit = [](double c) { return c == 0.0 || c == 1.0; };
            Handle(Standard_Transient) surf;
            if (unit(key.X()) && unit(key.Y()) && unit(key.Z())) {
                surf = STEPConstruct_Styles::EncodeColor(*color, dpdcs, rgbs);
            } else if (!rgbs.Find(key, surf)) {
                Handle(StepVisual_ColourRgb) rgb = new StepVisual_ColourRgb;
                rgb->Init(new TCollection_HAsciiString(""), key.X(), key.Y(), key.Z());
                surf = *rgbs.Bound(key, rgb);
            }
            NCollection_Sequence<Handle(StepRepr_RepresentationItem)> items;
            find_entities(styles.FinderProcess(), shape, items);
            for (const Handle(StepRepr_RepresentationItem)& item : items) {
                own = false;
                if (!styled.Add(item)) continue;
                Handle(StepVisual_PresentationStyleAssignment) psa =
                    styles.MakeColorPSA(item, Handle(StepVisual_Colour)::DownCast(surf), nullptr, STEPConstruct_RenderingProperties());
                style = styles.AddStyle(item, psa, over);
            }
        }
        if (type == TopAbs_EDGE) return;
        for (TopoDS_Iterator it(shape); it.More(); it.Next()) {
            walk(it.Value(), style, own ? &*color : nullptr);
        }
    }
};

void write_step_color_stream(
    const std::vector<TopoDS_Solid>& solids,
    rust::Slice<const uint64_t>      ids,
    rust::Slice<const float>         rgb,
    uint8_t                          assembly,
    uint8_t                          unit,
    RustWriter&                      writer)
{
    TopoDS_Compound shape = compound_of(solids);
    std::unordered_map<uint64_t, Quantity_Color> colors;
    for (size_t i = 0; i < ids.size(); i++) {
        colors[ids[i]] = Quantity_Color(rgb[3*i], rgb[3*i+1], rgb[3*i+2], Quantity_TOC_RGB);
    }

    STEPControl_Writer step_writer;
    Handle(XSControl_WorkSession) ws = step_writer.WS();
    // Start from the session's own defaults so only the two fields below differ.
    DESTEP_Parameters params;
    params.InitFromStatic();
    params.WriteAssembly = static_cast<DESTEP_Parameters::WriteMode_Assembly>(assembly);
    params.WriteUnit = static_cast<UnitsMethods_LengthUnit>(unit);
    // The model is declared to be in the written unit already, so no value is rescaled.
    step_writer.Model()->SetLocalLengthUnit(millimetres_per(unit));
    if (step_writer.Transfer(shape, STEPControl_AsIs, params, false) != IFSelect_RetDone) throw std::runtime_error("STEPControl_Writer could not transfer the shape");
    ws->ComputeGraph(true);

    // XCAF names a shape label after its type, and STEPCAFControl_Writer writes that name to the product.
    Handle(Transfer_FinderProcess) fp = ws->TransferWriter()->FinderProcess();
    Handle(StepShape_ShapeDefinitionRepresentation) sdr;
    if (fp->FindTypedTransient(TransferBRep::ShapeMapper(fp, shape), STANDARD_TYPE(StepShape_ShapeDefinitionRepresentation), sdr)) {
        Handle(StepBasic_Product) product = sdr->Definition().PropertyDefinition()->Definition().ProductDefinition()->Formation()->OfProduct();
        Handle(TCollection_HAsciiString) name = new TCollection_HAsciiString("COMPOUND");
        product->SetId(name);
        product->SetName(name);
    }

    STEPConstruct_Styles styles(ws);
    Handle(StepRepr_RepresentationContext) context = styles.FindContext(shape);
    if (!context.IsNull()) {
        StyleWriter{styles, colors, {}, {}, {}, {}}.walk(shape, nullptr, nullptr);
        Handle(StepData_StepModel) model = step_writer.Model();
        Handle(StepVisual_MechanicalDesignGeometricPresentationRepresentation) mdgpr;
        if (styles.CreateMDGPR(context, mdgpr, model)) model->AddWithRefs(mdgpr);
    }
    ws->ComputeGraph(true);

    RustWriteStreambuf sbuf(writer);
    std::ostream os(&sbuf);
    if (step_writer.WriteStream(os) != IFSelect_RetDone) throw std::runtime_error("STEPControl_Writer could not write the stream");
}

} // namespace cadrum

