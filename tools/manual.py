# PREMIX (NINE HANDS | DSP) - notice PDF en français, illustrée avec le rendu réel du plugin (tools/render).
# Usage : python3 tools/manual.py <dossier des captures (sortie de tools/render)> <fichier PDF de sortie>
import os, sys, re, subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import (BaseDocTemplate, PageTemplate, NextPageTemplate, Frame, Paragraph, Spacer, Image as RLImage,
                                Table, TableStyle, PageBreak, KeepTogether)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHOTS = sys.argv[1]
OUT = sys.argv[2]
VERSION = re.search(r"project\(PreMix VERSION ([0-9.]+)\)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)
TMP = os.path.join(os.path.dirname(os.path.abspath(OUT)), "notice_tmp")
os.makedirs(TMP, exist_ok=True)

FONTS = os.path.join(ROOT, "fonts"); FONTS2 = os.path.join(ROOT, "tools", "fonts_notice")
for n, f, d in (("Pop", "Poppins-Regular", FONTS), ("PopL", "Poppins-Light", FONTS2), ("PopM", "Poppins-Medium", FONTS), ("PopB", "Poppins-Bold", FONTS),
                ("Title", "BarlowCondensed-ExtraBold", FONTS2)):
    pdfmetrics.registerFont(TTFont(n, os.path.join(d, f + ".ttf")))

ACC = colors.HexColor("#1679DB"); ACC_L = colors.HexColor("#8CC4FF")        # bleu de PreMix (design v2)
DARK = colors.HexColor("#1A1C22"); GREY = colors.HexColor("#646B76"); LIGHT = colors.HexColor("#E7F1FC")
LOGO_PNG = os.path.join(TMP, "nine_hands_logo_blanc.png")
subprocess.run(["rsvg-convert", "-w", "1200", os.path.join(ROOT, "logo", "NineHandsLogoWhite.svg"), "-o", LOGO_PNG], check=True)

def shot(name): return Image.open(os.path.join(SHOTS, name)).convert("RGB")
src = shot("PreMix_apercu_2x.png")
k = src.width / 1600.0                                  # repère de l'interface : 1600 unités de large

def annotate(im, marks, name):
    a = im.copy(); dr = ImageDraw.Draw(a)
    fnt = ImageFont.truetype(os.path.join(FONTS, "Poppins-Bold.ttf"), 30)
    for n, x, y in marks:
        cx, cy, r = x * k, y * k, 24
        dr.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(255, 255, 255), outline=(22, 121, 219), width=5)
        dr.text((cx, cy + 1), str(n), font=fnt, fill=(10, 60, 120), anchor="mm")
    p = os.path.join(TMP, name); a.save(p); return p

ann1 = annotate(src, [(1, 584, 60), (2, 145, 130), (3, 160, 321), (4, 160, 409), (5, 347, 311), (6, 547, 133), (7, 547, 267),
                      (8, 622, 147), (9, 578, 409), (10, 1054, 267), (11, 1054, 133), (12, 1253, 311), (13, 1530, 130), (14, 1404, 321), (15, 1431, 409)], "annotated.png")

def crop_u(im, box): return im.crop(tuple(int(v * k) for v in box))
bars = os.path.join(TMP, "bars.png")
a = crop_u(src, (596, 40, 1004, 80)); b = crop_u(shot("PreMix_status_2x.png"), (596, 40, 1004, 80))
st_img = Image.new("RGB", (a.width, a.height * 2 + 12), (255, 255, 255)); st_img.paste(a, (0, 0)); st_img.paste(b, (0, a.height + 12)); st_img.save(bars)
vu = os.path.join(TMP, "vu.png"); crop_u(src, (591, 111, 1009, 369)).save(vu)
cons = os.path.join(TMP, "console.png"); crop_u(src, (590, 384, 1010, 452)).save(cons)

