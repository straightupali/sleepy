"""Pictures for Sleepy: song titles, covers, what Windy says. The PC draws the text, so any language works."""
import functools
import io
import os
import re
import unicodedata

from PIL import Image, ImageDraw, ImageFont

COVER = 112
MAX_W = 512                      # widest title Sleepy keeps

_WIN = os.path.join(os.environ.get("WINDIR", r"C:\Windows"), "Fonts")
_LINUX = "/usr/share/fonts/truetype/dejavu"
# tried in this order: the first font that has every character wins
FONTS = {
    True: ["seguisb.ttf", "segoeui.ttf", "tahomabd.ttf", "msyhbd.ttc", "YuGothB.ttc", "malgunbd.ttf", "Nirmala.ttc", "NirmalaB.ttf", "LeelUIsl.ttf", "DejaVuSans-Bold.ttf"],
    False: ["segoeui.ttf", "tahoma.ttf", "msyh.ttc", "YuGothR.ttc", "malgun.ttf", "Nirmala.ttc", "Nirmala.ttf", "LeelawUI.ttf", "DejaVuSans.ttf"],
}


@functools.lru_cache(None)
def _font(name, size):
    for folder in (_WIN, _LINUX):
        try:
            return ImageFont.truetype(os.path.join(folder, name), size, layout_engine=ImageFont.Layout.BASIC)
        except OSError:
            pass
    return None


@functools.lru_cache(4096)
def _has(name, size, ch):
    """False if the font would draw its 'missing character' box."""
    f = _font(name, size)
    a, b = f.getmask(ch), f.getmask("\U0010fffe")
    return a.size != b.size or bytes(a) != bytes(b)


def _shape(text):
    """Arabic letters joined and put in drawing order. Returns (text, reads right to left)."""
    rtl = next((unicodedata.bidirectional(c) in ("R", "AL") for c in text if unicodedata.bidirectional(c) in ("L", "R", "AL")), False)
    if any(unicodedata.bidirectional(c) in ("R", "AL") for c in text):
        import arabic_reshaper
        from bidi.algorithm import get_display
        text = get_display(arabic_reshaper.reshape(text))
    return text, rtl


def _pick_font(text, bold, size):
    best, most = None, -1
    for name in FONTS[bold]:
        if not _font(name, size):
            continue
        n = sum(_has(name, size, c) for c in text if not c.isspace())
        if n > most:
            best, most = name, n
        if n == sum(not c.isspace() for c in text):
            break
    return best


def text_mask(text, size, height, bold=False, max_w=MAX_W):
    """-> (width, height, 4-bit alpha bytes, right to left)"""
    text = re.sub(r"\s+", " ", "".join(c for c in text if unicodedata.category(c)[0] != "C" or c == " ")).strip() or " "
    shaped, rtl = _shape(text)
    name = _pick_font(shaped, bold, size)
    font = _font(name, size) if name else ImageFont.load_default(size)
    if name:
        shaped = "".join(c for c in shaped if c.isspace() or _has(name, size, c)).strip() or " "      # emoji and the like
    if font.getlength(shaped) > max_w - 4:                # cut the end of the sentence, which is on the left in Arabic
        while font.getlength(shaped + "...") > max_w - 4:
            shaped = shaped[1:] if rtl else shaped[:-1]
        shaped = "..." + shaped if rtl else shaped + "..."
    w = min(max_w, int(font.getlength(shaped)) + 3)
    w += w & 1
    im = Image.new("L", (w, height), 0)
    ImageDraw.Draw(im).text((1, round(height * 0.74)), shaped, 255, font, anchor="ls")
    return w, height, _pack(im), rtl


