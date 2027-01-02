#!/usr/bin/env python3
# Genera il livello clean di Coccode in tre forme coerenti:
# JSON per l'editor web, header C++ per il gioco e anteprima PNG.
# Le collisioni oblique usano valori dedicati, documentati nel JSON.
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path.home() / "workspace/your_files/platform2d"
W, H = 64, 18

background = [None] * (W * H)
decor = [None] * (W * H)
front = [None] * (W * H)
scene = [None] * (W * H)  # Scene Object: si vede, non collide
terrain = [None] * (W * H)
collision = [0] * (W * H)

def idx(x, y):
    return y * W + x

def put(layer, x, y, value):
    if 0 <= x < W and 0 <= y < H:
        layer[idx(x, y)] = value

def fill_below(x, first_row, slope=False, under_tile=None):
    # Strati orizzontali continui in tutto il livello: terra
    # T1/T40, poi T2 e T48 in fondo. Sotto il piede di una
    # pendenza serve pero' il raccordo terra T56-T59: continua
    # la profondita' della superficie, cosi' la fascia grass non
    # viene tagliata da un blocco verticale di terra.
    for offset, y in enumerate(range(first_row, H)):
        if y <= 14:
            if offset == 0 and under_tile:
                tile_id = under_tile
            else:
                tile_id = "T40" if slope and offset == 0 else "T1"
        elif y == 15:
            tile_id = "T2"
        else:
            tile_id = "T48"
        put(terrain, x, y, tile_id)
        collision[idx(x, y)] = 1

def flat(x, height):
    row = H - height
    put(terrain, x, row, "T0")
    collision[idx(x, row)] = 1
    fill_below(x, row + 1)

def gentle_up(x, start_height):
    # Raccordi curvi: T54 parte dal piano, T52 arriva al piano
    # alto. In mezzo la pendenza dolce resta continua.
    row = H - start_height - 1
    put(terrain, x, row, "T54")
    collision[idx(x, row)] = 10
    put(terrain, x + 1, row, "T52")
    collision[idx(x + 1, row)] = 8
    fill_below(x, row + 1, slope=True, under_tile="T56")
    fill_below(x + 1, row + 1, slope=True)

def gentle_down(x, start_height):
    row = H - start_height
    put(terrain, x, row, "T53")
    collision[idx(x, row)] = 9
    put(terrain, x + 1, row, "T55")
    collision[idx(x + 1, row)] = 11
    fill_below(x, row + 1, slope=True)
    fill_below(x + 1, row + 1, slope=True, under_tile="T57")

def steep_up(x, start_height):
    row = H - start_height - 1
    put(terrain, x, row, "T38")
    collision[idx(x, row)] = 6
    fill_below(x, row + 1, slope=True, under_tile="T58")

def steep_down(x, start_height):
    row = H - start_height
    put(terrain, x, row, "T39")
    collision[idx(x, row)] = 7
    fill_below(x, row + 1, slope=True, under_tile="T59")

# Profilo pulito: piano, colline dolci, casa, salita ripida,
# ponte su un avvallamento e tratto finale con l'uovo.
for x in range(0, 9):
    flat(x, 4)
gentle_up(9, 4)
for x in range(11, 15):
    flat(x, 5)
gentle_up(15, 5)
for x in range(17, 27):
    flat(x, 6)
gentle_down(27, 6)
for x in range(29, 33):
    flat(x, 5)
steep_up(33, 5)
for x in range(34, 38):
    flat(x, 6)
gentle_down(38, 6)
# Avvallamento con ponte di legno alla stessa quota del percorso.
for x in range(40, 44):
    flat(x, 3)
    put(terrain, x, 13, "T17")
    collision[idx(x, 13)] = 1
put(decor, 40, 14, "T6")
put(decor, 43, 14, "T6")
for x in range(44, 48):
    flat(x, 5)
gentle_up(48, 5)
for x in range(50, 56):
    flat(x, 6)
steep_down(56, 6)
for x in range(57, 64):
    flat(x, 5)

