"""Original 86 cm carbine, 30 mm reflex sight, range plates and first-person arms."""
from geometry import box, tube, face, CAST, WHITE, RUST, mul, add, sin, cos, pi
import geometry as g

oxide=(.24,.248,.239)
steel=(.39,.395,.38)
rubber=(.083,.085,.089)
rim=(.62,.63,.625)
tan=(.69,.55,.37)
brass=(1.34,.83,.26)

def block(x,y,z,w,h,d,c=oxide,b=.002):
    box(x,y,z,w,h,d,c,9,.21,b)

def rod(a,b,r,c,segments=16,r2=None,caps=True):
    tube(a,b,r,c,10 if g.model in (4,107,108) else 9,segments,r2,.21,caps)

def sleeve(x,y,z,end,r,t,c):
    rod((x,y,z),(x,y,end),r,c,48,caps=False)
    rod((x,y,z),(x,y,end),r-t,rubber,48,caps=False)
    for plane in (z,end):
        def p(i,radius):return (x+cos(i*pi/24)*radius,y+sin(i*pi/24)*radius,plane)
        for i in range(48):
            face([p(i,r),p(i+1,r),p(i+1,r-t),p(i,r-t)],c,9,.12,(0,0,-1))

def carbine(kind=0):
    g.model=(2,20,21)[kind]
    tan=((.69,.55,.37),(.32,.395,.426),(.52,.535,.37))[kind]
    rod((0,-.013,.018),(0,-.013,.232),.031,oxide,24,.023)
    block(0,.001,.131,.066,.037,.163,rubber,.009)
    for i in range(5):block(0,.019,.082+i*.017,.055,.003,.008,steel)
    for z,r,c in [(.203,.032,steel),(.215,.032,rubber),(.228,.03,oxide),(.237,.032,steel)]:
        rod((0,0,z),(0,0,z+.011),r,c,32)
    block(0,-.018,.347,.058,.068,.228,tan,.007)
    rod((0,.006,.234),(0,.006,.487),.033,tan,12)
    block(0,.014,.366,.066,.038,.245,tan,.004)
    block(0,-.061,.308,.038,.095,.049,rubber,.009)
    block(0,-.065,.421,.047,.097,.067,steel)
    for s in (-1,1):
        block(.033*s,.009,.318,.004,.018,.131,rubber)
        block(.036*s,.011,.321,.003,.009,.118,oxide)
        block(.034*s,-.013,.43,.005,.021,.063,oxide)
        for i in range(8):block(.037*s,-.012,.405+i*.007,.002,.013,.003,steel)
        for z,y in ((.264,-.019),(.318,-.03),(.382,-.033),(.472,.009),(.47,-.035)):
            rod((.029*s,y,z),(.035*s,y,z),.005,steel)
            rod((.035*s,y,z),(.0355*s,y,z),.0025,rubber,6)
        rod((.03*s,.014,.27),(.066*s,.016,.258),.007,oxide,12,.011)
        for k in range(7):
            block(s*(.041+.003*k),.016,.246+.001*(6-k),.002,.013,.003,steel)
    # Free-floating handguard, accessory rails, gas block, compensator.
    rod((0,.008,.485),(0,.008,.704),.036,oxide,12)
    for i in range(15):
        z=.492+.014*i
        for s in (-1,1):
            block(s*.034,.013,z,.009,.029,.009,steel)
            block(s*.028,.026,z,.003,.006,.009,rubber)
        block(0,-.028,z,.031,.009,.009,steel)
    rod((0,.005,.7),(0,.005,.824),.011,steel,24)
    for z in (.704,.715,.788,.81,.828,.836):rod((0,.005,z),(0,.005,z+.008),.016,rubber)
    sleeve(0,.005,.841,.861,.015,.007,steel)
    block(0,.036,.47,.03,.012,.455,rubber)
    for i in range(45):
        z=.248+.01*i
        block(0,.045,z,.035,.007,.006,steel,.001)
        block(0,.0485,z-.002,.032,.001,.001,rim)
    if kind==1:
        block(0,.054,.363,.067,.017,.089,oxide)
        block(0,.067,.363,.072,.016,.05,steel)
        for side in (-1,1):
            block(side*.034,.1,.369,.008,.072,.044,oxide)
            rod((.03*side,.107,.342),(.03*side,.115,.342),.0017,brass,6)
            rod((side*.032,.134,.369),(side*.018,.145,.369),.007,steel)
        block(0,.144,.369,.043,.01,.042,oxide)
        for i in range(8):block(.006*i-.021,.063,.335,.002,.003,.003,brass)
        rod((0,.005,.685),(0,.005,.79),.028,rubber,24)
        for k in range(6):rod((0,.005,.699+.015*k),(0,.005,.702+.015*k),.029,steel)
    elif kind==2:
        block(0,.052,.358,.059,.022,.231,steel)
        for z in (.29,.428):
            block(0,.056,z,.064,.021,.032,oxide)
            sleeve(0,.099,z-.014,z+.014,.049,.009,steel)
        sleeve(0,.099,.19,.46,.046,.003,oxide)
        sleeve(0,.099,.184,.236,.05,.006,rubber)
        sleeve(0,.099,.183,.185,.049,.006,steel)
        for i in range(48):
            x=.05*sin(i*pi/24);y=.099+.05*cos(i*pi/24)
            rod((x,y,.193),(x,y,.23),.0025,steel,8)
        for i in range(8):
            rod((0,.145+.005*i,.358),(0,.148+.005*i,.358),.021,steel if i%2 else rubber,24)
        rod((0,.005,.8),(0,.005,.998),.024,oxide,32)
        for z in (.803,.81,.953,.978):rod((0,.005,z),(0,.005,z+.006),.026,steel,24)
    else:
        # Optic, rear ring, windage controls, clamping hardware.
        block(0,.052,.341,.062,.019,.105,oxide,.005)
        block(0,.064,.339,.045,.02,.08,steel,.005)
        y=.099
        for z,e,r,t,c in ((.285,.374,.036,.006,oxide),(.278,.288,.038,.009,rubber),(.276,.279,.037,.007,steel),
                           (.275,.276,.035,.004,oxide),(.283,.285,.0385,.003,rim),(.365,.376,.038,.006,steel)):
            sleeve(0,y,z,e,r,t,c)
        for i in range(64):
            x=.037*sin(i*pi/32); h=.037*cos(i*pi/32)
            rod((x,y+h,.292),(x,y+h,.312),.0014,steel,6)
        for k in range(3):
            v=.132+.004*k
            rod((0,v,.34),(0,v+.004,.34),.014,steel if k==1 else rubber,24)
        for s in (-1,1):
            rod((.031*s,y,.335),(.045*s,y,.335),.013,steel,24)
            rod((.045*s,y,.335),(.048*s,y,.335),.011,rubber,24)
            for i in range(4):block((.038+i*.002)*s,.099,.3215,.0009,.006,.002,rubber)
            for z in (.311,.365):
                rod((.028*s,.053,z),(.038*s,.053,z),.007,rubber,12)
                rod((.038*s,.053,z),(.04*s,.053,z),.004,steel,6)
        block(0,.055,.287,.028,.007,.001,rubber)
        for i in range(6):box(-.009+i*.003,.055,.286,.001,.003,.001,brass)
        # Front sight with protective ears.
        block(0,.055,.687,.036,.017,.024)
        for s in (-1,1):rod((.013*s,.051,.687),(.017*s,.086,.687),.003,steel)
        rod((0,.05,.687),(0,.079,.687),.004,rubber,12,.002)
        box(0,.078,.684,.003,.004,.002,brass)
        # Witness marks on the etched focus ring and receiver.
        for i in range(13):
            a=(i-6)*.104
            def pos(r):return (-r*sin(a),.099+r*cos(a),.2746)
            rod(pos(.0317),pos(.0348 if i%3==0 else .0332),.00032,(2.,1.8,1.5),6)
        for i in range(3):
            block(-.0296,-.026-.004*i,.365,.001,.0017,.024-.006*i,(1.8,1.7,1.48))
        block(-.03,-.036,.365,.002,.003,.012,(2,.41,.13))
    if kind==1:
        for (model,mat),vertices in g.parts.items():
            if model==20:
                for j,(x,y,z,*rest) in enumerate(vertices):
                    vertices[j]=(x,y,.47+(z-.47)*.595 if z>.47 else z,*rest)
    if kind:return
    g.model=3
    block(0,-.14,.431,.039,.14,.069,oxide,.007)
    block(0,-.208,.431,.045,.012,.074,rubber)
    for i in range(6):block(0,-.139,.405+.01*i,.041,.108,.004,rubber)
    g.model=4
    # Forearm with folds, glove, separate finger segments and thumb.
    cloth=(.42,.385,.30)
    a=(-.28,-.262,.12); b=(-.104,-.055,.474)
    def wrist(t):return add(a,mul(g.sub(b,a),t))
    # Joined cross sections avoid overlapping cuffs and the old hard seams.
    axis=g.norm(g.sub(b,a))
    side=g.norm(g.cross(axis,(0,1,0)))
    up=g.cross(axis,side)
    rings=[]
    for k in range(19):
        t=k/20
        ring=[]
        for i in range(21):
            theta=2*pi*i/20
            n=add(mul(side,cos(theta)),mul(up,sin(theta)))
            f=.0045*sin(2.62*k+2.7*sin(theta))+.0025*cos(k*1.52-3*theta)
            v=add(wrist(t+.012*sin(theta*2+k*.6)),mul(n,.079-.025*t+f))
            ring.append((v,g.light(mul(cloth,1+f*32),n),(i/20,t)))
        rings.append(ring)
    for k in range(18):
        for i in range(20):
            q=[rings[k][i],rings[k+1][i],rings[k+1][i+1],rings[k][i+1]]
            g.quad(8,*zip(*q))
    rod(wrist(.83),wrist(1.03),.064,rubber,24,.051)
    for k in range(3):
        t=.852+k*.058
        rod(wrist(t),wrist(t+.032),.064-k*.003,oxide,24,.062-k*.003)
    for i in range(2):
        rod(wrist(.84+i*.129),wrist(.847+i*.129),.065-i*.007,cloth,24)
    for k in range(3):
        rod((-.119+.01*k,-.004,.475+.009*k),(-.081+.008*k,-.008,.498+.009*k),.005,cloth,8)
    for i in range(18):
        t=i/22
        rod(add(wrist(t),(-.036,.048,-.008)),add(wrist(t+.027),(-.036,.048,-.008)),.0016,tan,6)
    rod(b,(-.044,-.029,.56),.05,oxide,18,.041)
    for k in range(4):
        z=.548+k*.022
        p=(-.061,-.013,z); q=(.007,-.048,z); r=(.044,-.022,z)
        rod(p,q,.017,oxide,12,.012)
        rod(q,r,.012,rubber,12,.011)
        rod(r,(.043,.005,z),.011,oxide,12,.008)
        rod((-.071,-.011,z),(-.057,-.027,z),.011,steel,12,.008)
    rod((-.079,-.04,.5),(-.065,.019,.536),.023,rubber,16,.017)
    rod((-.065,.019,.536),(-.049,.031,.582),.018,oxide,16,.015)
    rod((-.049,.031,.582),(-.033,.031,.6),.015,rubber,16,.009)
    rod((-.072,.024,.539),(-.059,.038,.57),.009,steel,12,.007)
    # Raised knuckle guards, contrasting topstitching and leather edging.
    for i in range(4):
        z=.532+.022*i
        rod((-.082+.005*i,-.003,z),(-.067+.005*i,.003,z+.009),.010,rubber,8,.009)
        for j in range(3):
            p=(-.086+.005*i+.006*j,-.001+.003*j,z+.005*j)
            rod(p,add(p,(.004,.002,.003)),.001,(.55,.47,.33),4)
    for i in range(5):
        a=(-.08+.005*i,.018+.003*i,.533+.008*i)
        rod(a,add(a,(-.003,.009,.006)),.0025,rubber,6)
    # Stock and lower grip visible in the full-length armory preview.
    g.model=24
    block(0,-.045,.023,.064,.148,.025,rubber,.006)
    block(0,-.039,.061,.061,.089,.065,oxide,.009)
    rod((0,-.092,.047),(0,-.035,.188),.018,steel,10)
    rod((0,-.065,.316),(0,-.17,.273),.023,rubber,12,.028)
    for i in range(6):
        block(0,-.106-.012*i,.299-.005*i,.049,.004,.046,steel)
    block(0,-.173,.272,.054,.009,.061,oxide)
    block(0,-.093,.361,.024,.009,.087,oxide)
    block(0,-.069,.343,.012,.026,.008,rubber)
    # Scope reflection at oblique viewing angles, clear opening in ADS.
    for model,z,r in ((22,.277,.0294),(23,.184,.042)):
        g.model=model
        def point(i,t):
            a=pi*i/20
            x,y=t*cos(a),t*sin(a)
            col=g.tint((.40,.53,.575),(.92-.48*t*t,1-.59*t*t,1-.55*t*t))
            return (x*r,.099+y*r,z),col,(.68+x*.136,.484-y*.14)
        for k in range(4):
            for i in range(40):
                q=[point(i,k/4),point(i+1,k/4),point(i+1,(k+1)/4),point(i,(k+1)/4)]
                g.quad(g.SKY,*zip(*q))
    g.model=5
    from random import Random
    rnd=Random(1706)
    for i in range(38):
        x=rnd.uniform(-.041,.041); h=rnd.uniform(-.05,.05)
        end=.91+rnd.random()*.15
        tube((0,.005,.853),(x,.005+h,end),.006,(3.7,1.2,.19),segments=6,r2=.0002)
    tube((0,.005,.855),(0,.005,1.01),.019,(5,4,2),segments=12,r2=.001)
