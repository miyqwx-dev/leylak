"""Project Mist (packages_apps_Mistify) kilit ekrani saat duzenlerini Leylak'in okudugu dosyaya cevirir.

kullanim: python leylak_mist.py <mistify klasoru> <romfs/leylak klasoru>
"""
import glob, os, re, struct, sys
import xml.etree.ElementTree as ET
from PIL import ImageFont

MIST, OUT = sys.argv[1:3]
OPEN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "saat", "font")
A, APP = "{http://schemas.android.com/apk/res/android}", "{http://schemas.android.com/apk/res-auto}"

# original -> one that may be shared. the size and place stay those of the original.
FONTS = {
    "general_sans": "bricolagegrotesque", "montserrat_bold": "bricolagegrotesque", "Sans_Bold": "bricolagegrotesque", "samsung7": "bricolagegrotesque",
    "Futurist-Fixed-width-Bold": "spacemono", "Future": "synemono", "ntype82": "spacemono", "dot57": "doto", "Expanse": "oxanium",
    "Kenyen": "fjallaone", "Neumatic": "fjallaone", "Gobold": "fjallaone", "steelfish-rounded-bd": "fjallaone", "Blackout": "fjallaone",
    "Bebas": "bebasneue", "BebasNeue_Bold": "bebasneue", "bebasneue": "bebasneue", "bebasneue_bold": "bebasneue", "Gobold_long": "bebasneue",
    "Taller": "bebasneue", "tallclock": "bebasneue", "Longest": "bebasneue", "PXtall": "jersey20",
    "EncodeSansLight": "EncodeSansLight", "EncodeSansBold": "EncodeSansBold", "PlayfairDisplay": "PlayfairDisplay", "Badeen": "Badeen",
    "Neu": "rubikbubbles", "Modak": "rubikbubbles", "Fontarian": "rubikbubbles", "Galada": "grandstander", "Big-clock6": "gasoekone",
    "Digit4": "gasoekone", "Digit8": "sairastencilone", "ios": "sairastencilone", "Skewrom": "blackopsone", "Rothefigh": "blackopsone", "Getaway": "blackopsone",
    "Quartilla": "bodonimoda", "Quartilla_thin": "PlayfairDisplay", "Cotta": "syne", "Varino": "syne", "Heathergreen": "bevan", "filled": "bevan",
    "hollow": "rubikdoodleshadow", "hollow1": "rubikvinyl", "filled1": "rubikbubbles", "Hollow": "rubikmarkerhatch", "Hollow2": "rubikvinyl",
    "Delirium": "rubikglitch", "DeliriumNeon": "rubikgemstones", "Templer": "vt323", "Ayame": "handjet", "Electroharmonix": "handjet", "japanese3017": "handjet",
    "astthillabeltaden": "caveat", "FontsFree-Net-Carthart": "caveat", "cattyabrown": "caveat", "BR_SC": "courierprime", "subway": "majormonodisplay",
    "LightPixel": "vt323", "GoldenAge": "jersey20", "polyline": "rubikiso", "spaceage": "micro5",
}
TEXTS = {
    "Username": "@kullanici", "User": "@kullanici", "Device Name": "Nintendo Switch", "Today is": "Bugün", "Now It's": "Şu an", "Have a great": "Sana güzel bir",
    "Media volume": "Ses", "0%": "@ses", "Battery Status": "Pil durumu", "Welcome back!": "Tekrar hoş geldin!", "Time is": "Saat", "$df(h:mm a)$": "@saat",
    "Calendar": "Takvim", "of ": " ", "Hello !": "Merhaba!", "It's": "Saat", "Eight": "@saatyazi", "Seventeen": "@dakikayazi", "NEVER SETTLE": "NEVER SETTLE",
}


def tables(data):
    out = {}
    for i in range(struct.unpack(">H", data[4:6])[0]):
        tag, _, off, length = struct.unpack(">4sIII", data[12 + i * 16:28 + i * 16])
        out[tag.decode()] = (off, length)
    return out