# Casa sul pianoro, divisa come nel gioco di lordcambion:
# il tetto e' Collidable, cosi' Coccode ci sale e ci cammina
# sopra; muri T11 e fondazione T47 sono Scene Object sul layer
# scene, collisioni 0, e Coccode ci passa davanti sul grass
# T0 riga 12. Dietro porta e finestre la casa resta completa,
# senza buchi. Porta T49/T50 e finestre T51 stanno sul layer
# front, davanti alla casa e dietro Coccode.
for x in range(19, 25):
    put(scene, x, 11, "T47")
    put(scene, x, 10, "T11")
put(front, 20, 10, "T51")
put(front, 23, 10, "T51")
put(front, 22, 10, "T49")
put(front, 22, 11, "T50")
roof_rows = [
    (9, [(18, "T43"), (19, "T44"), (20, "T33"), (21, "T33"),
         (22, "T33"), (23, "T33"), (24, "T45"), (25, "T46")]),
    (8, [(20, "T43"), (21, "T44"), (22, "T45"), (23, "T46")]),
]
# Regola generale dei tetti: T9/T10 ripidi, T32 colmo,
# T33 centro e T43-T46 dolci, quando fanno da tetto, stanno
# sul layer terrain Collidable con la collisione della loro
# superficie. Solo il resto della casa e' Scene Object.
ROOF_COLLISION = {
    "T9": 6, "T10": 7, "T32": 1, "T33": 1,
    "T43": 2, "T44": 3, "T45": 4, "T46": 5,
}
for row, cells in roof_rows:
    for x, tile_id in cells:
        put(terrain, x, row, tile_id)
        collision[idx(x, row)] = ROOF_COLLISION[tile_id]

# Decorazioni leggere, senza coprire il percorso.
for x, y, tile_id in [
    (2, 13, "T3"), (5, 13, "T4"), (7, 13, "T31"),
    (12, 12, "T3"), (14, 12, "T4"), (18, 11, "T3"),
    (26, 11, "T4"), (32, 12, "T3"),
    (35, 11, "T4"), (37, 11, "T3"), (45, 12, "T3"),
    (51, 11, "T3"), (54, 11, "T4"),
    (58, 12, "T3"), (60, 12, "T4"), (62, 12, "T31"),
]:
    put(decor, x, y, tile_id)

# Props di sfondo: ogni P occupa 2x2 tile nell'anteprima e nel C++.
for x, y, prop_id in [
    (56, 1, "P0"), (8, 2, "P1"), (31, 1, "P1"), (46, 2, "P1"),
    (4, 12, "P2"), (29, 11, "P2"), (52, 10, "P2"), (59, 11, "P2"),
]:
    put(background, x, y, prop_id)

