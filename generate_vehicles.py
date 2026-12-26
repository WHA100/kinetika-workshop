"""Generate original hangar meshes. Y up, forward along -Z. Run with Python 3."""
import math as m
import struct
from pathlib import Path
out=Path(__file__).parent/'assets'
paint=(240,240,240,255)
dark=(34,41,48,70)
liner=(16,23,29,25)
steel=(112,131,144,195)
rim=(187,198,201,158)
white=(222,231,228,45)
glass=(27,60,78,217)
blue=(93,195,231,254)
red=(240,59,23,254)
gold=(252,174,42,45)
buf=bytearray()
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,x):return tuple(i*x for i in a)
def cross(a,b):return tuple(a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3))
def unit(a):return mul(a,1/max(1e-8,m.sqrt(sum(x*x for x in a))))
def face(color,*pts):
    for i in range(2,len(pts)):
        tri=pts[0],pts[i-1],pts[i]
        n=unit(cross(sub(tri[1],tri[0]),sub(tri[2],tri[0])))
        for v in tri:buf.extend(struct.pack('<6f4B',*v,*n,*color))
def save(name):
    (out/(name+'.mesh')).write_bytes(buf)
    buf.clear()
def bridge(a,b,c):
    for i in range(len(a)):face(c,a[i-1],a[i],b[i],b[i-1])
def solid(rings,c):
    face(c,*reversed(rings[0]))
    for a,b in zip(rings,rings[1:]):bridge(a,b,c)
    face(c,*rings[-1])
def box(p,d,c,u=(1,0,0),v=(0,1,0)):
    w=cross(u,v)
    solid([[add(p,add(mul(w,d[2]*k/2),add(mul(u,i*d[0]/2),mul(v,j*d[1]/2)))) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]] for k in (-1,1)],c)
def pipe(a,b,r,c,q=None,n=16):
    w=unit(sub(b,a));u=unit(cross(w,(1,0,0) if abs(w[0])<.9 else (0,1,0)))
    v=cross(w,u)
    solid([[add(p,add(mul(u,R*m.cos(2*m.pi*i/n)),mul(v,R*m.sin(2*m.pi*i/n)))) for i in range(n)] for p,R in [(a,r),(b,q or r)]],c)
def loft(profile,c,bands=False):
    rings=[[(rx*m.cos(a*m.pi/10),y+ry*m.sin(a*m.pi/10),z) for a in range(20)] for z,y,rx,ry in profile]
    solid(rings,c)
    if bands:
        for i in (0,10):
            for a,b in zip(rings,rings[1:]):
                def outer(p):return (p[0]+m.copysign(.005,p[0]),*p[1:])
                face(white,*map(outer,[a[i-1],a[i],b[i],b[i-1]]))
        for ring in [rings[2],rings[-2]]:
            for i in range(20):pipe(ring[i-1],ring[i],.012,dark,n=6)
def dome(z,y,l,w,h):
    rings=[]
    for f,r in [(-1,.1),(-.74,.72),(-.33,.97),(.18,1),(.72,.67),(1,.05)]:
        rings.append([(w*r*m.cos(a*m.pi/12),y+h*r*m.sin(a*m.pi/12),z+f*l) for a in range(13)])
    solid(rings,glass)
    for j in (1,3,4):
        for i in range(12):pipe(rings[j][i],rings[j][i+1],.026,dark,n=7)
    for a,b in zip(rings,rings[1:]):
        for i in [0,6,12]:pipe(a[i],b[i],.016,steel,n=6)
def grille(x,y,z,n):
    for i in range(n):box((x,y,z+i*.074),(.48,.045,.045),liner)
loft([(-3,-.03,.22,.21),(-2.78,-.03,.45,.42),(-2.25,0,.54,.49),(-.8,0,.63,.54),(.37,0,.59,.51),(2.71,.15,.18,.19),(3.3,.19,.075,.09)],paint,True)
dome(-.51,.22,1.37,.535,.685)
for s in [-1,1]:
    pipe((s*.44,-.15,-2.16),(s*.56,-.27,-1.69),.075,dark)
    for i in range(5):box((s*.526,.1,-2.28+i*.1),(.055,.175,.038),dark)
    box((s*.61,.02,-.52),(.052,.09,.26),rim)
