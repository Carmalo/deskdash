"""Buddy source art. Meet Mote: a cream loaf-blob with a bulb on a stalk.
The bulb (and belly button) is its mood light: bright when you're around, dim when not.

Edit the char grids below, then run `python3 build.py`.
Every grid is drawn at an (x, y) on a 32x32 canvas. '.' = transparent.
"""

# hex colours, one char each
PALETTE = {
    "c": "#E6DDC6",  # body cream
    "s": "#B9AF96",  # body shade, stalk, arms
    "k": "#26221D",  # eyes, mouth
    "w": "#FFF8E8",  # eye highlight
    "r": "#D98C86",  # cheeks, tongue, heart
    "a": "#A9C46A",  # bulb + belly button (mood light)
    "t": "#9DB7C0",  # tear
    "z": "#A9C46A",  # zzz
    "p": "#D98C86",  # sparks
}

# the mood light changes colour per mood
MOOD_PALETTE = {
    "SLEEPY": {"a": "#6F7D4A", "z": "#8A8272"},
    "SAD": {"a": "#5A6240"},
}

# body: (first col, last col) per row, rows 10..28
BODY_TOP = 10
BODY = [(10, 21), (8, 23), (7, 24), (6, 25)] + [(5, 26)] * 12 + [(6, 25), (7, 24), (8, 23)]
FEET = [(9, 13), (18, 22)]  # drawn on 2 rows under the body

# small grids: (x, y, rows)
G = lambda x, y, *rows: (x, y, list(rows))

ANTENNA = {
    "up": G(14, 2, ".aa.", "aaaa", "aaaa", ".aa.", ".ss.", ".ss.", ".ss.", ".ss."),
    "left": G(12, 2, ".aa...", "aaaa..", "aaaa..", ".aa...", "..ss..", "..ss..", "...ss.", "...ss."),
    "right": G(14, 2, "...aa.", "..aaaa", "..aaaa", "...aa.", "..ss..", "..ss..", ".ss...", ".ss..."),
    "droop": G(10, 7, "aasss..", "aaa.ss.", ".aa..ss"),
}

# left-hand versions; the right side is mirrored in build.py
EYES = {
    "wide": G(11, 15, "kkk", "kwk", "kkk", "kkk"),
    "dot": G(11, 16, "kk", "kk", "kk"),
    "blink": G(11, 18, "kk"),
    "happy": G(11, 17, ".k.", "k.k"),
    "closed": G(11, 18, "kkk"),
    "sad": G(11, 14, "..k", ".k.", "...", "kkk", "kwk", "kkk"),
}
CHEEK = G(8, 20, "rr")

MOUTH = {
    "big": G(14, 21, "kkkk", "krrk", ".kk."),
    "smile": G(14, 21, "k..k", ".kk."),
    "tiny": G(15, 22, "kk"),
    "frown": G(14, 22, ".kk.", "k..k"),
}

ARMS = {  # left arm, mirrored for the right
    "down": G(3, 18, "ss", "ss", "ss", "ss"),
    "up": G(3, 11, "ss.", "ss.", ".ss", ".ss"),
}

BUTTON = G(15, 25, "aa", "aa")
FRECKLES = [G(21, 13, "s"), G(8, 25, "s")]

SPARK = G(0, 0, ".p.", "ppp", ".p.")
HEART = G(0, 0, ".r.r.", "rrrrr", ".rrr.", "..r..")
Z_SMALL = G(0, 0, "zzzz", "..z.", ".z..", "zzzz")
Z_BIG = G(0, 0, "zzzzz", "...z.", "..z..", ".z...", "zzzzz")
TEAR = G(0, 0, "t", "t")


def at(patch, x, y):
    return (x, y, patch[2])


# per frame: dy (body bob), antenna, eyes, mouth, arms (left, right), cheeks,
# extras (absolute, don't bob), face extras (bob with body)
MOODS = {
    "HYPED": {
        "label": "cooking",
        "frames": [
            dict(dy=0, ant="left", eyes="wide", mouth="big", arms=("up", "down"), cheeks=True,
                 extras=[at(SPARK, 1, 5), at(SPARK, 27, 12)]),
            dict(dy=-1, ant="up", eyes="wide", mouth="big", arms=("down", "up"), cheeks=True,
                 extras=[at(SPARK, 28, 6)]),
            dict(dy=0, ant="right", eyes="wide", mouth="big", arms=("up", "down"), cheeks=True,
                 extras=[at(SPARK, 1, 11), at(SPARK, 26, 4)]),
            dict(dy=-1, ant="up", eyes="wide", mouth="big", arms=("down", "up"), cheeks=True,
                 extras=[at(SPARK, 2, 3)]),
        ],
    },
    "HAPPY": {
        "label": "vibing",
        "frames": [
            dict(dy=0, ant="left", eyes="happy", mouth="smile", arms=("down", "down"), cheeks=True, extras=[]),
            dict(dy=0, ant="up", eyes="happy", mouth="smile", arms=("down", "down"), cheeks=True,
                 extras=[at(HEART, 25, 6)]),
            dict(dy=0, ant="right", eyes="dot", mouth="smile", arms=("down", "down"), cheeks=True,
                 extras=[at(HEART, 26, 3)]),
            dict(dy=0, ant="up", eyes="blink", mouth="smile", arms=("down", "down"), cheeks=True, extras=[]),
        ],
    },
    "SLEEPY": {
        "label": "eepy",
        "frames": [
            dict(dy=1, ant="droop", eyes="closed", mouth="tiny", arms=("down", "down"), cheeks=True,
                 extras=[at(Z_SMALL, 24, 9)]),
            dict(dy=2, ant="droop", eyes="closed", mouth="tiny", arms=("down", "down"), cheeks=True,
                 extras=[at(Z_SMALL, 24, 9), at(Z_BIG, 25, 2)]),
            dict(dy=1, ant="droop", eyes="closed", mouth="tiny", arms=("down", "down"), cheeks=True,
                 extras=[at(Z_BIG, 25, 2)]),
        ],
    },
    "SAD": {
        "label": "miss u",
        "frames": [
            dict(dy=2, ant="droop", eyes="sad", mouth="frown", arms=("down", "down"), cheeks=False,
                 extras=[], face=[at(TEAR, 10, 21)]),
            dict(dy=2, ant="droop", eyes="sad", mouth="frown", arms=("down", "down"), cheeks=False,
                 extras=[], face=[at(TEAR, 10, 23)]),
            dict(dy=2, ant="droop", eyes="sad", mouth="frown", arms=("down", "down"), cheeks=False,
                 extras=[], face=[at(TEAR, 10, 25)]),
            dict(dy=2, ant="droop", eyes="sad", mouth="frown", arms=("down", "down"), cheeks=False,
                 extras=[], face=[]),
        ],
    },
}

THEME = {  # ui_theme.h
    "BG": "#121110",
    "PANEL": "#1D1B18",
    "TEXT": "#E6DDC6",
    "MUTED": "#8A8272",
    "ACCENT": "#A9C46A",
    "ACCENT2": "#D98C86",
}
