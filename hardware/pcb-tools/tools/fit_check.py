"""Puts the finished board (with its parts) into the case's STEP file and looks for clashes.
fit.json: {"case": "path to the STEP file with the parts in place", "z": height of the board's underside, "ignore": [names of case parts], "gap": 0.3,
 "add": [{"name": "Other board", "box": [x, y, z sizes], "at": [middle x, middle y, underside z]}]}      ("ignore" and "add" may be left out)
Needs: pip install cadquery trimesh manifold3d"""
import json, pathlib, sys, numpy as np, trimesh, cadquery as cq
import manifold3d as m3
d, n, src = pathlib.Path(sys.argv[1]), sys.argv[2], pathlib.Path(sys.argv[3])
c = json.loads((d / "fit.json").read_text()); path = pathlib.Path(c["case"]); path = path if path.is_absolute() else src / path
def solid(v, f):
    v = np.asarray(v, float); t = trimesh.Trimesh(v, f, process=True); t.merge_vertices(); return t
def man(t): return m3.Manifold(m3.Mesh(vert_properties=np.asarray(t.vertices, np.float32), tri_verts=np.asarray(t.faces, np.uint32)))
def named_solids(path):
    """(part name, solid in its place) for everything in a STEP file"""
    from OCP.STEPCAFControl import STEPCAFControl_Reader
    from OCP.TDocStd import TDocStd_Document
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.XCAFDoc import XCAFDoc_DocumentTool, XCAFDoc_ShapeTool
    from OCP.TDF import TDF_LabelSequence, TDF_Label
    from OCP.TDataStd import TDataStd_Name
    from OCP.TopLoc import TopLoc_Location
    doc = TDocStd_Document(TCollection_ExtendedString("x")); r = STEPCAFControl_Reader(); r.SetNameMode(True); r.ReadFile(str(path)); r.Transfer(doc)
    tool = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main()); out = []
    def name(l):
        a = TDataStd_Name(); return a.Get().ToExtString() if l.FindAttribute(TDataStd_Name.GetID_s(), a) else ""
    def walk(l, loc, nm):
        ref = TDF_Label()
        if XCAFDoc_ShapeTool.IsReference_s(l):
            loc = loc.Multiplied(XCAFDoc_ShapeTool.GetLocation_s(l)); XCAFDoc_ShapeTool.GetReferredShape_s(l, ref); l = ref
        nm = name(l) or nm; seq = TDF_LabelSequence()
        if XCAFDoc_ShapeTool.IsAssembly_s(l):
            XCAFDoc_ShapeTool.GetComponents_s(l, seq)
            for i in range(1, seq.Length() + 1): walk(seq.Value(i), loc, nm)
        else:
            for k in cq.Shape.cast(XCAFDoc_ShapeTool.GetShape_s(l).Moved(loc)).Solids(): out.append((nm, k))
    top = TDF_LabelSequence(); tool.GetFreeShapes(top)
    for i in range(1, top.Length() + 1): walk(top.Value(i), TopLoc_Location(), "")
    return out
parts = []
for nm, k in named_solids(path):
    v, f = k.tessellate(0.05, 0.3); parts.append((nm, solid([p.toTuple() for p in v], f)))
for a in c.get("add", []):
    q = trimesh.creation.box(a["box"]); q.apply_translation([a["at"][0], a["at"][1], a["at"][2] + a["box"][2] / 2]); parts.append((a["name"], q))
b = trimesh.load(d / "build" / f"{n}.stl"); b.merge_vertices(); bodies = [t for t in b.split(only_watertight=False) if len(t.faces) > 3]
pcb = max([t for t in bodies if 1.35 < t.extents[2] < 1.7] or bodies, key=lambda t: t.extents[0] * t.extents[1]); shift = c["z"] - pcb.bounds[0][2]
top = b.bounds[1][2] + shift
if "place" in c:   # board that stands: where its x, y and underside-to-top directions point in the case, and where its middle underside is
    R = np.eye(4); R[:3, 0], R[:3, 1], R[:3, 2] = c["place"]["x"], c["place"]["y"], c["place"]["up"]; R[:3, 3] = c["place"]["at"]
    mid = np.eye(4); mid[2, 3] = -pcb.bounds[0][2]
    for k in bodies: k.apply_transform(R @ mid)
    shift = 0; top = max(k.bounds[1][2] for k in bodies)
clash, near = [], []
g = c.get("gap", 0.3)
for name, t in parts:
    if any(name.startswith(i) for i in c.get("ignore", [])): continue
    try: M = man(t)
    except Exception: continue
    for k in bodies:
        q = k.copy(); q.apply_translation([0, 0, shift])
        if (q.bounds[0] - g > t.bounds[1]).any() or (q.bounds[1] + g < t.bounds[0]).any(): continue
        box = trimesh.creation.box(bounds=q.bounds) if not q.is_watertight else q
        K = man(box); vol = (M ^ K).volume()
        if vol > 0.05: clash.append((name, round(vol, 2), (q.bounds.mean(axis=0)).round(1).tolist()))
        elif M.min_gap(K, g) < g: near.append((name, round(M.min_gap(K, g), 2), (q.bounds.mean(axis=0)).round(1).tolist()))
print("Fit check against", path.name, "- parts:", ", ".join(sorted({p[0] for p in parts})))
print(f"  board from z = {c['z']} mm, highest point z = {top:.1f} mm")
for x in clash: print("  CLASH with %s, %s mm3, near %s" % x)
for x in near: print("  close to %s: %s mm, near %s" % x)
if not clash: print("  no clashes")
sys.exit(1 if clash else 0)