def targets():
    g.model=6
    tube((0,0,0),(0,1.4,0),.035,steel)
    box(0,.032,0,.62,.064,.32,oxide,CAST,.4,.04)
    for s in (-1,1):tube((s*.286,.045,0),(0,.46,0),.022,steel)
    g.model=7
    profile=[(-.23,.86),(-.32,1.46),(-.232,1.55),(-.135,1.56),(-.135,1.795),(-.085,1.85)]
    profile+=[(-x,y) for x,y in reversed(profile)]
    for i,(x,y) in enumerate(profile):
        u,v=profile[i-1]
        face([(x,y,-.031),(u,v,-.031),(u,v,.031),(x,y,.031)],steel)
        for s in (-1,1):
            face([(x,y,s*.031),(u,v,s*.031),(0,1.37,s*.031),(x,y,s*.031)],(1.2,1.24,1.21),CAST,.67,(0,0,s))
    for y,r in [(1.26,.214),(1.691,.089)]:
        for i in range(4):
            t=.033+.003*i
            tube((0,y,-t),(0,y,t),r*(1-.235*i),[(.15,.16,.17),(1.6,1.45,1.19),(.17,.18,.18),(2.1,.42,.12)][i],segments=32)
    g.model=8
    for i in range(12):
        a=i*pi/6
        tube((0,0,0),(.18*sin(a),.18*cos(a),.14*sin(3*a)),.006,(4,2,.56),segments=4,r2=.001)

