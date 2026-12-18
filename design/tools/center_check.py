#!/usr/bin/env python3
"""Mesure, sur le rendu final, le centrage de l'ENCRE des textes (pas de leur boîte) sur l'élément auquel ils se rapportent.
Usage : python3 center_check.py [rendu.png]   (Pillow, NumPy)"""
import sys, numpy as np
from PIL import Image
p=sys.argv[1] if len(sys.argv)>1 else '../reference/PreMix_Final_Reference_3600x1080.png'
g=np.asarray(Image.open(p).convert('L')).astype(float)
def bc(x0,y0,x1,y1,thr):
    r=g[y0:y1,x0:x1]; yy,xx=np.where(r>thr); return x0+(xx.min()+xx.max()+1)/2, y0+(yy.min()+yy.max()+1)/2
P=[('SAMPLE',250,1007,24),('GAIN',250,810,24),('CONSOLE',1800,1007,24),('MODE',3350,810,24),('TRANSFORMER',3350,1007,24),('POWER',250,365,24),
   ('DRIVE',3350,365,24),('INPUT',600,810,48),('OUTPUT',3000,810,48),('HPF',1075,508,24),('LOW',1075,810,24),('MIX',2525,508,24),('HIGH',2525,810,24)]
print('--- textes du boîtier (cible = centre de l\'élément) ---')
for n,tx,y,fs in P:
    hw=170 if fs==48 else 120
    cx,cy=bc(int(tx-hw),int(y-fs*0.8),int(tx+hw),int(y+3),120); print('%-12s x=%8.2f cible %7.1f écart %+5.2f px'%(n,cx,tx,cx-tx))
B=[('TUBE',1356,890),('TRANS',1507,890),('OP-AMP',1658,890),('VINTAGE',1809,890),('CRISP',1960,890),('DIGITAL',2111,890),('MULTI',3283.5,890),('4X',183.5,890),('TRACK',3208,692.5),('BUS',3359,692.5),('AUTO',183.5,692.5)]
print('--- boutons (centre de la face 133 x 60) ---')
for n,bx,by in B:
    cx,cy=bc(int(bx+10),int(by+8),int(bx+123),int(by+52),70); print('%-8s x %+5.2f px | y %+5.2f px'%(n,cx-(bx+66.5),cy-(by+30)))
