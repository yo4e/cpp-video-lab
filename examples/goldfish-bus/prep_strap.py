"""Trace the strap and reconstruct the thin bits of the bus window it hides.
Run from this directory. Sources are all local. Re-running is optional.
"""
import numpy as np
import cv2 as cv
from scipy.ndimage import gaussian_filter1d
from PIL import Image
W,H = 176,336
src=np.array(Image.open('cels/original.png').convert('RGB'))[:H,:W].astype(np.float32)
Y,X=np.mgrid[:H,:W].astype('f')+.5

# Hand traced paths in coordinates where the centre of the top-left pixel is (.5,.5).
outer=[(55,-4),
   (55,30,55,60,54.7,81.5),
   (52,85,52,94,51.4,105),
   (51,111,52,114,55,115),
   (51.5,120,49.5,125,49.2,134),
   (22,147.5,7,184,6.4,219.5),
   (6.1,245,13.5,266,23,284.5),
   (36,306,57,319.5,80.5,319),
   (100.5,319,119,308,132.4,289),
   (146.5,270,153,246,152.6,218),
   (152.2,186,138,149,113.5,134.5),
   (113,129,109,121,105,115.5),
   (112,113,111,106,111,98),
   (111,91,110.5,86,110.5,83.5),
   (111,50,111,20,111,-4)]
inner=[(61.5,167.7),
   (72,171,94,169.6,97.5,171.5),
   (100.4,172.5,102.6,170.2,104,169),
   (115,178,122,199,122,221),
   (122,250,104,283.8,81.5,283.6),
   (59,283.6,40.5,252.5,40.7,220.5),
   (40.5,199.5,49,179,61.5,167.7)]
def blend(A,B,a):
    return A+(B-A)*np.asarray(a)[...,None]
def ease(a,b,x):
    y=np.clip((x-a)/(b-a),0.,1.)
    return y*y*(3-2*y)
def take(src,x,y):
    return cv.remap(src,np.float32(x-.5),np.float32(y-.5),cv.INTER_CUBIC,borderMode=cv.BORDER_REPLICATE)
def bezier(path):
    p=path[0]
    pts=[]
    for c in path[1:]:
        t=np.linspace(0,1,100,endpoint=False)[:,None]
        u=1-t
        pts.append(u**3*p+3*u*u*t*c[:2]+3*u*t*t*c[2:4]+t**3*c[4:])
        p=c[4:]
    pts.append(np.array(p)[None,:])
    return np.vstack(pts)
def refine(path):
    """Follow the original dark ink, limiting the search to a couple of pixels."""
    curve=bezier(path)
    from scipy.interpolate import interp1d
    d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(curve,axis=0),axis=1))]
    spline=interp1d(d,curve,axis=0)
    d=np.linspace(0,d[-1],int(np.ceil(d[-1]*3)),endpoint=True)
    p=spline(d)
    n=np.gradient(p,axis=0)[:,::-1]*[-1,1]
    n/=np.linalg.norm(n,axis=1)[:,None]
    r=np.arange(-2.6,2.61,.1)
    q=p[:,None,:]+n[:,None,:]*r[None,:,None]
    rgb=take(src,q[...,0],q[...,1])
    val=rgb@np.array([.30,.50,.20])+r[None,:]**2*2
    shift=gaussian_filter1d(r[val.argmin(1)],sigma=2.5)
    return p+n*shift[:,None]
def trace():
    S=8
    line=np.zeros((H*S,W*S),np.uint8)
    for i,path in enumerate([outer,inner]):
        uv=refine(path)
        cv.fillPoly(line,[np.rint(uv*S-.5).astype(np.int32)],1-i)
    def dist(m):
        return cv.distanceTransform(m,cv.DIST_L2,cv.DIST_MASK_PRECISE)
    sdf=(dist(line)-dist(1-line)+(0.5-line))/S
    return cv.resize(sdf,(W,H),interpolation=cv.INTER_AREA)
D=trace()

