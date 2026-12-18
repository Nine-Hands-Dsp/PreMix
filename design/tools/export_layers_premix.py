import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
W,H=3600,1080
U='/mnt/user-data/uploads/'
tex=Image.open(U+'Aluminium_brosse_sombre_bleu_4096.png').convert('RGB')
x0=(4096-W)//2; y0=(4096-H)//2
base=tex.crop((x0,y0,x0+W,y0+H))
bg=np.asarray(base).astype(np.float32)/255.

# ---------- TEXTES (Orbitron Bold, blanc, imprimé sur le métal) ----------
S=4
f24=ImageFont.truetype(U+'Orbitron-Bold.ttf',24*S)
f48=ImageFont.truetype(U+'Orbitron-Bold.ttf',48*S)
# (font, x, y, [(dx,str)...], xscale)
T=[(f24,190.89,1007.32,[(0,'SAMPLE')],1),(f24,217.46,809.82,[(0,'GAIN')],1),
(f24,1731.83,1007.32,[(0,'CONSOLE')],1),(f24,3309.73,809.82,[(0,'MODE')],1),
(f24,3242.33,1007.32,[(0,'TRANSFORMER')],1),
(f24,197.66,365.16,[(0,'P'),(18.98,'O'),(38.21,'WER')],1),
(f24,3306.3,365.16,[(0,'DRIVE')],1),
(f48,526.06,809.64,[(0,'INPUT')],1),(f48,2884.97,809.64,[(0,'OUTPUT')],1),
(f24,1046.62,508.32,[(0,'HPF')],1),
(f24,1041.89,809.82,[(0,'L'),(18.7,'O'),(37.92,'W')],1),
(f24,2501.55,508.32,[(0,'MIX')],1),(f24,2492.05,809.82,[(0,'HIGH')],1)]
TARGET_CX={'SAMPLE':250,'GAIN':250,'CONSOLE':1800,'MODE':3350,'TRANSFORMER':3350,'POWER':250,'DRIVE':3350,'INPUT':600,'OUTPUT':3000,
           'HPF':1075,'LOW':1075,'MIX':2525,'HIGH':2525}      # centres des éléments auxquels les textes se rapportent
def ink_rel_cx(font,parts):
    tmp_=Image.new('L',(1400*S,150*S),0); dd_=ImageDraw.Draw(tmp_); ox_=30*S
    for dx_,t_ in parts: dd_.text((ox_+dx_*S,110*S),t_,font=font,fill=255,anchor='ls')
    bb_=tmp_.getbbox(); return ((bb_[0]+bb_[2])/2-ox_)/S
tl=Image.new('L',(W*S,H*S),0); d=ImageDraw.Draw(tl)
T2=[]
for f,x,y,parts,sx in T:
    key=''.join(t for _,t in parts).strip(); x_new=TARGET_CX[key]-ink_rel_cx(f,parts)*sx
    print('centrage %-15s x %8.2f -> %8.2f (%+.2f px)'%(key,x,x_new,x_new-x)); T2.append((f,x_new,y,parts,sx))
for f,x,y,parts,sx in T2:
    if sx==1:
        for dx,s_ in parts: d.text(((x+dx)*S,y*S),s_,font=f,fill=255,anchor='ls')
    else:   # échelle horizontale (transform scale du SVG) en conservant l'origine du texte
        tmp=Image.new('L',(900*S,110*S),0); dd=ImageDraw.Draw(tmp)
        for dx,s_ in parts: dd.text((20*S+dx*S,80*S),s_,font=f,fill=255,anchor='ls')
        tmp=tmp.resize((round(tmp.width*sx),tmp.height),Image.LANCZOS)
        tl.paste(tmp,(round(x*S-20*S*sx),round(y*S-80*S)),tmp)

# ---------- GRADUATIONS (même encre que les textes) ----------
import math
fl=ImageFont.truetype(U+'Orbitron-Regular.ttf',24*S)
GR=[(600,461,190,True),(3000,461,190,True),(1075,365.46,95,False),(1075,666.91,95,False),(2525,365.46,95,False),(2525,666.91,95,False)]
angs=[-135+22.5*i for i in range(13)]            # -24 ... +24, un trait sur 2 = majeur
labs={0:'-24',2:'-16',4:'-8',6:'0',8:'+8',10:'+16',12:'+24'}
def cap(a,b,w,fill):  # trait à bouts ronds, supersamplé
    dd=ImageDraw.Draw(tl)
    dx,dy=b[0]-a[0],b[1]-a[1]; L=math.hypot(dx,dy); nx,ny=-dy/L*w/2,dx/L*w/2
    dd.polygon([((a[0]+nx)*S,(a[1]+ny)*S),((b[0]+nx)*S,(b[1]+ny)*S),((b[0]-nx)*S,(b[1]-ny)*S),((a[0]-nx)*S,(a[1]-ny)*S)],fill=fill)
    for p in (a,b): dd.ellipse(((p[0]-w/2)*S,(p[1]-w/2)*S,(p[0]+w/2)*S,(p[1]+w/2)*S),fill=fill)
_cache={}
def ink(t):
    if t not in _cache:
        m=Image.new('L',(400*S//2,120*S//2),0); dm=ImageDraw.Draw(m)
        ox,oy=m.width//2,m.height//2
        dm.text((ox,oy),t,font=fl,fill=255,anchor='ms')
        p=np.argwhere(np.asarray(m)>100)[::2]
        _cache[t]=np.stack([(p[:,1]-ox)/S,(p[:,0]-oy)/S],1)
    return _cache[t]
def mind(t,A,p1): 
    q=ink(t)+np.array(A); return np.sqrt(((q-np.array(p1))**2).sum(1)).min()
# calibrage : distance réelle (encre -> bout du trait) du -24 / +24, jugée correcte
_R=190; _th=math.radians(-135); _sx,_sy=math.sin(_th),-math.cos(_th)
_r1=_R+0.10*_R+0.144*_R; _p1=(600+_sx*_r1,461+_sy*_r1)
_bb=fl.getbbox('-24',anchor='ls'); _tw=(_bb[2]-_bb[0])/S; _ch=(-fl.getbbox('0',anchor='ls')[1])/S
_c=_r1+7+abs(_sx)*_tw/2+abs(_sy)*_ch/2
D=mind('-24',(600+_sx*_c,461+_sy*_c+_ch/2),_p1); print('distance numéro->trait',D)
GAP=0.15                                   # éloignement des graduations / potard (x R)
for cx,cy,R,num in GR:
    g,Lmaj,Lmin=GAP*R,0.144*R,0.09*R
    wmaj,wmin=max(2.88,0.0315*R),max(2.16,0.0225*R)
    for i,a in enumerate(angs):
        th=math.radians(a); sx,sy=math.sin(th),-math.cos(th)
        r0=R+g; major=(i%2==0)
        r1=r0+(Lmaj if major else Lmin)
        p0=(cx+sx*r0,cy+sy*r0); p1=(cx+sx*r1,cy+sy*r1)
        cap(p0,p1,wmaj if major else wmin,255 if major else 150)
        if num and major:
            t=labs[i]; ch=(-fl.getbbox('0',anchor='ls')[1])/S
            lo,hi=0,150
            for _ in range(40):
                mid=(lo+hi)/2
                A=(p1[0]+sx*mid,p1[1]+sy*mid+ch/2*0+ch/2)
                if mind(t,A,p1)<D: lo=mid
                else: hi=mid
            A=(p1[0]+sx*hi,p1[1]+sy*hi+ch/2)
            ImageDraw.Draw(tl).text((A[0]*S,A[1]*S),t,font=fl,fill=255,anchor='ms')
tmask=np.asarray(tl.resize((W,H),Image.LANCZOS)).astype(np.float32)/255.
# encre blanche semi-mate : le grain de l'alu transparaît légèrement
lum=bg.mean(2,keepdims=True); grain=(lum-lum.mean())/ (lum.std()+1e-6)
ink=np.clip(0.93+0.025*grain,0,1)*np.array([1,1,1],np.float32)
a=(tmask*0.96)[...,None]
out=bg*(1-a)+ink*a

# ---------- POTARDS ----------
knobs=[(600,461,190),(3000,461,190),(1075,365.46,95),(1075,666.91,95),(2525,365.46,95),(2525,666.91,95)]
sprite=Image.open(U+'Knobs.png').convert('RGBA')
import sys; sys.path.insert(0,'/home/claude'); import knob_frames as kf
KNOB_DEFAULT={380:kf.frame(0,380),190:kf.frame(0,190)}
def disc_mask(cx,cy,r,dx=0,dy=0,grow=0):
    S2=4; m=Image.new('L',(W*1,H*1),0)
    # supersample localement
    box=int(r+abs(dx)+abs(dy)+grow+8)
    return None
def circle_L(cx,cy,r):
    m=Image.new('L',(W,H),0); ImageDraw.Draw(m).ellipse((cx-r,cy-r,cx+r,cy+r),fill=255); return m
def shift(m,dx,dy): return ImageChops.offset(m,int(round(dx)),int(round(dy)))
def sweep(m,vx,vy,n=24):
    acc=m
    for i in range(1,n+1): acc=ImageChops.lighter(acc,shift(m,vx*i/n,vy*i/n))
    return acc
def blur(m,s): return np.asarray(m.filter(ImageFilter.GaussianBlur(s))).astype(np.float32)/255.
k=0.7071
occl=np.zeros((H,W),np.float32)
def comb(acc,sh): return 1-(1-acc)*(1-sh)  # accumulation d'ombres
sh_all=np.zeros((H,W),np.float32)
for cx,cy,r in knobs:
    h=0.13*r*2                      # hauteur du potard (px)
    base_m=circle_L(cx,cy,r)
    # 1) occlusion de contact : serrée, sans décalage
    ao1=blur(circle_L(cx,cy,r+1.5),h*0.10)*0.80
    ao2=blur(circle_L(cx,cy,r+3),h*0.35)*0.45
    hs=h*0.8                         # ombre réduite de 20 %
    mf=np.asarray(base_m).astype(np.float32)/255.
    def wsweep(t0,t1,n,wfun):
        acc=np.zeros_like(mf)
        for i in range(n+1):
            t=t0+(t1-t0)*i/n
            sh=np.roll(np.roll(mf,int(round(hs*k*t)),1),int(round(hs*k*t)),0)
            acc=np.maximum(acc,sh*wfun(t))
        return acc
    def blurf(a,sg): return np.asarray(Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sg))).astype(np.float32)/255.
    # moitié proche : coupure nette ; moitié lointaine : fondu progressif + flou croissant
    near=blurf(wsweep(0,0.5,12,lambda t:1.0),hs*0.18)*0.62
    fade=lambda t:(1-((t-0.5)/0.5))**1.5 if t>0.5 else 1.0
    farsh=blurf(wsweep(0,1.0,24,fade),hs*0.45)*0.62
    cast=np.maximum(near,farsh)
    soft=blurf(wsweep(0,1.6,28,lambda t:max(0,1-t/1.6)**1.2),hs*0.8)*0.26
    for s in (ao1,ao2,cast,soft): sh_all=comb(sh_all,s)