save('swift')
loft([(-4.3,-.13,.028,.03),(-3.13,-.057,.385,.30),(-1.92,.025,.59,.49),(-.41,0,.84,.59),(1.6,0,.78,.49),(3.12,.08,.51,.28),(3.7,.1,.18,.12)],paint,True)
dome(-1.12,.316,1.48,.526,.652)
for s in (-1,1):
    pipe((s*.801,0,-1.11),(s*.801,0,.82),.305,dark,.44)
    pipe((s*.801,0,-1.18),(s*.801,0,-1.02),.334,steel)
    pipe((s*.801,0,-1.19),(s*.801,0,-1.15),.288,liner)
grille(0,.54,.61,9)
save('skylance')
# Separate left and right swept surfaces with inset ailerons and tip lights.
for s in [-1,1]:
    def ring(x):
        t=(x+1.85)/3.7
        a=-1.85+2.55*t;b=1.86-.33*t
        z=.124-.061*t
        return [(s*x,z*u,a+(b-a)*v) for u,v in [(0,0),(.91,.18),(1,.37),(.29,.92),(0,1),(-.42,.83),(-.55,.18)]][::s]
    for a,b,c in [(-1.85,1.04,paint),(1.04,1.18,white),(1.18,1.45,paint),(1.45,1.85,dark)]:
        solid([ring(a),ring(b)],c)
    pipe((s*.11,.064,1.42),(s*1.83,.045,1.24),.012,liner)
    pipe((s*1.82,.011,.64),(s*1.82,.011,1.54),.068,steel)
    pipe((s*1.82,.011,.59),(s*1.82,.011,.66),.063,blue if s>0 else red)
    save('sweep_r' if s>0 else 'sweep_l')
# Rotorcraft cabins and drive housings
loft([(-2.07,-.18,.18,.2),(-1.79,-.08,.64,.59),(-1.21,.02,.88,.86),(-.28,0,.948,.886),(.9,.03,.815,.8),(1.6,.18,.46,.54),(2.07,.23,.27,.25)],paint,True)
dome(-1.064,-.09,1.024,.87,1.025)
for s in [-1,1]:
    box((s*.903,.23,-.224),(.101,.59,.71),dark)
    box((s*.915,.23,-.224),(.105,.50,.612),glass)
    box((s*.914,-.154,-.118),(.105,.052,.21),white)
    pipe((s*.45,.68,.16),(s*.45,.68,1.49),.25,dark,.212)
    pipe((s*.45,.68,1.49),(s*.45,.68,1.63),.18,steel)
    pipe((s*.45,.68,1.63),(s*.45,.68,1.64),.134,liner)
    box((s*.41,-.43,-1.83),(.225,.135,.08),blue)
save('kite')
loft([(-2,.0,.32,.32),(-1.72,.0,.305,.294),(1.5,.29,.135,.167),(1.96,.736,.116,.27)],paint,True)
box((0,.63,1.79),(.21,.76,.38),paint)
box((0,1.006,1.79),(.214,.061,.38),red)
box((0,.35,1.19),(1.46,.096,.39),dark)
save('tailboom')
loft([(-4.62,-.23,.412,.311),(-4.19,-.12,.935,.827),(-3.33,0,1.06,1.03),(-2.51,0,1.115,1.064),(2.66,0,1.115,1.064),(3.6,.24,.898,.833),(4.62,.65,.41,.42)],paint,True)
dome(-3.6,.02,1.017,1.024,1.07)
for s in [-1,1]:
    for j in range(6):
        z=-2.51+j*.84
        pipe((s*1.047,.298,z),(s*1.128,.298,z),.255,dark)
        pipe((s*1.127,.298,z),(s*1.132,.298,z),.212,glass)
    box((s*1.035,-.347,.045),(.153,.093,5.69),white)
    pipe((s*.842,.658,1.56),(s*.842,.658,3.54),.322,dark)
    pipe((s*.842,.658,3.54),(s*.842,.658,3.786),.277,steel,.24)
    pipe((s*.842,.658,3.78),(s*.842,.658,3.8),.19,liner)
for z in [-3.02,3.06]:
    pipe((0,.81,z),(0,1.29,z),.696,paint,.453)
    pipe((0,1.28,z),(0,1.35,z),.414,dark)
save('condor')
pipe((0,-.34,0),(0,.14,0),.125,steel)
for y,r,c in [(-.31,.397,dark),(-.20,.31,paint),(-.066,.242,steel),(.085,.301,dark),(.18,.191,rim)]:
    pipe((0,y,0),(0,y+.105,0),r,c)
