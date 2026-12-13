"""Optional, run in the scene directory to redraw the mouth and blink cels.
Requires numpy, opencv-python, scipy and Pillow. Coordinates in source pixels.
"""
import numpy as np, cv2, math
from PIL import Image
from scipy import ndimage as nd
cv2.setNumThreads(1)
src=np.asarray(Image.open("cels/original.png").convert("RGB")).copy()
def xy(c):
    if isinstance(c,str):return tuple(bytes.fromhex(c.lstrip('#')))
    return c
def lerp(a,b,k):
    return np.array(a)*(1-k)+np.array(b)*k

def cubic(p,q,r,s,n=42):
    u=np.arange(n+1).reshape(-1,1)/n
    return (1-u)**3*np.array(p)+3*(1-u)**2*u*np.array(q)+3*u*u*(1-u)*np.array(r)+u**3*np.array(s)

def path(p,*segments):
    result=[np.array(p).reshape(1,2)]
    for a in segments:
        if len(a)==2:result.append(np.array(a).reshape(1,2))
        else:result.append(cubic(result[-1][-1],*np.array(a).reshape(3,2)))
    return np.concatenate(result)

class Cel:
    def __init__(self,origin,width,height,angle=0,scale=7):
        self.s=scale
        self.o=np.array(origin)
        self.rot=np.array([[math.cos(angle),math.sin(angle)],[-math.sin(angle),math.cos(angle)]])
        self.canvas=np.zeros((height*scale,width*scale,4),np.uint8)
    def shape(self,p,c,a=255):
        pts=np.rint(((np.array(p)@self.rot)+self.o+.5)*self.s-.5).astype(np.int32)
        cv2.fillPoly(self.canvas,[pts],(*xy(c),a))
    def line(self,p,w,c,a=255):
        t=np.gradient(p,axis=0)
        norm=t[:,[1,0]]*np.array([-1,1])
        norm/=np.maximum(np.linalg.norm(norm,axis=1,keepdims=True),1e-6)
        d=norm*np.array(w).reshape(-1,1)*.5
        self.shape(np.r_[p+d,(p-d)[::-1]],c,a)
    def oval(self,x,y,rx,ry,c,a=255):
        th=np.linspace(0,2*math.pi,72)
        self.shape(np.stack([x+rx*np.cos(th),y+ry*np.sin(th)],axis=-1),c,a)
    def finish(self,soft=.43):
        s=self.s
        q=self.canvas.astype(np.float32)
        q[:,:,:3]*=q[:,:,3:]/255
        if soft>0: q=cv2.GaussianBlur(q,(0,0),s*soft)
        q=cv2.resize(q,(q.shape[1]//s,q.shape[0]//s),interpolation=cv2.INTER_AREA)
        q[:,:,:3]*=255/np.maximum(q[:,:,3:],.05)
        return np.rint(q).clip(0,255).astype(np.uint8)

# Smile / anticipation / pursed lips. The local x axis follows the tilt of her eyes.
def lips(x,y,w,h,style,bend):
    c=Cel((x-700,y-504),88,68,angle=-.227,scale=8)
    r=w*.5
    if style=='u':
        p=cubic((-r,0),(-r*.78,bend*1.19),(r*.53,bend*1.55),(r,0))
        c.line(p+[0,1.1],2.25,'ffebd4',190)
        c.line(p,np.interp(np.linspace(0,1,len(p)),[0,.07,.45,.59,.63,.94,1],[2.4,2.25,1.62,1.45,1.76,1.91,1.6]),'b04443')
        c.line(p[5:25],1.45,'ce5951')
        c.oval(-r+.2,.35,1.25,1.65,'862e30')
    if style=='o':
        def ring(rx,ry,off=0):
            return path((-.02*rx,-ry+off),(-.69*rx,-1.02*ry+off,-1.06*rx,-.55*ry+off,-rx,.08*ry+off),
                    (-.98*rx,.65*ry+off,-.54*rx,1.07*ry+off,.10*rx,ry+off),
                    (.73*rx,.95*ry+off,rx,.49*ry+off,rx,-.09*ry+off),
                    (rx,-.68*ry+off,.57*rx,-ry+off,-.02*rx,-ry+off))
        c.shape(ring(r+1,h*.5+.9,.05),'f38e77',128)
        c.shape(ring(r,h*.5),'aa4141')
        c.shape(ring(r-1.32,max(.25,h*.5-1.5),-.02),'9e363e')
        if h>4.6:
            rx=r-1.48; ry=h*.5-1.36
            c.shape(path((-.93*rx,-.3*ry),(-.4*rx,-.71*ry,.89*rx,-.48*ry,.96*rx,-.2*ry),
              (.96*rx,.36*ry,.78*rx,.96*ry,.07*rx,.99*ry),(-.65*rx,ry,-1.09*rx,.41*ry,-.93*rx,-.3*ry)),'c05051')
            c.shape(path((-.78*rx,.53*ry),(-.48*rx,.16*ry,.19*rx,.06*ry,.90*rx,.42*ry),
              (.75*rx,.8*ry,.47*rx,ry,.03*rx,ry),(-.36*rx,ry,-.58*rx,.87*ry,-.78*rx,.53*ry)),'f48277')
            c.oval(-.09*rx,.54*ry,.35*rx,.093*ry,'ff9c8f')
            c.line(cubic((-.54*r,.5*h+1),(-.23*r,.5*h+2.48),(.41*r,.5*h+2.2),(.66*r,.5*h+.34)),np.sin(np.linspace(0,np.pi,43))*1.6,'ffebd6',241)
        else:c.oval(-.18*r,.5*h+1.6,2,.64,'ffebd6')
    if style=='s':
        # two cubic boundaries, a tapered shadow and a tongue partly occluded by lower lip
        top=cubic((-r,0),(-r*.56,bend*1.45),(r*.45,bend*1.21),(r,-.38),100)
        bot=cubic((-r,0),(-r*.51,h*1.32),(r*.395,h*1.36),(r,-.38),100)
        c.line(bot+[0,1.42],np.sin(np.linspace(0,np.pi,101))**.65*2.22,'ffebd5',215)
        c.shape(np.r_[top,bot[::-1]],'983035')
        c.shape(np.r_[lerp(top,bot,.27),bot[::-1]],'c85552')
        if h>9:
            start=20;end=79
            ton=cubic(bot[start],(-r*.34,h*.4),(r*.23,h*.31),bot[end])
            c.shape(np.r_[ton,bot[start:end+1][::-1]],'f78577')
            c.line(ton[5:-5]+[0,1.4],np.sin(np.linspace(0,np.pi,len(ton[5:-5])))*1.9,'ff9d88')
        if h>14:
            d=min((h-13)*.25,4)
            c.shape(np.r_[top[7:95],(top+np.stack([np.zeros(101),d*np.sin(np.linspace(-.21,3.34,101)).clip(0)**.6],axis=1))[7:95][::-1]],'fff1dd')
        c.line(top,np.interp(np.arange(101),[0,20,50,80,100],[2.18,1.95,1.46,1.54,2]),'9d3434')
        c.line(bot,np.interp(np.arange(101),[0,25,50,80,100],[1.77,1.84,1.62,1.82,2.04]),'ad3a3a')
        c.line(bot[33:71],1.43,'c24e47')
        c.oval(-r+.04,.21,1.25,1.62,'812931')
        c.oval(r-.14,-.25,.93,1.34,'923134')
    return c.finish()

poses=[
# 0-2 close original grin
 (744,537,27,0,'u',7),(745,538,20,0,'u',4.1),(746.5,539.5,14,0,'u',1.6),
# 3 closed, 4-10 O series
 (747,540,8.7,2.8,'o',0),(748,540,10.8,5,'o',0),(748,540.5,11.5,8.9,'o',0),
 (748.5,541,13.4,13.8,'o',0),(749,541.7,15.9,18.9,'o',0),(749.1,542.1,17.8,22.45,'o',0),
 (749,542,17.2,20.8,'o',0),(749.3,542.7,18.7,23.8,'o',0),
# 11-13 give way into a smile
 (744.8,537,20.6,0,'u',4.6),(743.5,535.3,31.5,0,'u',7.24),(742,532.1,41.5,0,'u',10),
# 14-20 smile opens, then settles
 (741.5,531.5,45,12,'s',7.8),(741,530.3,48.5,18.1,'s',6.1),
 (740.8,529.2,51.8,24.2,'s',5.12),(740.5,528.5,54.3,28.2,'s',4.9),
 (740.3,527.8,56.6,31.4,'s',4.45),(740.3,528.4,55.3,29.8,'s',4.8),
 (740.5,529.0,54.2,28.6,'s',5.3)]
def mouth():
    clean=src[504:572,700:788].copy()
    mask=np.zeros(clean.shape[:2],np.uint8)
    cv2.polylines(mask,[np.array([[728,540],[734,545],[744,547],[752,543],[757,537],[759,532]])-[700,504]],False,255,10)
    clean=cv2.inpaint(clean,mask,4,cv2.INPAINT_NS)
    Image.fromarray(clean).save('cels/face_skin.png')
    sheet=np.concatenate([lips(*args) for args in poses])
    Image.fromarray(sheet).save('cels/face_lips.png')
if __name__=='__main__':mouth()

def eyelids():
    # Retain the original iris behind the contracting lid. The moving ink and
    # shadows are traced in the same local coordinates as the exposed eye.
    X,Y,W,H=513,342,303,194
    u0=src[Y:Y+H,X:X+W].copy()
    yy,xx=np.mgrid[Y:Y+H,X:X+W]
    def inside(points,blur=1):
        mask=np.zeros((H,W),np.float32)
        cv2.fillPoly(mask,[np.rint(4*(np.array(points)-[X,Y])).astype(np.int32)],1,shift=2)
        return cv2.GaussianBlur(mask,(0,0),blur)
    def blend(a,b,k):return lerp(a,b,np.asarray(k)[...,None])
    def g(x,y,rx,ry):
        return np.exp(-((xx-x)/rx)**2-((yy-y)/ry)**2)
    left=inside([(519,495),(540,487),(547,471),(532,464),(534,455),(551,456),(563,446),(555,437),(558,433),(568,438),(593,420),(611,411),(627,400),(642,407),(637,420),(645,419),(658,418),(660,429),(670,441),(669,500),(660,525),(621,531),(598,531),(569,522),(541,506),(520,503)],.95)
    right=inside([(741,400),(748,376),(769,363),(770,373),(777,371),(784,364),(789,366),(785,378),(791,380),(794,389),(792,400),(793,441),(789,470),(780,479),(766,478),(749,463)],.95)
    tone=np.ones((H,W,3))*[253,202,190]+np.random.RandomState(22).normal(0,.62,(H,W,1))
    tone-=g(627,544,60,27)[...,None]*[1,22,19]
    tone-=g(790,490,26,29)[...,None]*[0,20,18]
    tone-=g(655,415,51,28)[...,None]*[0,11,10]
    tone-=g(782,390,24,32)[...,None]*[0,11,11]
    tone-=g(545,455,35,42)[...,None]*[0,5,5]
    clear=blend(u0,tone,np.maximum(left,right))
    hair=inside([(788,378),(800,373),(806,380),(814,400),(809,409),(800,411),(798,423),(790,425)],.74)
    edge=795.95-.33*np.sin((yy-381)*.133)
    hside=np.exp(-((xx-edge)/1.27)**2)
    patch=blend(np.array([249,192,181]),[98,80,134],np.clip((xx-edge+.8)/1.6,0,1))
    patch=blend(patch,[43,30,60],hside)
    patch=blend(patch,[80,62,117],.88*np.exp(-((xx-801+0.3*(yy-390))/1.08)**2) *np.clip((xx-797)/3,0,1))
    clear=blend(clear,patch,hair)
    # Two tips of the fringe lie in front of the eyelash line.
    fringe=inside([(561,423),(537,451),(545,453),(558,435),(564,427)],.5)
    fringe2=inside([(769,355),(768,365),(766,369),(769,370),(774,357)],.51)
    clear=blend(clear,u0,np.maximum(fringe,fringe2))
    hairink=Cel((-X,-Y),W,H,scale=5)
    hairink.shape(path((648.9,411),(645,418,643.8,421,637.5,425.4),(645.1,423,651.7,415,653,411)),'513b65')
    hairink.shape(path((648.7,410.6),(645,418,643,421,638.5,424.8),(645.2,422.3,650.2,414.8,652.6,411)),'765781')
    hairink.shape(path((768,365),(767,370,764,374,762.8,377),(766.2,374,769.3,370,771,365)),'4a355b')
    hairink.line(cubic((551,443.5),(556,437.7),(559,432),(563,425)),np.linspace(.6,1.8,43),'3c284a')
    hairink.shape(path((554,438.5),(557.3,430.8,559,430.3,562,425),(558,432,557,436,554,438.5)),'735e98')
    how=hairink.finish(.53)
    clear=blend(clear,how[:,:,:3],how[:,:,3]/255)
    def eye(k):
        under=clear.copy()
        ink=Cel((-X,-Y),W,H,scale=5)
        for flip in (0,1):
            if not flip:
                # Left-hand eye in the frame.
                a=[(568,514),(536,472),(629,409),(656,441)]
                b=[(568,514),(594,536),(685,537),(656,441)]
                end=[(560,503),(586,526),(650,507),(660,472)]
                l1=[(557,504),(546,461),(624,391),(659,441)]
            else:
                a=[(747,415),(756,363),(788,385),(789,430)]
                b=[(747,415),(752,486),(790,502),(789,430)]
                end=[(748,442),(759,465),(779,467),(793,442)]
                l1=[(747,402),(750,353),(797,364),(792,432)]
            tp=cubic(*lerp(a,end,k),n=120)
            bt=cubic(*lerp(b,end,k),n=120)
            m=inside(np.r_[tp,bt[::-1]],.61) if k<.999 else np.zeros((H,W))
            # Only original iris and sclera are revealed. Retain a warm lash shadow.
            base=blend(under,[246,210,211],m)
            inside_eye=np.clip(3.5*m-1.22,0,1)
            under=blend(base,u0,inside_eye)
            grad=np.linspace(0,1,121)
            tangent=np.gradient(tp,axis=0)
            normal=tangent[:,[1,0]]*np.array([-1,1])
            normal/=np.maximum(np.linalg.norm(normal,axis=-1,keepdims=True),1e-6)
            width=(10.6 if not flip else 9.0)*(1-.39*k)*np.sin(np.pi*grad)**.67
            width*=((1.57-.73*grad) if not flip else (.65+.84*grad))
            displace=normal*width[:,None]
            ink.line(tp-displace*.7-[0,4.1],width*.93,'ec998f',133)
            ink.shape(np.r_[tp+displace*.32,(tp-displace*1.05)[::-1]],'392a4a')
            ink.shape(np.r_[tp+displace*.32,(tp+displace*.02)[::-1]],'281f3a')
            z=(tp-displace*.13)
            if not flip:
                for j,dx,dy,sw in [(23,-27,-3,8.1),(36,-20,-8,5.8),(51,-11,-7,3.8),(86,6,-12,4.5)]:
                    bx,by=z[j]
                    dy=dy*(1-k)+k*(6.6 if dx<0 else -3)
                    if dx>0:dx=(1-k)*dx-7*k
                    if j>36 and k>.66:continue
                    p=cubic((bx+2,by-1),(bx+dx*.42,by+dy*.38+3),(bx+dx*.82,by+dy+2),(bx+dx,by+dy-2))
                    ink.line(p,np.linspace(sw,.06,43),'332644')
            else:
                for j,dx,dy,sw in [(67,8,-13,4),(83,13,-9,5.5),(98,17,-6,7.4)]:
                    bx,by=z[j]
                    dy=dy*(1-k)+k*3.8
                    p=cubic((bx-1,by-1),(bx+dx*.6,by+dy*.35+3),(bx+dx*.84,by+dy+1),(bx+dx,by+dy-2))
                    ink.line(p,np.linspace(sw,.05,43),'322643')
        out=ink.finish(.56)
        return blend(under,out[:,:,:3],out[:,:,3]/255).round().clip(0,255).astype(np.uint8)
    tiles=[eye(k) for k in [.28,.61,.86,1]]
    Image.fromarray(np.concatenate(tiles,axis=0)).save('cels/face_blink.png')
if __name__=='__main__':eyelids()