out=out*(1-sh_all[...,None]*0.92)
BASE_OUT=out.copy()
img=Image.fromarray((np.clip(out,0,1)*255+.5).astype(np.uint8)).convert('RGBA')
for cx,cy,r in knobs:
    sp=KNOB_DEFAULT[int(2*r)]
    img.alpha_composite(sp,(int(round(cx-r)),int(round(cy-r))))

# ================= ÉCRAN DE PRESET + DIODES (flush, sans ombre portée) =================
arr=np.asarray(img.convert('RGB')).astype(np.float32)/255.
EXP={'holes':[],'btn':[],'led':[]}
Lxy=np.array([-.7071,-.7071])
def capsule(X,Y,a,b,R):
    ax,ay=a;bx,by=b
    px,py=X-ax,Y-ay; vx,vy=bx-ax,by-ay
    vv=vx*vx+vy*vy
    t=np.clip((px*vx+py*vy)/vv,0,1) if vv>0 else np.zeros_like(X)
    qx,qy=px-t*vx,py-t*vy
    dist=np.sqrt(qx**2+qy**2)+1e-6
    return dist-R, qx/dist, qy/dist       # sdf, normale sortante
def sm(x): x=np.clip(x,0,1); return x*x*(3-2*x)
WHITE=np.array([.86,.90,1.0],np.float32)

def hole(x0,y0,x1,y1,a,b,Rout,Rscr=None,screen=False,sdf=None):
    global arr
    X,Y=np.meshgrid(np.arange(x0,x1,dtype=np.float32)+.5,np.arange(y0,y1,dtype=np.float32)+.5)
    reg=arr[y0:y1,x0:x1].copy()
    d,nx,ny=sdf(X,Y) if sdf else capsule(X,Y,a,b,Rout)
    mh=np.clip(0.5-d,0,1)[...,None]
    reg=reg*(1-mh)                                  # trou : noir pur
    # arête du métal : la paroi regarde le centre du trou -> éclairée côté bas/droite
    ndot=-(nx*Lxy[0]+ny*Lxy[1])
    inten=0.10+0.70*np.clip(ndot,0,1)**1.2
    band=np.clip(1.4-d,0,1)*np.clip(d+0.6,0,1)
    reg=reg+(inten*band)[...,None]*WHITE*(1-reg)
    # liseré fin de chanfrein, discret, tout autour
    band2=np.clip(1-np.abs(d-1.8)/0.9,0,1)
    reg=reg+(0.05*band2)[...,None]*WHITE
    return reg,X,Y,mh

# ---- écran preset : plastique noir brillant, roughness 0.2
x0,y0,x1,y1=1330,80,2270,190
reg,X,Y,mh=hole(x0,y0,x1,y1,(1387.5,135),(2212.5,135),37.5)
EXP['holes'].append((x0,y0,x1,y1,reg.copy()))
ds,snx,sny=capsule(X,Y,(1387.5,135),(2212.5,135),34.5)
ms=np.clip(0.5-ds,0,1)[...,None]
scr=np.zeros_like(reg)
# reflets flous (roughness 0.2) : voile diagonal doux + traînée large, plus marqués en haut à gauche
u=(X-1351.5)/897.0; v=(Y-99)/72.0
veil=0.050*np.clip(1-u*1.1,0,1)**2*(1-0.55*v)
streak=0.028*np.exp(-(((X*0.8+Y*0.6)-1900.0)/70.0)**2)*(1-0.4*v)
fres=0.020*np.exp(-np.clip(-ds,0,None)/5.0)           # Fresnel léger près des bords
scr=scr+(veil+streak+fres)[...,None]*np.array([.9,.95,1.0],np.float32)
# arête arrondie du plastique : accroche la lumière haut/gauche
lit=np.clip(snx*Lxy[0]+sny*Lxy[1],0,1)**2
edge=np.clip(1-(-ds)/1.8,0,1)*np.clip(ds+0.8,0,1)
scr=scr+((0.30*lit+0.035)*edge)[...,None]*WHITE
EXP['screen']=(x0,y0,x1,y1,scr.copy(),ms.copy())
reg=reg*(1-ms)+scr*ms
arr[y0:y1,x0:x1]=reg

# ---- LEDs (affleurantes, ombre quasi nulle)
led=Image.open(U+'LED_bleu_1024x1024.png').convert('RGBA')
def to_img(a): return Image.fromarray((np.clip(a,0,1)*255+.5).astype(np.uint8)).convert('RGBA')
for cx,cy in [(250,292.84),(3350,292.84)]:
    px0,py0=int(cx-40),int(cy-40)
    reg,X,Y,mh=hole(px0,py0,px0+80,py0+80,(cx,cy),(cx,cy),23)
    arr[py0:py0+80,px0:px0+80]=reg
    EXP['holes'].append((px0,py0,px0+80,py0+80,reg.copy()))
def _s2l(c): return np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)
def _l2s(c): return np.where(c<=0.0031308,c*12.92,1.055*np.power(np.maximum(c,1e-9),1/2.4)-0.055)
def lin_dark(rgb,stops=2.3): return _l2s(_s2l(rgb)*(2.0**-stops))      # assombrissement en lumière linéaire
# halo bleu diffus de la LED POWER (allumée) : posé sur le boîtier, sous la LED
def make_halo(cx,cy,size=200):
    ox,oy=int(cx)-size//2,int(cy)-size//2
    yy,xx=np.mgrid[0:size,0:size].astype(np.float32); xx+=ox+.5; yy+=oy+.5
    disc=((np.sqrt((xx-cx)**2+(yy-cy)**2))<=21.5).astype(np.uint8)*255
    dI=Image.fromarray(disc)
    t=np.asarray(dI.filter(ImageFilter.GaussianBlur(5))).astype(np.float32)/255.
    w_=np.asarray(dI.filter(ImageFilter.GaussianBlur(15))).astype(np.float32)/255.
    return ox,oy,size,np.clip(0.30*t+0.36*w_,0,1)