for i in range(4):
    a=i*m.pi/2;u=(m.cos(a),0,m.sin(a));v=(0,1,0)
    for lo,hi,c in [(.2,.68,steel),(.68,.89,paint),(.89,3.64,dark),(3.64,3.765,white),(3.765,4.11,dark),(4.11,4.37,gold)]:
        box(add(mul(u,(lo+hi)/2),(0,.085,0)),(hi-lo,.077,.256 if lo>.8 else .157),c,u,v)
    pipe(add(mul(u,.756),(0,.08,0)),(0,-.198,0),.035,rim)
save('rotor4')
def slab(y1,y2,x1,x2,z1,z2,l1,l2,c):
    def ring(y,x,z,l):
        return [(i*x,y,z+j*l) for i,j in [(-.75,-1),(-1,-.77),(-1,.77),(-.76,1),(.76,1),(1,.77),(1,-.77),(.75,-1)]]
    solid([ring(y1,x1,z1,l1),ring(y2,x2,z2,l2)],c)
slab(-.573,.054,1.05,1.32,.19,0,2.25,2.93,dark)
slab(.051,.556,1.34,1.16,0,.31,2.95,2.34,paint)
for s in [-1,1]:
    box((s*1.34,.116,0),(.66,.114,5.42),dark)
    box((s*1.345,.195,.04),(.665,.048,5.26),paint)
    for i in range(6):
        box((s*1.49,.02,-2.11+i*.84),(.4,.375,.778),paint)
        for z in (-.28,.28):pipe((s*1.68,.084,-2.11+i*.84+z),(s*1.707,.084,-2.11+i*.84+z),.035,steel,n=8)
    box((s*.85,.235,-2.54),(.42,.184,.174),liner)
    box((s*.85,.235,-2.635),(.32,.107,.041),blue)
    box((s*.93,.306,2.708),(.37,.154,.088),red)
    grille(s*.558,.56,1.15,17)
    pipe((s*1.036,.443,.96),(s*1.036,.443,2.71),.128,steel)
save('bastion')
# Continuous belt with angled shoes and recessed rubber pads
for y in (-.412,.412):
    for i in range(23):
        z=-2.12+i*4.24/22
        box((0,y,z),(.631,.105,.18),dark)
        box((0,y*1.156,z),(.54,.048,.132),liner)
        for s in (-1,1):box((s*.291,y,z+.077),(.066,.077,.1),steel)
for s in [-1,1]:
    for i in range(9):
        a=(i+.5)*m.pi/9
        v=(0,m.cos(a),s*m.sin(a))
        p=(0,0,s*2.2)
        box(add(p,mul(v,.412)),(.631,.105,.149),dark,(1,0,0),v)
        box(add(p,mul(v,.477)),(.54,.048,.119),liner,(1,0,0),v)
save('treads')
slab(-.51,-.27,1.03,1.29,.21,0,1.29,1.58,dark)
slab(-.27,.352,1.29,.938,0,.204,1.598,1.211,paint)
for s in (-1,1):
    for i in range(4):
        box((s*1.12,.009,-.797+.588*i),(.322,.359,.546),dark if i==3 else paint)
        box((s*1.29,.046,-.797+.588*i),(.032,.118,.414),steel if i==3 else white)
    pipe((s*.53,.348,.477),(s*.53,.43,.477),.351,dark)
    pipe((s*.53,.43,.477),(s*.53,.491,.477),.287,paint)
    box((s*.547,.395,-.393),(.415,.23,.26),dark)
    box((s*.547,.415,-.533),(.349,.106,.045),glass)
    for i in range(3):pipe((s*(.811+i*.134),0,-1.088),(s*(.811+i*.134),.31,-1.305),.069,steel)
box((0,.002,1.491),(1.72,.446,.338),dark)
for i in range(10):box((-.81+i*.18,.002,1.664),(.056,.496,.047),steel)
save('citadel')
for a,b,r,c in [(-1.94,-1.58,.174,dark),(-1.58,-1.5,.147,rim),(-1.5,.39,.107,steel),(.39,.904,.163,paint),(.904,1.464,.196,dark),(1.464,1.94,.274,paint)]:
    pipe((0,0,a),(0,0,b),r,c,n=24)
