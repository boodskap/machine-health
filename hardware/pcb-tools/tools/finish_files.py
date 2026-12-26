"""Parts list, placement file, Gerber zip and README pictures. Called by build.sh."""
import csv, pathlib, re, sys, zipfile
from PIL import Image, ImageDraw, ImageFont
d, n = pathlib.Path(sys.argv[1]), sys.argv[2]; b, fab = d / "build", d / "fabrication"
rows = list(csv.DictReader(open(b / "bom.csv")))
def assembled(r): return not (r["Footprint"].startswith("Connector") or r["Footprint"].startswith("boodskap:Wires") or r["Footprint"].startswith("Buzzer"))
with open(fab / f"{n}_parts_list.csv", "w", newline="") as f:
    w = csv.writer(f); w.writerow(["Comment", "Designator", "Footprint", "Manufacturer part or type", "Description", "Qty", "LCSC part (choose and check)", "Fitted by"])
    for r in rows: w.writerow([r["Value"], r["Ref"], r["Footprint"].split(":")[-1], r["MPN"], r["Description"], r["Qty"], "", "board maker or by hand" if assembled(r) else "by hand"])
def refs(text):
    """KiCad writes three or more neighbours as a range: "C1,C3-C5" is C1, C3, C4 and C5"""
    out = []
    for x in filter(None, (x.strip() for x in text.split(","))):
        m = re.fullmatch(r"([A-Za-z_]+)(\d+)-(?:[A-Za-z_]+)?(\d+)", x)
        out += [f"{m[1]}{i}" for i in range(int(m[2]), int(m[3]) + 1)] if m else [x]
    return out
smd = {x for r in rows if assembled(r) for x in refs(r["Ref"])}
lost = smd - {r["Ref"] for r in csv.DictReader(open(b / "pos.csv"))}
if lost: sys.exit("PLACEMENT: these parts are in the parts list but have no position: " + ", ".join(sorted(lost)))
with open(fab / f"{n}_placement.csv", "w", newline="") as f:
    w = csv.writer(f); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
    for r in csv.DictReader(open(b / "pos.csv")):
        if r["Ref"] in smd: w.writerow([r["Ref"], r["PosX"] + "mm", r["PosY"] + "mm", r["Side"].capitalize(), r["Rot"]])
g = fab / "gerbers"
with zipfile.ZipFile(fab / f"{n}_gerbers.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for p in sorted(g.iterdir()):
        if not p.name.endswith((".pdf", ".gbrjob")): z.write(p, p.name)
for p in g.iterdir(): p.unlink()
g.rmdir()
import cairosvg
cairosvg.svg2pdf(url=str(b / 'assembly.svg'), write_to=str(fab / f'{n}_assembly_drawing.pdf'), scale=3)
def crop(p):
    im = Image.open(p).convert("RGBA"); im.putalpha(im.getchannel("A").point(lambda a: max(0, min(255, (a - 200) * 255 // 50))))   # no shadows
    return im.crop(im.getchannel("A").getbbox())
def font(s):
    for f in ("/usr/share/fonts/truetype/inter/Inter-SemiBold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf"):
        if pathlib.Path(f).exists(): return ImageFont.truetype(f, s)
    return ImageFont.load_default(s)
def sheet(items, out, width=1600):
    pad, gap, cap = 60, 60, 70
    ims = [(crop(p), t) for p, t in items]; k = (width - 2 * pad - gap * (len(ims) - 1)) / sum(i.width for i, _ in ims); k = min(k, 900 / max(i.height for i, _ in ims))
    ims = [(i.resize((round(i.width * k), round(i.height * k)), Image.LANCZOS), t) for i, t in ims]; h = max(i.height for i, _ in ims)
    im = Image.new("RGB", (width, h + 2 * pad + cap), "#f4f5f3"); q = ImageDraw.Draw(im)
    x = (width - sum(i.width for i, _ in ims) - gap * (len(ims) - 1)) // 2
    for i, t in ims:
        im.paste(i, (x, pad + (h - i.height) // 2), i); q.text((x + i.width / 2, pad + h + 45), t, font=font(30), fill="#2b3a42", anchor="mm"); x += i.width + gap
    im.save(out)
sheet([(b / "top.png", "Top"), (b / "bottom.png", "Bottom")], d / "images" / "pcb.png")
sheet([(b / "angle.png", "Before the wires are soldered in")], d / "images" / "pcb_assembled.png")
print("Files:", ", ".join(sorted(str(p.relative_to(d)) for q in (fab, d / "images") for p in q.iterdir())))