# ---------- couverture : fenêtre détourée (coins arrondis) sur fond noir, reflet au sol, halo bleu très doux ----------
cutw, cuth = src.size
rmask = Image.new("L", src.size, 0); ImageDraw.Draw(rmask).rounded_rectangle((0, 0, cutw - 1, cuth - 1), radius=int(10 * k), fill=255)
cut = Image.new("RGBA", src.size, (0, 0, 0, 0)); cut.paste(src, (0, 0), rmask)
cw, ch = cut.size
pad = int(cw * 0.10)
canvas = Image.new("RGBA", (cw + 2 * pad, int(ch * 1.30) + pad), (0, 0, 0, 255))
yy, xx = np.mgrid[0:canvas.height, 0:canvas.width].astype(np.float64)
gcx, gcy = canvas.width / 2, pad + ch * 0.45
glow = np.exp(-(((xx - gcx) / (cw * 0.52)) ** 2 + ((yy - gcy) / (ch * 0.7)) ** 2)) * 34
edge = np.clip(np.minimum.reduce([xx, canvas.width - 1 - xx, yy, canvas.height - 1 - yy]) / (pad * 0.9), 0, 1)
glow *= edge ** 2
halo = np.dstack([glow * 0.10, glow * 0.48, glow * 0.86, np.full_like(glow, 255)]).astype(np.uint8)
canvas = Image.alpha_composite(canvas, Image.fromarray(halo, "RGBA"))
refl = cut.transpose(Image.FLIP_TOP_BOTTOM)
ra = np.array(refl).astype(np.float64)
fade = np.clip(1 - np.arange(refl.height) / (refl.height * 0.30), 0, 1) ** 1.6 * 0.22
ra[..., 3] *= fade[:, None]
canvas.alpha_composite(Image.fromarray(ra.astype(np.uint8), "RGBA"), (pad, pad + ch + 6))
canvas.alpha_composite(cut, (pad, pad))
canvas = canvas.crop((0, 0, canvas.width, pad + int(ch * 1.28)))
cover = os.path.join(TMP, "cover_cutout.png"); canvas.convert("RGB").save(cover)
COVER_PAD, COVER_CW, COVER_CH = pad, cw, ch

def img(path, width):
    im = Image.open(path); h = width * im.height / im.width
    return RLImage(path, width=width, height=h)