pipe((0,0,-1.945),(0,0,-1.929),.133,liner)
for i in range(4):box((0,0,-1.876+i*.075),(.359,.055,.04),liner)
save('bore')
for x,y,z,nx,ny,nz,*c in struct.iter_unpack('<6f4B',(out/'rotor4.mesh').read_bytes()):
    buf.extend(struct.pack('<6f4B',x*.191,y*.32,z*.191,*unit((nx/.191,ny/.32,nz/.191)),*c))
save('rotor_tail')
# First-person models in camera space. Origin at the rear sight.
rubber=(23,27,34,22)
grip=(47,54,62,70)
cloth=(44,61,72,25)
for gun in range(6):
    length=[.29,.666,.782,.88,.94,.56][gun]
    if gun==2:
        pipe((0,0,-.771),(0,0,.089),.078,paint,n=32)
        for z,r,c in [(-.72,.085,dark),(-.661,.083,gold),(-.497,.082,liner),(-.285,.084,steel),(-.16,.085,liner),(-.08,.087,dark),(.04,.093,dark)]:
            pipe((0,0,z),(0,0,z+.032),r,c,n=32)
        pipe((0,0,.083),(0,0,.152),.09,dark,.124,n=32)
        pipe((0,0,.152),(0,0,.154),.105,rubber,n=32)
        for i in range(6):box((-.079,.004,-.417+i*.019),(.012,.036,.009),white)
        box((-.048,.063,-.218),(.056,.123,.082),grip)
        box((-.05,.141,-.218),(.08,.069,.075),steel)
        box((-.05,.141,-.178),(.059,.045,.009),glass)
        pipe((0,0,-.757),(0,0,-.897),.07,grip,.025)
        pipe((0,0,-.894),(0,0,-.922),.025,gold,.013)
    elif gun>=3:
        box((0,-.024,-.158),(.089,.091,.337),dark)
        box((0,-.096,-.051),(.063,.159,.079),grip)
        box((0,.027,-.139),(.068,.014,.243),liner)
        for i in range(9):box((0,.012,-.056-.018*i),(.093,.017,.007),steel)
        if gun==3:
            for j in range(2):
                pipe((0,-.055*j,-.29),(0,-.055*j,-.88+j*.141),.027,steel)
            box((0,-.054,-.423),(.081,.095,.257),paint)
            for i in range(8):box((0,-.059,-.355-.022*i),(.087,.072,.013),grip)
            for s in (-1,1):box((s*.036,.045,-.027),(.009,.028,.028),steel)
            box((0,.039,-.835),(.012,.024,.021),red)
            for j in range(5):pipe((.05,-.055,-.065-j*.035),(.05,.022,-.065-j*.035),.014,red)
        elif gun==4:
            box((0,-.021,-.389),(.081,.079,.436),paint)
            pipe((0,.009,-.61),(0,.009,-.94),.021,dark)
            pipe((0,.009,-.92),(0,.009,-.84),.033,liner)
            box((0,-.113,-.197),(.058,.136,.092),grip)
            for z in [-.094,-.264]:box((0,.064,z),(.059,.086,.038),dark)
            pipe((0,.094,-.389),(0,.094,.069),.043,steel,n=24)
            for z in [-.38,-.045,.018]:pipe((0,.094,z),(0,.094,z+.053),.056,grip,n=24)
            pipe((0,.094,.071),(0,.094,.076),.043,glass,n=24)
            pipe((0,.121,-.178),(0,.159,-.178),.029,dark)
            pipe((.012,.094,-.178),(.071,.094,-.178),.022,liner)
        else:
            pipe((0,-.006,-.576),(0,-.006,-.292),.068,paint,n=24)
            pipe((0,-.044,-.326),(0,-.044,-.089),.122,dark,n=20)
            for i in range(6):
                a=m.pi*i/3
                pipe((.091*m.cos(a),-.044+.091*m.sin(a),-.314),(.091*m.cos(a),-.044+.091*m.sin(a),-.083),.039,steel)
                box((0,-.008,-.36-i*.034),(.139,.102,.018),grip)
            for s in [-1,1]:box((s*.043,.129,-.165),(.012,.099,.038),dark)
            box((0,.173,-.165),(.094,.014,.029),liner)
    else:
        body=.344 if gun else .244
        box((0,-.031,-body/2),(.081,.075,body),grip)
        box((0,.009,-body/2),(.073,.051,body+.009),steel if not gun else dark)
        box((0,.034,-body/2),(.054,.008,body),grip)
        for i in range(6):box((0,.009,-.017-i*.011),(.076,.049,.0045),liner)
        box((0,-.002,.003),(.057,.053,.019),dark)
        box((0,.003,.013),(.029,.006,.003),gold)
        box((0,-.097,-.052),(.063,.145,.076),rubber)
        pipe((0,0,-length),(0,0,-body+.023),.024,steel,n=20)
        if gun:
            box((0,-.009,-.416),(.079,.081,.217),paint)
            box((0,-.116,-.207),(.058,.219,.094),grip)
            for i in range(11):
                box((0,.037,-.298-i*.021),(.083,.012,.014),dark)
                box((0,-.009,-.307-i*.021),(.086,.042,.008),liner)
            pipe((0,0,-.666),(0,0,-.588),.032,liner)
            pipe((0,0,-.591),(0,0,-.577),.031,gold)
            box((0,.052,-.15),(.087,.029,.102),steel)
            for s in (-1,1):box((s*.039,.098,-.15),(.012,.079,.047),dark)
            box((0,.139,-.15),(.087,.015,.047),grip)
            box((0,.088,-.147),(.004,.006,.008),red)
            box((0,.031,-.555),(.012,.056,.021),dark)
        else:
            for s in [-1,1]:
                box((s*.019,.042,-.018),(.017,.024,.021),liner)
                box((s*.019,.047,-.006),(.008,.009,.006),blue)
            box((0,.043,-.208),(.011,.026,.014),liner)
            box((0,.052,-.201),(.007,.009,.003),gold)
            box((0,-.052,-.177),(.084,.022,.094),paint)
    # Padded gloves, cuff, forearm
    for s in [1,-1]:
        z=-.051 if s==1 else (-.43 if gun else -.096)
        y=-.123 if gun==2 else -.087
        p=(.048*s,y,z)
        pipe((.257*s,-.376,.223),p,.091,cloth,.052,n=12)
        pipe((.103*s,y-.055,z+.081),p,.074,rubber,.063,n=12)
        box(p,(.074,.095,.131),grip)
        for j in range(4):
            box((.048*s,y+.046,z-.049+j*.032),(.061,.026,.027),rubber)
        pipe((.067*s,y+.041,z+.022),(.041*s,y+.061,z-.054),.019,dark,n=8)
    save('hand'+str(gun))

