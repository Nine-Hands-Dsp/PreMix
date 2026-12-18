"""Rendu des images du potard à partir des 4 calques (pack Knobsmith) : couronne/centre/indicateur TOURNENT, reflet FIXE."""
from PIL import Image
K='/home/claude/knobzip/calques/'
_L=None
def layers():
    global _L
    if _L is None:
        _L=[Image.open(K+f).convert('RGBA') for f in ['0_couronne.png','1_centre.png','2_reflet.png','3_indicateur.png']]
    return _L
def rot(im,theta):
    if abs(theta)<1e-9: return im
    p=im.convert('RGBa').rotate(-theta,resample=Image.BICUBIC,center=(400,400))   # sens horaire positif, pivot (400,400)
    return p.convert('RGBA')
def frame800(theta):
    c,m,r,i=layers()
    out=rot(c,theta)
    out=Image.alpha_composite(out,rot(m,theta))
    out=Image.alpha_composite(out,r)                  # reflet : monde, ne tourne jamais
    out=Image.alpha_composite(out,rot(i,theta))
    return out
def reduce(im,size):                                   # réduction unique, haute qualité, en alpha prémultiplié
    return im.convert('RGBa').resize((size,size),Image.LANCZOS).convert('RGBA')
def frame(theta,size): return reduce(frame800(theta),size)