def metrics(path):
    """what android needs for the height of a line, in em."""
    data = open(path, "rb").read()
    t = tables(data)
    em = struct.unpack(">H", data[t["head"][0] + 18:t["head"][0] + 20])[0]
    top, bottom = struct.unpack(">h", data[t["head"][0] + 42:t["head"][0] + 44])[0], struct.unpack(">h", data[t["head"][0] + 38:t["head"][0] + 40])[0]
    asc, desc = struct.unpack(">hh", data[t["hhea"][0] + 4:t["hhea"][0] + 8])
    font = ImageFont.truetype(path, 1000)
    def size(ch):
        b = font.getbbox(ch, anchor="ls")
        return -b[1], font.getlength(ch)
    sizes = [size(c) for c in "0258"]
    high, wide = max(s[0] for s in sizes), sum(s[1] for s in sizes) / 4
    return asc / em, -desc / em, max(top, asc) / em, max(-bottom, -desc) / em, high / 1000, wide / 1000


def codepoints(data, t):
    """cmap of the windows unicode table, as {letter: glyph}."""
    off = t["cmap"][0]
    best = {}
    for i in range(struct.unpack(">H", data[off + 2:off + 4])[0]):
        sub = off + struct.unpack(">HHI", data[off + 4 + i * 8:off + 12 + i * 8])[2]
        if struct.unpack(">H", data[sub:sub + 2])[0] != 4:
            continue
        n = struct.unpack(">H", data[sub + 6:sub + 8])[0] // 2
        read = lambda at, kind="H": struct.unpack(f">{n}{kind}", data[at:at + 2 * n])
        ends, starts, deltas, ranges = read(sub + 14), read(sub + 16 + 2 * n), read(sub + 16 + 4 * n, "h"), read(sub + 16 + 6 * n)
        for k in range(n):
            for c in range(starts[k], min(ends[k], 0xFFFE) + 1):
                if not ranges[k]:
                    g = (c + deltas[k]) & 0xFFFF
                else:
                    at = sub + 16 + 6 * n + 2 * k + ranges[k] + 2 * (c - starts[k])
                    g = struct.unpack(">H", data[at:at + 2])[0]
                    g = (g + deltas[k]) & 0xFFFF if g else 0
                if g:
                    best[c] = g
    return best


def subset(path, out):
    """keeps the outlines of the letters that a clock shows. the glyphs keep their numbers."""
    data = open(path, "rb").read()
    t = tables(data)
    long = struct.unpack(">h", data[t["head"][0] + 50:t["head"][0] + 52])[0]
    count = struct.unpack(">H", data[t["maxp"][0] + 4:t["maxp"][0] + 6])[0]
    raw = data[t["loca"][0]:t["loca"][0] + t["loca"][1]]
    loca = struct.unpack(f">{count + 1}I", raw[:4 * count + 4]) if long else [2 * v for v in struct.unpack(f">{count + 1}H", raw[:2 * count + 2])]
    glyf = data[t["glyf"][0]:t["glyf"][0] + t["glyf"][1]]
    cmap = codepoints(data, t)
    keep, todo = {0}, [g for c, g in cmap.items() if 32 <= c < 127 or chr(c) in "ğşıİĞŞÇçÖöÜüâ•·⋅"]
    while todo:
        g = todo.pop()
        if g in keep:
            continue
        keep.add(g)
        b = glyf[loca[g]:loca[g + 1]]
        if len(b) < 10 or struct.unpack(">h", b[:2])[0] >= 0:
            continue
        at, more = 10, True
        while more:
            flags, part = struct.unpack(">HH", b[at:at + 4])
            todo.append(part)
            at += 4 + (4 if flags & 1 else 2) + (2 if flags & 8 else 4 if flags & 64 else 8 if flags & 128 else 0)
            more = flags & 32
    body, places = bytearray(), []
    for g in range(count):
        places.append(len(body))
        if g in keep:
            body += glyf[loca[g]:loca[g + 1]]
            body += b"\0" * (-len(body) % 4)
    places.append(len(body))
    head = bytearray(data[t["head"][0]:t["head"][0] + t["head"][1]])
    head[50:52] = b"\0\1"
    new = {"glyf": bytes(body), "loca": struct.pack(f">{count + 1}I", *places), "head": bytes(head)}
    for tag in ("cmap", "hhea", "hmtx", "maxp", "OS/2"):
        new[tag] = data[t[tag][0]:t[tag][0] + t[tag][1]]
    n = len(new)
    power = 1 << (n.bit_length() - 1)
    entries, blob, at = b"", b"", 12 + 16 * n
    for tag in sorted(new):
        d = new[tag]
        padded = d + b"\0" * (-len(d) % 4)
        check = sum(struct.unpack(f">{len(padded) // 4}I", padded)) & 0xFFFFFFFF
        entries += struct.pack(">4sIII", tag.encode(), check, at + len(blob), len(d))
        blob += padded
    open(out, "wb").write(struct.pack(">IHHHH", 0x10000, n, power * 16, n.bit_length() - 1, n * 16 - power * 16) + entries + blob)