# Drift builds. Keep glazing, rockers, hood, trunk and floor independent.
box((0,-.045,0),(1.4,.113,4.24),liner)
for s in (-1,1):
    box((s*.621,0,0),(.137,.202,4.36),steel)
    box((0,.026,s*1.455),(1.77,.124,.168),dark)
    for z in (-.81,.81):pipe((s*.61,.084,z),(s*.933,.074,z),.052,steel)
save('d_floor')
for rear in (False,True):
    # ring sections of each bumper, open cutouts around the two wheel arches
    f=1 if rear else -1
    def cz(z):return f*z
    def pos3(x,y,z):return (x,y,cz(z))
    rings=[]
    for z,b,t,w in [(-.665,-.137,.34,.935),(-.32,.08,.322,.99),(.05,.101,.294,.996),(.44,-.28,.268,.975),(.63,-.245,.19,.852)]:
        rings.append([pos3(x*w,y,z) for x,y in [(-1,b), (1,b),(1,t-.074),(.862,t),(-.862,t),(-1,t-.074)]])
    solid(rings[::f],paint)
    box(pos3(0,-.14,.495),(1.82,.38,.32),paint)
    box(pos3(0,-.324,.492),(1.96,.063,.364),liner)
    for s in (-1,1):
        for i in range(13):
            def lip(j):
                a=j*m.pi/13
                return pos3(s*(.971+.04*m.sin(a)),-.226+.455*m.sin(a),-.146+.449*m.cos(a))
            pipe(lip(i),lip(i+1),.027,paint,n=7)
            if i%3==0:pipe(lip(i),add(lip(i),(s*.03,0,0)),.011,steel,n=6)
        box(pos3(s*.604,.098,.644),(.495,.139,.058),liner)
        for j in range(2):
            box(pos3(s*.604,.067+j*.065,.674),(.444,.032,.015),red if rear else blue)
        if rear:
            for j in range(2):
                pipe(pos3(s*(.544+.118*j),-.25,.519),pos3(s*(.544+.118*j),-.25,.697),.053,steel)
                pipe(pos3(s*(.544+.118*j),-.25,.698),pos3(s*(.544+.118*j),-.25,.701),.041,liner)
        else:
            box(pos3(s*.681,-.143,.661),(.305,.17,.018),liner)
            pipe(pos3(s*.71,-.141,.665),pos3(s*.71,-.141,.683),.057,gold)
            for i in range(4):box(pos3(s*.565,.299,-.312+i*.09),(.218,.02,.048),dark)
    box(pos3(0,.087,.65),(.697,.15,.035),dark)
    if rear:
        box((0,-.071,.663),(.398,.116,.016),white)
        box((0,.252,.562),(1.83,.051,.157),paint)
        for i in range(7):box((-.451+i*.15,-.289,.591),(.032,.122,.201),dark)
    else:
        box((0,-.153,-.655),(1.025,.233,.035),liner)
        for i in range(7):box((0,-.242+i*.03,-.674),(.853,.011,.009),steel)
        box((0,.341,.213),(.714,.103,.524),paint)
        box((0,.35,-.054),(.576,.063,.018),liner)
        for i in range(5):box((0,.028+i*.029,-.674),(.592,.008,.01),steel)
    save('d_boot' if rear else 'd_scoop')
