"""Harbour plates. Run once in the scene directory to rebuild the PNGs.
The filters are deliberately soft to match the painted depth of field.
Only the original illustration is sampled. All paths are in camera pixels.
"""
import cv2
from PIL import Image
import numpy as np
from scipy.ndimage import gaussian_filter1d
from pathlib import Path

path=Path("cels")
orig=np.array(Image.open(path/"original.png").convert("RGB"),dtype=np.float32)
x0,y0=880,588
x1,y1=2144,1040
Y,X=np.mgrid[y0:y1,x0:x1].astype(np.float32)
shape=Y.shape

def soft(a,b,x):
    v=np.clip((x-a)/(b-a),0.,1.)
    return v*v*(3.-2.*v)
def mix(a,b,t): return a+(b-a)*t[...,None]
def blur(alpha,r): return cv2.GaussianBlur(alpha.astype(np.float32),(0,0),r)
def pathmask(points,w=1.3):
    pts=np.array(points,np.float32)-[x0,y0]
    alpha=np.zeros(shape,np.float32)
    cv2.fillPoly(alpha,[np.rint(pts*16).astype(np.int32)],1.,lineType=cv2.LINE_AA,shift=4)
    return blur(alpha,w) if w else alpha
def mat(image,alpha):
    return np.dstack([np.where(alpha[...,None]>.0019,image,0),alpha*255])
def save(name,pic,box):
    x,y,r,b=box
    arr=pic[y-y0:b-y0,x-x0:r-x0]
    Image.fromarray(np.uint8(np.clip(np.round(arr),0,255))).save(path/("coast_"+name+".png"))
def sample(x=X,y=Y):
    return cv2.remap(orig,x.astype(np.float32),y.astype(np.float32),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REFLECT_101)
def line(pts,x=X): return np.interp(x,*zip(*pts)).astype(np.float32)
def shifted(lefttop,target,scale=(1,1)):
    return (X-target[0])/scale[0]+lefttop[0],(Y-target[1])/scale[1]+lefttop[1]
def unmix(dst,back,a,weight=.65):
    """Decontaminate the soft line fringe by estimating the colour behind it."""
    u=np.maximum(.23,a)
    d=dst+(dst-back)*(weight*(1-u)/u)[...,None]
    return dst+np.clip(d-dst,-44,44)
src=sample()
sill=.20662*X+583.62

# Trace the red pencil edge of the cuff and of the painted window sill.
cuffY=np.arange(600,780)
edges=[]
for y in cuffY:
    row=orig[y,886:966]
    xx=np.flatnonzero((row[:,0]>249)&(row[:,1]>229)&(row[:,2]>170))
    edges.append((xx[-1]+886 if len(xx) else edges[-1])+3.3)
cuff=np.interp(Y,cuffY,gaussian_filter1d(edges,.68))
hold=soft(cuff-.7,cuff+1.4,X)*soft(-.2,2.4,sill-Y)
hold*=soft(594,607,Y)*soft(895,907,X)
save("window",mat(np.zeros_like(src),hold),(880,588,1672,941))

# Front row of roof tiles, posts and lamplight.
frontTrace=[(908,736),(992,741),(996,744),(1007,748),(1011,755),(1019,760),
 (1069,761),(1081,767),(1093,763),(1098,764),(1101,767),
 (1103,770),(1108,768),(1110,775),(1110,782),(1114,791),
 (1145,775),(1147,772),(1150,771.6),(1215,783),(1218,785),(1255,805),(1253,809),
 (1250,808),(1250,812),(1261,812),(1263,807),(1266,803),(1269,808),
 (1269,812),(1276,814),(1277,807),(1279,806),(1280,817),
 (1284,818),(1287,815),(1292,814),(1298,819),(1304,824),
 (1323,814),(1388,812),(1425,835),(1425,838),(1419,838),(1419,843),
 (1439,845),(1441,828),(1443,830),(1444,838),(1447,842),(1449,847),
 (1456,850),(1459,846),(1463,843),(1468,843),(1473,850),
 (1478,851),(1479,848),(1481,848),(1483,855),(1491,859),
 (1500,855),(1506,860),(1515,849),(1516,844),(1518,845),(1519,851),
 (1523,854),(1527,854),(1529,836),(1530,836),(1530,856),
 (1534,865),(1539,865),(1542,867),(1563,856),(1565,853),(1568,854),
 (1637,866),(1639,851),(1642,849),(1641,863),(1662,876),
 (1662,866),(1664,863),(1666,866),(1667,873),(1672,876)]