HALO_TINT=np.array([0.10,0.42,1.0],np.float32)
hx,hy,hs,ha=make_halo(250,292.84)
arr[hy:hy+hs,hx:hx+hs]=arr[hy:hy+hs,hx:hx+hs]*(1-ha[...,None])+HALO_TINT*ha[...,None]
EXP['halo']=(hx,hy,hs,HALO_TINT.copy(),ha.copy())
for cx,cy in [(250,292.84),(3350,292.84)]:
    S4=4; px,py=int(cx-30),int(cy-30)
    sp=led.convert('RGBa').resize((172,172),Image.LANCZOS).convert('RGBA')
    m=Image.new('L',(240,240),0)
    ccx,ccy=(cx-px)*S4,(cy-py)*S4
    ImageDraw.Draw(m).ellipse((ccx-20*S4,ccy-20*S4,ccx+20*S4,ccy+20*S4),fill=255)
    big=Image.new('RGBA',(240,240),(0,0,0,0))
    big.paste(sp,(int(round(ccx-86)),int(round(ccy-86))),sp)
    ba=np.asarray(big).astype(np.float32)/255.
    al=ba[...,3]*(np.asarray(m).astype(np.float32)/255.)
    pm=(lin_dark(ba[...,:3]) if cx>1800 else ba[...,:3])*al[...,None]     # LED de droite (DRIVE) éteinte
    pm=pm.reshape(60,4,60,4,3).mean((1,3)); al=al.reshape(60,4,60,4).mean((1,3))
    EXP['led'].append((px,py,al.copy(),pm.copy()))
    arr[py:py+60,px:px+60]=arr[py:py+60,px:px+60]*(1-al[...,None])+pm


# ================= JAUGES DES POTARDS (piste 1c1c1c en creux + arc bleu 1679db émissif) =================
def arc_mask(cx,cy,r,w,a0,a1,pad,SS=4):
    """masque supersamplé d'un arc à bouts ronds. angles en degrés depuis le haut, sens horaire."""
    n=int(2*(r+w)+2*pad); M=Image.new('L',(n*SS,n*SS),0); d=ImageDraw.Draw(M)
    ox,oy=cx-n/2,cy-n/2
    c=n*SS/2; R_=(r+w/2)*SS
    d.arc((c-R_,c-R_,c+R_,c+R_),a0-90,a1-90,fill=255,width=int(round(w*SS)))
    for a in (a0,a1):
        t=math.radians(a); px=c+math.sin(t)*r*SS; py=c-math.cos(t)*r*SS
        d.ellipse((px-w/2*SS,py-w/2*SS,px+w/2*SS,py+w/2*SS),fill=255)
    return np.asarray(M.resize((n,n),Image.BOX)).astype(np.float32)/255.,int(round(ox)),int(round(oy)),n
def place_arc(R_,cx,cy,r,w,a0,a1,pad=24):
    m,ox,oy,n=arc_mask(cx-int(cx)+int(cx),cy,r,w,a0,a1,pad)
    return m,ox,oy,n
BLUE=np.array([0x00,0x4D,0xFE],np.float32)/255.      # couleur de jauge du mockup PreMix : #004DFE (unique)
VALUE=0.5                                  # 50 % : 0 dB (haut). -135° -> +135°
def gauge(cx,cy,R,value=VALUE):
    global arr
    r=0.804*R; w=12 if R>150 else 6
    a1=-135+270*value
    pad=int(w*2.5)+12
    # centre sur la grille entière pour garder la précision sous-pixel
    ix,iy=int(math.floor(cx)),int(math.floor(cy)); fx,fy=cx-ix,cy-iy
    n=int(2*(r+w)+2*pad); n+=n%2
    def mk(a0,a1_,ww,SS=4):
        M=Image.new('L',(n*SS,n*SS),0); d=ImageDraw.Draw(M)
        c=n*SS/2; ccx,ccy=c+fx*SS,c+fy*SS; R_=(r+ww/2)*SS
        d.arc((ccx-R_,ccy-R_,ccx+R_,ccy+R_),a0-90,a1_-90,fill=255,width=int(round(ww*SS)))
        for a in (a0,a1_):
            t=math.radians(a); px=ccx+math.sin(t)*r*SS; py=ccy-math.cos(t)*r*SS
            d.ellipse((px-ww/2*SS,py-ww/2*SS,px+ww/2*SS,py+ww/2*SS),fill=255)
        return np.asarray(M.resize((n,n),Image.BOX)).astype(np.float32)/255.
    track=mk(-135,135,w); val=mk(-135,a1,w); core=mk(-135,a1,w*0.35)
    ox,oy=ix-n//2,iy-n//2
    reg=arr[oy:oy+n,ox:ox+n].copy()
    # piste en creux : fond gris 1c1c1c, paroi haut/gauche sombre, paroi bas/droite éclairée
    dd=1.2; dy=int(round(dd)); 
    sh=lambda M,a,b: np.roll(np.roll(M,a,0),b,1)
    dark=track*(1-sh(track,dy,dy)); lit=track*(1-sh(track,-dy,-dy))
    g1c=np.array([0x1c,0x1c,0x1c],np.float32)/255.
    col=g1c*(1-0.55*dark[...,None])+(0.10*lit)[...,None]*np.array([.8,.86,1.],np.float32)
    reg=reg*(1-track[...,None])+col*track[...,None]
    # halo bleu très léger autour de l'arc (sur le noir du potard)
    sg=3.2 if R>150 else 1.8
    glow=np.asarray(Image.fromarray((val*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sg))).astype(np.float32)/255.
    reg=reg+(0.22*glow)[...,None]*BLUE*(1-reg)
    # arc émissif : bleu 1679db, cœur légèrement plus clair, bord haut/gauche à peine plus sombre
    em=BLUE*(1.0)                                   # arc d'une seule couleur
    reg=reg*(1-val[...,None])+em*val[...,None]
    arr[oy:oy+n,ox:ox+n]=np.clip(reg,0,1)
for cx,cy,R,_n in GR: gauge(cx,cy,R)
# ================= BOUTONS (plastique sombre 18181e, bevel rond 6px, découpe 3px) =================
def rrect(cx,cy,hw,hh,r):
    def f(X,Y):
        qx=np.abs(X-cx)-(hw-r); qy=np.abs(Y-cy)-(hh-r)
        d=np.sqrt(np.maximum(qx,0)**2+np.maximum(qy,0)**2)+np.minimum(np.maximum(qx,qy),0)-r
        gy,gx=np.gradient(d); n=np.sqrt(gx**2+gy**2)+1e-6
        return d,gx/n,gy/n
    return f
BTN=[(1356,890),(1507,890),(1658,890),(1809,890),(3208,692.5),(3359,692.5),(1960,890),(2111,890),(3283.5,890),(183.5,890),(183.5,692.5)]
BASE=np.array([0x18,0x18,0x1e],np.float32)/255.
Lv=np.array([-.5,-.5,np.sqrt(.5)],np.float32); Lv/=np.linalg.norm(Lv)
Hv=Lv+np.array([0,0,1.],np.float32); Hv/=np.linalg.norm(Hv)
for bx,by in BTN:
    cx,cy=bx+66.5,by+30
    x0,y0=int(bx-14),int(by-14); x1,y1=int(bx+148),int(by+74)
    f_h=rrect(cx,cy,72.5,36,13.06)
    reg,X,Y,mh=hole(x0,y0,x1,y1,None,None,None,sdf=f_h)
    d_o,nx,ny=rrect(cx,cy,69.5,33,10.06)(X,Y)
    e=np.clip(-d_o,0,6)/6.0                       # 0 bord extérieur -> 1 limite de la face
    sinp=1-e; cosp=np.sqrt(np.clip(1-sinp**2,0,1))
    N=np.stack([nx*sinp,ny*sinp,cosp],-1)        # bevel rond : profil en quart de cercle
    lam=np.clip((N*Lv).sum(-1),0,1)
    spec=np.clip((N*Hv).sum(-1),0,1)**38
    shade=0.33+0.92*lam
    col=BASE*shade[...,None]+(0.50*spec)[...,None]*np.array([.9,.93,1.0],np.float32)
    # face plane : léger voile satiné haut-gauche
    u=(X-(bx-3))/139.0; v=(Y-(by-3))/66.0
    face=(e>=0.999)
    sheen=0.030*np.clip(1-0.8*u-0.5*v+0.3,0,1)**2
    col=col+(sheen*face)[...,None]*np.array([.9,.93,1.0],np.float32)
    mo=np.clip(0.5-d_o,0,1)[...,None]
    EXP['holes'].append((x0,y0,x1,y1,reg.copy())); EXP['btn'].append((bx,by,x0,y0,x1,y1,col.copy(),mo.copy()))
    reg=reg*(1-mo)+col*mo
    arr[y0:y1,x0:x1]=reg
