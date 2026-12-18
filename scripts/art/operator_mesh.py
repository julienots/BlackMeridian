"""Rig in metres. Hip, knee and neck pivots are shared with match.cpp."""
import geometry as g
from geometry import sin,cos,pi,mul,add,sub,norm,CAST,RUST,WHITE
cloth=(.695,.647,.519)
web=(.48,.46,.39)
pad=(.28,.27,.25)
boot=(.195,.19,.175)
black=(.126,.133,.137)
metal=(.38,.415,.42)
tan=(.74,.61,.41)
flash=(.91,.355,.094)
fabric=8

def band(a,b,r,c,r2=None,n=10):
    g.tube(a,b,r,c,CAST,n,r2,.28,caps=r>=.014)

def panel(x,y,z,w,h,d,c,bevel=.008):
    g.box(x,y,z,w,h,d,c,10 if c in (web,cloth,pad,boot) else 9,.31,bevel)

def loft(rows,c,n=14,mat=fabric):
    def ring(row,i):
        y,rx,rz,x,z=row
        a=i*pi*2/n
        return (x+sin(a)*rx,y,z+cos(a)*rz)
    for k in range(1,len(rows)):
        a,b=rows[k-1:k+1]
        for j in range(n):
            l=(j,j+1,j+1,j)
            p=[ring(r,i) for r,i in zip((a,a,b,b),l)]
            colors=[]
            for pos,i in zip(p,l):
                h=i*2*pi/n
                normal=norm((sin(h),(a[1]-b[1])/max(.001,b[0]-a[0]),cos(h)))
                colors.append(mul(g.light(c,normal),.79+.2*min(1,pos[1]*2)+.048*sin(37*pos[1]+4*h)))
            g.quad(mat,p,colors,[(i/n*1.6,v[1]*2.2) for i,v in zip(l,p)])
    for sign,row in ((-1,rows[0]),(1,rows[-1])):
        for j in range(1,n-2,2):
            g.face([ring(row,i) for i in (0,j,j+1,j+2)],c,mat,.44,(0,sign,0))

def uniform(a,b,radius,end,n=10):
    # Tube with gathered fabric at the wrist and elbow, discontinuous creases.
    axis=norm(sub(b,a))
    u=norm(g.cross(axis,(0,1,0)))
    v=g.cross(axis,u)
    rings=[]
    for k,t in enumerate((0,.095,.15,.25,.32,.49,.59,.65,.76,.84,.93,1)):
        ring=[]
        f=(1,1.05,.95,1.075,.967,1,1.068,.94,1.05,.946,1,.95)[k]
        for j in range(n):
            angle=2*pi*j/n
            normal=add(mul(u,cos(angle)),mul(v,sin(angle)))
            crease=.025*sin(angle*2.0+1.4*k)
            center=add(a,mul(sub(b,a),t+crease))
            point=add(center,mul(normal,(radius+(end-radius)*t)*(f+.03*sin(angle*4+7*k))))
            shade=g.light(mul((.566,.54,.433),1.0+1.83*(f-1)),normal)
            ring.append((point,shade))
        rings.append(ring)
    for k in range(1,len(rings)):
        for j in range(n):
            corners=[(j,k-1),(j+1,k-1),(j+1,k),(j,k)]
            points=[rings[l][i%n] for i,l in corners]
            g.quad(fabric,[p for p,c in points],[c for p,c in points],[(i/n,l*.047) for i,l in corners])