def colour(v):
    if not v:
        return None
    m = re.search(r"system_(accent1|accent2|accent3|neutral1)_(\d+)", v)
    if m:
        kind, n = m.group(1), int(m.group(2))
        if kind == "neutral1":
            return "k"
        if n == 0:
            return "i"
        return {"accent1": "P", "accent2": "Q", "accent3": "T"}[kind] + str(round(95 if n == 50 else 100 - n / 10))
    if "colorSurface" in v:
        return "s"
    if "colorAccent" in v:
        return "P80"
    if "red" in v:
        return "#ff4444ff"
    if v.endswith("white"):
        return "i"
    if v.startswith("#"):
        h = v[1:].lower()
        if len(h) == 8:
            alpha, h = h[:2], h[2:]
        else:
            alpha = "ff"
        if alpha == "00":
            return "n"
        if h in ("ffffff", "f9f9f9", "fefefe"):
            return "i"
        return "k" if h == "000000" else "#" + h + alpha
    return None


def number(v):
    return float(re.match(r"-?[\d.]+", v).group()) if v and re.match(r"-?[\d.]", v) else None


def drawable(v, tint):
    """what is behind a view: kind:colour:radius[:stroke]."""
    flat = colour(v)
    if flat:
        return f"rect:{tint or flat}:0"
    name = v.split("/")[-1]
    special = {"lockscreen_clock_29_bg": "win", "lockscreen_clock_40_bg": "sky", "lockscreen_clock_49_bg": "star", "ls_bg_ribbon": "slant", "ls_bg_kotak2": "frame"}
    if name in special:
        return special[name]
    path = f"{MIST}/res/drawable/{name}.xml"
    if not os.path.exists(path):
        return "rect:P30:20"
    root = ET.parse(path).getroot()
    solid, line, width, radius, oval = None, None, 0, 0, False
    for e in root.iter():
        if e.tag == "solid":
            solid = colour(e.get(A + "color")) or solid
        elif e.tag == "gradient":
            solid = colour(e.get(A + "startColor"))
        elif e.tag == "stroke":
            line, width = colour(e.get(A + "color")), number(e.get(A + "width"))
        elif e.tag == "corners":
            radius = max([radius] + [number(x) or 12 for k, x in e.attrib.items()])
        elif e.tag == "shape":
            oval |= e.get(A + "shape") == "oval"
    if solid == "n" and line:
        solid = None
    out = f"rect:{tint or solid or 'n'}:{999 if oval else radius:g}"
    return out + (f":{width:g}:{line}" if line else "")


used = {}
# their licence keeps these names for the fonts as they were.
RENAME = {"EncodeSansLight": "ince", "EncodeSansBold": "kalin", "PlayfairDisplay": "tirnakli"}


def natural(v):
    """the size a shape asks for."""
    path = f"{MIST}/res/drawable/{v.split('/')[-1]}.xml"
    if not v.startswith("@drawable/") or not os.path.exists(path):
        return []
    s = next((e for e in ET.parse(path).getroot().iter() if e.tag == "size"), None)
    return [] if s is None else [("mw", number(s.get(A + "width"))), ("mh", number(s.get(A + "height")))]


def unescape(s):
    s = re.sub(r"\\u([0-9a-fA-F]{4})", lambda m: chr(int(m.group(1), 16)), s)
    return s.replace("\\t", "      ").replace("\\'", "'").replace("\\n", " ")


