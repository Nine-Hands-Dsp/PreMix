import re, numpy as np
from PIL import Image, ImageDraw
def tokens(d):
    for m in re.finditer(r'([MmLlHhVvCcSsZzQqTtAa])|(-?\d*\.?\d+(?:[eE][-+]?\d+)?)',d):
        yield m.group(1) or float(m.group(2))
def parse(d):
    """-> liste de sous-chemins (polylignes) en coordonnées absolues"""
    t=list(tokens(d)); i=0; cmd=None; x=y=0; sx=sy=0; subs=[]; cur=[]; lastc=None
    def num():
        nonlocal i; v=t[i]; i+=1; return v
    def bez(p0,p1,p2,p3,n=24):
        s=np.linspace(0,1,n+1)[1:,None]
        return list((1-s)**3*p0+3*(1-s)**2*s*p1+3*(1-s)*s**2*p2+s**3*p3)
    while i<len(t):
        if isinstance(t[i],str): cmd=t[i]; i+=1
        rel=cmd.islower(); c=cmd.upper()
        if c=='Z':
            if cur: subs.append(np.array(cur)); cur=[]
            x,y=sx,sy; lastc=None; continue
        if c=='M':
            a,b=num(),num(); x,y=(x+a,y+b) if rel else (a,b); sx,sy=x,y
            if cur: subs.append(np.array(cur))
            cur=[(x,y)]; cmd='l' if rel else 'L'; lastc=None
        elif c=='L':
            a,b=num(),num(); x,y=(x+a,y+b) if rel else (a,b); cur.append((x,y)); lastc=None
        elif c=='H':
            a=num(); x=x+a if rel else a; cur.append((x,y)); lastc=None
        elif c=='V':
            a=num(); y=y+a if rel else a; cur.append((x,y)); lastc=None
        elif c=='C':
            v=[num() for _ in range(6)]
            if rel: v=[v[0]+x,v[1]+y,v[2]+x,v[3]+y,v[4]+x,v[5]+y]
            p0=np.array([x,y]);p1=np.array(v[0:2]);p2=np.array(v[2:4]);p3=np.array(v[4:6])
            cur+=bez(p0,p1,p2,p3); x,y=v[4],v[5]; lastc=p2
        elif c=='S':
            v=[num() for _ in range(4)]
            if rel: v=[v[0]+x,v[1]+y,v[2]+x,v[3]+y]
            p0=np.array([x,y]); p1=2*p0-lastc if lastc is not None else p0
            p2=np.array(v[0:2]);p3=np.array(v[2:4])
            cur+=bez(p0,p1,p2,p3); x,y=v[2],v[3]; lastc=p2
        else:
            raise ValueError('cmd '+c)
    if cur: subs.append(np.array(cur))
    return subs
def raster(ds,W,H,S=4,offset=(0,0)):
    """remplit (règle non-zéro via XOR sur sous-chemins orientés) -> masque L WxH"""
    from matplotlib.path import Path
    from matplotlib.backends.backend_agg import FigureCanvasAgg
    from matplotlib.figure import Figure
    from matplotlib.patches import PathPatch
    verts=[];codes=[]
    for d in ds:
        for sp in parse(d):
            sp=sp+np.array(offset)
            verts+=list(sp)+[sp[0]]; codes+=[Path.MOVETO]+[Path.LINETO]*(len(sp)-1)+[Path.CLOSEPOLY]
    return verts,codes