# ---- textes des boutons : gris BABCBE (inactif) / blanc (actif, léger glow)
f20=ImageFont.truetype(U+'Orbitron-Bold.ttf',20*S)
ACT=[('4X',234.58,927.1,1),('AUTO',217.49,729.6,1),('TUBE',1390.65,927.1,1),('TRACK',3234.11,729.6,1)]
INA=[('MULTI',3314.92,927.1,1),('TRANS',1532.72,927.1,1),('OP-AMP',1677.59,927.1,1),('SSL G',1990.83,927.1,1),
     ('NEVE VR',1825.4,927.1,1),('DIGITAL',2132.84,927.1,1),('BUS',3402.86,729.6,1)]
CTR={'TUBE':(1422.5,920.0),'TRANS':(1573.5,920.0),'OP-AMP':(1724.5,920.0),'NEVE VR':(1875.5,920.0),'SSL G':(2026.5,920.0),'DIGITAL':(2177.5,920.0),
     'TRACK':(3274.5,722.5),'BUS':(3425.5,722.5),'MULTI':(3350.0,920.0),'4X':(250.0,920.0),'AUTO':(250.0,722.5)}
def ink_center_xy(t,x,y):
    bb=f20.getbbox(t,anchor='ls'); return x+(bb[0]+bb[2])/2/S, y+(bb[1]+bb[3])/2/S
def fix(items):
    out=[]
    for t,x,y,sx in items:
        cx_,cy_=ink_center_xy(t,x,y); tx,ty=CTR[t]; out.append((t,x+(tx-cx_),y+(ty-cy_),sx))
    return out
def textmask(items):
    items=fix(items)
    M=Image.new('L',(W*S,H*S),0)
    for t,x,y,sx in items:
        tmp=Image.new('L',(500*S,50*S),0); ImageDraw.Draw(tmp).text((20*S,35*S),t,font=f20,fill=255,anchor='ls')
        if sx!=1: tmp=tmp.resize((round(tmp.width*sx),tmp.height),Image.LANCZOS)
        M.paste(tmp,(round(x*S-20*S*sx),round(y*S-35*S)),tmp)
    return M.resize((W,H),Image.LANCZOS)
mg=np.asarray(textmask(INA)).astype(np.float32)/255.
mw_img=textmask(ACT); mw=np.asarray(mw_img).astype(np.float32)/255.
GRAY=np.array([0x9B,0x9D,0xA0],np.float32)/255.
a=(mg*0.97)[...,None]; arr=arr*(1-a)+GRAY*a
g1=np.asarray(mw_img.filter(ImageFilter.GaussianBlur(2.2))).astype(np.float32)/255.
g2=np.asarray(mw_img.filter(ImageFilter.GaussianBlur(7))).astype(np.float32)/255.
glow=np.clip(0.22*g1+0.10*g2,0,1)[...,None]
arr=arr+glow*(1-arr)*np.array([.95,.97,1.0],np.float32)     # très léger halo
a=mw[...,None]; arr=arr*(1-a)+np.array([1,1,1],np.float32)*a

# ================= VU-MÈTRE (fond 3D3535, bevel plat 20px FF5F5F, découpe 3px A8FF00) =================
import re,sys
sys.path.insert(0,'/home/claude')
from svgpath import parse
svg=open(U+'PreMix_Mockup_Screen_v004.svg').read()
def raster_paths(ds,x0,y0,x1,y1,SS=4,dy=0.0):
    w,h=(x1-x0)*SS,(y1-y0)*SS
    acc=Image.new('1',(w,h),0)
    for d in ds:
        pm=Image.new('1',(w,h),0)
        for sp in parse(d):
            pts=[((px-x0)*SS,(py+dy-y0)*SS) for px,py in sp]
            if len(pts)<3: continue
            one=Image.new('1',(w,h),0); ImageDraw.Draw(one).polygon(pts,fill=1)
            pm=ImageChops.logical_xor(pm,one)          # règle pair/impair : contre-formes
        acc=ImageChops.logical_or(acc,pm)
    return np.asarray(acc.convert('L').resize((x1-x0,y1-y0),Image.BOX)).astype(np.float32)/255.
ps=re.findall(r'<path class="(cls-\d)" d="([^"]+)"',svg)
tab_d=[d for c,d in ps if c=='cls-2']
logo=[d for c,d in ps if c=='cls-1']
def ybox(d):
    sp=parse(d); ys=np.concatenate([q[:,1] for q in sp]); return ys.mean()
logo1=[d for d in logo if ybox(d)>700]; logo2=[d for d in logo if ybox(d)<=700]

x0,y0,x1,y1=1330,250,2270,830
f_hole=rrect(1800,540,453,273,22.18)
reg,X,Y,mh=hole(x0,y0,x1,y1,None,None,None,sdf=f_hole)
EXP['holes'].append((x0,y0,x1,y1,reg.copy())); EXP['vu_origin']=(x0,y0,x1,y1)
d_out,_,_=rrect(1800,540,450,270,19.18)(X,Y)
d_in,gx,gy=rrect(1800,540,430,250,0)(X,Y)
m_ext=np.clip(0.5-d_out,0,1)                    # tout le module (bevel + écran)
m_bev=m_ext*np.clip(d_in+0.5,0,1)               # anneau plat
m_dsp=m_ext*np.clip(0.5-d_in,0,1)               # zone d'affichage
# --- fond écran : noir bleuté + halo clair par le bas au milieu
rng=np.random.default_rng(7)
bg=np.array([0.030,0.038,0.062],np.float32)*np.ones_like(reg)
dx=(X-1800)/430.0; dy=(Y-800)/330.0
r2=dx**2+dy**2
halo=np.exp(-r2*1.9)
bg=bg+halo[...,None]*np.array([0.070,0.205,0.400],np.float32)*0.95
bg=bg+(np.clip(1-(Y-290)/500,0,1)**2*0.006)[...,None]*np.array([.6,.7,1.],np.float32)
# --- forme noire qui porte le logo (le halo passe derrière)
tab=np.zeros(reg.shape[:2],np.float32)
tm=raster_paths(tab_d,1560,730,2040,800)
tab[730-y0:800-y0,1560-x0:2040-x0]=tm
tabc=np.array([0x14,0x16,0x19],np.float32)/255.
tabcol=tabc*(1+0.25*np.clip(1-(Y-742)/50,0,1))[...,None]
# ---- GRADUATION COURBÉE (Vu-Metre_Grad.svg -> arc 99FFF7) + AIGUILLE
KS=4; RW,RH=x1-x0,y1-y0
Cx,Cy,r0=1800.0,1097.01-243.7,475.0           # centre du cercle 5AAD2D (repère de la contrainte -> coords mockup)
FLATW=1597.0; k=(r0*math.pi/2)/FLATW          # largeur plate 86.48..1683.48 -> longueur de l'arc (90°)
XF0=86.48; YL=587.46
def theta(xf): return -45+90*(xf-XF0)/FLATW
def pol(t,r): a=math.radians(t); return (Cx+math.sin(a)*r, Cy-math.cos(a)*r)
def px_(p): return ((p[0]-x0)*KS,(p[1]-y0)*KS)
def band(t0,t1,ri,ro,n=500):
    ths=np.linspace(t0,t1,n)
    return [px_(pol(t,ro)) for t in ths]+[px_(pol(t,ri)) for t in ths[::-1]]
