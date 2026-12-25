"""era_theme.py - the 2010s look for ERAs: pastel vaporwave, soft gradients, a striped sun, clean geometric type."""
import math
import numpy as np

THEME = {
    "decade": "2010s", "short": "'10s", "code_digit": "10", "pedal_tag": "BEDROOM STUDIO",
    "fonts": {"logo": "JosefinSans-VF.ttf", "title": "ArchivoBlack-Regular.ttf", "label": "Oswald-VF.ttf",
              "brand": "ArchivoBlack-Regular.ttf"},
    "panel": {"style": "gradient", "base": (232, 170, 200), "base2": (120, 200, 210), "trim": (255, 255, 255),
              "header_text": (40, 30, 60), "well": (36, 26, 56, 232), "well_rim": (255, 255, 255, 70),
              "well_line": (255, 255, 255, 120)},
    "colours": {"input": (255, 210, 150), "pitch": (200, 150, 255), "dist": (255, 150, 120), "delay": (240, 240, 250),
                "mod": (130, 220, 240), "amp": (255, 120, 160), "cab": (160, 240, 190), "dyn": (130, 150, 255),
                "reverb": (140, 240, 230), "master": (255, 190, 220)},
    "amp_tolex": (230, 220, 206), "amp_grille": (120, 110, 100), "amp_piping": (40, 40, 40), "amp_panel": (230, 230, 230),
    "amp_knob": (20, 20, 20), "amp_label": (20, 20, 20), "amp_logo": (40, 30, 30), "cab_cloth": (130, 120, 110),
    "cab_speakers": 2,
    "strip_face": (245, 236, 226), "strip_knob": (230, 120, 160), "strip_text": (50, 40, 60), "strip_name": "BEDROOM CHANNEL",
    "tape_face": (240, 230, 236), "tape_reel": (200, 190, 210), "tape_text": (60, 40, 70), "tape_name": "CASSETTE + LAPTOP",
    "kit": {"accent": "ffff9ad2", "background": "ff120e1a", "text": "fffff6fb", "muted": "ffe0d0e8"},
}


def panel_motif(img, page, A):
    W, H = A.W, A.H
    c = A.Cairo(W, H); cr = c.ctx
    for y in (172, 323, 474):
        c.rgba((255, 255, 255, 130)); cr.rectangle(20, y, 600, 2); cr.fill()
    img.alpha_composite(c.image())


def right_motif(img, page, A):
    W, H = A.W, A.H
    c = A.Cairo(W, H); cr = c.ctx
    c.rgba((255, 150, 200, 18)); cr.arc(960, 300, 260, 0, 2 * math.pi); cr.fill()
    for k in range(8):
        c.rgba((0, 0, 0, 255)); cr.rectangle(690, 300 + k * 24, 540, 3 + k * 1.2); cr.fill()
    img.alpha_composite(c.image())


def main_background(img, A):
    W, H = A.W, A.H
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    t = np.clip(yy / 185.0, 0, 1)
    sky = A.colorize(t, [(0, (120, 200, 220)), (0.5, (230, 170, 220)), (1, (255, 200, 170))])
    img.alpha_composite(A.to_img(sky))
    c = A.Cairo(W, H); cr = c.ctx
    import cairocffi as cairo
    g = cairo.LinearGradient(0, 30, 0, 185)
    g.add_color_stop_rgb(0, 1.0, 0.9, 0.5); g.add_color_stop_rgb(1, 1.0, 0.45, 0.7)
    cr.set_source(g); cr.arc(W / 2 + 330, 140, 90, 0, 2 * math.pi); cr.fill()
    for k in range(5):
        c.rgba((230, 170, 220, 255)); cr.rectangle(W / 2 + 230, 140 + k * 10, 200, 2 + k); cr.fill()
    img.alpha_composite(c.image())
    base = A.panel_texture("gradient", 2)
    m = A.rounded_mask(W, H, (8, 180, W - 16, H - 188), 22)
    img.paste(A.to_img(base), (0, 0), m)
    c = A.Cairo(W, H); cr = c.ctx
    c.rgba((255, 255, 255, 255)); cr.set_line_width(3); A.rr(cr, 10, 182, W - 20, H - 192, 21); cr.stroke()
    img.alpha_composite(c.image())


def main_logo(img, A):
    W, H = A.W, A.H
    f = A.font("ArchivoBlack-Regular.ttf", 96)
    img.alpha_composite(A.text_layer(W, H, (474, 96), "ERAs", f, (255, 120, 190, 255), "mm"))
    img.alpha_composite(A.text_layer(W, H, (468, 90), "ERAs", f, (40, 30, 70, 255), "mm"))
    g = A.font("JosefinSans-VF.ttf", 62)
    img.alpha_composite(A.text_layer(W, H, (742, 92), "2010s", g, (255, 255, 255, 255), "mm"))
    s = A.font("JosefinSans-VF.ttf", 20)
    img.alpha_composite(A.text_layer(W, H, (600, 156), "E C H O S C A P E   ·   D E C A D E   M U L T I - F X", s, (40, 30, 70, 255), "mm"))

THEME["pedal_style"] = "boutique"
