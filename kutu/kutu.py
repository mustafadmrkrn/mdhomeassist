import numpy as np, trimesh
from manifold3d import Manifold as M, CrossSection as C
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt

W,H,D,T,R = 150,85,42,2,9          # D: govde derinligi (kapak +2)
OLED=(42.8,38.4); WIN=(37,20); WIN_DY=2
DHT=(15.6,20.6); ESP=(51.5,28.5)
SX,SY = 100.8,42.5; DX=26

def box(x0,y0,z0,x1,y1,z1): return M.cube((x1-x0,y1-y0,z1-z0)).translate((x0,y0,z0))
def rr(x0,y0,x1,y1,r):
    return C.square((x1-x0-2*r,y1-y0-2*r)).translate((x0+r,y0+r)).offset(r, __import__('manifold3d').JoinType.Round, quality=64)
def slab(inset,z,h=0.01): return rr(inset,inset,W-inset,H-inset,R-inset).extrude(h).translate((0,0,z))

# govde
body = M.batch_hull([slab(1.2,0), slab(0,1.2), slab(0,D-0.01)])
body -= rr(T,T,W-T,H-T,R-T).extrude(D).translate((0,0,T))
# ekran penceresi (pahli)
def pane(cx,cy,w,h,z): return box(cx-w/2,cy-h/2,z,cx+w/2,cy+h/2,z+0.01)
wy=SY+WIN_DY
body -= M.batch_hull([pane(SX,wy,WIN[0]+3,WIN[1]+3,-0.5), pane(SX,wy,*WIN,1.4), pane(SX,wy,*WIN,T+0.5)])
# ekran yuvasi
pw,ph=OLED
frame = box(SX-pw/2-1.2,SY-ph/2-1.2,T,SX+pw/2+1.2,SY+ph/2+1.2,T+3)-box(SX-pw/2,SY-ph/2,0,SX+pw/2,SY+ph/2,10)
frame -= box(SX-12,SY-40,0,SX+12,SY+40,10)     # pin/kablo boslugu
body += frame
# DHT22 acikligi ve yan tutucular
body -= box(DX-DHT[0]/2,SY-DHT[1]/2,-1,DX+DHT[0]/2,SY+DHT[1]/2,T+1)
for s in (-1,1):
    a=DX+s*DHT[0]/2; b=a+s*1.2
    body += box(min(a,b),SY-8,T,max(a,b),SY+8,T+3)
# bolme (isiyi sensorden ayirir)
body += box(52,T,T,53.6,H-T,D-4) - box(51,H-18,D-16,55,H-8,D)
# USB (sag yan = onden bakinca sol)
body -= box(W-T-1,SY-6.5,D-7.5,W+1,SY+6.5,D+1)

# arka kapak (montaj konumunda: z = D .. D+2)
lid = M.batch_hull([slab(0,D), slab(0,D+0.8), slab(1.2,D+1.99)])
g=0.2
for y0 in (T+g, H-T-g-1.5):
    lid += box(8,y0,D-3.5,W-8,y0+1.5,D)
lid += box(T+g,10,D-3.5,T+g+1.5,H-10,D)
x1=W-T-0.4; x0=x1-ESP[0]; ya=SY-ESP[1]/2; yb=SY+ESP[1]/2
for px,xs in ((x0,-1),(x1,1)):
    for py,ys in ((ya,-1),(yb,1)):
        lid += box(min(px,px-xs*3),min(py,py-ys*3),D-5,max(px,px-xs*3),max(py,py-ys*3),D)
        lid += box(min(px,px-xs*3),min(py+ys*0.2,py+ys*1.4),D-7,max(px,px-xs*3),max(py+ys*0.2,py+ys*1.4),D)
    if xs<0: 
        for py in (ya,yb-3): lid += box(px-1.4,py,D-7,px-0.2,py+3,D)
def mesh(m):
    g=m.to_mesh(); return trimesh.Trimesh(np.array(g.vert_properties)[:,:3], np.array(g.tri_verts))