# ---------- styles ----------
st = {
    "h1": ParagraphStyle("h1", fontName="PopB", fontSize=20, leading=24, textColor=ACC, spaceAfter=8, spaceBefore=4, keepWithNext=1),
    "h2": ParagraphStyle("h2", fontName="PopM", fontSize=13, leading=17, textColor=DARK, spaceAfter=4, spaceBefore=10, keepWithNext=1),
    "p": ParagraphStyle("p", fontName="Pop", fontSize=9.6, leading=14, textColor=DARK, spaceAfter=5),
    "small": ParagraphStyle("small", fontName="Pop", fontSize=8.2, leading=11.5, textColor=GREY, spaceAfter=6),
    "cell": ParagraphStyle("cell", fontName="Pop", fontSize=8.4, leading=11, textColor=DARK),
    "cellb": ParagraphStyle("cellb", fontName="PopM", fontSize=8.4, leading=11, textColor=DARK),
}
def P(t, s="p"): return Paragraph(t, st[s])
def bullets(items): return [P("&bull;&nbsp;&nbsp;" + i) for i in items]
def table(rows, widths, header=True):
    data = [[P(c, "cellb" if (header and r == 0) else "cell") for c in row] for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    style = [("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (-1, -1), 0.3, colors.HexColor("#D5DDE5")),
             ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 3)]
    if header: style += [("BACKGROUND", (0, 0), (-1, 0), LIGHT), ("LINEBELOW", (0, 0), (-1, 0), 0.8, ACC)]
    t.setStyle(TableStyle(style)); return t

W = A4[0] - 36 * mm
f = [NextPageTemplate("p"), Spacer(1, 1), PageBreak()]


# ---------- 1. Présentation ----------
f.append(P("1. Présentation", "h1"))
f += [P("<b>PreMix</b> est un préampli de console, analogique et numérique, dans l'esprit de <b>KONSOL</b> d'Analog Obsession : on le place sur chaque piste (mode TRACK) ou sur les bus et le master (mode BUS) pour donner au mixage la cohésion et la couleur d'une table de mixage. Comme KONSOL, il propose une console à lampes, une console à transistors et une console à amplis opérationnels, un transformateur commutable et deux correcteurs en plateau."),
      P("PreMix y ajoute la couleur de deux consoles de légende : la <b>Neve VR Legend</b> (entrées à transformateur, saturation qui naît dans le grave, aigus soyeux) et la <b>SSL 4000 G</b> (amplis opérationnels et VCA, harmonique 2 presque seule à niveau normal, grave serré, haut du spectre en avant, correcteurs à dépassement et filtre coupe-bas à 18 dB/oct), ainsi qu'une <b>console numérique</b> parfaitement transparente."),
      P("Il s'agit d'une interprétation de NINE HANDS | DSP, construite d'après le fonctionnement connu de ces circuits et non d'après des mesures de consoles réelles. À niveau normal (−18 dBFS), la couleur reste discrète ; elle monte franchement quand on pousse INPUT.", "small")]

# ---------- 2. Installation ----------
f.append(P("2. Installation", "h1"))
f.append(P("Windows", "h2"))
f.append(P("Compilez PreMix sur votre PC : dans le dossier des sources, clic droit sur <b>compiler_windows.bat</b> &gt; Exécuter en tant qu'administrateur (Visual Studio 2022 avec « Développement Desktop en C++ », voir <b>LISEZMOI.txt</b>). Le plugin est copié dans <b>C:\\Program Files\\Common Files\\VST3\\PreMix.vst3</b>."))
f.append(P("macOS", "h2"))
f.append(P("Dans le Terminal, depuis le dossier des sources : <b>./compiler_macos.sh</b> (Xcode Command Line Tools et CMake requis, voir <b>LISEZMOI.txt</b>). Le plugin est copié dans <b>~/Library/Audio/Plug-Ins/VST3</b> (binaire universel Apple Silicon et Intel)."))
f.append(P("Dans Reaper", "h2"))
f.append(P("Options &gt; Preferences &gt; Plug-ins &gt; VST : <b>Re-scan</b>. PreMix apparaît sous le nom <b>PreMix (NINE HANDS | DSP)</b>. Il accepte une piste mono ou stéréo."))
f.append(PageBreak())

# ---------- 3. Vue d'ensemble ----------
f.append(P("3. La façade", "h1"))
f.append(img(ann1, W)); f.append(Spacer(1, 3 * mm))
f.append(table([["N°", "Élément", "Rôle"],
      ["1", "Barre de presets", "Flèches : preset précédent / suivant ; clic sur le nom : liste des presets. Devient la ligne d'état pendant un réglage."],
      ["2", "POWER", "Voyant et interrupteur : un clic contourne PreMix en fondu (le son reste aligné, même avec la latence du suréchantillonnage)."],
      ["3", "AUTO (GAIN)", "Compensation automatique : la sortie baisse d'autant que INPUT monte. On entend la couleur sans être trompé par le volume."],
      ["4", "4X (SAMPLE)", "Suréchantillonnage de toute la console (allumé par défaut) : 4x à 44,1 / 48 kHz, 2x à 88,2 / 96 kHz (le bouton garde l'inscription 4X). Filtres à phase linéaire, latence entière de 67 échantillons à 48 kHz (53 à 96 kHz), compensée par le DAW. Éteint : latence nulle, et l'anticrénelage par primitive (ADAA) limite quand même le repliement."],
      ["5", "INPUT", "Niveau envoyé dans la console, de −24 à +24 dB. C'est le réglage de couleur : plus on pousse, plus le préampli, le transformateur et le bus saturent."],
      ["6", "HPF", "Filtre coupe-bas, de Off à 400 Hz : 12 dB/oct, 18 dB/oct sur la SSL 4000 G."],
      ["7", "LOW", "Correcteur en plateau grave, ±12 dB ; fréquence et forme selon la console (tableau de la section 4)."],
      ["8", "VU", "Aiguille à ballistique VU, 0 VU = −18 dBFS. Un clic sur le VU passe de la sortie (OUTPUT) à l'entrée de la console (INPUT)."],
      ["9", "CONSOLE", "Choix de la console : TUBE, TRANS (transistors), OP-AMP, NEVE VR (Neve VR Legend), SSL G (SSL 4000 G), DIGITAL. Le changement se fait en fondu enchaîné, sans clic."],
      ["10", "HIGH", "Correcteur en plateau aigu, ±12 dB ; fréquence et forme selon la console."],
      ["11", "MIX", "Mélange parallèle du son direct et du son de la console, sans décalage de phase. Le son direct suit INPUT : pas de trou de niveau."],
      ["12", "OUTPUT", "Volume final, de −24 à +24 dB."],
      ["13", "DRIVE", "Voyant bleu qui s'allume quand le préampli est poussé : éteint à plus de 14 dB sous l'écrêtage de la console, plein à l'écrêtage."],
      ["14", "MODE", "TRACK : un canal de console (préampli + transformateur d'entrée). BUS : on ajoute l'ampli de sommation, le transformateur de sortie et la diaphonie entre canaux, comme sur un bus de mélange."],
      ["15", "MULTI", "Transformateur(s) en ou hors circuit (appelé XFMR dans les menus) : un en TRACK, deux en BUS. Le fer sature d'abord dans le grave."]],
      [9 * mm, 28 * mm, W - 37 * mm]))

# ---------- 4. Les consoles ----------
f.append(PageBreak())
f.append(P("4. Les six consoles", "h1"))
f.append(img(cons, W * 0.78))
f.append(Spacer(1, 2 * mm))
f.append(table([["Console", "Caractère", "LOW / HIGH"],
      ["TUBE", "Lampes très tôt dans la courbe : harmonique 2 franche, saturation ronde ; grave un peu plus plein, aigus adoucis (−0,9 dB à 20 kHz).", "60 Hz / 10 kHz, plateaux larges"],
      ["TRANS", "Classe A discrète : harmoniques 2 et 3 modérées, bas médium plein.", "100 Hz / 10 kHz"],
      ["OP-AMP", "Propre jusqu'aux rails, puis écrêtage arrondi (harmoniques impaires) : la console la plus neutre, qui ne colore qu'en fin de course.", "80 Hz / 12 kHz"],
      ["NEVE VR", "Entrée à transformateur : la couleur naît dans le grave (fer), légère bosse vers 35 Hz, harmoniques 2 et 3 douces, aigus soyeux (−0,5 dB à 20 kHz).", "60 Hz / 12 kHz ; le grave déborde un peu (creux léger au-dessus)"],
      ["SSL G", "Amplis 5534 + VCA : harmonique 2 presque seule à niveau normal, grave serré, haut du spectre en avant (+0,25 dB au-dessus de 10 kHz), écrêtage net quand on pousse fort.", "100 Hz / 8 kHz, plateaux à dépassement (série G) ; HPF 18 dB/oct"],
      ["DIGITAL", "Console numérique en virgule flottante : aucune saturation, aucune diaphonie. Le XFMR reste disponible pour ajouter seulement le fer.", "100 Hz / 10 kHz"]],
      [20 * mm, W - 68 * mm, 48 * mm]))
f.append(Spacer(1, 2 * mm))
f.append(KeepTogether([P("Mesures (sinus 1 kHz à −18 dBFS, TRACK, XFMR, 4x OS)", "h2"), table(
     [["Console", "INPUT 0 dB", "INPUT +12 dB", "INPUT +24 dB"],
      ["TUBE", "H2 −43 / H3 −58 dB", "H2 −31 / H3 −34 dB", "H2 −27 / H3 −16 dB"],
      ["TRANS", "H2 −50 / H3 −66 dB", "H2 −38 / H3 −42 dB", "H2 −30 / H3 −21 dB"],
      ["OP-AMP", "aucune mesurable", "aucune mesurable", "H3 −37 dB"],
      ["NEVE VR", "H2 −51 / H3 −64 dB", "H2 −40 / H3 −40 dB", "H2 −33 / H3 −19 dB"],
      ["SSL G", "H2 −60 dB", "H2 −48 dB", "H2 −52 / H3 −29 dB"],
      ["DIGITAL", "aucune", "aucune", "aucune"]],
     [24 * mm] + [(W - 24 * mm) / 3] * 3),
     P("Harmoniques en dB sous le fondamental. Le fer suit la loi des vrais transformateurs (distorsion en 1 / f²) : sur la Neve VR à INPUT +12 dB, il fait passer l'harmonique 3 de −40 à −30 dB à 40 Hz et ne change rien à 1 kHz. En BUS, la diaphonie est d'environ −52 dB à 10 kHz et −78 dB à 100 Hz.", "small")]))

# ---------- 5. MIDI ----------
f.append(P("5. MIDI et automation", "h1"))
f += bullets(["Tous les réglages sont automatisables dans le DAW : Power, Input, Output, Console, Bus Mode, Transformer, HPF, Low, High, Mix, Oversampling 4x, Auto Gain.",
              "<b>MIDI Learn</b> : clic droit sur un potard, sur le sélecteur CONSOLE, sur TRACK / BUS, MULTI, 4X, AUTO ou POWER &gt; <b>MIDI Learn</b>, puis bougez la pédale d'expression ou le bouton MIDI. Le menu principal &gt; <b>MIDI</b> les propose aussi. La ligne d'état affiche MIDI LEARN puis le CC appris.",
              "Aucun CC n'est assigné par défaut. <b>Clear MIDI</b> retire une assignation, <b>Clear all MIDI assignments</b> les retire toutes. Les assignations sont sauvegardées avec le projet.",
              "La course réelle de la pédale d'expression est apprise : une pédale qui n'envoie que 2 à 116 atteint quand même 0 et 100 %. Les réglages audio sont lissés (pas de saccades, pas de clic au changement de console)."])

# ---------- 6. Fenêtre ----------
f.append(P("6. Fenêtre et ligne d'état", "h1"))
wt = Table([[[P("La fenêtre s'ouvre à la taille par défaut (<b>60 %</b>) et ne peut pas être réduite en dessous. Clic droit &gt; <b>Plugin size</b> : 60 %, 75 % ou 100 % pour cette fenêtre seulement ; <b>Default size (new windows)</b> choisit la taille par défaut de toutes les fenêtres de PreMix (les fenêtres ouvertes qui la suivent s'y alignent). Le coin en bas à droite agrandit jusqu'à 150 %, proportions conservées. Clic droit &gt; <b>Glow intensity</b> : 25, 50, 75 ou 100 % pour l'intensité des halos (voyants, VU, boutons)."),
              P("La <b>barre de presets</b> et la <b>ligne d'état</b> partagent la même pastille. Dès qu'un réglage bouge (souris, molette, automation, MIDI), la ligne d'état prend sa place avec la valeur en direct ; elle s'efface 2,5 s après le dernier mouvement. Un clic sur la pastille fait revenir la barre de presets tout de suite. Chaque potard affiche aussi sa valeur dans une pastille au bout de son anneau lumineux : elle apparaît dès qu'on clique sur le potard ou qu'il tourne (souris, molette, automation, MIDI), puis s'efface en fondu 2,5 s après.")],
             [img(bars, 66 * mm), P("Au repos (barre de presets) et pendant un réglage (ligne d'état).", "small")]]], colWidths=[W - 70 * mm, 70 * mm])
wt.setStyle(TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (0, 0), 0)]))
f.append(wt)
f.append(P("Souris : glisser verticalement sur un potard (Maj : réglage fin), molette, double-clic pour la valeur par défaut, clic droit pour le MIDI. Clic droit ailleurs : menu principal (presets ; Settings : console, mode bus, transformateur, auto gain, suréchantillonnage, VU ; MIDI ; taille ; Glow)."))