def interface():
    # Unit quad in screen space, transformed in pixels by the shared HUD.
    g.model=9
    g.quad(WHITE,[(0,0,0),(1,0,0),(1,1,0),(0,1,0)],[(1,1,1)]*4,[(0,0)]*4)
    for i,mask in enumerate((0x3f,6,0x5b,0x4f,0x66,0x6d,0x7d,7,0x7f,0x6f)):
        g.model=10+i
        for bit,(x,y,w,h) in enumerate(((1,0,12,3),(11,1,3,11),(11,13,3,11),(1,22,12,3),(0,13,3,11),(0,1,3,11),(1,11,12,3))):
            if mask & (1<<bit):
                g.quad(WHITE,[(a/14,b/25,0) for a,b in [(x,y),(x+w,y),(x+w,y+h),(x,y+h)]],[(1,1,1)]*4,[(0,0)]*4)

def support():
    # Three distinct upper assemblies. The shared sleeve uses the same grip datum.
    for model,coat in [(70,(.47,.37,.27)),(71,(.38,.43,.285)),(72,(.31,.405,.48))]:
        g.model=model
        block(0,-.013,.16,.054,.064,.244,oxide,.009)
        block(0,-.006,.32,.073,.079,.218,coat,.009)
        block(0,-.062,.302,.048,.095,.061,rubber,.01)
        for side in (-1,1):
            block(.037*side,.004,.334,.005,.038,.15,steel)
            for i in range(4):
                z=.26+i*.047
                rod((side*.038,.006,z),(side*.042,.006,z),.0058,oxide,12)
                rod((side*.042,.006,z),(side*.043,.006,z),.0025,rim,6)
            block(.04*side,-.025,.375,.004,.007,.063,rubber)
        block(0,.035,.339,.052,.011,.197,rubber)
        for i in range(19):block(0,.044,.252+.01*i,.045,.009,.006,steel)
        # Receiver pins, rail stops, trigger guard and textured grip.
        for side in (-1,1):
            for i in range(13):
                block(side*.024,-.042-i*.0046,.305,.002,.002,.043,oxide,.0004)
            for i in range(6):
                z=.26+.028*i
                block(side*.033,.024,z,.011,.014,.017,rubber)
                rod((side*.038,.024,z),(side*.041,.024,z),.0053,steel,16)
                rod((side*.041,.024,z),(side*.0415,.024,z),.0032,rubber,6)
            rod((side*.012,-.087,.327),(side*.012,-.087,.381),.004,steel)
            rod((side*.012,-.087,.381),(side*.012,-.043,.39),.004,steel)
        rod((0,-.046,.361),(0,-.071,.35),.005,steel)
        rod((0,-.071,.35),(0,-.077,.355),.005,steel)
        # Recessed cross bolts and captive thumbwheel below the sight.
        for side in (-1,1):
            for z in (.274,.32):
                rod((0,.048,z),(side*.034,.048,z),.007,oxide,20)
                rod((side*.034,.048,z),(side*.036,.048,z),.005,steel,20)
                rod((side*.036,.048,z),(side*.0365,.048,z),.003,rubber,6)
        rod((-.023,.058,.301),(-.057,.058,.301),.014,oxide,32)
        rod((-.057,.058,.301),(-.058,.058,.301),.009,rim,28)
        rod((-.058,.058,.301),(-.059,.058,.301),.006,rubber,6)
        for i in range(24):
            y=.058+.014*sin(i*pi/12)
            z=.301+.014*cos(i*pi/12)
            rod((-.056,y,z),(-.043,y,z),.001,steel,6)
        if model==70:
            # Tubular magazine, ventilated rib, brass bead, spare shells and ghost ring.
            rod((0,.009,.41),(0,.009,.951),.022,steel,28)
            rod((0,-.03,.403),(0,-.03,.821),.019,oxide,24)
            for z in (.458,.773,.815,.929):
                rod((0,.009,z),(0,.009,z+.014),.024,oxide,24)
            block(0,.036,.69,.018,.012,.51,oxide)
            for k in range(13):block(0,.029,.455+.039*k,.019,.012,.012,rubber)
            sleeve(0,.009,.949,.963,.023,.005,oxide)
            block(0,.064,.289,.019,.049,.036,steel)
            sleeve(0,.099,.272,.302,.024,.004,rubber)
            block(0,.066,.895,.009,.048,.015,steel)
            rod((0,.094,.89),(0,.094,.905),.004,brass,12)
            sleeve(0,.099,.269,.273,.0248,.002,steel)
            for i in range(5):
                z=.288+.026*i
                rod((-.058,.034,z),(-.058,.0346,z),.008,oxide,20)
                rod((-.058,.0346,z),(-.058,.035,z),.0048,rim,20)
                rod((-.058,.035,z),(-.058,.0354,z),.0016,rubber,10)
            block(-.047,.001,.34,.02,.041,.148,oxide)
            for i in range(5):
                z=.288+.026*i
                rod((-.058,-.03,z),(-.058,.026,z),.012,(.81,.135,.078))
                rod((-.058,.022,z),(-.058,.034,z),.0127,brass)
            g.model=73
            rod((0,-.017,.53),(0,-.017,.739),.039,(.5,.27,.11),14)
            for i in range(14):
                z=.538+.013*i
                rod((0,-.017,z),(0,-.017,z+.004),.04,rubber,14)
        elif model==71:
            # Belt-fed gun with ammunition box and folding carry handle.
            block(0,-.008,.454,.102,.107,.253,coat,.014)
            block(0,.032,.395,.116,.031,.247,oxide,.007)
            block(0,.056,.355,.076,.027,.154,steel)
            for s in (-1,1):
                block(.042*s,.097,.38,.008,.072,.062,oxide)
                block(.042*s,.127,.38,.012,.015,.072,steel)
            rod((0,.003,.55),(0,.003,1.023),.019,steel,26)
            for i in range(23):
                z=.556+.011*i
                rod((0,.003,z),(0,.003,z+.007),.035,oxide,14)
            for s in (-1,1):
                rod((s*.047,.018,.515),(s*.047,.135,.59),.006,steel)
                rod((s*.025,-.025,.806),(s*.044,-.061,.61),.007,oxide)
            rod((-.051,.135,.59),(.051,.135,.59),.014,rubber,18)
            sleeve(0,.003,.97,1.031,.026,.008,oxide)
            block(0,.05,.79,.012,.087,.024,oxide)
            block(0,.098,.79,.006,.009,.013,brass)
            for i in range(12):
                block(0,.049,.443+i*.008,.094,.008,.004,steel,.001)
            for s in (-1,1):
                for i in range(3):
                    y=.076+i*.023
                    rod((s*.042,y,.349),(s*.042,y,.346),.0052,rim,14)
                    rod((s*.042,y,.346),(s*.042,y,.345),.003,oxide,6)
                block(s*.042,.114,.345,.003,.014,.003,brass)
            g.model=74
            block(-.022,-.122,.451,.16,.146,.119,coat,.009)
            for i in range(3):block(-.022,-.068-.051*i,.451,.164,.009,.126,steel)
            for i in range(10):
                a=i*.185
                x=-.048-.071*sin(a)
                y=.013-.071*(1-cos(a))
                rod((x,y,.325),(x,y,.397),.0076,brass,12)
                rod((x,y,.359),(x,y,.368),.0086,oxide,12)
                rod((x,y,.397),(x,y,.421),.0074,(.84,.47,.23),10,.001)
        else:
            # Burst carbine, broad shielded prism with open centre and short shroud.
            block(0,-.036,.429,.066,.11,.08,steel,.007)
            block(0,.008,.567,.076,.076,.298,coat,.013)
            rod((0,.006,.684),(0,.006,.868),.026,rubber,24)
            for j in range(9):
                z=.729+j*.014
                rod((0,.006,z),(0,.006,z+.008),.028,steel,22)
            for s in (-1,1):
                for i in range(12):
                    z=.484+i*.018
                    block(.037*s,.011,z,.005,.017,.013,rubber)
                    block(.028*s,.043,z,.011,.004,.009,steel)
                block(s*.042,.099,.328,.013,.087,.066,oxide,.004)
                rod((s*.041,.143,.326),(s*.024,.16,.326),.009,steel)
                block(s*.041,.129,.29,.006,.007,.006,brass)
                rod((s*.042,.082,.342),(s*.062,.082,.342),.015,oxide)
            block(0,.159,.326,.057,.016,.067,oxide)
            block(0,.056,.336,.093,.017,.115,steel)
            for i in range(8):block(-.026+i*.007,.059,.276,.003,.005,.004,brass)
            for s in (-1,1):
                for i in range(7):
                    y=.071+i*.01
                    block(s*.042,y,.294,.014,.004,.005,steel,.001)
                for y in (.072,.145):
                    rod((s*.042,y,.294),(s*.042,y,.291),.005,steel,18)
                    rod((s*.042,y,.291),(s*.042,y,.29),.003,rubber,6)
                rod((s*.031,.151,.293),(s*.031,.151,.289),.004,rim,14)
            g.model=75
            block(0,-.128,.428,.054,.137,.071,oxide,.008)
            for i in range(6):block(0,-.132,.4+.011*i,.056,.086,.005,steel)
            block(0,-.2,.428,.063,.021,.079,rubber)
    # Ejected brass and spent red shell, in camera space.
    for model,length,r in ((76,.043,.005),(77,.066,.011)):
        g.model=model
        rod((0,0,0),(0,0,length),r,brass if model==76 else (.78,.09,.04))
        rod((0,0,0),(0,0,.009),r*1.11,brass)
        rod((0,0,length),(0,0,length+.001),r*.79,rubber)