for n,m in (("govde",body),("kapak",lid)):
    p = m if n=="govde" else m.rotate((0,180,0))
    bb=p.bounding_box(); p=p.translate((-bb[0],-bb[1],-bb[2]))
    t=mesh(p); t.export(n+".stl")
    print(n, "su gecirmez:",t.is_watertight, "parca:",len(m.decompose()), "boyut:",t.extents.round(1))
print("cakisma mm3:", round((body^lid).volume(),2))
print("ESP kart-govde cakisma:", round((body^box(x0,ya,D-6.6,x1,yb,D-5)).volume(),2))

# onizleme
def render(ax,parts,az,el,title):
    S=1100; img=np.ones((S,S,3)); zb=np.full((S,S),np.inf)
    a,e=np.radians(az),np.radians(el)
    Ry=np.array([[np.cos(a),0,np.sin(a)],[0,1,0],[-np.sin(a),0,np.cos(a)]])
    Rx=np.array([[1,0,0],[0,np.cos(e),-np.sin(e)],[0,np.sin(e),np.cos(e)]])
    Rm=Rx@Ry
    ctr=np.array([W/2,H/2,D/2])
    for m,col in parts:
        t=mesh(m); V=(t.vertices-ctr)@Rm.T
        # izleyici -z yonunde: ekranda saga = -x
        P=np.c_[S/2-V[:,0]*6.2, S/2-V[:,1]*6.2, V[:,2]]
        N=t.face_normals@Rm.T
        L=np.array([0.35,0.55,-0.75]); L/=np.linalg.norm(L)
        for f,n in zip(t.faces,N):
            p=P[f]; mn=np.floor(p[:,:2].min(0)).astype(int).clip(0,S-1); mx=np.ceil(p[:,:2].max(0)).astype(int).clip(0,S-1)
            (ax0,ay0,az0),(bx,by,bz),(cx,cy,cz)=p
            den=(by-cy)*(ax0-cx)+(cx-bx)*(ay0-cy)
            if abs(den)<1e-9: continue
            X,Y=np.meshgrid(np.arange(mn[0],mx[0]+1),np.arange(mn[1],mx[1]+1))
            u=((by-cy)*(X-cx)+(cx-bx)*(Y-cy))/den; v=((cy-ay0)*(X-cx)+(ax0-cx)*(Y-cy))/den; w=1-u-v
            z=u*az0+v*bz+w*cz
            ok=(u>=-1e-6)&(v>=-1e-6)&(w>=-1e-6)&(z<zb[Y,X])
            zb[Y[ok],X[ok]]=z[ok]
            img[Y[ok],X[ok]]=np.array(col)*(0.35+0.65*abs(n@L))
    ax.imshow(img,interpolation="antialiased"); ax.set_title(title,fontsize=14); ax.axis("off")
screen=box(SX-WIN[0]/2,wy-WIN[1]/2,T,SX+WIN[0]/2,wy+WIN[1]/2,T+0.5)
sensor=box(DX-7.55,SY-10,0.2,DX+7.55,SY+10,7)
for y in range(int(SY)-7,int(SY)+9,3): sensor-=box(DX-5,y,-1,DX+5,y+1.4,2)
fig,axs=plt.subplots(3,1,figsize=(7,15),dpi=130)
white=(.88,.89,.92)
parts=[(body,white),(screen,(.08,.12,.2)),(sensor,(.97,.97,1)),(lid,white)]
for ax,(az,el,t) in zip(axs,[(25,18,"Ön ve USB tarafı"),(-30,22,"Ön ve diğer yan"),(180-25,20,"Arka")]):
    render(ax,parts,az,el,t)
plt.tight_layout(); plt.savefig("150x85_onizleme.png")
ic=lambda w,h,d:(w-4)*(h-4)*(d-2)
print("ic olcu:",W-4,H-4,D-2,"oran:",round(ic(W,H,D)/ic(90,48,42),2))