# ---------- 7. Presets ----------
f.append(P("7. Presets", "h1"))
f.append(P("Flèches de la barre de presets, clic sur son nom, clic droit &gt; Factory presets, ou menu de presets du DAW. Un astérisque après le nom signale un preset modifié. <b>Save user preset...</b> et <b>Load user preset...</b> enregistrent et rechargent vos réglages (fichiers .premix, dossier Documents/Nine Hands DSP/PreMix par défaut)."))
f.append(table([["Preset", "Réglages"],
                ["Default", "Neve VR Legend, TRACK, XFMR, INPUT et OUTPUT à 0 dB, correcteurs à plat."],
                ["Neve Vocal Warmth", "Neve VR, INPUT +6, OUTPUT −5, HPF 80 Hz, HIGH +1,5 dB : voix plus dense, aigus soyeux."],
                ["Neve Bass Iron", "Neve VR, INPUT +10, OUTPUT −8, LOW +2 dB : le fer travaille le grave de la basse."],
                ["Neve Mix Bus", "Neve VR, BUS, INPUT +3, OUTPUT −3, HIGH +1 dB : cohésion d'un mix."],
                ["Neve Drums Drive", "Neve VR, INPUT +14, OUTPUT −11, MIX 70 % : batterie poussée en parallèle."],
                ["SSL Drum Bus", "SSL G, BUS, INPUT +8, OUTPUT −7, LOW +1,5, HIGH +2 dB : bus de batterie serré et brillant."],
                ["SSL Mix Bus", "SSL G, BUS, INPUT +3, OUTPUT −3 : le mix « sur la console »."],
                ["SSL Snare Crunch", "SSL G, INPUT +18, OUTPUT −12, HPF 90 Hz, MIX 60 % : caisse claire qui craque en parallèle."],
                ["SSL Vocal Air", "SSL G, INPUT +4, OUTPUT −4, HPF 100 Hz, HIGH +3 dB."],
                ["Tube Glow", "Tube, INPUT +8, OUTPUT −7 : chaleur des lampes."],
                ["Tube Guitar Bus", "Tube, BUS, INPUT +12, OUTPUT −9, HPF 70 Hz : bus de guitares saturé."],
                ["Transistor Punch", "Transistor, INPUT +10, OUTPUT −8, LOW +1 dB."],
                ["Op-Amp Clean Bus", "Op-Amp, BUS, INPUT +2, OUTPUT −2 : sommation propre."],
                ["Digital Clean", "Digital, sans transformateur : PreMix ne colore rien, seuls HPF, LOW, HIGH et MIX agissent."],
                ["Digital + Iron", "Digital avec XFMR, INPUT +6, OUTPUT −6 : seulement le fer, sans ampli."]],
               [34 * mm, W - 34 * mm]))