frontAlpha=pathmask(frontTrace+[(1675,1060),(880,1060)],1.24)
# Little radiance around the lamps is carried with the cel.
for x,y,rx,ry in [(1102,783,10,12),(1289,822,9,8),(1464,850,10,13),(1526,869,10,10)]:
    g=np.exp(-((X-x)/rx)**2-((Y-y)/ry)**2)
    frontAlpha=np.maximum(frontAlpha,np.minimum(1,g*1.85))
villageTrace=[(899,643),(939,645),(950,649),(954,654),(961,655),
 (970,654),(980,660),(982,665),(988,660),(989,655),(992,653),
 (997,655),(1001,662),(999,670),(1006,666),(1015,671),(1018,680),
 (1020,678),(1024,678),(1029,686),(1035,684),(1043,686),(1049,696),
 (1053,695),(1057,697),(1060,691),(1062,691),(1063,699),
 (1069,695),(1077,699),(1082,711),(1088,705),(1091,704),
 (1097,714),(1108,719),(1118,712),(1125,713),(1139,719),
 (1143,725),(1151,726),(1158,724),(1162,724),(1165,731),
 (1179,730),(1182,719),(1186,719),(1183,723),(1181,731),(1193,737),
 (1198,730),(1202,732),(1206,738),(1213,734),(1214,729),
 (1216,734),(1221,737),(1225,743),(1230,745),(1231,725),
 (1233,724),(1233,745),(1240,746),(1249,741),(1255,744),(1261,740),
 (1269,744),(1272,748),(1281,749),(1286,751),(1290,746),
 (1295,749),(1299,755),(1307,753),(1314,753),(1320,759),(1324,761),
 (1321,765),(1295,768),(1261,773),(1230,782),(1213,793),
 (1249,807),(1258,815),(1276,831),(1315,857),(1326,902),(897,900)]
villageAlpha=pathmask(villageTrace,1.42)
for x,y,rx,ry in [(992,668,12,16),(1024,687,9,12),(1091,718,10,13),(1159,728,9,9),(1199,735,7,8)]:
    g=np.exp(-((X-x)/rx)**2-((Y-y)/ry)**2)
    villageAlpha=np.maximum(villageAlpha,np.minimum(1,g*1.6))

# Clean plate. Stretch strips of sky, headland and water *behind* the
# moving village, using separate texture sources for each level.
islands=sample(1042+(X-929)*.89,Y)
water=sample(1150+(X-1030)*.425,Y)
base=mix(islands,water,soft(660,673,Y))
base=mix(base,sample(1280+(X-1295)*.68,Y),soft(681,699,Y)*soft(1118,1190,X))
base=mix(base,sample(1526+(X-1225)*.29,709+(Y-723)*.77),
         soft(675,698,Y)*soft(1287,1160,X))
base=mix(base,sample(1276+(X-1196)*.83,Y-14),soft(711,736,Y)*soft(1170,1220,X))
base=mix(base,sample(1611+(X-1200)*.19,794+(Y-750)*.35),soft(727,752,Y))
# Top of shadowed hillside. The village matte covers this line. Mask a
# few pixels beyond the opaque region to avoid "ghost" ridges in the sea.
crest=line([(896,645),(950,647),(992,654),(1030,679),(1100,701),
           (1180,718),(1234,721),(1288,740),(1324,745)])