def walk(e, depth, lines, font=None):
    get = lambda k: e.get(A + k)
    tag = e.tag.split(".")[-1]
    if tag == "include":
        return
    kind = {"LinearLayout": "L", "FrameLayout": "F", "RelativeLayout": "R", "TextClock": "C", "TextView": "C", "View": "V", "ImageView": "I", "AnalogClock": "A",
            "ProgressBar": "B", "LottieAnimationView": "O"}[tag]
    p = [str(depth), kind]
    def size(k):
        v = get(k)
        return "m" if v in ("match_parent", "fill_parent") else "w" if v in (None, "wrap_content") else f"{number(v):g}"
    p += [size("layout_width"), size("layout_height")]
    def side(name, kinds):
        base = number(get(name)) or 0
        hor, ver = number(get(name + "Horizontal")), number(get(name + "Vertical"))
        pick = lambda *ks: next((number(get(name + k)) for k in ks if get(name + k) and number(get(name + k)) is not None), None)
        left, right = pick("Start", "Left"), pick("End", "Right")
        top, bottom = pick("Top"), pick("Bottom")
        v = [left if left is not None else hor if hor is not None else base, top if top is not None else ver if ver is not None else base,
             right if right is not None else hor if hor is not None else base, bottom if bottom is not None else ver if ver is not None else base]
        if any(v):
            p.append(f"{kinds}={','.join(f'{x:g}' for x in v)}")
    side("layout_margin", "m")
    side("padding", "p")
    def gravity(k, short):
        v = get(k)
        if not v:
            return
        parts = v.split("|")
        h = "r" if set(parts) & {"end", "right"} else "l" if set(parts) & {"start", "left"} else "c" if set(parts) & {"center", "center_horizontal"} else "-"
        w = "b" if "bottom" in parts else "t" if "top" in parts else "c" if set(parts) & {"center", "center_vertical"} else "-"
        p.append(f"{short}={h}{w}")
    gravity("gravity", "g")
    gravity("layout_gravity", "lg")
    if kind == "L" and get("orientation") == "vertical":
        p.append("v")
    for k, s in (("layout_weight", "wt"), ("alpha", "a"), ("rotation", "r"), ("minWidth", "mw"), ("minHeight", "mh")):
        if number(get(k)):
            p.append(f"{s}={number(get(k)):g}")
    tint = colour(get("backgroundTint"))
    if get("background"):
        back = drawable(get("background"), tint)
        for k, v in natural(get("background")):
            p.append(f"{k}={v:g}")
        if kind == "I":
            p.append("ic=" + icon(get("background")))
        else:
            p.append("b=" + back)
    if kind == "R" or any(k.startswith(A + "layout_align") or k.startswith(A + "layout_to") for k in e.attrib) or get("layout_below") or get("layout_above"):
        for k, s in (("layout_below", "bl"), ("layout_above", "ab"), ("layout_toEndOf", "to")):
            if get(k):
                p.append(f"{s}={get(k).split('/')[-1]}")
        al = "".join(s for k, s in (("layout_alignParentStart", "l"), ("layout_alignParentEnd", "r"), ("layout_alignParentTop", "t"), ("layout_alignParentBottom", "b"), ("layout_centerInParent", "c")) if get(k) == "true")
        if al:
            p.append("al=" + al)
    if get("id"):
        p.append("id=" + get("id").split("/")[-1])
    if kind == "I":
        if get("src"):
            n = get("src").split("/")[-1]
            path = f"{MIST}/res/drawable/{n}.xml"
            shape = os.path.exists(path) and ET.parse(path).getroot().tag in ("shape", "inset", "ripple")
            if n in ("ls_bg_ribbon", "ls_bg_kotak2") or shape:
                # a shape, and not a glyph.
                wide = dict(natural(get("src"))) or {"mw": 100, "mh": 100}
                p[2:4] = [f"{wide['mw']:g}" if p[2] == "w" else p[2], f"{wide['mh']:g}" if p[3] == "w" else p[3]]
                p[1] = "V"
                p.append("b=" + drawable(get("src"), colour(e.get(APP + "tint") or get("tint"))))
            else:
                p.append("ic=" + icon(get("src")))
        p.append("c=" + (colour(e.get(APP + "tint") or get("tint")) or "i"))
    if kind == "C":
        f = get("fontFamily") or ""
        f = f.split("/")[-1] if f.startswith("@font/") else ""
        if not f and get("textStyle") == "bold":
            f = "bold"
        if f:
            used[f] = True
            p.append("f=" + f)
        p.append(f"s={number(get('textSize')) or 14:g}")
        p.append("c=" + (colour(get("textColor")) or "i"))
        if number(get("letterSpacing")):
            p.append(f"ls={number(get('letterSpacing')):g}")
        if get("textAllCaps") == "true":
            p.append("up")
        if get("includeFontPadding") == "false":
            p.append("np")
        if tag == "TextClock":
            text = get("format24Hour") or get("format12Hour") or "HH:mm"
            # the day goes first here.
            text = text.replace("⋅", "•")
            text = "HHmm" if text == "Hmm" else text
            text = "%" + re.sub(r"(MMMM?)(\s+|-)(dd?)(?!\w)", r"\3\2\1", text)
        else:
            text = unescape(get("text") or "")
            if "𝗡" in text:
                text = "NEVER SETTLE"
            text = TEXTS.get(text, TEXTS.get(text.strip(), text))
            if "battery_level" in (get("id") or ""):
                text = "@pil"
        p.append("t=" + text)
    lines.append(" ".join(p) if "t=" not in p[-1] else " ".join(p))
    for c in e:
        walk(c, depth + 1, lines)