# ---------- 8. Conseils ----------
f.append(P("8. Conseils d'utilisation", "h1"))
f += bullets(["Comme sur une vraie console, mettez PreMix en premier sur chaque piste (TRACK) et sur les bus (BUS) : c'est l'accumulation de petites couleurs qui fait le son « console ».",
              "Réglez INPUT à l'oreille avec <b>AUTO</b> allumé : le volume ne change pas, on n'entend que la couleur. Le voyant DRIVE indique quand la console commence à travailler.",
              "Neve VR sur les voix, la basse et les guitares pour le grave et la douceur ; SSL G sur la batterie et le bus de mix pour la tenue et le mordant.",
              "Pour une guitare dans Reaper, PreMix se place après Ampire et Impulse, comme le préampli de console qui reçoit le micro de l'ampli. Sur une 7 cordes en Sol ou plus bas, laissez le HPF bas (Off à 60 Hz) pour garder la fondamentale.",
              "MIX entre 40 et 70 % avec beaucoup d'INPUT donne une saturation parallèle : densité sans perdre les attaques.",
              "Le suréchantillonnage est conseillé ; coupez-le pour la prise de son ou pour économiser le processeur sur de nombreuses pistes : la latence tombe à zéro et l'ADAA garde le repliement bas (−43 à −60 dB à INPUT +24 au lieu de −74 à −92 dB en 4x)."])