def reconstruct():
    # Upper two diagonals are continued beneath the vertical leather band.
    # Both sides are sampled in the slope direction, with a small colour match.
    x0=np.clip(X-16,18,44)
    x1=np.clip(X+11,122,141)
    def diag(x, slope):
        return take(src,x,Y+(X-x)*slope)
    slope=.77-.15*ease(66,93,Y+.69*X)
    top=blend(diag(x0,slope),diag(x1,slope),ease(49,113,X))
    # A very narrow area above the steel hand rail
    top=blend(top,diag(x0,.82),ease(88,58,Y+.73*X))
    # Sky, left and right panes
    C1=np.array([155,168,253]); C2=np.array([216,173,241]); C3=np.array([235,175,231])
    sky=blend(C1,C2,ease(96,286,Y+.13*(80-X)))
    sky=blend(sky,C3,ease(270,335,Y))
    sky=blend(sky,take(src,np.full_like(X,1),Y),ease(42,9,X)*ease(217,242,Y))
    # Left post. Copy from the visible continuation in the hole and below.
    t=ease(225,307,Y)
    pX=X+.02*(Y-220)
    post=blend(take(src,np.maximum(pX,43.5),np.full_like(X,222)),take(src,pX-1.7,np.full_like(X,311)),t)
    post=blend(post,take(src,pX-2.0,np.full_like(X,327)),ease(312,327,Y))
    post=blend(post,take(src,np.minimum(pX+2.3,47),np.full_like(X,127)),ease(198,132,Y))
    post=blend(post,take(src,np.maximum(pX-.65,49),np.full_like(X,254)),ease(237,254,Y)*ease(289,254,Y)*ease(44,48,pX)*ease(55,50,pX))

    post=blend(post,take(src,pX-1.75,np.full_like(X,315)),ease(45,40,pX)*ease(123,165,Y))
    back=blend(sky,post,ease(33,37,pX)*ease(55,50,pX))
    # Right window post visible in the very widest part of the handle
    rx=X+.013*(Y-233)
    postR=blend(take(src,rx+.9,np.full_like(X,158)),take(src,rx-.76,np.full_like(X,294)),ease(160,245,Y))
    back=blend(back,postR,ease(141,146,rx))
    # Bottom edge of the upper rail leading into the post
    back=blend(back,top,ease(150,139,Y+.55*X))
    # Lower hand rail reflected up through the centre of the handle.
    k=Y+.443*X
    beamL=diag(np.full_like(X,2.2),.445)
    beamR=diag(np.full_like(X,142.2),.445)
    beam=blend(beamL,beamR,ease(35,133,X))
    # Sample the rail through the hole for its lower edge.
    under=blend(diag(np.full_like(X,68),.445),diag(np.full_like(X,101),.405),ease(218,223,k))
    beam=blend(beam,under,ease(204,210,k)*ease(0,55,X)*ease(150,125,X))
    back=blend(back,beam,ease(187,193,k)*ease(230+7*ease(10,63,X),224+7*ease(10,63,X),k))
    return np.float32(back)

base=reconstruct()
# Gently match small residuals close to the original plate.
visible=ease(-2.35,-3.3,D)
def gauss(x,s): return cv.GaussianBlur(np.float32(x),(0,0),s)
def patch(base,r):
    strength=gauss(visible,r)
    residual=gauss((src-base)*visible[...,None],r)/np.maximum(.02,strength)[...,None]
    return base+residual*ease(.02,.26,strength)[...,None]
for s in (6,2,1): base=patch(base,s)
base=gauss(base,.55)
bg=blend(base,src,ease(-1.8,-3.0,D))
bg=np.uint8(np.clip(np.rint(bg),0,255)).astype('f')

alpha=ease(-1.46,.64,D)
def matting(src,bg,a):
    # Solve src = a*cel + (1-a)*bg, subject to the cel remaining in gamut.
    C=src-bg
    # The outside edge is warm ink. Restrict the least-squares matte to the
    # region near the traced edge to avoid carrying across stray sky pixels.
    ink=np.array([135.,87.,88.])
    u=ink-bg
    least=(C*u).sum(axis=2)/np.maximum((u*u).sum(axis=2),200.)
    mask=ease(-1.65,-.95,D)
    a=mask*blend(a[...,None],np.clip(least,0,1)[...,None],ease(.15,-1.05,D))[...,0]
    a=np.ceil(255*a)/255
    rgb=bg+C/np.maximum(a,.0039)[...,None]
    rgb=blend(rgb,ink,ease(.49,.02,a)*.85)
    return np.dstack([rgb,a*255])
def save(path,rgb):
    Image.fromarray(np.uint8(np.clip(np.rint(rgb),0,255))).save(path,optimize=True)
cel=matting(src,bg,alpha)
save('cels/strap.png',cel)
save('cels/strap_window.png',bg)