def generate():
    g.model=30
    loft([(.78,.138,.101,0,0),(.86,.185,.126,0,0),(.98,.169,.116,0,0),
          (1.04,.158,.121,0,.009),(1.2,.199,.135,0,.033),(1.39,.234,.135,0,.053),
          (1.47,.205,.117,0,.064),(1.53,.088,.072,0,.069)],cloth)
    loft([(.929,.192,.14,0,.004),(.984,.19,.135,0,.008)],boot,14,CAST)
    loft([(1.035,.188,.161,0,.016),(1.31,.229,.175,0,.045),(1.443,.219,.156,0,.057),
          (1.49,.145,.132,0,.057)],web,14,CAST)
    for s in (-1,1):
        for i in range(3):
            panel(.19*s,.982,(-.085+.075*i),.069,.124,.065,pad)
        band((.136*s,1.297,.211),(.175*s,1.465,.074),.036,web)
        band((.175*s,1.465,.074),(.146*s,1.245,-.124),.035,web)
        panel(.178*s,1.315,.166,.067,.143,.073,pad)
    for y in (1.263,1.302,1.341,1.38):panel(0,y,.218,.255,.026,.014,pad)
    for j in range(4):
        x=(j-1.5)*.084
        panel(x,1.128,.185,.077,.152,.073,web)
        panel(x,1.184,.224,.073,.047,.021,tan)
        panel(x,1.136,.235,.022,.094,.009,pad)
        panel(x,1.149,.241,.033,.024,.01,black)
    panel(0,1.353,.23,.115,.049,.008,black)
    for i in range(3):panel(i*.021-.02,1.353,.237,.012,.026,.008,flash)
    # Radio, aerial, rear plate pack.
    panel(0,1.251,-.146,.318,.378,.14,web,.041)
    panel(0,1.222,-.225,.249,.23,.07,pad,.016)
    for i in range(6):panel(0,1.14+i*.032,-.265,.23,.013,.012,web)
    panel(-.208,1.222,-.086,.072,.191,.081,boot)
    band((-.215,1.3,-.094),(-.239,1.636,-.134),.006,black,n=6)
    # Shoulder, bent elbows and articulated gloves holding a service rifle.
    for s in (-1,1):
        p=(.225*s,1.364,.086)
        elbow=(.274*s,1.19,.259 if s<0 else .163)
        hand=(-.016 if s<0 else .103,1.398 if s<0 else 1.36,.544 if s<0 else .293)
        band((.162*s,1.398,.051),p,.084,cloth,.093)
        uniform(p,elbow,.096,.078)
        band((.208*s,1.423,.039),(.227*s,1.373,.101),.063,web,.092)
        band((.228*s,1.372,.096),(.239*s,1.353,.123),.094,pad,.095)
        band((.239*s,1.353,.123),(.24*s,1.347,.13),.095,web,.095)
        band(add(p,(0,.015,-.014)),add(p,(.007*s,-.033,.036)),.107,pad,.109)
        band(add(p,(.007*s,-.033,.036)),add(p,(.011*s,-.061,.059)),.11,flash,.105)
        uniform(elbow,hand,.076,.045)
        def cuff(t):return add(elbow,mul(sub(hand,elbow),t))
        band(cuff(.7),cuff(.83),.06,boot,.057)
        band(cuff(.74),cuff(.784),.061,pad,.06)
        band(cuff(.83),cuff(.925),.055,web,.051)
        band(cuff(.91),hand,.053,boot,.049)
        panel(hand[0]+s*.035,hand[1]+.025,hand[2]+.025,.032,.066,.059,pad)
        for k in range(3):
            band((hand[0]+s*.048,hand[1]+.014+k*.012,hand[2]+.012),
                 (hand[0]+s*.048,hand[1]+.014+k*.012,hand[2]+.042),.006,boot,n=6)
        band(add(elbow,(0,.048,0)),add(elbow,(0,-.055,0)),.081,pad,.065)
        band(add(hand,(-.044*s,-.026,-.036)),hand,.052,boot,.049)
        band(hand,add(hand,(0,.077,.041)),.048,pad,.043)
    panel(.081,1.454,.298,.078,.099,.321,boot)
    panel(.115,1.456,.14,.088,.108,.216,pad)
    panel(.076,1.444,.39,.052,.191,.074,black)
    band((.075,1.466,.407),(.075,1.466,.672),.043,pad,.036)
    for i in range(8):panel(.075,1.508,.43+i*.029,.065,.016,.018,black)
    band((.075,1.466,.66),(.075,1.466,.841),.016,black)
    band((.075,1.466,.788),(.075,1.466,.849),.023,metal)
    panel(.075,1.511,.318,.061,.042,.127,pad)
    band((.075,1.546,.247),(.075,1.546,.395),.039,black,n=14)
    band((.075,1.546,.392),(.075,1.546,.397),.03,(.26,.43,.48),n=14)
    for i in range(10):
        band((.035,1.454,.431+i*.023),(.116,1.454,.431+i*.023),.006,boot,n=8)
    for s in (-1,1):
        for k in range(4):
            x=(-.01 if s<0 else .109)
            z=(.548 if s<0 else .303)
            y=(1.41 if s<0 else 1.36)+k*.015
            band((x-.027,y,z),(x+.038,y,z+.03),.012,boot,n=8)
        for k in range(3):
            band((s*.128,1.421-k*.022,.18),(s*.144,1.411-k*.022,.18),.006,tan,n=8)
    for side in (-1,1):
        panel(.081+side*.04,1.477,.315,.007,.024,.139,metal)
        panel(.081+side*.044,1.477,.317,.005,.014,.134,black)
        panel(.081+side*.045,1.441,.292,.007,.009,.054,web)
        for z in (.234,.342,.417):
            band((.081+side*.041,1.452,z),(.081+side*.048,1.452,z),.006,metal,n=6)
        for k in range(4):
            panel(.075+side*.041,1.475,.458+k*.052,.006,.02,.035,black,.003)
        for k in range(4):
            panel(.076+side*.027,1.384,.362+k*.016,.004,.083,.005,pad,.001)
    for z in (.273,.356):
        band((.075,1.546,z),(.075,1.546,z+.019),.044,pad,n=12)
    band((.075,1.551,.33),(.075,1.597,.33),.017,black,n=12)
    band((.075,1.592,.33),(.075,1.601,.33),.018,metal,n=12)
    for k in range(4):band((.075,1.466,.692+k*.025),(.075,1.466,.702+k*.025),.02,pad)
    # Hood, ear protection, goggles, ballistic helmet and mounting plate.
    g.model=31
    loft([(1.452,.075,.075,0,.083),(1.535,.084,.085,0,.104),
          (1.561,.083,.09,0,.124),(1.613,.102,.119,0,.119),(1.72,.11,.122,0,.109),
          (1.804,.08,.096,0,.105)],boot,16,CAST)
    loft([(1.685,.134,.155,0,.105),(1.744,.139,.164,0,.105),
          (1.785,.115,.131,0,.094),(1.824,.056,.075,0,.089),(1.83,.012,.028,0,.089)],web,18)
    loft([(1.68,.136,.16,0,.11),(1.699,.14,.164,0,.111)],pad,16,CAST)
    panel(0,1.733,.268,.065,.069,.023,boot)
    panel(0,1.737,.28,.036,.035,.014,metal)
    for s in (-1,1):
        band((.093*s,1.641,.096),(.14*s,1.641,.096),.058,pad,.049,12)
        band((.138*s,1.64,.096),(.146*s,1.64,.096),.042,boot)
        band((.146*s,1.64,.096),(.15*s,1.64,.096),.036,web,n=12)
        band((.15*s,1.64,.096),(.153*s,1.64,.096),.02,pad,n=12)
        band((.151*s,1.64,.045),(.151*s,1.64,.142),.004,boot,n=6)
        band((.15*s,1.639,.096),(.137*s,1.735,.081),.008,pad,n=8)
        band((.126*s,1.722,.038),(.126*s,1.72,.18),.018,pad,.021,8)
        band((.139*s,1.724,.038),(.141*s,1.724,.18),.006,web,n=6)
        for j in range(4):
            band((.124*s,1.718,.055+.033*j),(.147*s,1.718,.055+.033*j),.006,black,n=6)
        band((.014*s,1.657,.237),(.091*s,1.657,.191),.046,black,.038)
        # Continuous curved lens with a cool horizon and warm reflected sky.
        for j in range(6):
            def lens(k,l):
                u=k/6
                v=l/4
                return (s*(.006+.089*u),1.627+.062*v+.005*u,.284-.044*u-.015*u*u-.01*(2*v-1)**2)
            hues=[(.082,.10,.118),(.132,.169,.192),(.63,.457,.29),(.34,.48,.54),(.14,.20,.27)]
            for l in range(4):
                g.quad(WHITE,[lens(j,l),lens(j+1,l),lens(j+1,l+1),lens(j,l+1)],
                       [hues[l]]*2+[hues[l+1]]*2,[(0,0)]*4)
        band((.017*s,1.67,.276),(.076*s,1.67,.247),.003,(.75,.78,.74),.002,6)
        band((.014*s,1.633,.247),(.086*s,1.633,.215),.009,pad,.008,8)
        band((.015*s,1.682,.255),(.09*s,1.682,.213),.009,black,.009,8)
        band((.018*s,1.789,.02),(.036*s,1.779,.204),.011,pad,.009,8)
    band((-.127,1.617,.095),(-.072,1.558,.247),.006,black,n=6)
    band((-.072,1.558,.247),(-.032,1.568,.252),.012,pad,n=8)
    for s in (-1,1):
        for k in range(4):
            band((.111*s,1.736,.046+.032*k),(.139*s,1.736,.046+.032*k),.011,black,n=8)
        band((.079*s,1.644,.18),(.099*s,1.554,.144),.013,web)
        band((.099*s,1.554,.144),(.035*s,1.574,.228),.013,web)
    for s in (-1,1):
        g.model=32 if s<0 else 34
        x=s*.112
        loft([(.469,.073,.077,x,.018),(.523,.096,.092,x,.026),(.559,.089,.092,x,.024),
              (.613,.105,.118,x,.017),(.734,.108,.126,x,.01),(.822,.119,.124,x,0),
              (.908,.096,.102,x,0)],cloth,10)
        panel(x+s*.092,.698,0,.071,.168,.148,web)
        panel(x+s*.122,.756,0,.026,.049,.147,pad)
        g.model+=1
        loft([(.106,.066,.071,x,-.036),(.192,.078,.08,x,-.026),(.216,.068,.07,x,-.021),
              (.312,.085,.092,x,-.018),(.398,.082,.079,x,-.002),(.515,.091,.092,x,.021)],cloth,10)
        band((x,.384,.003),(x,.404,.003),.088,pad)
        band((x,.412,.086),(x,.532,.101),.065,boot,.076)
        panel(x,.472,.158,.089,.088,.032,pad,.013)
        loft([(.009,.079,.153,x,.02),(.066,.082,.154,x,.022),(.096,.074,.139,x,.023),
              (.15,.069,.092,x,-.019),(.209,.069,.072,x,-.036)],boot,12,CAST)
        loft([(.004,.081,.155,x,.024),(.038,.084,.156,x,.024)],black,12,CAST)
        for i in range(4):panel(x,.093+i*.02,.102-i*.018,.094,.014,.025,pad)
    g.model=36
    for i in range(20):
        def p(j):return (.36*sin(j*pi/10),.011,.23*cos(j*pi/10))
        g.face([(0,.011,0),p(i),p(i+1),(0,.011,0)],(.145,.141,.132),WHITE)
    g.model=37
    for i in range(7):
        band((.075,1.466,.85),(.075+.04*sin(i*8),1.466+.043*cos(i*8),.995),.018,(7,3,.8),.001,6)