# ---------- 9. Caractéristiques ----------
f.append(KeepTogether([P("9. Caractéristiques techniques", "h1"), table([
    ["Format", "VST3 (Windows 64 bits, macOS universel), mono ou stéréo"],
    ["Consoles", "Tube, Transistor, Op-Amp, Neve VR Legend, SSL 4000 G, Digital ; changement en fondu enchaîné de 25 ms"],
    ["Modes", "TRACK (préampli + transformateur d'entrée), BUS (+ ampli de sommation, transformateur de sortie, diaphonie)"],
    ["Correcteurs", "HPF Off à 400 Hz (12 ou 18 dB/oct), LOW et HIGH ±12 dB, fréquences et formes propres à chaque console"],
    ["Niveaux", "INPUT et OUTPUT ±24 dB, AUTO GAIN, MIX parallèle sans décalage ; 0 VU = −18 dBFS"],
    ["Suréchantillonnage", "4x à 44,1 / 48 kHz, 2x à 88,2 / 96 kHz (demi-bande RIF à phase linéaire, latence entière : 67 échantillons à 48 kHz) ; ADAA et latence nulle sans suréchantillonnage"],
    ["MIDI", "MIDI Learn sur tous les réglages, aucun CC par défaut"],
    ["Fenêtre", "60 / 75 / 100 %, jusqu'à 150 %, jamais sous 60 % ; anti-gel v2 sous Windows"]],
    [36 * mm, W - 36 * mm], header=False)]))