# Cover the residual soft glow. A broad feather prevents a copy of the
# moving hill from staying behind as it pulls away from the window.
fix=soft(crest-19,crest-4,Y)*soft(1334,1309,X)
sea=mix(src,base,fix)
# Extend the top surface of the curved harbour wall leftwards.
dy=np.maximum(0,1312-X)
offset=2.1+dy*.074+.00036*dy**2
jetty=sample(1419+np.clip((X-1172)*.65,-100,129),Y-offset)
# A second, shallower strip helps the lights blend in with the original pier.
jt=soft(749,755,Y-offset)*soft(1332,1307,X)
sea=mix(sea,jetty,jt)
# Water beneath and beside the pier. Keep its original dappled reflection.
yy=Y-offset
wet=sample(1322+np.abs(np.mod(31+(X-1276)*.47,47)-23),np.minimum(809,Y-13))
wet=mix(wet,sample(1541+28*np.sin((X-1260)*.023),np.minimum(845,Y)),soft(808,837,Y))
sea=mix(sea,wet,soft(779,785,yy)*soft(1315,1250,X))
pierline=line([(1110,820),(1185,792),(1220,776),(1265,770),(1295,767),(1326,765)])
sea=mix(sea,src,soft(pierline-1,pierline+2,Y)*soft(1242,1278,X))
# Restore near-water texture behind the moving foreground. Several short
# stamps continue the boat's cool reflection and the warm sunset streaks.
rx=1534+np.abs(np.mod(59+(X-1510)*.75,62)-31)
under=sample(rx,np.minimum(Y,844))
under=mix(under,sample(1611+22*np.sin((X-1620)*.03),814+(Y-857)*.41),soft(837,850,Y))
under=mix(under,sample(1452+(X-1380)*.50,Y),soft(1309,1360,X)*soft(1525,1490,X)*soft(837,825,Y))
under=mix(under,wet,soft(1389,1349,X))
under=mix(under,sample(1330+(X-1330)*.63,807+(Y-814)*.38),soft(1328,1351,X)*soft(1380,1359,X)*soft(829,810,Y))
# A generous brush under the roofline avoids leaving a silhouette behind.
# Join to the actual hull near x=1370 and its reflected keel.
waterline=line([(1150,885),(1220,814),(1250,795),(1280,804),(1320,812),(1350,813),
                (1376,811),(1398,814),(1440,829),(1504,838),(1530,832),
                (1556,851),(1598,860),(1634,849),(1672,854)])
sea=mix(sea,under,soft(waterline-7,waterline-1,Y))
# Keep the warm reflection stretching toward the nearest rooftops.
sea=mix(sea,src,soft(1542,1578,X)*soft(1622,1598,X)*soft(855,851,Y))
# Only the region above the sill is sampled. Taper the texture before
# the off-camera edge so the editable cel remains clean on its own.
sea=mix(sea,sample(1626+31*np.sin((X-1590)*.027),800+(Y-857)*.49),
        soft(831,844,Y)*soft(1400,1340,X))
save("sea",sea,(880,588,1712,941))

# Lower strip of the village behind the foremost roofs.
def terrace(u,v):
    # Reuse a shaded bank of trees for the bottom of the hill.
    w=1441+np.abs(np.mod(u+v*.08,154)-77)
    h=852+.21*(w-1441)+12*soft(-4,26,v)
    bank=sample(w,h)
    return mix(bank,sample(w,858+.178*(w-1441)),soft(203,246,bank[...,0])*.85)