def icon(v):
    n = v.split("/")[-1]
    return "pil" if "power" in n else "ses" if "media" in n else "kilit" if "lock" in n and "clock" not in n else "tarih" if "ic_date" in n else "saat" if "ic_time" in n else "kisi"


src = open(f"{MIST}/src/org/mist/settings/fragments/lockscreen/ClockUtils.kt", encoding="utf-8").read()
order = re.findall(r"R\.layout\.(keyguard_\w+)", src.split("getClockNames")[0])
names = re.findall(r'"([^"]+)"', src.split("arrayOf(")[-1])
todo = []
for f, n in zip(order, names):
    if f not in ("keyguard_clock_hyperos", "keyguard_clock_graffiti") and f not in [x[0] for x in todo]:
        todo.append((f, n))
# those that the list leaves out, in the same folder.
for f in sorted(glob.glob(f"{MIST}/res/layout/keyguard_*.xml")):
    f = os.path.basename(f)[:-4]
    if f not in [x[0] for x in todo] and f not in ("keyguard_clock_style", "keyguard_clock_hyperos", "keyguard_clock_graffiti"):
        todo.append((f, f.split("_", 2)[-1].replace("_", " ").title()))

# the rom draws these itself, and only their names are in Mistify. so these are
# our own, in the same manner.
OWN = """# HyperOS art2
0 L m w g=ct lg=ct v
1 C w w m=0,0,0,-34 lg=c- f=Digit4 s=120 c=i np t=%HH
1 C w w m=0,-22,0,0 lg=c- f=Digit4 s=120 c=P70 np a=0.8 t=%mm
1 C w w m=0,4,0,0 lg=c- f=general_sans s=14 c=i np t=%EEEE, d MMMM
# HyperOS art4
0 L m w g=ct lg=ct
1 F w w
2 C w w m=0,0,0,0 f=Heathergreen s=110 c=i np t=%HH
2 C w w m=64,52,0,0 f=Heathergreen s=110 c=T70 np a=0.85 t=%mm
1 L w w m=12,20,0,0 v
2 C w w f=general_sans s=44 c=P80 np t=%dd
2 C w w f=general_sans s=15 c=i np t=%MMMM
2 C w w f=general_sans s=15 c=i np t=%EEEE
# HyperOS duo
0 L m w g=ct lg=ct v
1 L w w lg=c-
2 F 120 120 b=rect:P85:34
3 C w w lg=cc f=general_sans s=76 c=P20 np t=%HH
2 F 120 120 m=10,0,0,0 b=rect:P30:60
3 C w w lg=cc f=general_sans s=76 c=P90 np t=%mm
1 C w w m=0,12,0,0 lg=c- f=general_sans s=16 c=i np t=%EEEE, d MMMM
# HyperOS tall
0 L m w g=ct lg=ct v
1 C w w lg=c- f=general_sans s=14 c=i np t=%EEE, d MMM
1 L w w lg=c-
2 C w w f=Longest s=190 c=i np t=%HH
2 C w w m=10,0,0,0 f=Longest s=190 c=P70 np t=%mm
# HyperOS tall2
0 L m w g=ct lg=ct
1 C w w f=Neumatic s=170 c=i np t=%HH
1 L w w m=8,0,8,0 g=cc lg=-c v
2 C w w lg=c- f=general_sans s=13 c=P80 np up t=%EEE
2 V 2 60 m=0,8,0,8 lg=c- b=rect:P80:1
2 C w w lg=c- f=general_sans s=22 c=P80 np t=%dd
1 C w w f=Neumatic s=170 c=i np t=%mm
# HyperOS tall3
0 L m w g=lt lg=lt v
1 L w w
2 C w w f=PXtall s=150 c=i np t=%HH
2 C w w m=8,0,0,0 f=PXtall s=150 c=i np a=0.5 t=%mm
1 C w w m=4,4,0,0 f=general_sans s=16 c=P80 np t=%EEEE
1 C w w m=4,0,0,0 f=general_sans s=16 c=i np t=%d MMMM yyyy
# HyperOS stack
0 L m w g=ct lg=ct
1 L w w v
2 C w w m=0,0,0,-16 f=Gobold s=100 c=i np t=%HH
2 C w w m=0,-10,0,0 f=Gobold s=100 c=P70 np t=%mm
1 L w w m=14,0,0,12 lg=-b v
2 C w w f=Gobold s=30 c=T80 np up t=%EEE
2 C w w f=Gobold s=30 c=i np t=%dd
2 C w w f=Gobold s=30 c=i np up t=%MMM
# Graffiti art
0 L m w g=ct lg=ct v
1 L w w lg=c-
2 C w w r=-6 f=hollow s=120 c=i np t=%HH
2 C w w m=-6,10,0,0 r=5 f=filled1 s=120 c=P70 np t=%mm
1 C w w m=0,-14,0,0 lg=c- r=-4 f=astthillabeltaden s=46 c=T80 np t=%EEEE
# Graffiti stack
0 L m w g=ct lg=ct v
1 C w w m=0,0,60,-24 lg=c- r=-5 f=Hollow s=100 c=i np t=%HH
1 C w w m=60,-18,0,0 lg=c- r=4 f=hollow1 s=110 c=P75 np t=%mm
1 C w w m=0,-4,0,0 lg=c- f=astthillabeltaden s=30 c=T80 np t=%d MMMM, EEEE
# Graffiti compact
0 L m w g=ct lg=ct v
1 F w w lg=c-
2 C w w m=8,6,0,0 f=Delirium s=110 c=T60 np a=0.7 t=%HH:mm
2 C w w f=filled1 s=110 c=i np t=%HH:mm
1 C w w lg=c- r=-3 f=cattyabrown s=34 c=P80 np t=%EEEE, d MMMM""".split("\n")