def deco(c, doc):
    c.saveState()
    c.setFillColor(DARK); c.rect(0, A4[1] - 6 * mm, A4[0], 6 * mm, stroke=0, fill=1)
    c.setFillColor(ACC); c.rect(0, A4[1] - 6.8 * mm, A4[0], 0.8 * mm, stroke=0, fill=1)
    c.setFont("Pop", 7.5); c.setFillColor(GREY)
    c.drawString(18 * mm, 10 * mm, "PreMix (NINE HANDS | DSP) · v" + VERSION)
    c.drawRightString(A4[0] - 18 * mm, 10 * mm, str(doc.page))
    c.restoreState()

# ---- Couverture « minimale » (modèle 6) : gabarit fixe commun à toutes les notices ----
COVER_NAME = "PREMIX"; COVER_SUB = "Préampli de console"
PEDAL_H, PEDAL_MAXW, PEDAL_TOP = 82 * mm, 115 * mm, 84 * mm
LANG_TOP = 18 * mm
NAME_TOP, NAME_PT = 194 * mm, 30
SUB_TOP, SUB_PT = 208 * mm, 10
LOGO_W, LOGO_BOTTOM = 38 * mm, 22 * mm
BAND_H = 3 * mm
def cover_bg(c, doc):
    c.saveState(); c.setFillColor(colors.black); c.rect(0, 0, A4[0], A4[1], stroke=0, fill=1)
    c.setFillColor(ACC); c.rect(0, 0, A4[0], BAND_H, stroke=0, fill=1)
    def line(text, top, font, size, cs, col):
        w = pdfmetrics.stringWidth(text, font, size) + cs * (len(text) - 1)
        t = c.beginText((A4[0] - w) / 2, A4[1] - top - size * 0.8); t.setFont(font, size); t.setCharSpace(cs)
        t.setFillColor(col); t.textOut(text); c.drawText(t)
    line("FRANÇAIS", LANG_TOP, "PopM", 8.5, 0, ACC_L)
    ci = Image.open(cover); iw, ih = ci.size
    kk = min(PEDAL_H / COVER_CH, PEDAL_MAXW / COVER_CW)
    dw, dh = iw * kk, ih * kk
    y0 = A4[1] - (PEDAL_TOP + (PEDAL_H - COVER_CH * kk) / 2) + COVER_PAD * kk
    c.drawImage(cover, (A4[0] - dw) / 2, y0 - dh, dw, dh)
    line(COVER_NAME, NAME_TOP - NAME_PT * 0.02, "Title", NAME_PT, NAME_PT * 0.5, colors.white)
    line(COVER_SUB, SUB_TOP, "Pop", SUB_PT, 1.5, colors.HexColor("#BDC4B8"))
    lw, lh = Image.open(LOGO_PNG).size
    c.drawImage(LOGO_PNG, (A4[0] - LOGO_W) / 2, LOGO_BOTTOM, LOGO_W, LOGO_W * lh / lw, mask="auto")
    c.restoreState()

doc = BaseDocTemplate(OUT, pagesize=A4, leftMargin=18 * mm, rightMargin=18 * mm, topMargin=16 * mm, bottomMargin=18 * mm,
                      title="PREMIX - Notice v" + VERSION, author="NINE HANDS | DSP")
doc.addPageTemplates([PageTemplate(id="cover", frames=[Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="fc")], onPage=cover_bg),
                      PageTemplate(id="p", frames=[Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")], onPage=deco)])
doc.build(f)
print(OUT)