for s in (-1,1):
    box((s*.884,0,0),(.118,.659,1.987),paint)
    box((s*.932,-.282,0),(.128,.14,2.025),paint)
    box((s*.956,-.338,0),(.124,.041,2.041),dark)
    box((s*.946,-.158,0),(.011,.045,1.985),gold)
    for z in (-.263,-.08,.103):
        pipe((s*.947,-.23,z),(s*.947,.205,z+.351),.048,white,n=6)
    for z in (.033,.874):
        box((s*.946,.205,z),(.028,.039,.155),dark)
        box((s*.944,0,z+.101),(.009,.599,.011),dark)
    pipe((s*.915,.324,-.784),(s*1.061,.414,-.714),.036,dark)
    box((s*1.073,.414,-.724),(.163,.088,.143),paint)
    box((s*1.073,.413,-.65),(.145,.06,.008),steel)
save('d_side')
for j,(lo,hi) in enumerate([(-.61,.68),(-.473,.357),(-.592,1.109)]):
    bottom=[(-.912,-.269,-1.318),(.912,-.269,-1.318),(.912,-.269,1.318),(-.912,-.269,1.318)]
    top=[(-.746,.238,lo),(.746,.238,lo),(.746,.238,hi),(-.746,.238,hi)]
    bridge(top,bottom,glass)
    for a,b in zip(bottom,top):pipe(a,b,.042,paint)
    for s in [-1,1]:
        pipe((.914*s,-.265,.082),(.748*s,.238,.082),.041,dark)
        if j==2:pipe((.914*s,-.265,.739),(.748*s,.238,.704),.035,dark)
        pipe((.912*s,-.245,-1.292),(.912*s,-.245,1.293),.022,liner)
    box((0,.245,(lo+hi)/2),(1.516,.064,hi-lo+.052),paint if j!=1 else dark)
    for s in [-1,1]:box((s*.704,.277,(lo+hi)/2),(.023,.011,hi-lo),dark)
    save('d_glass'+str(j))
# Long modular window bay. Turn the same chassis into a delivery van or a city bus.
for bus in [0,1]:
    box((0,-.799,0),(2.322,.554,4.05),paint)
    box((0,1.024,0),(2.346,.119,4.04),paint)
    for s in [-1,1]:
        box((s*1.135,.19,0),(.058,1.567,4.042),glass if bus else paint)
        for i in range(5):box((s*1.168,.189,-1.97+i*.989),(.037,1.52,.083),dark if bus else steel)
        box((s*1.169,-.674,0),(.038,.074,4.044),white)
        box((s*.584,.13,2.014),(1.145,1.677,.049),paint)
        box((s*.574,.314,2.042),(.89,.944,.036),glass)
        box((s*1.039,-.737,2.039),(.151,.364,.038),red)
    box((0,0,-2.015),(2.32,2.1,.04),dark)
    save('transit' if bus else 'parcel')
