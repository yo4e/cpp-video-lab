"""Create fish cels from cels/original.png. Optional, prebuilt PNGs are supplied.
Run in the scene folder with NumPy, Pillow, OpenCV and SciPy.
Pixel (0,0) on each plate corresponds to image pixel (1030,180)."""
import numpy as np
import cv2
from scipy import ndimage as nd
from PIL import Image

source = np.array(Image.open('cels/original.png').convert('RGB').crop((1030,180,1550,545)),float)
H,W = source.shape[:2]
Y,X = np.mgrid[:H,:W]
r,g,b = source.transpose(2,0,1)
sat = lambda a: np.clip(a,0.,1.)
fil = lambda a,s: nd.gaussian_filter(a,s if a.ndim==2 else (s,s,0))
def smooth(a,b,x):
    u=sat((x-a)/(b-a))
    return u*u*(3-2*u)
def mix(a,b,t):
    return a+(b-a)*t[...,None]
def save(name,rgb,alpha=None):
    a=np.dstack([np.where(alpha[...,None]>.001,rgb,0),255*alpha]) if alpha is not None else rgb
    Image.fromarray(np.rint(np.clip(a,0,255)).astype('uint8')).save('cels/fish_'+name+'.png')

# The warm-coloured character occupies a contiguous island in a cool sky.
warm=((b-r<26)&((b-g<22)|(r-b>45))) | (g<155) | (g>195)
regions=nd.label(warm,np.ones((3,3)))[0]
matte=nd.binary_fill_holes(regions==regions[220,125])
outside=nd.distance_transform_edt(~matte)
inside=nd.distance_transform_edt(matte)

# Reconstruct the local evening gradient from a ring of exposed sky.
# Suppress the thin cloud streaks during the fit, keeping them in place in the plate.
u,v=(X-260)/255,(Y-180)/170
poly=np.stack([u**i*v**j for i in range(5) for j in range(5-i) if i<4],axis=-1)
ring=(outside>4)&(outside<27)
for _ in range(3):
    coefs=np.linalg.lstsq(poly[ring],source[ring],rcond=None)[0]
    field=poly@coefs
    ring=ring & (np.linalg.norm(source-field,axis=2)<8)
res=source-field
ref=np.exp(-((outside-6)/5)**2)*(outside>3)
ref*=smooth(12,5,np.linalg.norm(res,axis=-1))
total=np.zeros_like(res)
f=np.zeros((H,W))
for radius in (4,13,38):
    w=fil(ref,radius)
    c=fil(res*ref[...,None],radius)/np.maximum(w,1e-6)[...,None]
    amt=smooth(0,.08,w)*(1-f)
    total+=c*amt[...,None]
    f+=amt
sky=field+total+np.random.default_rng(135).normal(size=field.shape)*.64
replace=smooth(5,2,outside)
sky=mix(source,sky,replace)
save('sky',sky)

# Recover colour behind partial alpha pixels and keep the tail's translucent wash.
# Preserve the silhouette ink and the white glint on the nose.
def unmix(rgb,bg,a):
    return np.clip(bg+(rgb-bg)/np.maximum(a,.002)[...,None],0,255)
def min_alpha(fg,bg,tol):
    d=fg-bg
    return np.max(np.where(d>=0,d/(255+tol-bg),-d/(bg+tol)),axis=2)
delta=np.linalg.norm(source-sky,axis=-1)
edge=smooth(2.2,52,delta)*smooth(3.5,1.5,outside)
alpha=np.maximum(smooth(-1,1.25,inside-outside),edge)
veil=smooth(256,395,X)*smooth(145,225,g)
alpha*=1-.29*veil
alpha=np.maximum(alpha,min_alpha(source,sky,1.4+2*veil[...,None])*smooth(1.,11.,delta)*smooth(3.5,1.45,outside))
alpha=sat(alpha)
col=unmix(source,sky,alpha)
# Isolate the pectoral fin. Restore the concealed belly arc and flesh behind it.
u=(X-191)/40.
arc=282.93*(2*u**3-3*u**2+1)+259.37*(-2*u**3+3*u**2) - 13.7*(u**3-2*u**2+u) - 37.8*(u**3-u**2)
norm=(Y-arc)/np.sqrt(1+np.gradient(arc,axis=1)**2)
pts=np.array([[180,260],[183,260],[185,256],[188,255],[199,258],[217,256],[227,257],[230,259],[232,261],[236,258],[247,260],[246,304],[188,302],[191,283],[192,281],[189,280],[185,275],[180,265]],np.int32)
region=cv2.fillPoly(np.zeros((H,W),np.uint8),[pts],1)>0
active=(region&(g<200))|nd.binary_erosion(region,iterations=2)
active&=(Y>255.3)
scope=nd.binary_dilation(active,iterations=1)
belly=np.empty_like(source)
shade=smooth(-7,0,norm)
belly[:]=[253,215,205]
belly-=shade[...,None]*[.4,5,5]
belly+=np.exp(-((norm+1.44)/.59)**2)[...,None]*[2,12,11]
belly=mix(belly,np.array([195,75,85]),smooth(-1.52,.03,norm))
belly_a=smooth(1.51,.15,norm)
# Keep the original arc where it is visible on either side of the fin.
repair=smooth(186,193,X)*smooth(234,230,X)*smooth(6,2,norm)
repair=np.maximum(repair*(Y>=255),active.astype(float))
repair=np.maximum(repair,((X>232)&(X<=246)&(Y>260)&(Y<=306)).astype(float))
repair=np.maximum(repair,((X>194)&(X<=246)&(Y>274)&(Y<=306)).astype(float))
repair*=scope
repair=np.maximum(repair,smooth(187,192,X)*smooth(232,228,X)*smooth(255,257,Y)*smooth(286,284,Y))
left=X-(193+.90*(Y-282))
repair*=np.where((Y>=280)&(X<194),smooth(-2.8,-1.,left),1.)
bodyalpha=alpha+(belly_a-alpha)*repair
body=mix(col,belly,repair)
# Near the free edges of the fin the sky already supplies the backing.
bg=mix(sky,body,bodyalpha)
diff=np.linalg.norm(source-bg,axis=-1)
fa=np.maximum(smooth(3,44,diff),min_alpha(source,bg,3)*smooth(3,15,diff))
fa=np.where(norm>2,alpha,fa)
fa*=repair>0
fa*=nd.binary_closing(region,iterations=2)|(diff>13)
fa=np.maximum(fa,nd.binary_erosion(region,iterations=4)&(Y<284)&(X<230))
fa=np.where((Y>=280)&(Y<=285)&(X<196),smooth(-1.2,.0,left),fa)
fa=np.where((Y<261)&(X>229),fa*smooth(258.4,260.4,Y),fa)
fin=unmix(source,bg,fa)

# Paint out the original aperture, keeping the source salmon lip ring.
p=X-76.78
q=Y-224.55
lipDist=((p-.205*q)/3.33)**2+(q/6.9)**2
paint=smooth(1.8,1.02,lipDist)
peach=np.empty_like(source)
peach[:]=[253,176,161]
peach+=np.clip((p-.205*q)/4,-1,1)[...,None]*[0,5,7]
blank=mix(body,peach,paint)
save('body',body,bodyalpha)
save('lips',blank[198:248,55:100],bodyalpha[198:248,55:100])
save('fin',fin,fa)
