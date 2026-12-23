"""Repack and slim drawable font/icon byte ranges at build time.

Lossless for English + Simplified Chinese UI:
- Keeps full printable ASCII (32..126, preserving gfx.c O(1) fast-path) plus
  all UI punctuation/symbols used by NOVA/G100D in F_XS..F_XL.
- Drops unused European accented Latin glyphs and F_*_cc/F_*_cm composite tables,
  re-indexing kerning tables (F_*_k / F_*_ks) cleanly.
- Drops unreferenced icons_M entries (keeping enum indices intact via {0,0,0})
  and encodes kept icons with the exact 4-bit RLE stream format used by
  gfx.c:glyph_draw(), verified pixel-for-pixel via round-trip decode.
"""
import re


KEEP_EXTRA_CP = {
    0x00B0,  # °
    0x00B1,  # ±
    0x00B7,  # ·
    0x00D7,  # ×
    0x2013,  # –
    0x2014,  # —
    0x2026,  # …
    0x2039,  # ‹
    0x203A,  # ›
    0x2713,  # ✓
}
KEEP_CP = set(range(32, 127)) | KEEP_EXTRA_CP

PRUNED_FONTS = ("F_XS", "F_SM", "F_MD", "F_MDB", "F_LG", "F_ROW", "F_XL")
FONT_ALIASES = {
    "F_SMALL": "F_SM",
    "F_BODY": "F_MD",
    "F_BOLD": "F_MDB",
    "F_TITLE": "F_LG",
}


def compact(pieces):
    packed = bytearray()
    offsets = {}
    for chunk in sorted(set(pieces), key=lambda data: (-len(data), data)):
        offset = packed.find(chunk)
        if offset < 0:
            overlap = min(len(chunk), len(packed))
            while overlap and not packed.endswith(chunk[:overlap]):
                overlap -= 1
            offset = len(packed) - overlap
            packed.extend(chunk[overlap:])
        offsets[chunk] = offset
    for chunk, offset in offsets.items():
        if packed[offset:offset + len(chunk)] != chunk:
            raise ValueError("Packed bitmap bytes differ")
    return bytes(packed), offsets


def glyph_stream(blob, offset, pixels):
    end = offset
    while pixels > 0:
        run = blob[end]
        end += 1
        pixels -= ((run & 127) if run & 128 else (run >> 4)) + 1
    if pixels:
        raise ValueError("Glyph runs exceed bitmap bounds")
    return blob[offset:end]


def rle_encode_4bit(pixels):
    """Encode a flat list/bytes of 4-bit coverage values (0..15) into gfx.c glyph RLE."""
    out = bytearray()
    n = len(pixels)
    i = 0
    while i < n:
        v = pixels[i]
        run = 1
        if v == 0:
            while i + run < n and run < 128 and pixels[i + run] == 0:
                run += 1
            out.append(0x80 | (run - 1))
        else:
            while i + run < n and run < 8 and pixels[i + run] == v:
                run += 1
            out.append(((run - 1) << 4) | v)
        i += run
    return bytes(out)


def rle_decode_4bit(stream, count):
    """Decode gfx.c 4-bit glyph RLE back into flat pixels for round-trip verification."""
    out = bytearray()
    pos = 0
    while len(out) < count:
        b = stream[pos]
        pos += 1
        if b & 0x80:
            run = (b & 0x7F) + 1
            out.extend(bytes(run))
        else:
            run = (b >> 4) + 1
            val = b & 15
            out.extend(bytes([val]) * run)
    if len(out) != count or pos != len(stream):
        raise ValueError(f"RLE round-trip mismatch: decoded={len(out)} expected={count} pos={pos}/{len(stream)}")
    return bytes(out)