def _pack(im):
    """8-bit picture -> 4 bits per pixel. Its width has to be even."""
    px = [(v * 15 + 127) // 255 for v in im.tobytes()]
    return bytes(px[i] << 4 | px[i + 1] for i in range(0, len(px), 2))


def text_pages(text, size, leading, width, lines):
    """A longer text, wrapped and centred like subtitles -> [(width, height, 4-bit alpha bytes, how many characters)], one per page"""
    text = re.sub(r"\s+", " ", "".join(c for c in text if unicodedata.category(c)[0] != "C" or c.isspace())).strip()
    name = _pick_font(_shape(text)[0], False, size)
    font = _font(name, size) if name else ImageFont.load_default(size)
    # these fonts have no emoji: out with them, and with the gap they leave
    text = "".join(c for c in text if not "\ufe00" <= c <= "\ufe0f" and (c.isspace() or c.isalpha() or not name or _has(name, size, c)))
    text = re.sub(r"\s+(?=[.,!?;:\u060c\u061b\u061f]|$)", "", re.sub(r"\s+", " ", text)).strip()
    clean = lambda s: "".join(c for c in s if c.isspace() or not name or _has(name, size, c)).strip()
    fits = lambda s: font.getlength(clean(_shape(s)[0])) <= width - 4
    rows, row = [], ""
    for word in text.split(" "):
        if row and not fits(row + " " + word):
            rows.append(row)
            row = ""
        while not fits(word) and len(word) > 1:           # a long link: cut it wherever it is full
            n = next((i for i in range(len(word) - 1, 0, -1) if fits(word[:i])), 1)
            rows.append(word[:n])
            word = word[n:]
        row = (row + " " + word).strip()
    rows = [r for r in rows + [row] if clean(_shape(r)[0])]
    pages = []
    for i in range(0, len(rows), lines):
        part = [clean(_shape(r)[0]) for r in rows[i:i + lines]]
        w = min(width, max(int(font.getlength(r)) for r in part) + 4)
        w += w & 1
        im = Image.new("L", (w, leading * len(part)), 0)
        d = ImageDraw.Draw(im)
        for n, r in enumerate(part):
            d.text((w / 2, n * leading + round(leading * 0.74)), r, 255, font, anchor="ms")
        pages.append((w, im.height, _pack(im), sum(map(len, part))))
    return pages


def load_cover(data, app=""):
    """Thumbnail bytes -> square 112x112 picture, or None"""
    try:
        im = Image.open(io.BytesIO(data)).convert("RGB")
    except Exception:
        return None
    if "spotify" in app.lower() and im.size == (300, 300):
        im = im.crop((33, 0, 267, 234))                   # Spotify adds a frame and its name around the cover
    s = min(im.size)
    x, y = (im.width - s) // 2, (im.height - s) // 2
    return im.crop((x, y, x + s, y + s)).resize((COVER, COVER), Image.Resampling.LANCZOS)


_BAYER = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)


def to_565(im):
    """RGB565, low byte first, with a fine dither so skies don't turn into stripes."""
    out, w, px = bytearray(im.width * im.height * 2), im.width, im.tobytes()
    for i in range(w * im.height):
        d = _BAYER[(i // w & 3) << 2 | i % w & 3]
        r, g, b = px[3 * i], px[3 * i + 1], px[3 * i + 2]
        v = min(31, (r + d // 2) >> 3) << 11 | min(63, (g + d // 4) >> 2) << 5 | min(31, (b + d // 2) >> 3)
        out[2 * i], out[2 * i + 1] = v & 255, v >> 8
    return bytes(out)


def accent(im):
    """The colour that stands out in the cover, bright enough for a dark screen, as RGB565. 0 = nothing stands out."""
    small = im.resize((32, 32)).quantize(12)
    pal, best, top = small.getpalette(), None, 0
    for count, idx in small.getcolors():
        r, g, b = pal[3 * idx:3 * idx + 3]
        hi, lo = max(r, g, b), min(r, g, b)
        score = (hi - lo) / 255 * (hi / 255) ** 0.5 * (count / 1024) ** 0.35
        if hi - lo > 45 and score > top:
            best, top = (r, g, b), score
    if not best:
        return 0
    k = max(1.0, 200 / max(best))
    r, g, b = (min(255, int(c * k)) for c in best)
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