objects = [
    {"id": "casa", "type": "house", "x": 18, "y": 8, "w": 8, "h": 4,
     "link": "", "note": "Tetto Collidable calpestabile; muri, fondazione, porta e finestre Scene Object, Coccode passa davanti",
     "props": {"objectType": "Misto", "collidable": True,
               "roofObjectType": "Collidable", "roofCollidable": True,
               "roofLayer": "terrain",
               "roofTiles": ["T43", "T44", "T33", "T45", "T46"],
               "bodyObjectType": "Scene Object", "bodyCollidable": False,
               "layer": "scene", "frontLayer": "front",
               "sceneTiles": ["T11", "T47"],
               "frontTiles": ["T49", "T50", "T51"]}},
    {"id": "spawn", "type": "spawn", "x": 2, "y": 13, "w": 1, "h": 1,
     "link": "", "note": "Partenza sul tratto piano", "props": {}},
    {"id": "cartello-inizio", "type": "sign", "x": 4, "y": 13, "w": 1, "h": 1,
     "link": "", "note": "Colline dolci avanti", "props": {}},
    {"id": "checkpoint-casa", "type": "checkpoint", "x": 18, "y": 11, "w": 1, "h": 1,
     "link": "", "note": "Prima della casa", "props": {}},
    {"id": "uovo-finale", "type": "egg", "x": 61, "y": 12, "w": 1, "h": 1,
     "link": "cancello-mulino", "note": "Dietro il cancello del grande enigma", "props": {}},
    # Un solo grande enigma per livello, stile Professor Layton:
    # "Il mulino fermo". Pezzi raccolti esplorando, tre fasi dello
    # stesso meccanismo in un pannello unico, un solo sblocco.
    {"id": "ingranaggio-piccolo", "type": "puzzle_piece", "x": 6, "y": 13, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 1: raggio 34", "props": {"puzzle": "mulino-fermo", "phase": 1, "kind": "gear", "index": 0, "radius": 34}},
    {"id": "ingranaggio-medio", "type": "puzzle_piece", "x": 14, "y": 12, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 1: raggio 48", "props": {"puzzle": "mulino-fermo", "phase": 1, "kind": "gear", "index": 1, "radius": 48}},
    {"id": "ingranaggio-grande", "type": "puzzle_piece", "x": 24, "y": 11, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 1: raggio 62", "props": {"puzzle": "mulino-fermo", "phase": 1, "kind": "gear", "index": 2, "radius": 62}},
    {"id": "sacco-1kg", "type": "puzzle_piece", "x": 34, "y": 11, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 2: sacco 1 kg", "props": {"puzzle": "mulino-fermo", "phase": 2, "kind": "sack", "index": 0, "kg": 1}},
    {"id": "sacco-2kg", "type": "puzzle_piece", "x": 36, "y": 11, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 2: sacco 2 kg", "props": {"puzzle": "mulino-fermo", "phase": 2, "kind": "sack", "index": 1, "kg": 2}},
    {"id": "sacco-3kg", "type": "puzzle_piece", "x": 38, "y": 11, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 2: sacco 3 kg", "props": {"puzzle": "mulino-fermo", "phase": 2, "kind": "sack", "index": 2, "kg": 3}},
    {"id": "sacco-5kg", "type": "puzzle_piece", "x": 42, "y": 12, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 2: sacco 5 kg sul ponte", "props": {"puzzle": "mulino-fermo", "phase": 2, "kind": "sack", "index": 3, "kg": 5}},
    {"id": "maniglia-valvola", "type": "puzzle_piece", "x": 48, "y": 11, "w": 1, "h": 1,
     "link": "mulino-fermo", "note": "Fase 3: serve per ruotare i tubi", "props": {"puzzle": "mulino-fermo", "phase": 3, "kind": "valve_handle", "index": 0}},
    {"id": "mulino-fermo", "type": "big_puzzle", "x": 53, "y": 10, "w": 3, "h": 3,
     "link": "cancello-mulino", "note": "Grande enigma unico del livello: E o click apre il pannello Layton",
     "props": {"title": "Il mulino fermo", "phases": ["ingranaggi", "contrappeso", "tubi"], "hints": True, "reset": "fase"}},
    {"id": "cancello-mulino", "type": "puzzle_gate", "x": 57, "y": 0, "w": 1, "h": 13,
     "link": "mulino-fermo", "note": "Alto fino in cima: niente planata o wall-jump, si apre solo risolvendo il grande enigma",
     "props": {"puzzle": "mulino-fermo", "opens": "egg", "objectType": "Collidable", "collidable": True}},
]

level = {
    "schema": "coccode-level",
    "version": 1,
    "name": "Livello Clean",
    "world": 1,
    "theme": "giorno",
    "tileSize": 16,
    "metersPerTile": 0.5,
    "origin": "top-left",
    "width": W,
    "height": H,
    "gravity": -28,
    "layers": {
        "background": background,
        "decor": decor,
        "front": front,
        "scene": scene,
        "terrain": terrain,
        "collision": collision,
    },
    "objectTypes": {
        "Collidable": "Terreno, piattaforme, pendenze, tetti, ponte e cancello enigma: hanno collisioni Box2D; sui tetti Coccode sale e cammina.",
        "Scene Object": "Muri e fondazione casa, alberi, decorazioni e cartelli: si vedono nella scena ma non hanno collisioni, Coccode ci passa davanti.",
    },
    "playerScale": {
        "tilePixels": 20, "doorPixels": 40,
        "coccodeSpritePixels": 32, "polloSpritePixels": 24,
        "coccodeCapsuleMeters": 0.60, "polloCapsuleMeters": 0.38,
    },
    "objects": objects,
    "customTileset": None,
    "collisionLegend": {
        "0": "vuoto",
        "1": "pieno (anche T32 colmo e T33 centro tetto)",
        "2": "pendenza dolce sale verso destra, meta bassa (T34 collina/T43 tetto)",
        "3": "pendenza dolce sale verso destra, meta alta (T35 collina/T44 tetto)",
        "4": "pendenza dolce scende verso destra, meta alta (T36 collina/T45 tetto)",
        "5": "pendenza dolce scende verso destra, meta bassa (T37 collina/T46 tetto)",
        "6": "pendenza ripida sale verso destra (T38 collina/T9 tetto)",
        "7": "pendenza ripida scende verso destra (T39 collina/T10 tetto)",
        "8": "raccordo cima salita T52: meta alta -> pieno, curva che finisce orizzontale",
        "9": "raccordo cima discesa T53: pieno -> meta alta, curva che parte orizzontale",
        "10": "raccordo piede salita T54: vuoto -> meta alta, curva che parte orizzontale",
        "11": "raccordo piede discesa T55: meta alta -> vuoto, curva che finisce orizzontale",
    },
    "notes": "Sprite consecutive: T0 ha superficie erba a y=0 attaccata alla terra, bordi diagonali con stessa altezza e colori per profondita, casa appoggiata su fondazione T47. Casa divisa: tetto Collidable sul layer terrain, Coccode ci sale e ci cammina sopra; muri T11 e fondazione T47 Scene Object sul layer scene con collisioni 0, Coccode passa davanti sul grass collidable. Porta T49/T50 e finestre T51 sul layer front davanti a muro T11 e fondazione T47 continui, dietro Coccode. Scala: tile 20 px, porta 40 px, Coccode 32 px, pollo 24 px. Raccordi curvi T54/T52 salita e T53/T55 discesa collegano pendenze dolci e terra piatta continua; sotto il piede T56/T57 e sotto le ripide T58/T59 raccordano anche il corpo terra, senza parete verticale marrone sopra il piano. Percorso: piano, colline dolci, casa col tetto dolce, salita ripida, ponte, mulino, cancello, uovo. Un solo grande enigma per livello stile Professor Layton: Il mulino fermo, pezzi raccolti esplorando, tre fasi dello stesso meccanismo in un pannello unico, un solo sblocco finale.",
}

json_path = ROOT / "livello-clean.json"
json_path.write_text(json.dumps(level, indent=2, ensure_ascii=False) + "\n")

def numbers(layer, prefix):
    out = []
    for value in layer:
        if value is None:
            out.append(-1)
        elif isinstance(value, int):
            out.append(value)
        else:
            out.append(int(value[1:]))
    return out

def cpp_array(name, values, per_row=16):
    lines = [f"inline constexpr std::array<int, {len(values)}> {name} = {{"]
    for i in range(0, len(values), per_row):
        lines.append("    " + ", ".join(str(v) for v in values[i:i + per_row]) + ",")
    lines.append("};")
    return "\n".join(lines)

header = """#pragma once
#include <array>

// Livello clean generato da prototipi/generate_level_clean.py.
// La sorgente leggibile e modificabile e' livello-clean.json,
// compatibile con l'editor web. Qui stanno solo i numeri dei
// tile: -1 vuol dire cella vuota. Il tetto sta in TERRAIN ed
// e' Collidable: Coccode ci sale e ci cammina sopra. SCENE
// contiene gli Scene Object (muri e fondazione casa,
// decorazioni): si disegnano dietro Coccode e non hanno
// collisioni. FRONT si disegna dopo la casa e prima di
// Coccode. TERRAIN e cancello sono Collidable.
// Collisioni: 0 vuoto, 1 pieno, 2-5 pendenze dolci, 6-7
// ripide, 8-11 raccordi curvi T52-T55.
namespace level_clean
{
inline constexpr int WIDTH = 64;
inline constexpr int HEIGHT = 18;
inline constexpr float TILE_METERS = 0.5f;
inline constexpr float SPAWN_X = 1.25f;
inline constexpr float SPAWN_FEET_Y = 2.0f;
inline constexpr float CHECKPOINT_X = 9.25f;
inline constexpr float CHECKPOINT_FEET_Y = 3.0f;
inline constexpr float EGG_X = 30.75f;
inline constexpr float EGG_Y = 2.75f;

"""
header += cpp_array("BACKGROUND", numbers(background, "P")) + "\n\n"
header += cpp_array("DECOR", numbers(decor, "T")) + "\n\n"
header += cpp_array("SCENE", numbers(scene, "T")) + "\n\n"
header += cpp_array("FRONT", numbers(front, "T")) + "\n\n"
header += cpp_array("TERRAIN", numbers(terrain, "T")) + "\n\n"
header += cpp_array("COLLISION", collision) + "\n"
header += "} // namespace level_clean\n"
header_path = ROOT / "coccode-cpp/pulito/Coccode/LevelCleanData.h"
header_path.write_text(header)

# Anteprima: tile nuovi, livello intero e dettagli assemblati.
tiles_img = Image.open(ROOT / "coccode-cpp/pulito/assets/tiles.png").convert("RGB")
props_img = Image.open(ROOT / "coccode-cpp/pulito/assets/props.png").convert("RGB")
birds_img = Image.open(ROOT / "coccode-cpp/pulito/assets/birds.png").convert("RGB")
coccode_img = Image.open(ROOT / "coccode-cpp/pulito/assets/coccode.png").convert("RGB")

def cut(img, index, size, cols):
    x = (index % cols) * size
    y = (index // cols) * size
    tile = img.crop((x, y, x + size, y + size)).convert("RGBA")
    data = []
    for pixel in tile.getdata():
        data.append((0, 0, 0, 0) if pixel[:3] == (255, 0, 255) else pixel)
    tile.putdata(data)
    return tile

def paste_tile(canvas, tile_id, x, y, size):
    if tile_id is None:
        return
    if tile_id.startswith("P"):
        tile = cut(props_img, int(tile_id[1:]), 32, 9)
        canvas.alpha_composite(tile.resize((size * 2, size * 2), Image.NEAREST), (x, y))
    else:
        tile = cut(tiles_img, int(tile_id[1:]), 16, 16)
        canvas.alpha_composite(tile.resize((size, size), Image.NEAREST), (x, y))

def font(size, bold=False):
    name = "DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf"
    try:
        return ImageFont.truetype(name, size)
    except OSError:
        return ImageFont.load_default()

preview = Image.new("RGBA", (1600, 1180), (250, 240, 220, 255))
draw = ImageDraw.Draw(preview)
draw.rectangle([0, 0, 1600, 72], fill=(74, 48, 34, 255))
draw.text((28, 16), "Coccode - tile consecutivi e livello clean", font=font(34, True), fill=(255, 240, 210, 255))

new_tiles = [
    (34, "sale basso"), (35, "sale alto"), (36, "scende alto"),
    (37, "scende basso"), (38, "ripido sale"), (39, "ripido scende"),
    (40, "riempimento"), (41, "bordo sin."), (42, "bordo des."),
    (43, "tetto S basso"), (44, "tetto S alto"),
    (45, "tetto D alto"), (46, "tetto D basso"),
]
for n, (tile_id, label) in enumerate(new_tiles):
    x = 28 + n * 118
    draw.rounded_rectangle([x, 92, x + 104, 238], radius=12, fill=(255, 250, 238, 255), outline=(190, 150, 105, 255), width=2)
    draw.rectangle([x + 12, 104, x + 92, 184], fill=(150, 205, 235, 255))
    paste_tile(preview, f"T{tile_id}", x + 12, 104, 80)
    draw.text((x + 10, 192), f"T{tile_id}", font=font(20, True), fill=(140, 62, 38, 255))
    draw.text((x + 10, 216), label, font=font(14), fill=(74, 48, 34, 255))

# Livello intero in miniatura.
level_x, level_y, ts = 32, 282, 24
for yy in range(H):
    for xx in range(W):
        t = yy / max(1, H - 1)
        color = (int(150 + 105 * t), int(205 + 19 * t), int(235 - 57 * t), 255)
        draw.rectangle([level_x + xx * ts, level_y + yy * ts,
                        level_x + (xx + 1) * ts - 1, level_y + (yy + 1) * ts - 1], fill=color)
for layer in (background, terrain, scene, decor, front):
    for yy in range(H):
        for xx in range(W):
            paste_tile(preview, layer[idx(xx, yy)], level_x + xx * ts, level_y + yy * ts, ts)
for bx, by, frame in [(180, 330, 0), (520, 306, 1), (980, 338, 2), (1320, 310, 0)]:
    bird = cut(birds_img, frame, 16, 3).resize((48, 48), Image.NEAREST)
    preview.alpha_composite(bird, (bx, by))
egg = cut(tiles_img, 21, 16, 16).resize((24, 24), Image.NEAREST)
preview.alpha_composite(egg, (level_x + 61 * ts, level_y + 12 * ts))
hero = cut(coccode_img, 0, 16, 12).resize((38, 38), Image.NEAREST)  # 32 px su tile da 20, in anteprima ts=24
preview.alpha_composite(hero, (level_x + 2 * ts - 7, level_y + 14 * ts - 38))
draw.rectangle([level_x, level_y, level_x + W * ts - 1, level_y + H * ts - 1], outline=(74, 48, 34, 255), width=3)
draw.text((32, 256), "Livello clean 64x18: colline oblique, casa, ponte, uovo", font=font(24, True), fill=(74, 48, 34, 255))

# Dettaglio collina e tetto, ingranditi per vedere le cuciture.
detail_y = 760
draw.text((32, detail_y - 38), "Dettaglio: bordi consecutivi senza salti", font=font(24, True), fill=(74, 48, 34, 255))
for panel_x, title, rows in [
    (32, "Piano -> T54/T56 -> terra continua -> T55/T57 -> piano", [
        [None, None, "T54", "T52", "T0", "T0", "T53", "T55", None, None],
        ["T0", "T0", "T56", "T40", "T1", "T1", "T40", "T57", "T0", "T0"],
        ["T2", "T2", "T2", "T2", "T2", "T2", "T2", "T2", "T2", "T2"],
    ]),
    (850, "Tetto Collidable, porta/finestre front, muri Scene Object", [
        [None, None, "T43", "T44", "T45", "T46", None, None],
        ["T43", "T44", "T33", "T33", "T33", "T33", "T45", "T46"],
        [None, "T11", "T11", "T11", "T11", "T11", "T11", None],
        [None, "T47", "T47", "T47", "T47", "T47", "T47", None],
        ["T0", "T0", "T0", "T0", "T0", "T0", "T0", "T0"],
        ["T1", "T1", "T1", "T1", "T1", "T1", "T1", "T1"],
        ["T2", "T2", "T2", "T2", "T2", "T2", "T2", "T2"],
    ]),
]:
    size = 58 if panel_x < 800 else 54
    width = len(rows[0]) * size
    height = len(rows) * size
    draw.rounded_rectangle([panel_x, detail_y, panel_x + width + 24, detail_y + height + 58], radius=14, fill=(255, 250, 238, 255), outline=(190, 150, 105, 255), width=2)
    draw.rectangle([panel_x + 12, detail_y + 12, panel_x + 12 + width, detail_y + 12 + height], fill=(150, 205, 235, 255))
    for yy, row in enumerate(rows):
        for xx, tile_id in enumerate(row):
            paste_tile(preview, tile_id, panel_x + 12 + xx * size, detail_y + 12 + yy * size, size)
    if panel_x > 800:
        # Stesso ordine del gioco: casa completa dietro, finestre
        # e porta front sopra muro/fondazione continui.
        paste_tile(preview, "T51", panel_x + 12 + 2 * size, detail_y + 12 + 2 * size, size)
        paste_tile(preview, "T51", panel_x + 12 + 5 * size, detail_y + 12 + 2 * size, size)
        paste_tile(preview, "T49", panel_x + 12 + 4 * size, detail_y + 12 + 2 * size, size)
        paste_tile(preview, "T50", panel_x + 12 + 4 * size, detail_y + 12 + 3 * size, size)
    draw.text((panel_x + 14, detail_y + height + 22), title, font=font(20, True), fill=(74, 48, 34, 255))

preview_path = ROOT / "prototipi/livello-clean-anteprima.png"
preview.convert("RGB").save(preview_path)
print(json_path)
print(header_path)
print(preview_path)