mwI=Image.new('L',(RW*KS,RH*KS),0); mrI=Image.new('L',(RW*KS,RH*KS),0); mnI=Image.new('L',(RW*KS,RH*KS),0)
dW,dR,dN=ImageDraw.Draw(mwI),ImageDraw.Draw(mrI),ImageDraw.Draw(mnI)
dW.polygon(band(theta(86.48),theta(1392.48),r0-3.5*k,r0+3.5*k),fill=255)       # ligne blanche (7 px plat)
dR.polygon(band(theta(1390.98),theta(1683.48),r0-7.5*k,r0+7.5*k),fill=255)     # bande rouge (15 px plat)
vsvg=open(U+'Vu-Metre_Grad.svg').read()
ticks=[]
for cls,d in re.findall(r'<path class="(cls-\d)" d="([^"]+)"',vsvg):
    sp=parse(d); allp=np.concatenate(sp); xt=(allp[:,0].min()+allp[:,0].max())/2
    ticks.append((cls,sp,xt))
for cls,sp,xt in ticks:                           # traits : rotation rigide + échelle uniforme, sans déformation
    th=theta(xt); a=math.radians(th); sn,cs=math.sin(a),math.cos(a)
    D=dR if cls=='cls-3' else dW
    for q in sp:
        pts=[]
        for X_,Y_ in q:
            u=(X_-xt)*k; v=(YL-Y_)*k
            wx=Cx+sn*(r0+v)+cs*u; wy=Cy-cs*(r0+v)+sn*u
            pts.append(px_((wx,wy)))
        D.polygon(pts,fill=255)
FF=8; fM=ImageFont.truetype(U+'Orbitron-Medium.ttf',30*1.3*FF); fM0=ImageFont.truetype(U+'Orbitron-Medium.ttf',30*FF)
LBL=[('20',65.02,89.98),('10',469.1,487.48),('7',677.58,687.48),('5',875.03,887.48),('3',1075.09,1087.48),
     ('2',1175.03,1187.48),('1',1281.61,1287.48),('0',1374.97,1387.48),('+1',1475.0,1487.48),('+2',1568.41,1587.48),('+3',1660.97,1679.98)]
for t,xl,xt_ in LBL:
    th=theta(xt_); a=math.radians(th)
    tdir=(math.sin(a),-math.cos(a)); tan=(math.cos(a),math.sin(a))
    bb=fM0.getbbox(t,anchor='ls'); cink=(bb[0]+bb[2])/2/FF
    xl=xl-0.3*cink                                   # police +30 % : centre de l'encre conservé, distance au trait conservée
    T=pol(th,r0); u0=(xl-xt_)*k; v0=(YL-511.63)*k
    O=(T[0]+tdir[0]*v0+tan[0]*u0, T[1]+tdir[1]*v0+tan[1]*u0)  # même décalage rigide qu'à plat
    ox,oy=60*FF,60*FF
    tm=Image.new('L',(200*FF,120*FF),0); ImageDraw.Draw(tm).text((ox,oy),t,font=fM,fill=255,anchor='ls')
    tm=tm.rotate(-th,center=(ox,oy),resample=Image.BICUBIC)           # même angle que le trait repère
    f=k*KS/FF; tm=tm.resize((max(1,round(tm.width*f)),max(1,round(tm.height*f))),Image.LANCZOS)
    P=px_(O); (mrI if t in ('+1','+2','+3') else mwI).paste(255,(int(round(P[0]-ox*f)),int(round(P[1]-oy*f))),tm)    # +1 +2 +3 en rouge
fT=ImageFont.truetype(U+'Orbitron-Medium.ttf',18*KS)
for t_,xx,yy in [('VU',1462.13,1018.19-243.7),('OUTPUT',2073.32,1018.19-243.7)]:
    dW.text(((xx-x0)*KS,(yy-y0)*KS),t_,font=fT,fill=255,anchor='ls')
# aiguille : pivot = centre du cercle, position par défaut = 0, largeur = traits majeurs, pointe à la limite de la graduation
th_n=theta(1387.48); wN=7*k*0.9; r_tip=r0+(YL-548.96)*k
a=math.radians(th_n); dirn=np.array([math.sin(a),-math.cos(a)]); nrm=np.array([math.cos(a),math.sin(a)])
Pv=np.array([Cx,Cy]); Tp=Pv+dirn*(r_tip-wN/2)
dN.polygon([px_(Pv+nrm*wN/2),px_(Tp+nrm*wN/2),px_(Tp-nrm*wN/2),px_(Pv-nrm*wN/2)],fill=255)
cx_,cy_=px_(Tp); dN.ellipse((cx_-wN/2*KS,cy_-wN/2*KS,cx_+wN/2*KS,cy_+wN/2*KS),fill=255)
dwn=lambda I: np.asarray(I.resize((RW,RH),Image.BOX)).astype(np.float32)/255.
aw,ar,an=dwn(mwI),dwn(mrI),dwn(mnI)
dial=bg
WH=np.array([.95,.96,1.0],np.float32); RDc=np.array([0xE5,0x23,0x23],np.float32)/255.
dial=dial*(1-0.96*aw[...,None])+WH*(0.96*aw[...,None])
dial=dial*(1-0.97*ar[...,None])+RDc*(0.97*ar[...,None])
EXP['dial0']=dial.copy()
# ombre : même largeur, décalée vers bas/droite (lumière haut-gauche) d'un vide égal à la largeur de l'aiguille
ldir=np.array([1.0,1.0])/np.sqrt(2)
perp=float(np.dot(ldir,nrm))                          # composante perpendiculaire à l'aiguille
off=ldir*(2*wN/perp)                                  # vide = wN entre l'aiguille et son ombre
mS=Image.new('L',(RW*KS,RH*KS),0); dS=ImageDraw.Draw(mS)
Pv2,Tp2=Pv+off,Tp+off                                 # ombre PARALLÈLE à l'aiguille, décalée partout comme à la pointe (décalage max)
d2=(Tp2-Pv2)/np.linalg.norm(Tp2-Pv2); n2=np.array([d2[1]*-1,d2[0]])
dS.polygon([px_(Pv2+n2*wN/2),px_(Tp2+n2*wN/2),px_(Tp2-n2*wN/2),px_(Pv2-n2*wN/2)],fill=255)
cs_,cy2=px_(Tp2); dS.ellipse((cs_-wN/2*KS,cy2-wN/2*KS,cs_+wN/2*KS,cy2+wN/2*KS),fill=255)
shn=np.asarray(mS.resize((RW,RH),Image.BOX).filter(ImageFilter.GaussianBlur(0.9))).astype(np.float32)/255.
dial=dial*(1-0.40*shn[...,None]*(1-an[...,None]))
dial=dial*(1-an[...,None])+np.array([.98,.98,1.0],np.float32)*an[...,None]
disp=dial*(1-tab[...,None])+tabcol*tab[...,None]
# logo BARRE : encre blanche sur la forme noire
lm=np.zeros_like(tab); lm[745-y0:785-y0,1650-x0:1950-x0]=raster_paths(logo1,1650,745,1950,785)
disp=disp*(1-0.94*lm[...,None])+0.94*lm[...,None]*np.array([.95,.96,1.],np.float32)
EXP['tabinfo']=(tab.copy(),tabcol.copy(),lm.copy())
# --- occlusion douce du bevel sur l'écran (haut/gauche plus marquée)
dd=np.clip(-d_in,0,None)
aoh=np.exp(-dd/9.0)*0.42*(0.55+0.45*np.clip(-(gx*Lxy[0]+gy*Lxy[1])*-1,0,1)*0+0.0)
lit_in=np.clip(-(gx*Lxy[0]+gy*Lxy[1]),0,1)      # côtés haut/gauche (normale sortante regarde la lumière) -> plus d'ombre
# occlusion par arête (et non par normale du SDF) : évite la discontinuité en diagonale dans les coins haut-droit / bas-gauche
w_lit=0.20+0.30*0.70710678                           # arêtes bas/droite (valeurs identiques à avant le long des bords)
_e=lambda d,w: w*np.exp(-np.clip(d,0,None)/10.0)
aoh=1-(1-_e(Y-290.0,0.20))*(1-_e(X-1370.0,0.20))*(1-_e(790.0-Y,w_lit))*(1-_e(2230.0-X,w_lit))
disp=disp*(1-aoh[...,None])
EXP['ao']=aoh.copy()
# --- bevel plat 45° tourné vers l'intérieur (creux) : haut/gauche sombres, bas/droite éclairés
s45=np.sqrt(.5)
N=np.stack([-gx*s45,-gy*s45,np.full_like(gx,s45)],-1)
lam=np.clip((N*Lv).sum(-1),0,1)
spec=np.clip((N*Hv).sum(-1),0,1)**14
BEV=np.array([0x18,0x18,0x1e],np.float32)/255.
bevc=BEV*(0.30+0.95*lam)[...,None]+(0.13*lam**3)[...,None]*np.array([.8,.86,1.],np.float32)+(0.25*spec)[...,None]*np.array([.85,.9,1.],np.float32)
# --- assemblage : trou noir (déjà dans reg) -> bevel -> écran
EXP['bev']=(bevc.copy(),m_bev.copy(),m_dsp.copy(),m_ext.copy())
out_reg=reg*(1-m_ext[...,None])
out_reg=out_reg+bevc*m_bev[...,None]+disp*m_dsp[...,None]
# --- plastique transparent (roughness 0.2) : reflets flous, Fresnel de bord
uu=(X*0.82-Y*0.57)                                # axe perpendiculaire à la bande oblique
band=0.050*sm((uu-(1360*0.82-520*0.57)-120)/-260.0+0.0)*0+0
tl_blob=0.060*np.exp(-(((X-1500)/260.0)**2+((Y-330)/150.0)**2))
diag=0.048*sm(((X-1360)*0.55+(Y-280)*0.83-60.0)/-300.0+1.0)*np.clip(1-(Y-280)/520.0,0,1)**0.6
vert=0.030*np.exp(-(Y-270)/70.0)
rim_n=rrect(1800,540,450,270,19.18)(X,Y)
rim_lit=np.clip(rim_n[1]*Lxy[0]+rim_n[2]*Lxy[1],0,1)**2
rim=np.exp(-np.clip(-rim_n[0],0,None)/1.6)*(0.04+0.22*rim_lit)
gl=(tl_blob+diag+vert)[...,None]*np.array([.85,.92,1.],np.float32)+rim[...,None]*WHITE
EXP['gl']=gl.copy()
out_reg=out_reg+gl*m_ext[...,None]*(1-out_reg*0.4)
out_reg=out_reg+(rng.random(out_reg.shape[:2])[...,None]-0.5)/255.   # dither anti-banding
arr[y0:y1,x0:x1]=np.clip(out_reg,0,1)
# --- logo PreMix déplacé (Vu-Texts_v004) : encre blanche sur le métal
nvg=open(U+'PreMix_Mockup_Vu-Texts_v004_1847ea.svg').read()
lp=re.findall(r'<path class="cls-1" d="([^"]+)"',nvg)
lx0,ly0,lx1,ly1=60,70,450,195
m2=raster_paths(lp,lx0,ly0,lx1,ly1,dy=-243.7)
reg2=arr[ly0:ly1,lx0:lx1]; ink2=ink[ly0:ly1,lx0:lx1]
a2=(m2*0.96)[...,None]; arr[ly0:ly1,lx0:lx1]=reg2*(1-a2)+ink2*a2
EXP['logo']=(lx0,ly0,lx1,ly1,m2.copy())
canvas=to_img(arr)
img=canvas
img.convert('RGB').save('/tmp/_ref_v009.png')
img.convert('RGB').resize((1800,540),Image.LANCZOS).save('prev3.png')
img.convert('RGB').crop((1330,70,1830,200)).resize((1500,390),Image.LANCZOS).save('scr_l.png')
img.convert('RGB').crop((2000,70,2300,200)).resize((1200,520),Image.LANCZOS).save('scr_r.png')
img.convert('RGB').crop((200,243,300,343)).resize((600,600),Image.LANCZOS).save('led.png')