def _prune_font(text, fname):
    cp_re = re.compile(rf"(static const unsigned short {fname}_cp\[\]=\{{)([^}}]+)(\}};)")
    g_re = re.compile(rf"(static const glyph {fname}_g\[\]=\{{)([^;]+)(\}};)")
    k_re = re.compile(rf"(static const kern {fname}_k\[\]=\{{)([^;]+)(\}};)")
    ks_re = re.compile(rf"(static const unsigned short {fname}_ks\[\]=\{{)([^}}]+)(\}};)")
    cc_re = re.compile(rf"\n?static const comp {fname}_cc\[\]=\{{[^;]+\}};")
    cm_re = re.compile(rf"\n?static const glyph {fname}_cm\[\]=\{{[^;]+\}};")

    cp_m = cp_re.search(text)
    g_m = g_re.search(text)
    k_m = k_re.search(text)
    ks_m = ks_re.search(text)
    if not (cp_m and g_m and k_m and ks_m):
        raise ValueError(f"Missing expected tables for font {fname}")

    cps = [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\d+", cp_m[2])]
    gs = re.findall(r"\{[^}]+\}", g_m[2])
    if len(cps) != len(gs):
        raise ValueError(f"{fname}: cp/g length mismatch ({len(cps)} vs {len(gs)})")

    kept_old = [i for i, cp in enumerate(cps) if cp in KEEP_CP]
    if len(kept_old) < 95 or any(cps[kept_old[i]] != 32 + i for i in range(95)):
        raise ValueError(f"{fname}: ASCII 32..126 fast-path broken after pruning")
    old_to_new = {old_i: new_i for new_i, old_i in enumerate(kept_old)}
    new_n = len(kept_old)

    new_cps = [cps[i] for i in kept_old]
    new_gs = [gs[i] for i in kept_old]

    # Re-index kerning table (F_*_k and F_*_ks)
    ks = [int(x, 0) for x in re.findall(r"0x[0-9a-fA-F]+|\d+", ks_m[2])]
    k_recs = [tuple(map(int, m.groups())) for m in re.finditer(r"\{(\d+),(\d+),(-?\d+)\}", k_m[2])]
    if len(ks) != len(cps) + 1 or ks[-1] != len(k_recs):
        raise ValueError(f"{fname}: invalid ks table")

    new_k = []
    new_ks = []
    for new_a, old_a in enumerate(kept_old):
        new_ks.append(len(new_k))
        for idx in range(ks[old_a], ks[old_a + 1]):
            a, b, kval = k_recs[idx]
            if a != old_a:
                raise ValueError(f"{fname}: kerning a mismatch ({a} != {old_a})")
            if b in old_to_new:
                new_k.append(f"{{{new_a},{old_to_new[b]},{kval}}}")
    new_ks.append(len(new_k))
    if not new_k:
        new_k = ["{0,0,0}"]
        new_ks = [0] * (new_n + 1)

    text = cp_re.sub(lambda m: m[1] + ",".join(map(str, new_cps)) + m[3], text, count=1)
    text = g_re.sub(lambda m: m[1] + ",".join(new_gs) + m[3], text, count=1)
    text = k_re.sub(lambda m: m[1] + ",".join(new_k) + m[3], text, count=1)
    text = ks_re.sub(lambda m: m[1] + ",".join(map(str, new_ks)) + m[3], text, count=1)
    text = cc_re.sub("", text, count=1)
    text = cm_re.sub("", text, count=1)

    def rewrite_font_struct(match):
        # {F_g,F_cp,old_n,height,ascent,F_k,F_ks,F_cc,F_cm,old_ncomp}
        return (
            f"{match[1]}{fname}_g,{fname}_cp,{new_n},{match[2]},{match[3]},"
            f"{fname}_k,{fname}_ks,0,0,0{match[4]}"
        )

    f_re = re.compile(
        rf"(const font {fname}=\{{){fname}_g,{fname}_cp,\d+,(\d+),(\d+),"
        rf"{fname}_k,{fname}_ks,{fname}_cc,{fname}_cm,\d+(\}};)"
    )
    text, nsub = f_re.subn(rewrite_font_struct, text, count=1)
    if nsub != 1:
        raise ValueError(f"Could not rewrite font struct for {fname}")
    return text, len(cps), new_n


def _rewrite_aliases(text, new_counts):
    for alias, base in FONT_ALIASES.items():
        new_n = new_counts[base]
        a_re = re.compile(
            rf"(const font {alias}=\{{){base}_g,{base}_cp,\d+,(\d+),(\d+),"
            rf"{base}_k,{base}_ks,{base}_cc,{base}_cm,\d+(\}};)"
        )
        text, nsub = a_re.subn(
            lambda m: f"{m[1]}{base}_g,{base}_cp,{new_n},{m[2]},{m[3]},{base}_k,{base}_ks,0,0,0{m[4]}",
            text,
            count=1,
        )
        if nsub != 1:
            raise ValueError(f"Could not rewrite alias font struct {alias} -> {base}")
    return text


def _icon_names(header_path):
    hdr = header_path.read_text(encoding="utf8")
    m = re.search(r"enum\s*\{\s*(IC_[^}]+)\};", hdr)
    if not m:
        raise ValueError("Could not parse IC_* enum from assets.h")
    return [x.strip() for x in m[1].split(",") if x.strip() and x.strip() != "IC_COUNT"]


def pack_assets(source, output, used_icons=None):
    text = source.read_text(encoding="utf8")
    array = re.search(r"const unsigned char asset_blob\[\]=\{([^}]+)\};", text)
    original = bytes(map(int, re.findall(r"\d+", array[1])))

    # 1. Prune unused non-ASCII glyphs, cc/cm tables, and kerning entries in F_XS..F_XL
    new_counts = {}
    glyphs_before = glyphs_after = 0
    for fname in PRUNED_FONTS:
        text, old_n, new_n = _prune_font(text, fname)
        new_counts[fname] = new_n
        glyphs_before += old_n
        glyphs_after += new_n
    text = _rewrite_aliases(text, new_counts)

    # 2. Gather kept glyph streams + prune & 4-bit RLE compress icons_M
    ic_names = _icon_names(source.parent / "assets.h")
    table = re.compile(r"((?:static const glyph F_(?!S9)\w+|const icon icons_M)\[\]=\{)([^;]+)(\};)")
    record = re.compile(r"\{(\d+)((?:,-?\d+)+)\}")
    streams = {}
    icon_rle_by_idx = {}
    kept_icons = 0

    for match in table.finditer(text):
        is_icon = match[1].startswith("const icon")
        if is_icon:
            recs = list(record.finditer(match[2]))
            if len(recs) != len(ic_names):
                raise ValueError(f"icons_M length {len(recs)} != IC_* enum length {len(ic_names)}")
            for idx, item in enumerate(recs):
                if used_icons is not None and ic_names[idx] not in used_icons:
                    icon_rle_by_idx[idx] = None
                    continue
                offset = int(item[1])
                w, h = list(map(int, item[2][1:].split(",")))
                if w * h > 1024:
                    raise ValueError(f"Icon {ic_names[idx]} exceeds 1024 px ({w}x{h})")
                stride = (w + 1) // 2
                raw = original[offset:offset + stride * h]
                if len(raw) != stride * h:
                    raise ValueError(f"Truncated icon {ic_names[idx]}")
                pixels = bytearray(w * h)
                p = 0
                for y in range(h):
                    row = raw[y * stride:(y + 1) * stride]
                    for x in range(w):
                        pixels[p] = (row[x >> 1] & 15) if (x & 1) else (row[x >> 1] >> 4)
                        p += 1
                rle = rle_encode_4bit(pixels)
                if rle_decode_4bit(rle, w * h) != bytes(pixels):
                    raise ValueError(f"Icon {ic_names[idx]} RLE verification failed")
                icon_rle_by_idx[idx] = (rle, w, h)
                kept_icons += 1
        else:
            for item in record.finditer(match[2]):
                offset = int(item[1])
                _, _, w, h, _ = list(map(int, item[2][1:].split(",")))
                chunk = glyph_stream(original, offset, w * h)
                streams[(offset, item[2])] = chunk

    all_chunks = list(streams.values()) + [v[0] for v in icon_rle_by_idx.values() if v is not None]
    if not all_chunks:
        raise ValueError("No drawing tables found")
    packed, offsets = compact(all_chunks)

    def relocate(match):
        if match[1].startswith("const icon"):
            out_items = []
            for idx in range(len(ic_names)):
                entry = icon_rle_by_idx[idx]
                if entry is None:
                    out_items.append("{0,0,0}")
                else:
                    rle, w, h = entry
                    out_items.append(f"{{{offsets[rle]},{w},{h}}}")
            return match[1] + ",".join(out_items) + match[3]

        def rewrite(item):
            chunk = streams[(int(item[1]), item[2])]
            return "{" + str(offsets[chunk]) + item[2] + "}"

        return match[1] + record.sub(rewrite, match[2]) + match[3]

    text = table.sub(relocate, text)
    text = re.sub(
        r"(const unsigned char asset_blob\[\]=\{)[^}]+(\};)",
        lambda m: m[1] + ",".join(map(str, packed)) + m[2],
        text,
        count=1,
    )
    output.write_text(text, encoding="utf8")
    print(
        f"Upstream bitmap pool: {len(original)} -> {len(packed)} B | "
        f"fonts: {glyphs_before}->{glyphs_after} glyphs | "
        f"icons: {len(ic_names)}->{kept_icons} (4-bit RLE verified)"
    )
