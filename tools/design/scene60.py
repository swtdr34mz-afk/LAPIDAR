"""A drive-in at dusk: the flank of a big car with its tail fin and two rocket lamps, a steel guitar in ivory leaning on it, a milkshake on the chrome, the titles of a jukebox, and below cherry leather, tucked and rolled, with the knobs.
   python3 scene.py OUT.exr PERCENT SAMPLES WHAT [x y w h]   places in panel points (1500 x 960)
   WHAT: full (as it looks in use), base (no knobs, no bar of steel, nothing chosen), lit (all keys and titles alight), t1 t2 (the switches the other ways), bar, knob0..2 (alone, clear around them; knobs: every place of the turn, OUT_00.exr ...)"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from mathutils import Vector
from scipy.interpolate import splprep,splev
from PIL import Image,ImageDraw,ImageFont
OUT,pct,spp,WHAT=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]; FULL=WHAT=='full'; LIT=WHAT=='lit'; fine=pct>70; rnd=random.Random(5); HERE=os.path.dirname(os.path.abspath(__file__)); FT=HERE+'/fonts/'
_U=U
def U(px,py,z=0.): return (*_U(px,py,z),z)
NEON=(1.,.085,.20); NEONH=(1.,.42,.50); CREAM=(.86,.76,.54)
WZ,EZ=-.62,.10      # the counter; the front with the knobs
lin=lambda h:tuple((lambda c:c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4)(int(h[i:i+2],16)/255) for i in(0,2,4))
font=lambda n,s:ImageFont.truetype(FT+n+'.ttf',max(4,int(round(s))))
def words(w,h,k,items,fn='Josefin-Bold'):      # white on black, w x h points, k pixels a point; items: x y text size spacing [font] [anchor l m r]
    im=Image.new('L',(int(w*k),int(h*k)),0); d=ImageDraw.Draw(im)
    for it in items:
        x,y,t,sz,sp=it[:5]; f=font(it[5] if len(it)>5 else fn,sz*k); L=[d.textlength(c,font=f)+sp*k for c in t]; tot=sum(L)-sp*k; an=it[6] if len(it)>6 else 'm'; cx=x*k-(tot/2 if an=='m' else tot if an=='r' else 0)
        for c,l in zip(t,L): d.text((cx,y*k),c,font=f,fill=255,anchor='ls'); cx+=l
    return np.asarray(im,'f4')/255
def sheetpx(x0,y0,x1,y1,z,m,nx=24,ny=6,name='sheet'):      # lies on the panel exactly over these points
    xs,ys=np.linspace(x0,x1,nx),np.linspace(y1,y0,ny); V=np.array([[(*U(x,y,z)[:2],z) for x in xs] for y in ys]); return grid(V,m,name,cu=np.repeat(((xs-x0)/(x1-x0))[None],ny,0),cv=np.repeat(((y1-ys)/(y1-y0))[:,None],nx,1))
def spl(P,n=200,closed=False): P=np.array(P,float); P=np.vstack([P,P[:1]]) if closed else P; t,_=splprep(P.T,s=0,per=closed,k=min(3,len(P)-1)); return np.array(splev(np.linspace(0,1,n,endpoint=not closed),t)).T
def tube(P,r,m,name='tube',closed=False,n=14,par=None,cap=False,**at):
    P=np.asarray(P,'f8'); D=(np.roll(P,-1,0)-np.roll(P,1,0)) if closed else np.gradient(P,axis=0); D/=np.linalg.norm(D,axis=1)[:,None]+1e-9; N=np.zeros_like(P); v=np.array([.01,.02,1.])
    for i in range(len(P)): v=v-D[i]*v.dot(D[i]); v/=np.linalg.norm(v)+1e-9; N[i]=v
    B=np.cross(D,N); a=np.linspace(0,2*pi,n,endpoint=False); r=np.broadcast_to(np.asarray(r,'f8'),len(P)).copy()
    if cap: r[0]=r[-1]=.001
    V=P[:,None]+r[:,None,None]*(N[:,None]*np.cos(a)[None,:,None]+B[:,None]*np.sin(a)[None,:,None]); l=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))])
    if closed: V=np.concatenate([V,V[:1]]); l=np.append(l,l[-1]+np.linalg.norm(P[0]-P[-1]))
    return grid(V,m,name,True,par=par,gx=np.repeat(l[:,None],n,1),gy=np.repeat(a[None],len(l),0),**at)
def turn(prof,m,x=0,y=0,z=0,n=64,par=None,rot=(0,0,0),flute=None,name='turned',sharp=35): return link(lathe([(max(a,.0004),b) for a,b in prof],m.m if isinstance(m,M) else m,n,None,sharp,flute),name,None,(x,y,z),rot,par=par)
def bar(x,y,z,w,d,h,m,bev=.01,rot=(0,0,0),par=None): return box(x,y,z,w,d,h,m.m if isinstance(m,M) else m,bev,rot,par)
def cap(x,y,z,r,m,rot=0.,dome=.02,n=40):      # a round face that carries a picture
    q=np.linspace(0,1,8); t=np.linspace(0,2*pi,n,endpoint=False); X=r*q[:,None]*np.cos(t)[None]; Y=r*q[:,None]*np.sin(t)[None]; V=np.stack([X,Y,np.repeat((dome*(1-q**2))[:,None],n,1)],-1)[::-1]; o=grid(V,m,'cap',True,cu=((X/r+1)/2)[::-1],cv=((Y/r+1)/2)[::-1]); o.location=(x,y,z); o.rotation_euler=(0,0,rot); return o
# ================================================================ metals and the rest
def metal(name,base,dark,ro,worn=.5,scr=.06,sc=3.,pits=0.):
    m=M(name); n=m.noise(sc,det=9,ro=.70); w=m.rng(n,.42,.72,0,worn); a=m.noise(34,(1,7,1),det=5,ro=.7); b=m.noise(26,(8,1,1),det=5,ro=.7); h=m.op('ADD',a,b); nr=m.bump(h,scr,.003)
    if pits: nr=m.bump(m.noise(58,det=4,ro=.7),pits,.010,nr)
    c=m.mix(w,base,dark); c=m.mix(m.rng(m.noise(sc*4.5,det=7,ro=.72),.61,.78,0,.5),c,tuple(v*.28 for v in dark)); m.set(Base_Color=c,Metallic=1.,Roughness=m.op('ADD',m.rng(m.noise(sc*2,det=8,ro=.68),.3,.72,*ro),m.op('MULTIPLY',w,.16)),Normal=nr); return m
CHROME=metal('chrome',(.62,.63,.645),(.40,.39,.37),(.04,.16),.35,.05); CHROMEW=metal('chromeworn',(.58,.58,.58),(.34,.32,.29),(.07,.22),.5,.07); NICKEL=metal('nickel',(.66,.62,.55),(.36,.31,.24),(.13,.30),.6,.06); STEEL=metal('steelbar',(.70,.70,.70),(.50,.49,.47),(.03,.11),.25,.045,2.2); BRASS=metal('brass',(.62,.42,.17),(.24,.15,.06),(.16,.34),.6,.05)
BRIGHT=metal('bright',(.86,.865,.87),(.70,.69,.68),(.10,.20),.15,.02); CAST=metal('cast',(.56,.55,.525),(.27,.255,.23),(.20,.40),.75,.10,1.5,.22)      # sand-cast aluminium, ninety years old
BLK=M('black'); BLK.set(Base_Color=(.0045,.0045,.0050),Roughness=.4); VOID=M('void'); VOID.set(Base_Color=(.0012,.0012,.0013),Roughness=.8)
BONE=M('bone'); BONE.set(Base_Color=BONE.mix(BONE.rng(BONE.noise(3,det=7),.35,.7),(.62,.53,.36),(.42,.32,.18)),Roughness=.32,Coat_Weight=.3)
def bakelite(name,k,a=(.050,.0105,.0060),b=(.0105,.0035,.0028)):      # oxblood, marbled
    m=M(name); g=m.n('TexCoord').outputs['Object']; mv=m.n('VectorMath',operation='ADD'); mv.inputs[1].default_value=(k*7.1,k*3.3,k); m.L(g,mv.inputs[0]); v=mv.outputs[0]; n=m.noise(2.4,(1,1.7,1),det=8,ro=.62,dist=1.6,vec=v); m.set(Base_Color=m.mix(m.rng(n,.36,.66),a,b),Roughness=m.rng(m.noise(5,det=7,vec=v),.3,.7,.12,.32),Coat_Weight=.5,Coat_Roughness=.07,Normal=m.bump(m.noise(48,(1,6,1),det=4,vec=v),.05,.003)); return m
def lit(name,k=9.,c=NEON): m=M(name); m.set(Base_Color=(.02,.10,.10),Roughness=.1,Emission_Color=c,Emission_Strength=k); return m
def screw(x,y,z,r,m=None):
    a=np.linspace(.12,1.42,8); turn([(r,0),(r,.12*r)]+[(r*math.cos(q)**.8,.12*r+.38*r*math.sin(q)) for q in a],m or CHROMEW,x,y,z,32); bar(x,y,z+.50*r,r*1.7,r*.24,r*.12,VOID,0,(0,0,rnd.uniform(0,3)))
# ================================================================ dusk behind the car
TEAL=(.0040,.115,.125)
def sky():
    k=1.; w,h=int(1700*k),int(780*k); y,x=np.mgrid[0:h,0:w].astype('f4'); X=x/k-100; Y=y/k-120; t=np.clip((Y+60)/240,0,1); t=np.where(Y>190,1+np.clip((Y-190)/120,0,1),t); c=Q.ramp(t,[(0,(.020,.016,.060)),(.35,(.075,.028,.110)),(.62,(.30,.070,.130)),(.85,(.80,.23,.15)),(1,(1.,.45,.20)),(1.35,(.22,.050,.055)),(2,(.020,.010,.014))]); r=np.random.default_rng(12)
    pal=np.zeros((h,w),'f4')      # palms far away
    for px,py,L,le in ((560,-34,48,.06),(1120,-52,62,-.05),(1215,-10,40,.08),(820,4,34,-.06)):
        P=[(px+le*u*200,py+u*230) for u in np.linspace(0,1,20)]; cv2.polylines(pal,[np.array([[int((a+100)*k*16),int((b+120)*k*16)] for a,b in P])],False,1.,int(4*k),cv2.LINE_AA,4)
        for a in (3.05,2.6,2.1,1.5,.95,.5,.05,3.5,-.35):
            q=np.array([(px+L*math.cos(a)*u,py-L*math.sin(a)*u+L*.75*u*u) for u in np.linspace(0,1,24)])
            for i in range(2,24): ln=L*.34*math.sin(pi*min(1,i/24*.9+.1)); d=q[i]-q[i-1]; cv2.line(pal,(int((q[i][0]+100)*k*16),int((q[i][1]+120)*k*16)),(int((q[i][0]+d[0]*1.4+100)*k*16),int((q[i][1]+ln+120)*k*16)),1.,max(1,int(2*k)),cv2.LINE_AA,4)
    c=Q.lerp(c,(.010,.006,.020),np.clip(cv2.GaussianBlur(pal,(0,0),2.2*k),0,1)*.93)
    for i in range(46):      # lights out of focus
        px=r.uniform(-60,1560); py=r.uniform(20,150) if i<34 else r.uniform(-30,60); R=r.uniform(7,20); col=[(1.,.16,.30),(1.,.55,.20),(.10,.85,.80),(1.,.80,.50)][r.integers(0,4)]; d=np.hypot(X-px,Y-py); m=np.clip((R-d)/2.2,0,1)*(.72+.28*np.clip(d/R,0,1)**3); c+=(m*r.uniform(.10,.46))[...,None]*np.array(col,'f4')
    m=M('sky'); col,_=m.picture(np.clip(c,0,1),True); m.set(Base_Color=(0,0,0),Roughness=1.,Specular_IOR_Level=0.,Emission_Color=col,Emission_Strength=.62); sheetpx(-100,-120,1600,660,-3.2,m,4,4,'sky').visible_shadow=False
sky()
# ================================================================ the flank: a sheet of steel under many coats of lacquer, its crest the fin
cx_=np.array([-60,20,40,54,130,280,520,860,1270,1600.]); cy_=np.array([64,58,12,5,24,58,88,108,122,130.])      # the crest
from scipy.interpolate import PchipInterpolator as PCH
crest=PCH(cx_[2:],cy_[2:])
def flank():
    xs=np.concatenate([np.linspace(36,400,300),np.linspace(402,1560,360)]); us=np.concatenate([np.linspace(0,1,46)**1.6*60,np.linspace(62,600,150)]); X=np.repeat(xs[None],len(us),0); C=crest(xs)[None]; Y=C+us[:,None]; d=us[:,None]
    z=.34*np.sqrt(np.clip(1-(1-np.clip(d/34,0,1))**2,0,1))-.34; t=np.clip((X-60)/1200,0,1); ax=137+.060*(X-120); z=z+.02*0-.30*np.exp(-((Y-ax)/(34-10*t))**2)*np.clip(1.15-t*1.1,0,1)*np.clip(d/20,0,1); z+=.10*np.exp(-((Y-(ax+62+20*t))/30)**2)*(1-.4*t); re=np.clip((X-36)/26,0,1); z-=.5*(1-np.sqrt(np.clip(1-(1-re)**2,0,1))); z-=.00000085*(Y-240)**2*2
    V=np.zeros((*X.shape,3)); zz=WZ+z
    for i in range(X.shape[0]):
        for j in range(X.shape[1]): p=U(X[i,j],Y[i,j],zz[i,j]); V[i,j]=p
    m=M('lacquer'); fl=m.cells(420,'F1'); g=m.n('TexCoord').outputs['Object']; vo=m.n('TexVoronoi'); vo.inputs['Scale'].default_value=260; m.L(g,vo.inputs['Vector']); sp=m.n('SeparateColor'); m.L(vo.outputs['Color'],sp.inputs[0]); spark=m.rng(sp.outputs[0],.86,1.,0,1); lw=m.n('LayerWeight'); lw.inputs[0].default_value=.35; base=m.mix(m.rng(lw.outputs['Facing'],0,.8),(.0055,.165,.175),(.0020,.040,.052)); base=m.mix(m.op('MULTIPLY',spark,.45),base,(.10,.48,.48)); dust=m.rng(m.noise(1.3,det=8,ro=.7),.50,.80,0,.10); base=m.mix(dust,base,(.16,.15,.13)); m.set(Base_Color=base,Metallic=.72,Roughness=.36,Coat_Weight=1.,Coat_Roughness=m.op('ADD',m.rng(m.noise(.9,det=6),.3,.7,.02,.07),dust),Coat_IOR=1.55); m.L(m.bump(m.noise(26,det=2),.012,.01),m.b.inputs['Coat Normal']); grid(V[::-1],m,'flank')
    x=np.linspace(44,1580,260); tube(np.array([(*U(a,b+1.5,WZ-.17)[:2],WZ-.17) for a,b in zip(x,crest(x))]),.050,CHROME,'crest',n=18); e=np.array([(42,18),(37,34),(35,60),(34,100),(33,300),(33,580)],float); q=spl(e,60); tube(np.array([(*U(a,b,WZ-.30)[:2],WZ-.30) for a,b in q]),.045,CHROME,'edge',n=16)
flank()
LENS=M('lens'); fz=LENS.n('LayerWeight'); LENS.set(Base_Color=(.42,.006,.014),Roughness=.07,Coat_Weight=1.,Coat_Roughness=.02,Emission_Color=LENS.mix(LENS.rng(fz.outputs['Facing'],0,.45),(1.,.10,.14),(.80,.006,.030)),Emission_Strength=LENS.rng(fz.outputs['Facing'],0,.7,1.15,.28))
def rocket(px,py,R,L):      # lies on its side and points to the left: a chrome pod, a ring, a cone of glass
    p=U(px,py,WZ+.22); f=lambda u,h:0.; rot=(0,-pi/2,0)
    turn([(.02,-L*1.55),(R*.30,-L*1.35),(R*.62,-L*1.0),(R*.88,-L*.5),(R*1.0,-L*.12),(R*1.0,0),(R*1.10,.02),(R*1.16,.055),(R*1.16,.10),(R*1.08,.135),(R*.98,.14),(R*.95,.10)],CHROME,p[0],p[1],WZ+.22,72,None,rot,None,'pod',40)
    t=np.linspace(0,1,16); turn([(R*.94*(1-a**2.0)**.72 if a<1 else .001,.10+L*.92*a) for a in t],LENS,p[0],p[1],WZ+.22,48,None,rot,(lambda u,h:.010*(.5+.5*math.cos(2*pi*u*16))),'lens',50)
    turn([(R*.10,.10+L*.86),(R*.13,.10+L*.90),(R*.10,.10+L*.97),(.01,.10+L*.99)],CHROME,p[0],p[1],WZ+.22,30,None,rot)
rocket(122,104,.29,.98); rocket(122,170,.29,.98)
def emblem():      # the name in chrome script, as it sat on every flank
    from skimage import measure
    k=6 if fine else 4; f=font('Yellowtail',158*k); im=Image.new('L',(760*k,300*k),0); d=ImageDraw.Draw(im); d.text((380*k,150*k),'Lapidar',font=f,fill=255,anchor='mm'); yy_=172
    a=np.asarray(im,'f4')/255; x=np.where(a.max(0)>.5)[0]; y=np.where(a.max(1)>.5)[0]; q=np.array([(x[0]-26*k,(y[-1]-6*k)),(x[0]+180*k,y[-1]+8*k),(x[-1]-70*k,y[-1]+2*k),(x[-1]+20*k,y[-1]-12*k)],float); q=spl(q,80); b=np.asarray(im).copy(); a=cv2.GaussianBlur(b.astype('f4')/255,(0,0),.7*k); cs=[c for c in measure.find_contours(a,.5) if len(c)>30]; O=[]; W=a.shape[1]; H=a.shape[0]; mid=((x[0]+x[-1])/2,(y[0]+y[-1])/2)
    for c in cs: c=measure.approximate_polygon(c,.22*k)[:-1]; P=np.stack([(c[:,1]-mid[0])/k/100,-(c[:,0]-mid[1])/k/100],1); O.append(P)
    o=flat(O,.15,.045,BRIGHT,'emblem',seg=6); p=U(880,186,WZ+.13); o.location=(p[0],p[1],WZ+.135); o.rotation_euler=(0,0,math.radians(3.2))
emblem()
# ================================================================ the guitar
GA=math.radians(-1.15); GC=(228.,342.)
def G(px,py,z=0.): x,y=px-GC[0],py-GC[1]; return U(GC[0]+x*math.cos(GA)-y*math.sin(GA),GC[1]+x*math.sin(GA)+y*math.cos(GA),z)
XB,LS=121.,1120.; fret=lambda n:XB+LS*2**(-n/12)
IV=M('ivory'); IV.set(Base_Color=IV.mix(IV.rng(IV.noise(1.4,det=7,ro=.65),.32,.75),(.70,.585,.40),(.60,.46,.275)),Roughness=.30,Coat_Weight=1.,Coat_Roughness=.05); IV.L(IV.bump(IV.noise(14,det=2),.015,.01),IV.b.inputs['Coat Normal'])
CHER=M('cherry'); CHER.set(Base_Color=CHER.mix(CHER.rng(CHER.noise(2.2,det=6),.35,.7),(.23,.0055,.014),(.12,.0025,.008)),Roughness=.25,Coat_Weight=1.,Coat_Roughness=.05)
gp=lambda P:np.array([G(a,b,0)[:2] for a,b in P])
def ccw(q): return q if np.sum(q[:,0]*np.roll(q[:,1],-1)-np.roll(q[:,0],-1)*q[:,1])>0 else q[::-1]
OUTL=spl([(40,300),(30,342),(38,400),(26,470),(52,532),(130,552),(215,540),(290,546),(372,530),(420,470),(446,412),(449,342),(446,276),(416,250),(340,262),(250,242),(150,238),(74,250)],260,True)
o=flat([ccw(gp(OUTL))],.52,.10,IV,'body',seg=8); o.location=(0,0,-.29)
q=gp(OUTL); tube(np.column_stack([q,np.full(len(q),-.22)]),.030,CHROME,'binding',True,14)
GRD=spl([(60,424),(150,418),(300,418),(404,424),(398,462),(352,516),(286,530),(212,522),(134,532),(66,512),(48,466)],200,True); o=flat([ccw(gp(GRD))],.05,.018,CHER,'guard',seg=5); o.location=(0,0,-.010); q=gp(GRD); tube(np.column_stack([q,np.full(len(q),.004)]),.013,CHROME,'guardline',True,10)
for a,b in ((66,470),(212,512),(390,440)): p=G(a,b,0); screw(p[0],p[1],.012,.040)
def label(px,py,t,sz=15.5):
    k=6 if fine else 3; w,h=len(t)*13+16,22; ink=words(w,h,k,[(w/2,16.4,t,sz,1.8)]); m=M('label'+t); c=Q.lerp(np.ones((*ink.shape,3),'f4')*np.array((.185,.004,.011),'f4'),(.86,.76,.56),ink); _,q=m.picture(np.repeat(ink[...,None],3,-1)); m.set(Base_Color=(.80,.70,.50),Roughness=.3,Alpha=q[0]); xs=np.linspace(-w/2,w/2,8); V=np.array([[(*G(px+x,py+y,.018)[:2],.018) for x in xs] for y in (h/2,-h/2)]); grid(V,m,'label',cu=np.repeat(((xs+w/2)/w)[None],2,0),cv=np.array([[0.]*8,[1.]*8]))
label(163,438,'TONE'); label(305,438,'VOLUME')
def half(px): return 62-(px-446)*.0072      # half the width of the neck
def neck():
    zf=.045; xs=np.linspace(380,1262,90); P=[]; prof=[(-1.0,-.52),(-1.0,-.05),(-.985,-.005),(-.955,.012),(-.93,.014)]      # the cast rails
    for sg in (-1,1): V=np.array([[(*G(x,GC[1]+sg*half(x)*abs(u)*1.0,0)[:2],z) for x in xs] for u,z in prof]); grid(V if sg<0 else V[::-1],CHROME,'rail')
    k=2.4 if fine else 1.2; x0,x1=432,1262; w,h=int((x1-x0)*k),int(116*k); X,F=np.meshgrid(np.linspace(x0,x1,w,dtype='f4'),np.linspace(-1,1,h,dtype='f4')); f=lambda a,b,s,o=4,r=.55:Q.field((h,w),a*k,b*k,500+s,o,r)
    wear=np.zeros((h,w),'f4')      # black paint, gone where the bar has slid for ninety years
    for j in range(6): wear+=np.exp(-((F-(-.76+.304*j))/.085)**2)
    d=np.full((h,w),99.,'f4')
    for n in range(0,26): d=np.minimum(d,np.abs(X-fret(n)))
    mid=.55+.45*np.exp(-((X-900)/330)**2); b=np.clip((.42*wear*mid+.62*np.exp(-d/4.5)+.34*f(70,16,1)+.20*f(9,5,2)+.30*(np.abs(F)>.93)-1.22)*2.2,0,1)*.6; sc=Q.lines((h,w),120,60*k,7,.03,1,.1); b=np.clip(b+.22*sc*(wear>.4),0,1); g=np.clip(.5+.3*f(60,20,4),0,1)
    c=Q.lerp(np.ones((h,w,3),'f4')*np.array((.0060,.0058,.0060),'f4'),(.17,.16,.15),b); c=Q.lerp(c,(.050,.040,.028),np.clip(np.exp(-np.abs(d-4.6)/1.6)*.55*g,0,1))
    dots=np.zeros((h,w),'f4'); py=F*58
    for n in (3,5,7,9,12,15,17,19,21,24):
        q=(fret(n)+fret(n-1))/2
        for o in ((0,) if n%12 else (-19,19)): dots=np.maximum(dots,np.clip((9.5 if n<20 else 7.)-(np.abs(X-q)*1.25+np.abs(py-o)),0,1))
    dots*=np.clip(1.25-1.1*b*(f(8,8,9)>-.2),0,1); pl_=np.clip(.5+.5*f(7,5,11,2),0,1); c=c*(1-dots[...,None])+Q.lerp(np.ones((h,w,3),'f4')*np.array((.80,.70,.52),'f4'),(.88,.80,.64),pl_)*dots[...,None]; mt=.35*b*(1-dots)
    m=M('fretboard'); col,_=m.picture(c,True); _,q=m.picture(np.stack([mt,g,np.clip(1-mt*.7+dots*.3,0,1)*.8],-1)); m.set(Base_Color=col,Metallic=q[0],Roughness=m.op('ADD',m.rng(q[1],0,1,.20,.42),0.),Normal=m.bump(q[2],.30,.012),Specular_IOR_Level=.4,Coat_Weight=.8,Coat_Roughness=.10)
    xs=np.linspace(x0,x1,100); us=np.linspace(-.945,.945,9)[::-1]; V=np.array([[(*G(x,GC[1]+u*half(x),zf)[:2],zf) for x in xs] for u in us]); grid(V,m,'fretboard',cu=np.repeat(((xs-x0)/(x1-x0))[None],9,0),cv=np.repeat((.5-us/2)[:,None],100,1))
    a=[G(432,GC[1]+s_*60*.945,0) for s_ in (-1,1)]; grid(np.array([[(p[0],p[1],-.1) for p in a[::-1]],[(p[0],p[1],zf) for p in a[::-1]]]),CHROME,'end')
    for n in range(0,25):
        x=fret(n); a,b_=G(x,GC[1]-half(x)*.95,zf),G(x,GC[1]+half(x)*.95,zf); y=np.linspace(0,1,14); P=np.outer(1-y,a)+np.outer(y,b_); P[:,2]=zf+.012; tube(P,.024,NICKEL if n else BONE,'fret',n=10)
neck()
# ---- the bridge: a cast block, a bar of steel, six ball ends
SY=[-46+18.4*k for k in range(6)]
def block(px0,py0,px1,py1,z0,z1,m,bev=.03,r=.05,name='block'):
    a,b=G(px0,py0,z1),G(px1,py1,z1); w,h=b[0]-a[0],a[1]-b[1]; o=flat([rrect(-w/2,-h/2,w/2,h/2,r)],z1-z0,bev,m,name,seg=5); o.location=((a[0]+b[0])/2,(a[1]+b[1])/2,(z0+z1)/2); o.rotation_euler=(0,0,-GA); return o
block(62,GC[1]-66,142,GC[1]+66,-.06,.13,NICKEL,.035,.10); block(74,GC[1]-60,98,GC[1]+60,.12,.20,NICKEL,.03,.03)
a,b=G(XB,GC[1]-58,.2),G(XB,GC[1]+58,.2); y=np.linspace(0,1,20); P=np.outer(1-y,a)+np.outer(y,b); P[:,2]=.215; tube(P,.062,STEEL,'saddle',n=24,cap=True)
for sg in (-1,1): p=G(131,GC[1]+sg*51,.13); screw(p[0],p[1],.13,.055)
ZS=.300
STR=M('string'); STR.set(Base_Color=(.62,.61,.59),Metallic=1.,Roughness=.18)
def winding(name,pitch):
    m=M(name); w=m.op('SINE',m.op('ADD',m.op('MULTIPLY',m.at('gx'),2*pi/pitch),m.at('gy'))); m.set(Base_Color=m.mix(m.rng(w,-1.,-.1),(.14,.13,.115),m.mix(m.rng(m.noise(5,det=6),.45,.75,0,.7),(.60,.57,.51),(.30,.26,.21))),Metallic=1.,Roughness=.24,Normal=m.bump(w,.9,.012)); return m
WD=winding('wound',.030); rs=(.0270,.0230,.0190,.0150,.0125,.0105)
for k in range(6):
    y0=GC[1]+SY[k]; y1=GC[1]+SY[k]*.93; P=[G(84,y0,.225),G(98,y0,.25),G(112,y0,.285)]; Z=[.225,.25,.283]; xs=np.concatenate([np.linspace(121,440,40),np.linspace(450,1300,110)]); L_=[(*G(x,y0+(y1-y0)*(x-121)/1454,ZS)[:2],ZS+rs[k]) for x in xs]; W3=np.array([(p[0],p[1],z+rs[k]) for p,z in zip(P,Z)]+L_); tube(W3,rs[k],WD if k<4 else STR,'string',n=12); p=G(83,y0,.21); turn([(.030,-.035),(.045,-.02),(.050,0),(.045,.02),(.030,.035)],BRASS,p[0],p[1],.222,20,None,(0,pi/2,0))
o=flat([ccw(gp(spl([(1238,278),(1262,268),(1330,262),(1400,274),(1412,336),(1398,398),(1330,410),(1262,404),(1238,396)],120,True)))],.30,.06,IV,'head',seg=6); o.location=(0,0,-.17)
for i in range(3):
    for sg in (-1,1): p=G(1306+i*34,GC[1]+sg*36,0); turn([(.085,0),(.085,.05),(.05,.07),(.045,.16),(.062,.18),(.06,.22),(.002,.23)],CHROME,p[0],p[1],-.02,32)
COVER='chrome cover'
def hood(px0,px1):      # the pickup sits in a chrome housing the strings run through, ribbed like a grille
    t=np.linspace(-1,1,90); yy=np.sign(t)*np.abs(t)**.85*84; hh=.02+.56*(1-np.abs(t)**7.)**.5; us=np.linspace(0,1,120); edge=np.minimum(us,1-us); dz=-.13*np.exp(-edge/.018)-.020*(.5+.5*np.cos(2*pi*us*9))**3*(edge>.05); w0=.10
    V=np.array([[(*G(px0+(px1-px0)*(.5+(u-.5)*(1-w0*max(0,h)/.58)),GC[1]+y,0)[:2],max(-.05,h+d)) for y,h in zip(yy,hh)] for u,d in zip(us,dz)]); grid(V[:,::-1],CHROME,'hood')
hood(258,412)
# ---- two knobs, their names stamped into the metal below
def gknob(x,y,z,R_,m,flutes=30,hh=.34):
    f=lambda u,h:(.050*R_*(.5+.5*math.cos(2*pi*u*flutes))**.7 if .10<h/hh<.86 else 0); pr=[(R_*1.12,0),(R_*1.13,.02),(R_*1.08,.045),(R_,.05),(R_*.98,.3*hh),(R_*.95,.6*hh),(R_*.92,.84*hh),(R_*.86,.95*hh),(R_*.74,hh),(R_*.70,.985*hh),(.01,.97*hh)]; k=[]
    [k.extend([(a[0]+(b[0]-a[0])*t/4,a[1]+(b[1]-a[1])*t/4) for t in range(4)]) for a,b in zip(pr,pr[1:])]; k.append(pr[-1]); return turn(k,m,x,y,z,flutes*8,None,(0,0,rnd.uniform(0,3)),f,'knob',30)
GK=((305,481,'VOLUME',38),(163,484,'TONE',-52))
for i,(x,y_,t,a) in enumerate(GK):
    p=G(x,y_,.0); turn([(.305,-.06),(.305,-.035),(.295,-.022),(.25,-.020)],NICKEL,p[0],p[1],0,64); gknob(p[0],p[1],-.02,.235,bakelite('gk%d'%i,i+30,(.66,.55,.37),(.54,.42,.26))); k=6 if fine else 3; z=np.zeros((60*k,60*k),'f4'); yy,xx=np.mgrid[0:60*k,0:60*k].astype('f4')/k-30; z=np.clip((1.2-np.abs(np.hypot(xx,yy)-21))*1.,0,1)*.8; m=M('gcap%d'%i); _,q=m.picture(np.repeat(z[...,None],3,-1)); m.set(Base_Color=m.mix(q[0],(.12,.10,.08),(.62,.62,.62)),Metallic=m.rng(q[0],0,1,1,1),Roughness=.28,Normal=m.bump(m.noise(30,(1,7,1),det=4),.05,.003)); cap(p[0],p[1],.298,.165,m,-GA)
    an=math.radians(a); d=np.array((math.sin(an),math.cos(an))); (bar(p[0]+d[0]*.215,p[1]+d[1]*.215,.30,.018,.085,.02,CHER,.004,(0,0,-an)) if FULL else None)
# ---- the bar of steel, where the note is
BF=7; bx=fret(BF)
p=G(bx,GC[1]-8,ZS+.24); RB=.235; pr=[(.004,-.86),(.09,-.855),(.17,-.83),(.215,-.785),(RB,-.72),(RB,.72)]+[(RB*math.cos(a),.72+RB*.95*math.sin(a)) for a in np.linspace(.15,1.50,9)]
turn(pr,STEEL,p[0],p[1],ZS+.045+RB,96,None,(-pi/2,0,-GA),name='bar',sharp=50)
turn([(.12,0),(.105,-.02),(.03,-.022)],STEEL,p[0],p[1]-.86,ZS+.045+RB,40,None,(pi/2,0,-GA),name='barend')
# ================================================================ the jukebox: titles and keys
CARDS=[('SUNDAY DRIVE','easy hula'),('SLOW LANE','doo wop'),('BOARDWALK','bossa nova'),('LAST WALTZ','waltz'),('POOLSIDE','cha cha'),('TWO STRAWS','ballad')]; ON=5; JX0,JW,JY=467.,134.,(416,492); KYJ=(504,546); JZ=WZ+.30
def jukebox():
    x0,x1=460,1278; a,b=U(x0,406,JZ),U(x1,555,JZ); w,h=b[0]-a[0],a[1]-b[1]; c=((a[0]+b[0])/2,(a[1]+b[1])/2)
    o=flat([rrect(-w/2,-h/2,w/2,h/2,.20)],.30,.05,CHER,'jukebox',seg=6); o.location=(*c,JZ-.15); o=flat([rrect(-w/2-.02,-h/2-.02,w/2+.02,h/2+.02,.22),rrect(-w/2+.055,-h/2+.055,w/2-.055,h/2-.055,.15)[::-1]],.14,.045,CHROME,'jrim',seg=6); o.location=(*c,JZ-.03)
    for i,(t,sub) in enumerate(CARDS):
        u=JX0+i*JW; W,H=JW-10,JY[1]-JY[0]; k=5 if fine else 2.5; ink=words(W,H,k,[(W/2,31,t,15.0 if len(t)<11 else 12.7,.0,'Josefin-Bold'),(W/2,63,sub,14.4,.1,'Elite')]); fr=np.zeros_like(ink); hh,ww=ink.shape; yy,xx=np.mgrid[0:hh,0:ww].astype('f4')/k; e=np.minimum(np.minimum(xx,W-xx),np.minimum(yy,H-yy)); fr=((e>3.2)&(e<5.4)).astype('f4'); mid=(np.abs(yy-40)<4.2)&(e>5.4); tri=np.where((xx-W/2)*np.sign(W/2-xx)>-200,1,0); arrow=mid&(np.abs(xx-W/2)>0); fr=np.maximum(fr,(np.abs(yy-40)<1.1)&(e>5.4)&(np.abs(np.abs(xx-W/2)-W/4+3)<W/4-13)); fr=np.maximum(fr,(np.abs(yy-40)+np.abs(xx-W/2)<4.6)).astype('f4')
        f=lambda p_,s_:Q.field((hh,ww),p_*k,p_*k,700+i*9+s_,4); pap=np.array((.70,.60,.42),'f4')*(1+.10*f(60,1)+.05*f(5,2))[...,None]; pap=Q.lerp(pap,(.20,.105,.040),np.clip((f(34,3)-1.1)*.4+.25*np.exp(-e/4),0,.5)); cc=Q.lerp(pap,(.42,.012,.022),cv2.GaussianBlur(fr,(0,0),.25*k)*(.72+.2*f(6,4))); cc=Q.lerp(cc,(.012,.008,.007),np.clip(cv2.GaussianBlur(ink,(0,0),.28*k)*1.75,0,1)*np.clip(.97+.10*f(4,5),0,1))
        m=M('card%d'%i); col,_=m.picture(cc,True); m.set(Base_Color=col,Roughness=.62,Emission_Color=col,Emission_Strength=(.62 if (i==ON if FULL else LIT) else .10),Coat_Weight=.9,Coat_Roughness=.05); dy=rnd.uniform(-.8,.8); sheetpx(u+5,JY[0]+dy,u+5+W,JY[1]+dy,JZ+.012,m,8,4,'card')
        for q in (0,1): pt=[U(u+5+(W+2)*(-0.0 if q==0 else 1),y_,JZ+.03) for y_ in (JY[0]-1,JY[1]+1)]; P=np.array([(pt[0][0]+(pt[1][0]-pt[0][0])*s_,pt[0][1]+(pt[1][1]-pt[0][1])*s_,JZ+.022) for s_ in np.linspace(0,1,12)]); tube(P,.022,CHROMEW,'cardrim',n=12)
        for y_ in (JY[0]-1,JY[1]+1): A,B_=U(u+4,y_,JZ+.03),U(u+7+W,y_,JZ+.03); P=np.array([(A[0]+(B_[0]-A[0])*s_,A[1],JZ+.022) for s_ in np.linspace(0,1,20)]); tube(P,.022,CHROMEW,'cardrim',n=12)
    names=['1','2','3','4','5','6']; KW=JW
    for i in range(6): key(JX0+i*JW+5+(JW-10)*.5,sum(KYJ)/2,JW-44,KYJ[1]-KYJ[0]-8,names[i],(i==ON if FULL else LIT),i)
def key(px,py,w,h,t,on,i,z=None,sz=19.):
    z=JZ if z is None else z; a=U(px,py,z+.14); W,H=w/200,h/200; k=6 if fine else 3; ink=words(w,h,k,[(w/2,h/2+sz*.33,t,sz,.8)]); hh,ww=ink.shape; yy,xx=np.mgrid[0:hh,0:ww].astype('f4'); f=lambda p_,s_:Q.field((hh,ww),p_*k,p_*k,1700+i*9+s_,4); e=np.minimum(np.minimum(xx,ww-xx),np.minimum(yy,hh-yy))/k; c=np.array((.56,.47,.30),'f4')*(1+.09*f(30,1))[...,None]; c=Q.lerp(c,(.22,.13,.055),np.clip(.42*np.exp(-e/3.5)+.18*(f(12,2)-.6),0,.8)); c=Q.lerp(c,(.018,.012,.010),ink*np.clip(.93+.2*f(5,3),0,1)); core=np.clip(e/(h*.42),0,1)
    m=M('key%s%d'%(t,i)); col,_=m.picture(c,True); _,q=m.picture(np.stack([core,ink,ink],-1)); m.set(Base_Color=(m.mix(q[1],(.40,.05,.08),(.012,.001,.002)) if on else col),Roughness=.20,Coat_Weight=.6,Coat_Roughness=.06,Subsurface_Weight=.1,Subsurface_Radius=(.05,.035,.02))
    if on: m.set(Emission_Color=NEON,Emission_Strength=m.op('MULTIPLY',m.rng(q[0],0,1,.35,1.7),m.rng(q[1],.05,.6,1.,.0)))
    o=flat([rrect(-W-.035,-H-.035,W+.035,H+.035,.09)],.02,.006,VOID,'well'); o.location=(a[0],a[1],z+.006); o=flat([rrect(-W,-H,W,H,.075)],.17,.035,m,'key',seg=6); me=o.data; co=np.zeros(len(me.vertices)*3,'f4'); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); attr(me,'cu',(co[:,0]+W)/(2*W)); attr(me,'cv',(co[:,1]+H)/(2*H)); o.location=(a[0]+rnd.uniform(-.005,.005),a[1],z+(.055 if on else .085)); o.rotation_euler=(math.radians(rnd.uniform(-.7,.7)),math.radians(rnd.uniform(-.5,.5)),math.radians(rnd.uniform(-.3,.3)))
jukebox()
# ================================================================ the front: engine-turned metal, bands of enamel, twelve knobs
PX0,PY0,PX1,PY1=22,584,1478,944; KN=12; KX=[91+119.8*i for i in range(KN)]; KY0=690.
KNOBS=[('SLIDE',.25),('GLIDE',.50),('VIBRATO',.68),('SUSTAIN',.62),('GUITAR',.44),('BASS',.48),('SWING',.66),('LOOSE',.30),('DRIVE',.10),('TREMOLO',.08),('CHAMBER',.50),('ROOM',.22)]
def front():      # leather, tucked and rolled
    P_=33.; xs=np.linspace(PX0-10,PX1+10,1500 if fine else 800); ys=np.linspace(PY1+10,PY0-10,60); u=((xs-PX0)/P_)%1; seam=np.minimum(u,1-u)*P_; h=.115*(np.sqrt(np.clip(1-(1-np.clip(seam/(P_/2),0,1))**2.6,0,1)))-.105; r_=np.random.default_rng(5); n=np.floor((xs-PX0)/P_).astype(int); dn=r_.normal(0,.008,80)[n%80]
    V=np.array([[(*U(x+0,y,EZ)[:2],EZ+a+b*math.sin(y*.013+c)) for x,a,b,c in zip(xs,h,dn,n*1.7)] for y in ys]); m=M('leather'); g=m.noise(3.0,det=8,ro=.65); cr=m.cells(46); cre=m.noise(2.6,(7,.7,1),det=7,ro=.7,dist=.8); base=m.mix(m.rng(g,.32,.72),(.150,.0050,.0105),(.078,.0022,.0060)); base=m.mix(m.rng(m.at('sm'),0,1,.85,0),base,(.012,.0008,.0014)); base=m.mix(m.rng(cre,.60,.80,0,.35),base,(.30,.055,.050)); nr=m.bump(cr,.22,.006); nr=m.bump(cre,.16,.012,nr); m.set(Base_Color=base,Roughness=m.op('ADD',m.rng(g,.3,.7,.34,.50),0.),Coat_Weight=.35,Coat_Roughness=.22,Normal=nr,Specular_IOR_Level=.45); grid(V,m,'front',sm=np.repeat(np.clip(seam/3.2,0,1)[None],len(ys),0))
    TH_=M('thread'); TH_.set(Base_Color=(.55,.42,.30),Roughness=.7)
front()
def rail(a,b,r,z,m=None): A,B=np.array(U(*a,z)),np.array(U(*b,z)); t=np.linspace(0,1,60)[:,None]; tube(A+(B-A)*t,r,m or CHROME,'pole',n=36,cap=True)
BZ=EZ+.07; rail((-14,PY0-6),(1514,PY0-6),.125,BZ); rail((-14,PY0+11),(1514,PY0+11),.030,BZ-.02); rail((-14,PY1+8),(1514,PY1+8),.115,BZ); rail((PX0-10,PY0-10),(PX0-10,PY1+20),.105,BZ-.02); rail((PX1+10,PY0-10),(PX1+10,PY1+20),.105,BZ-.02)
for px in (PX0-10,PX1+10):
    for py in (PY0-6,PY1+8): p=U(px,py,BZ); turn([(.175,-.02),(.180,.05),(.168,.09),(.13,.105),(.115,.13),(.09,.20),(.05,.245),(.002,.258)],CHROME,p[0],p[1],BZ,56)
def band(y0,y1,items,x0=40,x1=1460,lines=()):      # enamel, cream print, chrome bead round it
    k=4. if fine else 2.; ink=words(x1-x0,y1-y0,k,items); h,w=ink.shape; yy,xx=np.mgrid[0:h,0:w].astype('f4'); f=lambda a,s:Q.field((h,w),a*k,a*k,int(y0)*3+int(x0)+s,4)
    for a,b,y in lines: ink=np.maximum(ink,((xx/k>a-x0)&(xx/k<b-x0)&(np.abs(yy/k-(y-y0))<.75)).astype('f4')*.62)
    c=np.array((.0035,.046,.051),'f4')*(1+.2*f(90,2))[...,None]; c=Q.lerp(c,CREAM,ink*np.clip(.90+.10*f(5,4),0,1)); m=M('enamel%d_%d'%(y0,x0)); col,_=m.picture(c,True); m.set(Base_Color=col,Roughness=.36,Coat_Weight=.5,Coat_Roughness=.12,Specular_IOR_Level=.3); a,b=U(x0,y0,EZ+.03),U(x1,y1,EZ+.03); W,H=b[0]-a[0],a[1]-b[1]; c_=((a[0]+b[0])/2,(a[1]+b[1])/2)
    sheetpx(x0,y0,x1,y1,EZ+.022,m,24,3,'band'); r=min(.10,H*.45); P=np.array(rrect(-W/2,-H/2,W/2,H/2,.03,5)); tube(np.column_stack([P+np.array(c_),np.full(len(P),EZ+.024)]),.026,CHROMEW,'bead',True,12)
SEC=(('BAR',0,3),('BAND',4,7),('AMP',8,11)); it=[];ln=[]
for t,a,b in SEC: m_=(KX[a]+KX[b])/2; it.append((m_-40,17.2,t,15.5,5.)); hw=len(t)*9+20; ln+=[(KX[a]-44,m_-hw,610.),(m_+hw,KX[b]+44,610.)]
band(598,622,it,lines=ln); band(761,787,[(x-40,18.6,n,16.2,1.0) for x,(n,_) in zip(KX,KNOBS)])
def dial(i,px,py,v):
    x,y,_=U(px,py,EZ); k=6 if fine else 3; S=126; n=int(S*k); yy,xx=np.mgrid[0:n,0:n].astype('f4'); dx,dy=(xx/k-S/2),(yy/k-S/2); r=np.hypot(dx,dy); an=np.degrees(np.arctan2(dx,-dy)); ink=np.zeros((n,n),'f4')
    for q in range(0,51):
        a=-135+270*q/50; big=q%5==0; r0,r1=(43.5,52.) if big else (47.5,51.); da=np.radians((an-a+180)%360-180)*r; ink=np.maximum(ink,np.clip(((1.05 if big else .55)-np.abs(da))*k*.7+.5,0,1)*((r>r0)&(r<r1))*(1 if big else .7))
    f=lambda a_,s:Q.field((n,n),a_*k,a_*k,2000+i*7+s,4); c=np.array((.0035,.046,.051),'f4')*np.ones((n,n,1),'f4'); c=Q.lerp(c,CREAM,ink*np.clip(.9+.12*f(6,1),0,1)); c=Q.lerp(c,(.0010,.012,.014),np.clip(np.exp(-np.abs(r-37)/4.)*.6,0,.6)); m=M('dial%d'%i); col,_=m.picture(c,True); m.set(Base_Color=col,Roughness=.36,Coat_Weight=.12,Coat_Roughness=.3,Specular_IOR_Level=.25); cap(x,y,EZ+.030,.63*(S/2-6)/ (S/2)*1.0,None or m,0,0.,96); 
    turn([(.585,.0),(.60,.012),(.605,.030),(.592,.050),(.572,.050),(.560,.034),(.558,.02)],CHROMEW,x,y,EZ,96)
    # the pointer knob: a skirt, a grip like a beak
    m=bakelite('kn%d'%i,i+1,(.70,.59,.41),(.58,.46,.29)); e=bpy.data.objects.new('kn%d'%i,None); s.collection.objects.link(e); e.location=(x,y,EZ+.036); e.rotation_euler=(0,0,-math.radians(-135+270*v)); turn([(.335,0),(.345,.012),(.345,.05),(.332,.070),(.30,.088),(.20,.105),(.01,.11)],m,0,0,0,72,e)
    P=[(0,.415),(.030,.385),(.062,.28),(.098,.12),(.112,-.04),(.104,-.20),(.066,-.300),(0,-.330)]; P=P+[(-a,b) for a,b in P[-2:0:-1]]; q=spl(P,130,True); q=q if np.sum(q[:,0]*np.roll(q[:,1],-1)-np.roll(q[:,0],-1)*q[:,1])>0 else q[::-1]; o=flat([q*1.06],.36,.050,m,'grip',e,7); me=o.data; co=np.zeros(len(me.vertices)*3,'f4'); me.vertices.foreach_get('co',co); co=co.reshape(-1,3); t=np.clip((co[:,2]+.18)/.36,0,1); co[:,0]*=1.10-.34*t; co[:,1]*=1.0-.10*t; me.vertices.foreach_set('co',co.ravel()); me.update(); o.location=(0,0,.235)
    bar(0,.245,.4165,.024,.24,.010,CHER,.003,(0,0,0),e); turn([(.080,0),(.084,.008),(.074,.022),(.05,.032),(.002,.036)],CHROME,0,-.02,.410,36,e); KN_.append(e)
KN_=[]
for i,(n_,v) in enumerate(KNOBS): dial(i,KX[i],KY0,v)
# ================================================================ below: switches, the window with the sound's name, buttons
def plate(x0,y0,x1,y1,items,lines=()): band(y0,y1,items,x0,x1,lines)
def toggle(px,py,ang,sideways=0.):
    return      # (the switches are drawn by the plugin: common/SwtdToggle.h)
    x,y,_=U(px,py,EZ); turn([(.205,.022),(.205,.034),(.185,.040),(.150,.040)],CHROMEW,x,y,EZ,48); turn([(.165,.03),(.165,.105),(.150,.120),(.105,.122)],NICKEL,x,y,EZ,6,None,(0,0,rnd.uniform(0,1)),None,'nut',20); turn([(.105,.05),(.105,.170),(.092,.185),(.070,.188),(.060,.15)],CHROMEW,x,y,EZ,40); turn([(.066,.0),(.002,.001)],VOID,x,y,EZ+.165,24)
    t=math.radians(ang); d=Vector((math.sin(sideways)*math.sin(t),math.cos(sideways)*math.sin(t),math.cos(t))); e=d.to_track_quat('Z','Y').to_euler(); turn([(.034,.05),(.036,.16),(.044,.30),(.058,.44),(.070,.52),(.074,.575),(.066,.625),(.044,.658),(.002,.668)],NICKEL,x,y,EZ+.03,40,None,e)
LY=(806,924)
plate(40,LY[0],200,LY[1],[(80,20,'WHEEL',16.,1.2),(112,56,'VIBRATO',14.,.4),(112,96,'BAR',14.,.4)]); toggle(88,881,-33 if WHAT=='t1' else 33)
plate(216,LY[0],334,LY[1],[(59,20,'MAGNET',16.,1.2),(88,56,'ON',14.,.4),(88,96,'OFF',14.,.4)]); toggle(256,881,-33 if WHAT=='t1' else 33)
plate(350,LY[0],468,LY[1],[(59,20,'STRINGS',16.,1.2),(88,50,'4',15.,0),(88,76,'2',15.,0),(88,102,'1',15.,0)]); toggle(390,879,{'t1':33,'t2':-33}.get(WHAT,0))
def window(x0,y0,x1,y1):
    k=5 if fine else 2.5; w,h=x1-x0,y1-y0; ink=words(w,h,k,[(w/2,h/2+9.5,'DRIVE-IN' if FULL else '',28,3.2,'Josefin-Semi')]); im=Image.fromarray((ink*255).astype('u1')); d=ImageDraw.Draw(im)
    for sx,xx_ in (((-1,34),(1,w-34)) if FULL else ()): d.polygon([((xx_+sx*8)*k,h/2*k),((xx_-sx*5)*k,(h/2-9)*k),((xx_-sx*5)*k,(h/2+9)*k)],fill=255)
    ink=np.asarray(im,'f4')/255; gl=np.clip(cv2.GaussianBlur(ink,(0,0),4*k)*1.6,0,1); m=M('display'); _,q=m.picture(np.stack([ink,gl,ink],-1)); m.set(Base_Color=(.0040,.0014,.0020),Roughness=.12,Coat_Weight=1.,Coat_Roughness=.03,Emission_Color=m.mix(q[0],NEON,NEONH),Emission_Strength=m.op('ADD',m.op('MULTIPLY',q[0],2.6),m.op('ADD',m.op('MULTIPLY',q[1],.10),.006))); sheetpx(x0,y0,x1,y1,EZ+.03,m,12,4,'glass'); a,b=U(x0,y0,EZ),U(x1,y1,EZ); W,H=(b[0]-a[0])/2,(a[1]-b[1])/2; o=flat([rrect(-W-.10,-H-.10,W+.10,H+.10,.16),rrect(-W+.02,-H+.02,W-.02,H-.02,.06)[::-1]],.13,.045,CHROME,'glassrim',seg=7); o.location=((a[0]+b[0])/2,(a[1]+b[1])/2,EZ+.045)
window(500,812,1000,870)
def lampkey(px,t,on,i): key(px,905,74,27,t,on,20+i,EZ,14.8 if len(t)<6 else 13.)
for i,(t,on) in enumerate((('HOLD',1),('SOLO',0),('MPE',0),('SPREAD',0),('SAVE',0),('INIT',0))): lampkey(535+86*i,t,(on if FULL else LIT),i)
def button(px,py,kind,i):
    x,y,_=U(px,py,EZ); k=8 if fine else 4; S=40; im=Image.new('L',(S*k,S*k),0); d=ImageDraw.Draw(im)
    if kind=='?': d.text((S*k/2,S*k/2+1.5*k),'?',font=font('Josefin-Bold',26*k),fill=255,anchor='mm')
    else: d.rounded_rectangle([11*k,14*k,25*k,28*k],3*k,fill=255); d.arc([21*k,16*k,31*k,25*k],-95,95,fill=255,width=int(2.2*k)); d.polygon([(18*k,25.2*k),(13.6*k,20.6*k),(14.2*k,18.2*k),(16.6*k,18.*k),(18*k,19.4*k),(19.4*k,18.*k),(21.8*k,18.2*k),(22.4*k,20.6*k)],fill=0)
    ink=np.asarray(im,'f4')/255; m=M('but%d'%i); _,q=m.picture(np.repeat(ink[...,None],3,-1)); m.set(Base_Color=m.mix(q[0],m.mix(m.rng(m.noise(4,det=6),.35,.7),(.58,.49,.32),(.36,.26,.14)),(.018,.012,.010)),Roughness=.22,Coat_Weight=.6,Coat_Roughness=.06); turn([(.245,0),(.25,.02),(.235,.045),(.205,.045),(.200,.02)],CHROMEW,x,y,EZ,56); cap(x,y,EZ+.075,.180,m,0,.03,48); turn([(.186,0),(.186,.06),(.180,.077)],BONE,x,y,EZ,48)
button(1050,841,'?',0); button(1050,903,'cup',1)
def maker():      # a sticker, worn, a little askew
    tag=Image.open(HERE+'/swtdr34mz-tag.png').split()[3]; k=5 if fine else 3; w,h=330,72; im=Image.new('L',(w*k,h*k),0); tw=int(286*k); tg=tag.resize((tw,int(tag.height*tw/tag.width)),Image.LANCZOS); im.paste(tg,((w*k-tw)//2,(h*k-tg.height)//2)); ink=np.asarray(im,'f4')/255; H_,W_=ink.shape; f=lambda a,s:Q.field((H_,W_),a*k,a*k,3300+s,4); wear=np.clip((f(26,1)*.5+f(4,2)*.55-1.15)*3,0,1); sc=Q.lines((H_,W_),36,70*k,33,.6,1,.2); c=np.array((.0080,.0085,.0092),'f4')*(1+.15*f(60,3))[...,None]; c=Q.lerp(c,(.62,.57,.46),ink*(1-.85*wear)*(1-.6*sc)); c=Q.lerp(c,(.10,.095,.085),np.clip(.4*sc,0,1)); m=M('sticker'); col,_=m.picture(c,True); m.set(Base_Color=col,Roughness=.38,Coat_Weight=.35,Coat_Roughness=.2)
    a=U(1330,906,EZ); W,Hh=w/200*.62,h/200*.62; xs=np.linspace(-W,W,40); ys=np.linspace(-Hh,Hh,14); V=np.array([[(x,y,.010+.085*max(0,(x/W+y/Hh-1.62))**1.5*2) for x in xs] for y in ys]); o=grid(V,m,'sticker',cu=np.repeat(((xs+W)/(2*W))[None],14,0),cv=np.repeat(((ys+Hh)/(2*Hh))[:,None],40,1)); o.location=(a[0],a[1],EZ+.045); o.rotation_euler=(0,0,math.radians(1.3)); b_=flat([rrect(-W-.03,-Hh-.03,W+.03,Hh+.03,.05)],.05,.015,CHROME,'tagplate',seg=4); b_.location=(a[0],a[1],EZ+.022); b_.rotation_euler=(0,0,math.radians(1.3))
maker()
# one octave up: a key like its neighbours, a jewel lamp above it
def jewel(px,py,on):
    x,y,_=U(px,py,EZ); turn([(.165,0),(.170,.015),(.165,.035),(.140,.060),(.118,.066),(.108,.050),(.106,.02)],CHROMEW,x,y,EZ,64); m=M('jewel'); m.set(Base_Color=(.20,.006,.014),Roughness=.10,Coat_Weight=1.,Coat_Roughness=.03)
    if on: q=m.n('LayerWeight'); m.set(Emission_Color=NEON,Emission_Strength=m.rng(q.outputs['Facing'],.02,.75,2.5,.30))      # (glowing from within: the middle bright, the edge deep)
    turn([(.108,.03),(.106,.060),(.092,.092),(.066,.114),(.034,.125),(.001,.128)],m,x,y,EZ,24,None,(0,0,.2),(lambda u,h:.006*(.5+.5*math.cos(2*pi*u*12))),'jewel',40)
key(1287,841,74,27,'DIRTY',LIT,30,EZ,14.); key(1373,841,74,27,'60s',FULL or LIT,31,EZ,16.); jewel(1137,841,LIT); lampkey(1137,'HIGH',LIT,6)
# ================================================================ the milkshake
def shake(px=1388,py=561,z=.42):
    p=U(px,py,z); rot=(-pi/2,0,0); H=2.95      # stands on the chrome; its axis is the picture's height
    fl=lambda u,h:(.028*(.5+.5*math.cos(2*pi*u*14))**1.3 if .62<h<2.35 else 0)
    prof=[(.02,.0),(.50,.0),(.54,.03),(.54,.09),(.47,.14),(.24,.20),(.155,.28),(.15,.36),(.20,.46),(.33,.60),(.44,.80),(.53,1.1),(.605,1.5),(.665,1.95),(.71,2.35),(.745,2.6),(.79,2.80),(.815,2.93),(.80,2.96),(.775,2.93)]
    def dense_(P,n=5): return [(a[0]+(b[0]-a[0])*t/n,a[1]+(b[1]-a[1])*t/n) for a,b in zip(P,P[1:]) for t in range(n)]+[P[-1]]
    q=spl(prof[4:-3],80); P=prof[:4]+[tuple(v) for v in q]+prof[-3:]; g=bpy.data.materials.new('glass'); g.use_nodes=True; nt=g.node_tree; nt.nodes.clear(); N=nt.nodes.new; o_=N('ShaderNodeOutputMaterial'); mx=N('ShaderNodeMixShader'); tr=N('ShaderNodeBsdfTransparent'); gl=N('ShaderNodeBsdfGlossy'); gl.inputs['Roughness'].default_value=.025; gl.inputs['Color'].default_value=(1,1,1,1); tr.inputs[0].default_value=(.93,.96,.96,1); fr=N('ShaderNodeFresnel'); fr.inputs[0].default_value=1.62; nt.links.new(fr.outputs[0],mx.inputs[0]); nt.links.new(tr.outputs[0],mx.inputs[1]); nt.links.new(gl.outputs[0],mx.inputs[2]); nt.links.new(mx.outputs[0],o_.inputs[0])
    o=turn(P,g,p[0],p[1],z,168,None,rot,fl,'glass',60); o.visible_shadow=False
    foot=M('foot'); foot.set(Base_Color=(.55,.62,.62),Roughness=.06,Metallic=.65,Coat_Weight=1.,Coat_Roughness=.02,Alpha=.55); turn([(.02,.01),(.48,.012),(.52,.05),(.45,.12),(.22,.185),(.14,.28),(.135,.36),(.02,.38)],foot,p[0],p[1],z,64,None,rot,None,'foot',60).visible_shadow=True
    m=M('strawberry'); n=m.noise(1.5,(1,1,.55),det=5,dist=1.8); sw=m.rng(n,.50,.66,0,1); m.set(Base_Color=m.mix(m.op('MULTIPLY',sw,.62),(.86,.33,.36),(.58,.045,.075)),Roughness=.34,Subsurface_Weight=.35,Subsurface_Radius=(.20,.07,.06),Subsurface_Scale=.5,Coat_Weight=.5,Coat_Roughness=.08); I=[(max(.01,a-.045),b) for a,b in [tuple(v) for v in q] if .50<b<2.80]; turn([(.01,.49)]+I+[(I[-1][0]*.96,2.84),(.01,2.86)],m,p[0],p[1],z,96,None,rot,(lambda u,h:fl(u,h)*.6),'milk',60)
    CR=M('cream'); CR.set(Base_Color=(.88,.80,.70),Roughness=.42,Subsurface_Weight=.45,Subsurface_Radius=(.25,.16,.11),Subsurface_Scale=.5,Normal=CR.bump(CR.noise(26,det=4),.10,.006))
    e=bpy.data.objects.new('top',None); s.collection.objects.link(e); e.location=(p[0],p[1],z); e.rotation_euler=rot; t=np.linspace(0,1,150); a=np.linspace(0,2*pi,220,endpoint=False); T,A_=np.meshgrid(t,a,indexing='ij')      # piped: folds that wind up in three turns
    st_=np.abs(((T*3.05)%1)-.5)*2; R_=(.80*(1-T)**.62+.02)*(1+.13*np.cos(pi*st_)*(1-T*.3)); fold=.075*(1-T)**.4*np.cos(9*A_+T*19); r_=np.maximum(.004,R_*(1+fold)); h=2.80+.98*T**.92+.05*np.sin(A_*2+T*8)*(1-T); tilt=.10*T**2; grid(np.stack([r_*np.cos(A_)+tilt,r_*np.sin(A_),h],-1),CR,'cream',True,par=e)
    lip=np.linspace(0,2*pi,160,endpoint=False); tube(np.stack([(.74+.035*np.sin(lip*7))*np.cos(lip),(.74+.035*np.sin(lip*7))*np.sin(lip),2.90+.03*np.sin(lip*5)],-1),.10+.02*np.sin(lip*9),CR,'cream',True,18,e)
    rr=random.Random(4)      # it runs down the glass
    for a_,L in ((-1.95,.62),(-1.25,.34),(-.75,.85)):
        t=np.linspace(0,1,30); hh=2.92-L*t; ra=np.interp(hh,[v[1] for v in q],[v[0] for v in q])+.012; aa=a_+.03*np.sin(t*5); tube(np.stack([ra*np.cos(aa),-0*t+ra*np.sin(aa),hh],-1),.036+.030*np.exp(-((t-.95)/.07)**2)-.012*t,CR,'cream',n=16,cap=True,par=e)
    CH=M('cherry fruit'); CH.set(Base_Color=CH.mix(CH.rng(CH.noise(3,det=4),.35,.7),(.40,.004,.010),(.20,.001,.006)),Roughness=.09,Coat_Weight=1.,Coat_Roughness=.02,Subsurface_Weight=.2,Subsurface_Radius=(.2,.02,.02)); aa=np.linspace(0,pi,26); turn([(.225*math.sin(v)*(1+.04*math.cos(v)),-.215*math.cos(v)-(.055*math.exp(-((pi-v)/.38)**2))) for v in aa],CH,.10,0,3.90,48,e,(.12,.10,0)); ST=M('stem'); ST.set(Base_Color=(.085,.050,.012),Roughness=.5); t=np.linspace(0,1,24); tube(np.stack([.12+.30*t**1.7,-.03*t,4.05+.52*t-.10*t**3],-1),.017+.012*t**6,ST,'stem',n=10,cap=True,par=e)
    for k_,(x0,ti,c_) in enumerate(((-.36,-.155,(.62,.010,.030)),(-.62,-.215,(.010,.30,.31)))):
        SW=M('straw%d'%k_); w=SW.op('SINE',SW.op('ADD',SW.op('MULTIPLY',SW.at('gx'),13.),SW.at('gy'))); SW.set(Base_Color=SW.mix(SW.rng(w,-.06,.06),(.84,.78,.68),c_),Roughness=.38,Coat_Weight=.4,Coat_Roughness=.12); t=np.linspace(0,1,60); tube(np.stack([x0+ti*(t*2.1),-.12-.10*k_+0*t,2.75+2.02*t+.10*k_],-1),.082,SW,'straw',n=26,par=e); q2=(x0+ti*2.1,-.12-.10*k_,2.75+2.02+.10*k_); turn([(.062,-.10),(.062,.002),(.082,.003)],VOID,*q2,24,e,(0,ti*.98,0))
    cs=[(.80,.02,.05),(.02,.42,.42),(.90,.55,.10),(.85,.80,.72)]
    for i in range(54):
        T_=rr.uniform(.04,.80); a_=rr.uniform(-pi,0); st1=abs(((T_*3.05)%1)-.5)*2; R1=(.80*(1-T_)**.62+.02)*(1+.13*math.cos(pi*st1)*(1-T_*.3))*(1+.075*(1-T_)**.4*math.cos(9*a_+T_*19)); c=np.array((R1*math.cos(a_)+.10*T_**2,R1*math.sin(a_),2.80+.98*T_**.92)); d=np.array((rr.uniform(-1,1),rr.uniform(-.3,.3),rr.uniform(-1,1))); d/=np.linalg.norm(d); SP=bpy.data.materials.get('spr%d'%(i%4)) or M('spr%d'%(i%4)).set(Base_Color=cs[i%4],Roughness=.3).m; tube(np.array([c-d*.045,c-d*.03,c+d*.03,c+d*.045]),.013,SP,'sprinkle',n=8,cap=True,par=e)
    DR=M('drop'); DR.set(Base_Color=(.75,.85,.85),Roughness=.03,Metallic=.0,Alpha=.35,Coat_Weight=1.,Coat_Roughness=.01)
    for i in range(130): hh=rr.uniform(.7,2.6); a_=rr.uniform(-pi*.95,-pi*.05); ra=float(np.interp(hh,[v[1] for v in q],[v[0] for v in q]))-fl((a_%(2*pi))/(2*pi),hh)+.004; R1=rr.uniform(.007,.020); turn([(R1,0),(R1*.8,R1*.45),(R1*.4,R1*.7),(.001,R1*.75)],DR,ra*math.cos(a_),ra*math.sin(a_),hh,10,e,(pi/2,0,a_+pi/2))
shake()
# ================================================================ light: the last sun from the left, a pink sign on the right, the sky
KL=area((-6.5,9.5,11.),(0.,1.0,0),1.1,1.1,3300,(1.,.74,.50),False); area((-7.5,7.,8.),(-3.,1.2,0),4.2,1.0,190,(1.,.78,.56)); area((2.,12.,8.),(1.,1.2,0),13.,1.1,330,(.80,.86,1.))
area((-3.,-13.,11.),(0,-3.,0),8.,2.4,900,(1.,.86,.72),False); area((-9.,4.,8.),(-1.,-3.,0),1.2,1.2,420,(1.,.80,.60),False); area((0.,4.,12.),(0,-3,0),17.,1.0,210,(.80,.88,1.))
SIDE=[area((-9.5,-1.,5.),(-3.,-2.,0),.6,7.,110,(1.,.75,.50)),area((10.,1.,5.),(5.,1.,0),.7,7.,170,(1.,.22,.38),False)]
bpy.context.view_layer.update(); yl_=U(0,570,0)[1]; CT_=bpy.data.collections.new('top')
for o in s.objects:
    if o.type=='MESH':
        c_=sum((o.matrix_world@Vector(b) for b in o.bound_box),Vector())/8
        if c_.y>yl_: CT_.objects.link(o)
for l in SIDE: l.light_linking.receiver_collection=CT_
world((.012,.014,.018),1.); nt=s.world.node_tree; tc=nt.nodes.new('ShaderNodeTexCoord'); sx=nt.nodes.new('ShaderNodeSeparateXYZ'); rp=nt.nodes.new('ShaderNodeValToRGB'); ad=nt.nodes.new('ShaderNodeMapRange'); ad.inputs[1].default_value=-1; ad.inputs[2].default_value=1; nt.links.new(tc.outputs['Generated'],sx.inputs[0]); nt.links.new(sx.outputs[1],ad.inputs[0]); nt.links.new(ad.outputs[0],rp.inputs[0]); nt.links.new(rp.outputs[0],nt.nodes['Background'].inputs[0])      # what chrome sees: dark ground, a burning horizon, an evening sky
e_=rp.color_ramp.elements; e_[0].position,e_[0].color=0.,(.020,.012,.012,1); e_[1].position,e_[1].color=1.,(.34,.42,.62,1)
for p_,c_ in ((.40,(.030,.015,.016)),(.475,(.06,.022,.024)),(.50,(1.10,.42,.24)),(.545,(.95,.55,.50)),(.66,(.52,.47,.60))): e_.new(p_).color=(*c_,1)
nt.nodes['Background'].inputs[1].default_value=.62
cam=bpy.data.cameras.new('c'); cam.sensor_width=36; cam.lens=36*DIST/15.; co=bpy.data.objects.new('c',cam); s.collection.objects.link(co); s.camera=co; co.location=(0,-math.sin(TILT)*DIST,math.cos(TILT)*DIST); co.rotation_euler=(TILT,0,0)
r=s.render; r.resolution_x=1500; r.resolution_y=960; r.resolution_percentage=pct; s.cycles.max_bounces=6; s.cycles.glossy_bounces=4; s.cycles.diffuse_bounces=3; s.cycles.blur_glossy=.4; s.cycles.sample_clamp_indirect=5; s.cycles.use_adaptive_sampling=True; s.cycles.adaptive_threshold=.018; s.cycles.denoising_prefilter='ACCURATE'; s.cycles.denoising_input_passes='RGB_ALBEDO_NORMAL'
BARS=[o for o in s.objects if o.name.split('.')[0]=='bar' or o.name=='barend']; KIDS=[[c for c in e.children] for e in KN_]
if not FULL:
    [bpy.data.objects.remove(c) for k,K in enumerate(KIDS) if not (WHAT.startswith('knob') and k==4+int(WHAT[4:])) for c in K]
    if WHAT!='bar': [bpy.data.objects.remove(o) for o in BARS]
def catcher(x0,y0,x1,y1,z): m=M('catcher'); m.set(Base_Color=(.2,.2,.2),Roughness=.8); o=sheetpx(x0,y0,x1,y1,z,m,2,2,'catcher'); o.is_shadow_catcher=True; return o
box_=list(map(float,sys.argv[5:9])) if len(sys.argv)>8 else None
if WHAT=='bar' or WHAT.startswith('knob'):
    keep=set(BARS if WHAT=='bar' else KIDS[4+int(WHAT[4:])]); r.film_transparent=True; r.image_settings.color_mode='RGBA'
    for o in list(s.objects):
        if o.type=='MESH' and o not in keep:
            if WHAT=='bar': o.visible_camera=False; o.visible_shadow=False
            else: bpy.data.objects.remove(o)
    if WHAT=='bar': box_=box_ or [809,205,120,215]; ct=catcher(757,266,977,392,.05)
    else: x_=KX[4+int(WHAT[4:])]; box_=[x_-60,KY0-60,120,120]; ct=catcher(x_-58,KY0-58,x_+58,KY0+58,EZ+.034)
if box_: x,y,w,h=box_; r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1500; r.border_max_x=(x+w)/1500; r.border_min_y=1-(y+h)/960; r.border_max_y=1-y/960
r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='16'
def cover(path): ct.hide_render=True; go(path,12); ct.hide_render=False
if WHAT=='bar': go(os.path.abspath(OUT),spp); cover(os.path.abspath(OUT)[:-4]+'_c.exr')
elif WHAT.startswith('knob'):
    e=KN_[4+int(WHAT[4:])]
    for f in range(0,48,int(os.environ.get('STEP','1'))): e.rotation_euler=(0,0,math.radians(135-270*f/47)); q='%s_%02d'%(os.path.abspath(OUT)[:-4],f); go(q+'.exr',spp); cover(q+'_c.exr')
else: go(os.path.abspath(OUT),spp)