img.convert('RGB').crop((1300,230,2300,850)).save('/home/claude/vu.png')
img.convert('RGB').crop((230,60,640,210)).resize((1230,450),Image.LANCZOS).save('/home/claude/logo2.png')

img.convert('RGB').crop((380,240,1260,700)).save('/home/claude/j1.png')
img.convert('RGB').crop((2780,240,3220,700)).save('/home/claude/j2.png')

img.convert('RGB').crop((1330,250,2270,830)).save('/home/claude/vu5.png')

# ===================================================================================
#                              EXPORT  JUCE  (calques + sprites)
# ===================================================================================
import os, json, shutil
ROOT='/mnt/user-data/outputs/PreMix_Repo_Contribution/design'
if os.path.exists(ROOT): shutil.rmtree(ROOT)
for d in ['assets','reference','docs','juce','tools','fonts','source_mockups']: os.makedirs(f'{ROOT}/{d}')
A=f'{ROOT}/assets'
def to8(a): return (np.clip(a,0,1)*255+.5).astype(np.uint8)
def save_rgba(path,c,a):
    Image.fromarray(np.dstack([to8(c),to8(np.clip(a,0,1))]),'RGBA').save(path,optimize=True)
def over(tc,ta,bc,ba):
    A_=ta+ba*(1-ta)
    C_=(tc*ta[...,None]+bc*(ba*(1-ta))[...,None])/np.maximum(A_,1e-6)[...,None]
    return C_,A_
LAYOUT={'canvas':{'width':3600,'height':1080},'order':[]}
def reg_layer(name,x,y,w,h,note=''):
    LAYOUT['order'].append({'file':name,'x':int(x),'y':int(y),'w':int(w),'h':int(h),'note':note})

# ---------------- 1. PANEL (statique) ----------------
P=np.asarray(Image.fromarray(to8(BASE_OUT)).convert('RGB')).astype(np.float32)/255.
for hx0,hy0,hx1,hy1,rg in EXP['holes']: P[hy0:hy1,hx0:hx1]=rg
lx0,ly0,lx1,ly1,m2_=EXP['logo']
a2_=(m2_*0.96)[...,None]; P[ly0:ly1,lx0:lx1]=P[ly0:ly1,lx0:lx1]*(1-a2_)+ink[ly0:ly1,lx0:lx1]*a2_
Image.fromarray(to8(P)).save(f'{A}/Panel.png',optimize=True)
reg_layer('Panel.png',0,0,3600,1080,'fond complet : alu, impressions, graduations, ombres des potards, découpes (écran, LED, boutons, VU), logo PreMix')

# ---------------- 2. POTARDS (sprites rotatifs) ----------------
KN=[('INPUT',600,461,190),('OUTPUT',3000,461,190),('HPF',1075,365.46,95),('LOW',1075,666.91,95),('MIX',2525,365.46,95),('HIGH',2525,666.91,95)]
NFR,KCOLS,KROWS=129,11,12                     # 129 images : l'image 64 = exactement 0° (valeur 50 %)
KANG=[-135+270*i/(NFR-1) for i in range(NFR)]
for fn,sz in (('Knob_Big_380_Frames.png',380),('Knob_Small_190_Frames.png',190)):
    sheet_=Image.new('RGBA',(KCOLS*sz,KROWS*sz),(0,0,0,0))
    for i,ang in enumerate(KANG):
        r_,c_=divmod(i,KCOLS); sheet_.paste(kf.frame(ang,sz),(c_*sz,r_*sz))
    sheet_.save(f'{A}/{fn}',optimize=True)

