#!/usr/bin/env python3
"""Recompose le rendu final à partir des calques/sprites + layout.json, puis compare à la référence.
Usage : python3 recompose_check.py [dossier_Assets] [reference.png] [sortie.png]
Dépendances : pillow, numpy
"""
import sys, json, numpy as np
from PIL import Image
A=sys.argv[1] if len(sys.argv)>1 else '../Assets'
REF=sys.argv[2] if len(sys.argv)>2 else '../Reference/PreMix_Final_Reference_3600x1080.png'
OUT=sys.argv[3] if len(sys.argv)>3 else 'recomposed.png'
L=json.load(open(f'{A}/layout.json'))
W,H=L['canvas']['width'],L['canvas']['height']
canvas=np.asarray(Image.open(f'{A}/Panel.png').convert('RGB')).astype(np.float32)/255.
def paste(img,x,y,sub=None):
    """alpha-over d'une image RGBA sur le canvas à (x,y) ; sub=(sx,sy,w,h) = sous-zone d'une planche"""
    global canvas
    if sub: img=img.crop((sub[0],sub[1],sub[0]+sub[2],sub[1]+sub[3]))
    a=np.asarray(img.convert('RGBA')).astype(np.float32)/255.
    h,w=a.shape[:2]
    x0,y0=max(x,0),max(y,0); x1,y1=min(x+w,W),min(y+h,H)
    a=a[y0-y:y1-y,x0-x:x1-x]
    al=a[...,3:4]; canvas[y0:y1,x0:x1]=canvas[y0:y1,x0:x1]*(1-al)+a[...,:3]*al
# 1. potards (rotation 0 = valeur 50 %), puis piste et image de valeur de la jauge
for kn in L['knobs']:
    fr=kn['frames']; n0=fr['frame_size']; r0_,c0_=divmod(fr['default_frame'],fr['columns'])
    paste(Image.open(f"{A}/{kn['sprite']}"),kn['sprite_x'],kn['sprite_y'],(c0_*n0,r0_*n0,n0,n0))
    g=kn['gauge']; n=g['frame_size']
    paste(Image.open(f"{A}/{g['track']}"),g['x'],g['y'])
    r,c=divmod(g['default_frame'],g['columns'])
    paste(Image.open(f"{A}/{g['values']}"),g['x'],g['y'],(c*n,r*n,n,n))
# 2. écran preset, LED, boutons (état par défaut)
p=L['preset_screen']; paste(Image.open(f"{A}/{p['file']}"),p['x'],p['y'])
for l in L['leds']:
    on=(l['default']=='On')
    if on: paste(Image.open(f"{A}/{l['halo']['file']}"),l['halo']['x'],l['halo']['y'])
    paste(Image.open(f"{A}/{l['on'] if on else l['off']}"),l['x'],l['y'])
for b in L['buttons']: paste(Image.open(f"{A}/{b['on'] if b['default']=='On' else b['off']}"),b['x'],b['y'])
# 3. VU : base, aiguille + ombre (couche de contrôle), overlay
v=L['vu']; paste(Image.open(f"{A}/{v['base']['file']}"),v['base']['x'],v['base']['y'])
n_=v['needle_check']; paste(Image.open(f"{A}/{n_['file']}"),n_['x'],n_['y'])
paste(Image.open(f"{A}/{v['overlay']['file']}"),v['overlay']['x'],v['overlay']['y'])
out=(np.clip(canvas,0,1)*255+.5).astype(np.uint8)
Image.fromarray(out).save(OUT)
ref=np.asarray(Image.open(REF).convert('RGB')).astype(np.int16)
d=np.abs(out.astype(np.int16)-ref)
print('taille        :',out.shape[1],'x',out.shape[0])
print('écart moyen   : %.4f /255'%d.mean())
print('écart max     : %d /255'%d.max())
print('pixels > 2    : %d (%.5f %%)'%((d.max(-1)>2).sum(),100*(d.max(-1)>2).mean()))
print('pixels > 6    : %d'%((d.max(-1)>6).sum()))