row=terrace((X-994)*.99,Y-(769+.14*(X-1140)))
row=mix(row,sample(X,np.minimum(Y,766)),soft(773,765,Y)*soft(1044,1081,X))
row=mix(row,sample(X,np.minimum(Y,751)),soft(752,746,Y)*soft(1063,1022,X))
town=mix(src,row,np.maximum(soft(.005,.44,blur(frontAlpha,1.8)),soft(779,784,Y)))
town=unmix(town,sea,villageAlpha,.58)
# Discard the part under the sill and beneath the edge of the cuff.
villageAlpha*=soft(775+.18*(X-950),767+.18*(X-950),Y)*soft(cuff-1,cuff+2,X)
save("town",mat(town,villageAlpha),(880,623,1344,940))
townComp=mix(sea,town,villageAlpha)

# Lift the roofline off the harbour. Extend colour below the sill to avoid
# sampling its red line into the moving artwork.
roofs=sample(X,np.minimum(Y,sill-2.4))
roofs=unmix(roofs,townComp,frontAlpha,.47)
# Beyond the screen, continue the same shoreline with recombined pieces:
# the tree bank, a different group of windows, two roofs and local lamp cels.
# The transform's vanishing point is at (377,662), aligned to the sill.
t= (X-1672)*.20662
d=(X-1672)
h=Y-t
treeX=1421+np.abs(np.mod(d+30,212)-106)
treeY=h-33-.20662*(1486-treeX)
treeSill=583.62+.20662*treeX
bank=sample(treeX,np.minimum(treeY,treeSill-2.8))
bankA=soft(841,851,treeY+1.5*np.sin(X*.55)-.16*(treeX-1421))
# Reuse only the foliage. No repeated windows or poles at the joins.
bank=mix(bank,[155,118,165],.43*soft(treeSill-20,treeSill-8,treeY))
extended=bank
a=bankA
def cut(point,target,scale,edges,w=1.2,tint=(0,0,0),ymax=None):
    global extended,a
    s,v=shifted(point,target,scale)
    if ymax:
        # Turn the original two floors into a small inn. Repeat the upper
        # storey below, using the unoccluded strip as a window source.
        wall=sample(s,np.minimum(v,ymax))
        v2=745+np.mod(v-745,16)
        alt=sample(s,v2)
        draw=mix(wall,alt,soft(761,765,v))
    else:
        draw=sample(s,np.minimum(v,.20662*s+580.5))
    draw=np.clip(draw+tint,0,255)
    mask=pathmask([((x-point[0])*scale[0]+target[0],(y-point[1])*scale[1]+target[1]) for x,y in edges],w)
    k=a*(1-mask)+mask
    extended=mix(extended,draw,mask/np.maximum(1e-5,k))
    a=k
# Three-storey inn.
cut((1099,731),(1703,876),(1.08,1.23),
    [(1094,740),(1105,732),(1180,731),(1198,741),(1197,743),
     (1195,744),(1195,816),(1110,816),(1110,766),(1093,753)],1.2,(-7,5,16),768.)
# House with an indigo roof.
cut((1296,823),(1813,926),(1.18,1.13),
    [(1297,825),(1324,816),(1390,814),(1424,835),(1424,838),(1419,838),
     (1419,910),(1300,910),(1300,829)],1.35,(-7,6,7))
# One more gabled roof across the road.
cut((1108,784),(1970,936),(1.45,1.44),
    [(1111,797),(1147,775),(1149,772),(1215,784),(1255,805),
     (1253,809),(1248,808),(1248,880),(1116,880),(1116,800)],1.55,(6,2,4))
# Nearby streetlights.
for xx,yy,k in [(1687,878,1.21),(1810,916,.82),(1961,957,1.4)]:
    cut((1102,783),(xx,yy),(k,k),
        [(1095,783),(1097,776),(1101,773),(1106,775),(1109,782),
         (1108,790),(1104,792),(1104,840),(1101,840),(1101,791),(1096,789)],1.6)
seam=soft(1668,1676,X)
roofs=mix(roofs,extended,seam)
frontAlpha=frontAlpha*(1-seam)+a*seam
frontAlpha*=soft(sill+10,sill+4,Y)*soft(cuff-3,cuff,X)
save("roofs",mat(roofs,frontAlpha),(880,724,x1,y1))