lines = []
for f, name in todo:
    root = ET.parse(f"{MIST}/res/layout/{f}.xml").getroot()
    lines.append("# " + name.replace("Clock", "").strip().replace("  ", " "))
    if f.endswith("_nos3"):
        lines.append("0 A 200 200 lg=cc")
        continue
    walk(root, 0, lines)

# the foot of this one hangs on the sizes of its pictures.
at = next(i for i, l in enumerate(lines) if "al=b id=summary" in l)
assert "ic=kilit" in lines[at - 2] and lines[at - 4].startswith("2 L 0 w")
lines[at - 4:at + 1] = [
    "2 L 0 w g=lc lg=-c wt=1.2",
    "3 I 26 26 m=0,0,10,0 lg=-c ic=kilit c=i",
    "3 L w w lg=-c v",
    "4 C w w s=11 c=i t=Tekrar hoş geldin!",
    "4 C w w f=dot57 s=18 c=P90 t=@kullanici",
]
lines += OWN
os.makedirs(f"{OUT}/yazi", exist_ok=True)
for f in glob.glob(f"{OUT}/yazi/*"):
    os.remove(f)
table, files = [], {}
ROBOTO = (.927, .244, 1.056, .271, .711, .5617)
for f in sorted(used):
    if f == "bold":
        m, new = ROBOTO, "bricolagegrotesque"
    else:
        path = next(glob.iglob(f"{MIST}/res/font/{f}.?tf"))
        m, new = metrics(path), FONTS[f]
    file = f"{OPEN}/{new}.ttf"
    if not os.path.exists(file):
        file = f"{MIST}/res/font/{new}.ttf"
    n = metrics(file)
    tall = m[4] / n[4]
    wide = min(max(m[5] / n[5], tall * .6), tall * 1.08)
    files[new] = file
    ext = "" if f == "bold" else os.path.basename(path)
    table.append(f"font {f} {RENAME.get(new, new)} {ext or '-'} {m[0]:.4f} {m[1]:.4f} {m[2]:.4f} {m[3]:.4f} {wide:.4f} {tall:.4f} {m[4]:.4f}")
for new, file in files.items():
    subset(file, f"{OUT}/yazi/{RENAME.get(new, new)}.ttf")
open(f"{OUT}/duzenler.txt", "w", encoding="utf-8", newline="\n").write("\n".join(table + lines) + "\n")
print(len(todo), "duzen,", len(table), "yazi ->", len(files), "dosya,", sum(os.path.getsize(x) for x in glob.glob(f"{OUT}/yazi/*")) // 1024, "KB,", os.path.getsize(f"{OUT}/duzenler.txt") // 1024, "KB metin")
for t in table:
    print(t)