# ---------------- 3. JAUGES : piste + 101 images de valeur ----------------
def gauge_assets(cx,cy,R):
    r=0.804*R; w=12 if R>150 else 6; pad=int(w*2.5)+12
    ix,iy=int(math.floor(cx)),int(math.floor(cy)); fx,fy=cx-ix,cy-iy
    n=int(2*(r+w)+2*pad); n+=n%2
    def mk(a0,a1_,ww,SS=4):
        M=Image.new('L',(n*SS,n*SS),0); d=ImageDraw.Draw(M)
        c=n*SS/2; ccx,ccy=c+fx*SS,c+fy*SS; R_=(r+ww/2)*SS
        d.arc((ccx-R_,ccy-R_,ccx+R_,ccy+R_),a0-90,a1_-90,fill=255,width=int(round(ww*SS)))
        for a in (a0,a1_):
            t=math.radians(a); px=ccx+math.sin(t)*r*SS; py=ccy-math.cos(t)*r*SS
            d.ellipse((px-ww/2*SS,py-ww/2*SS,px+ww/2*SS,py+ww/2*SS),fill=255)
        return np.asarray(M.resize((n,n),Image.BOX)).astype(np.float32)/255.
    track=mk(-135,135,w)
    dy_=1
    sh=lambda M,a,b: np.roll(np.roll(M,a,0),b,1)
    dark=track*(1-sh(track,dy_,dy_)); lit=track*(1-sh(track,-dy_,-dy_))
    g1c=np.array([0x1c,0x1c,0x1c],np.float32)/255.
    colT=g1c*(1-0.55*dark[...,None])+(0.10*lit)[...,None]*np.array([.8,.86,1.],np.float32)
    sg=3.2 if R>150 else 1.8
    frames=[]
    for i in range(101):
        v=i/100.0; a1=-135+270*v
        val=mk(-135,a1,w); core=mk(-135,a1,w*0.35)
        glow=np.asarray(Image.fromarray((val*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sg))).astype(np.float32)/255.
        ag=0.22*glow
        em=np.broadcast_to(BLUE*1.0,val.shape+(3,))
        Cc,Aa=over(em,val,np.broadcast_to(BLUE,em.shape),ag)
        frames.append((Cc,Aa))
    return dict(n=n,ox=ix-n//2,oy=iy-n//2,track=(colT,track),frames=frames)
GAUGES={}
for key,(cx,cy,R) in {'Big':(600,461,190),'SmallA':(1075,365.46,95),'SmallB':(1075,666.91,95)}.items():
    g_=gauge_assets(cx,cy,R); GAUGES[key]=g_
    n=g_['n']; save_rgba(f"{A}/Gauge_{key}_Track.png",*g_['track'])
    cols,rows=11,10
    sheet=np.zeros((rows*n,cols*n,4),np.uint8)
    for i,(Cc,Aa) in enumerate(g_['frames']):
        r_,c_=divmod(i,cols); sheet[r_*n:(r_+1)*n,c_*n:(c_+1)*n]=np.dstack([to8(Cc),to8(Aa)])
    Image.fromarray(sheet,'RGBA').save(f"{A}/Gauge_{key}_Values.png",optimize=True)
    print('gauge',key,n)

# ---------------- 4. ÉCRAN PRESET ----------------
sx0,sy0,sx1,sy1,scr_,ms_=EXP['screen']
ys,xs=np.where(ms_[...,0]>0)
bx0,bx1,by0,by1=xs.min(),xs.max()+1,ys.min(),ys.max()+1
save_rgba(f'{A}/Preset_Screen.png',scr_[by0:by1,bx0:bx1],ms_[by0:by1,bx0:bx1,0])
PRESET=dict(file='Preset_Screen.png',x=int(sx0+bx0),y=int(sy0+by0),w=int(bx1-bx0),h=int(by1-by0))

# ---------------- 5. LED (On avec halo / Off) ----------------
(lpx,lpy,lal,lpm),(rpx,rpy,ral,rpm)=EXP['led']
assert np.allclose(lal,ral)
save_rgba(f'{A}/LED_On.png',lpm/np.maximum(lal,1e-6)[...,None],lal)
save_rgba(f'{A}/LED_Off.png',rpm/np.maximum(ral,1e-6)[...,None],ral)
hx_,hy_,hs_,htint,ha_=EXP['halo']
save_rgba(f'{A}/LED_Halo.png',np.broadcast_to(htint,(hs_,hs_,3)),ha_)
LEDS=[dict(name='POWER',x=int(lpx),y=int(lpy),w=60,h=60,on='LED_On.png',off='LED_Off.png',default='On',
           halo=dict(file='LED_Halo.png',x=int(hx_),y=int(hy_),w=int(hs_),h=int(hs_))),
      dict(name='DRIVE',x=int(rpx),y=int(rpy),w=60,h=60,on='LED_On.png',off='LED_Off.png',default='Off',
           halo=dict(file='LED_Halo.png',x=int(hx_)+(int(rpx)-int(lpx)),y=int(hy_),w=int(hs_),h=int(hs_)))]

# ---------------- 6. BOUTONS : états Off / On ----------------
LABELS=['TUBE','TRANS','OP-AMP','NEVE VR','TRACK','BUS','SSL G','DIGITAL','MULTI','4X','AUTO']
ITEMS={t:(t,x,y,sx) for t,x,y,sx in ACT+INA}
DEFAULT_ON={t for t,_,_,_ in ACT}
GRAYc=GRAY; TINT=np.array([.95,.97,1.0],np.float32)

# ---------------- états PRESSÉ des boutons (proposition E : enfoncé + texte mi-allumé) ----------------
def pressed_E_plastic(bx,by,x0_,y0_,x1_,y1_):
    yy_,xx_=np.mgrid[y0_:y1_,x0_:x1_].astype(np.float32); X_=xx_+.5; Y_=yy_+.5
    cx_,cy_=bx+66.5,by+30
    d_o,nx_,ny_=rrect(cx_,cy_,69.5,33,10.06)(X_,Y_)
    e_=np.clip(-d_o,0,6)/6.0; sinp_=(1-e_)*0.55; cosp_=np.sqrt(np.clip(1-sinp_**2,0,1))   # bevel aplati
    N_=np.stack([nx_*sinp_,ny_*sinp_,cosp_],-1)
    lam_=np.clip((N_*Lv).sum(-1),0,1); spec_=np.clip((N_*Hv).sum(-1),0,1)**38
    col_=BASE*(0.33+0.92*lam_*0.80)[...,None]+(0.50*spec_*0.25)[...,None]*np.array([.9,.93,1.],np.float32)
    u_=(X_-(bx-3))/139.; v_=(Y_-(by-3))/66.
    col_=col_+(0.030*np.clip(1-0.8*u_-0.5*v_+0.3,0,1)**2*(e_>=0.999))[...,None]*np.array([.9,.93,1.],np.float32)
    col_=col_*0.93
    dist_=np.clip(-d_o,0,None); lit_=np.clip(nx_*Lxy[0]+ny_*Lxy[1],0,1)
    col_=col_*(1-(np.exp(-dist_/7.0)*(0.15+0.85*lit_)*0.50)[...,None])                      # ombre de la paroi de la découpe (haut/gauche)
    return col_,np.clip(0.5-d_o,0,1)
BUTTONS=[]
for (bx,by,bx0_,by0_,bx1_,by1_,col,mo),lab in zip(EXP['btn'],LABELS):
    tm_img=textmask([ITEMS[lab]]); tmf=np.asarray(tm_img).astype(np.float32)/255.
    tmc=tmf[by0_:by1_,bx0_:bx1_]
    crop=tm_img.crop((bx0_,by0_,bx1_,by1_))
    g1=np.asarray(crop.filter(ImageFilter.GaussianBlur(2.2))).astype(np.float32)/255.
    g2=np.asarray(crop.filter(ImageFilter.GaussianBlur(7))).astype(np.float32)/255.
    glow_a=np.clip(0.22*g1+0.10*g2,0,1)
    base_c,base_a=col,mo[...,0]
    # Off : texte gris
    c,a=over(np.broadcast_to(GRAYc,col.shape),tmc*0.97,base_c,base_a)
    nm=lab.replace(' ','_').replace('-','_')
    save_rgba(f'{A}/Btn_{nm}_Off.png',c,a)
    # On : halo léger + texte blanc
    c,a=over(np.broadcast_to(TINT,col.shape),glow_a,base_c,base_a)
    c,a=over(np.ones_like(col),tmc,c,a)
    save_rgba(f'{A}/Btn_{nm}_On.png',c,a)
    # états pressé : plastique enfoncé, texte descendu de 1 px, mi-chemin gris -> blanc, début de halo
    pc,pmk=pressed_E_plastic(bx,by,bx0_,by0_,bx1_,by1_)
    tm1=np.roll(tmc,1,axis=0); tm1[0,:]=0
    im1=Image.fromarray((np.clip(tm1,0,1)*255+.5).astype(np.uint8))
    h1=np.clip(0.22*np.asarray(im1.filter(ImageFilter.GaussianBlur(2.2))).astype(np.float32)/255.+0.10*np.asarray(im1.filter(ImageFilter.GaussianBlur(7))).astype(np.float32)/255.,0,1)
    midc=GRAYc*0.45+np.ones(3,np.float32)*0.55
    for kind_,gf_ in (('PressOff',0.45),('PressOn',0.30)):
        c,a=over(np.broadcast_to(TINT,col.shape),h1*gf_,pc,pmk)
        c,a=over(np.broadcast_to(midc,col.shape),tm1*0.97,c,a)
        save_rgba(f'{A}/Btn_{nm}_{kind_}.png',c,a)
    BUTTONS.append(dict(label=lab,name=nm,x=int(bx0_),y=int(by0_),w=int(bx1_-bx0_),h=int(by1_-by0_),
                        face=dict(x=float(bx),y=float(by),w=133,h=60),default='On' if lab in DEFAULT_ON else 'Off',
                        off=f'Btn_{nm}_Off.png',on=f'Btn_{nm}_On.png',pressOff=f'Btn_{nm}_PressOff.png',pressOn=f'Btn_{nm}_PressOn.png'))

# ---------------- 7. VU-MÈTRE ----------------
vx0,vy0,vx1,vy1=EXP['vu_origin']
bevc,m_bev,m_dsp,m_ext=EXP['bev']
Cb,Ab=over(EXP['dial0'],m_dsp,bevc,m_bev)
save_rgba(f'{A}/VU_Base.png',Cb,Ab)
tab_,tabcol_,lm_=EXP['tabinfo']
WHl=np.array([.95,.96,1.],np.float32)
tabC=tabcol_*(1-0.94*lm_[...,None])+0.94*lm_[...,None]*WHl; tabA=tab_*m_dsp
Co,Ao=tabC,tabA
Co,Ao=over(np.zeros_like(tabC),EXP['ao']*m_dsp,Co,Ao)
gg=EXP['gl']*m_ext[...,None]; ga=gg.max(-1); gC=gg/np.maximum(ga,1e-6)[...,None]
Co,Ao=over(gC,ga,Co,Ao)
save_rgba(f'{A}/VU_Overlay.png',Co,Ao)
# aiguille par défaut (couche de contrôle + paramètres pour le dessin dynamique en code)
def needle_layer(th,ox=1440,oy=290,w_=720,h_=500):
    a=math.radians(th); dirn=np.array([math.sin(a),-math.cos(a)]); nrm_=np.array([math.cos(a),math.sin(a)])
    wN_=7*k*0.9; r_tip_=r0+(YL-548.96)*k
    Pv_=np.array([Cx,Cy]); Tp_=Pv_+dirn*(r_tip_-wN_/2)
    P_=lambda p:((p[0]-ox)*KS,(p[1]-oy)*KS)
    mN=Image.new('L',(w_*KS,h_*KS),0); dN_=ImageDraw.Draw(mN)
    dN_.polygon([P_(Pv_+nrm_*wN_/2),P_(Tp_+nrm_*wN_/2),P_(Tp_-nrm_*wN_/2),P_(Pv_-nrm_*wN_/2)],fill=255)
    c_=P_(Tp_); dN_.ellipse((c_[0]-wN_/2*KS,c_[1]-wN_/2*KS,c_[0]+wN_/2*KS,c_[1]+wN_/2*KS),fill=255)
    ld=np.array([1.0,1.0])/np.sqrt(2); perp_=float(np.dot(ld,nrm_)); off_=ld*(2*wN_/perp_)
    Pv2_=Pv_+off_; Tp2_=Tp_+off_; d2_=(Tp2_-Pv2_)/np.linalg.norm(Tp2_-Pv2_); n2_=np.array([-d2_[1],d2_[0]])
    mSh=Image.new('L',(w_*KS,h_*KS),0); dS_=ImageDraw.Draw(mSh)
    dS_.polygon([P_(Pv2_+n2_*wN_/2),P_(Tp2_+n2_*wN_/2),P_(Tp2_-n2_*wN_/2),P_(Pv2_-n2_*wN_/2)],fill=255)
    c2_=P_(Tp2_); dS_.ellipse((c2_[0]-wN_/2*KS,c2_[1]-wN_/2*KS,c2_[0]+wN_/2*KS,c2_[1]+wN_/2*KS),fill=255)
    an_=np.asarray(mN.resize((w_,h_),Image.BOX)).astype(np.float32)/255.
    sh_=np.asarray(mSh.resize((w_,h_),Image.BOX).filter(ImageFilter.GaussianBlur(0.9))).astype(np.float32)/255.
    s_=0.40*sh_*(1-an_)
    zero=np.zeros((h_,w_,3),np.float32)
    C_,A_=over(np.broadcast_to(np.array([.98,.98,1.0],np.float32),zero.shape),an_,zero,s_)
    return C_,A_
th_default=theta(1387.48)
Cn,An=needle_layer(th_default)
# l'aiguille est rognée à la zone d'affichage (1370..2230 x 290..790) : elle est coupée par le bevel dans le rendu
save_rgba(f'{A}/VU_Needle_Default_Check.png',Cn,An)
tick_angles={lab:round(theta(xt_),4) for lab,_,xt_ in LBL}
VU=dict(base=dict(file='VU_Base.png',x=int(vx0),y=int(vy0),w=int(vx1-vx0),h=int(vy1-vy0)),
        overlay=dict(file='VU_Overlay.png',x=int(vx0),y=int(vy0),w=int(vx1-vx0),h=int(vy1-vy0)),
        needle_check=dict(file='VU_Needle_Default_Check.png',x=1440,y=290,w=720,h=500),
        display_clip=dict(x=1370,y=290,w=860,h=500),
        pivot=dict(x=Cx,y=Cy),scale_radius=r0,needle_tip_radius=r0+(YL-548.96)*k,needle_width=7*k*0.9,
        needle_default_angle_deg=th_default,angle_range_deg=[-45,45],
        needle_color=[0.98,0.98,1.0],shadow=dict(color=[0,0,0],alpha=0.40,light_dir=[0.70710678,0.70710678],gap_factor_in_needle_widths=1.0,blur_px=0.9,
                                                 note='ombre = MÊME capsule que l aiguille, parallèle, décalée partout de offset=ldir*(2*w/dot(ldir,normale_aiguille))'),
        tick_angles_deg=tick_angles,
        tick_values={'20':-20,'10':-10,'7':-7,'5':-5,'3':-3,'2':-2,'1':-1,'0':0,'+1':1,'+2':2,'+3':3})

# ---------------- 8. LAYOUT.JSON ----------------
knobs_json=[]
for nm_,cx,cy,R in KN:
    gk='Big' if R>150 else ('SmallA' if abs(cy-365.46)<1 else 'SmallB')
    g_=GAUGES[gk]
    knobs_json.append(dict(name=nm_,cx=cx,cy=cy,radius=R,
        sprite='Knob_Big_380_Frames.png' if R>150 else 'Knob_Small_190_Frames.png',
        sprite_x=int(round(cx-R)),sprite_y=int(round(cy-R)),sprite_size=2*R,
        frames=dict(count=NFR,columns=KCOLS,rows=KROWS,frame_size=2*R,default_frame=64,angle_min=-135,angle_max=135,
                    note='image = round(valeur_normalisée*(count-1)) ; rien ne tourne en direct ; le reflet reste fixe (haut-gauche)'),
        gauge=dict(track=f'Gauge_{gk}_Track.png',values=f'Gauge_{gk}_Values.png',frame_size=g_['n'],x=int(math.floor(cx))-g_['n']//2,y=int(math.floor(cy))-g_['n']//2,
                   frames=101,columns=11,rows=10,default_frame=50,value_range=[0,1])))
LAYOUT.update(dict(
  knobs=knobs_json,buttons=BUTTONS,preset_screen=PRESET,leds=LEDS,vu=VU,
  stacking_order=['Panel','Knob sprites (rotatifs)','Gauge track','Gauge value frame','Preset_Screen','LED_Blue','Btn_* (Off/On)','VU_Base','aiguille+ombre (code)','VU_Overlay'],
  light='haut-gauche, 45°',colors=dict(gauge='#004dfe',gauge_track='#1c1c1c',btn_plastic='#18181e',btn_text_off='#9b9da0',btn_text_on='#ffffff',vu_ink='#ffffff',vu_red='#e52323',needle='#fafaff',led_halo='#1a6bff'),
  fonts=dict(labels='Orbitron-Bold',scale_numbers='Orbitron-Regular / Orbitron-Medium (VU)')))
json.dump(LAYOUT,open(f'{ROOT}/assets/layout.json','w'),indent=1,ensure_ascii=False)
print('export ok',len(os.listdir(A)),'fichiers')
