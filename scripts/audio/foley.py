"""Render the variation bank used by the mixer.

Source takes in assets/sound are CC0 recordings (see CREDITS.md). They are cut
into events, then layered with physical modelling: damped modes for metal and
wood, dense grains for gravel and snow, shaped pressure pulses for muzzle blast.
Everything is seeded, so the bank can be rebuilt from this file alone:

    python3 scripts/audio/foley.py

Any file of assets/sound/bank can be replaced by a mono 16-bit recording at
48000 or 24000 Hz. Files named <event>_<n>.wav are alternate takes of an event.
"""
from pathlib import Path
import sys
import wave
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
BANK=ROOT/'assets/sound/bank'
SR=48000
rng=np.random.default_rng(3600)
u=rng.uniform

def source(name,a=0,b=None):
    with wave.open(str(ROOT/'assets/sound'/(name+'.wav'))) as w:
        x=np.frombuffer(w.readframes(w.getnframes()),'<i2')/32768
    return x[int(a*SR):None if b is None else int(b*SR)].copy()

def n(t):return int(t*SR)
def spectrum(x,shape):
    """Multiply by a magnitude curve given as (Hz, dB) points, log-frequency."""
    size=1<<int(np.ceil(np.log2(len(x)+4096)))
    f=np.maximum(np.fft.rfftfreq(size,1/SR),1)
    hz,db=zip(*shape)
    g=10**(np.interp(np.log(f),np.log(hz),db)/20)
    return np.fft.irfft(np.fft.rfft(x,size)*g,size)[:len(x)]
def band(x,lo,hi,slope=24):
    return spectrum(x,[(lo/4,-slope*2),(lo,0),(hi,0),(min(hi*4,95000),-slope*2)])
def noise(t):return rng.normal(0,1,n(t))
def hiss(t,lo,hi,slope=24):
    """Band of noise at unit RMS, whatever its width."""
    x=band(noise(t),lo,hi,slope)
    return x/np.sqrt(np.mean(x*x))
def decay(t,tau,attack=.0004):
    x=np.arange(n(t))/SR
    return np.exp(-x/tau)*np.minimum(1,x/attack)
def add(x,y,at=0,gain=1):
    i=max(0,n(at))
    if i>=len(x):return x
    m=min(len(y),len(x)-i)
    x[i:i+m]+=gain*y[:m]
    return x
def stretch(x,rate):
    """Change speed and pitch together, like a different strike."""
    return np.interp(np.arange(int(len(x)/rate))*rate,np.arange(len(x)),x)
def modes(t,table,jitter=.04,bright=1):
    x=np.zeros(n(t))
    s=np.arange(n(t))/SR
    for hz,tau,g in table:
        f=hz*(1+u(-jitter,jitter))
        if f<20000:x+=g*u(.65,1.3)*bright**(f/4000)*np.sin(2*np.pi*f*s+u(0,6.3))*np.exp(-s/(tau*u(.8,1.2)))
    return x*np.minimum(1,s/.0002)
def fade(x,out=.02,into=0):
    k=min(n(out),len(x));x[-k:]*=np.cos(np.linspace(0,np.pi/2,k))**2
    if into:
        k=n(into);x[:k]*=np.linspace(0,1,k)
    return x
def level(x,peak,drive=0):
    x=x-np.mean(x)
    x=x/np.max(abs(x))
    if drive:x=np.tanh(x*drive)/np.tanh(drive)
    return x*peak
def envelope_trim(x,floor=.0016):
    """Drop inaudible samples at the end, then fade."""
    e=np.maximum.accumulate(abs(x[::-1]))[::-1]
    stop=max(n(.03),int(np.sum(e>floor*np.max(abs(x)))))
    return fade(x[:stop],min(.05,stop/SR*.3))
expected=set()
def save(name,x,rate=SR,trim=True):
    if trim:x=envelope_trim(spectrum(x,[(10,-36),(34,-6),(55,0)]))
    else:x=np.fft.irfft(np.fft.rfft(x)*np.clip(np.fft.rfftfreq(len(x),1/SR)/55,0,1)**2,len(x))
    if rate==SR//2:
        x=spectrum(x,[(9500,0),(11500,-70),(24000,-110)])[::2]
    x=np.clip(np.round(x*32767),-32767,32767).astype('<i2')
    with wave.open(str(BANK/(name+'.wav')),'wb') as w:
        w.setnchannels(1);w.setsampwidth(2);w.setframerate(rate)
        w.writeframes(x.tobytes())
    expected.add(name+'.wav')

# Cut the recordings into single events.
TAKE={'mag_out':source('magazine',.215,.36),'mag_in':source('magazine',1.00,1.14),
      'bolt':source('magazine',1.155,1.40),'blast':source('report',0,.65),
      'click':source('selector',.028,.13)}
STEP=[source('left'),source('right')]

# ------------------------------------------------------------------ mechanisms
def metal(t=.16,size=1.,ring=1.,hard=1.):
    """Steel part hitting a steel stop: contact noise plus short inharmonic modes."""
    table=[(h/size,tau*ring,g) for h,tau,g in
        ((920,.011,.5),(1640,.014,.8),(2470,.012,.9),(3390,.010,.8),(4710,.009,.65),(6230,.007,.5),(8120,.005,.36),(10400,.004,.22))]
    x=modes(t,table,.07)
    x+=hiss(t,1400/size,9000)*decay(t,.0035)*1.5*hard
    x+=hiss(t,240,900)*decay(t,.011)*.8
    return x/np.max(abs(x))
def slide(t,lo=1800,hi=7000,peak=.5):
    s=np.linspace(0,1,n(t))
    e=np.where(s<peak,s/peak,(1-s)/(1-peak))**1.4
    grit=np.clip(1+.5*hiss(t,60,260),.1,3)
    return hiss(t,lo,hi)*e*grit
def cloth(t,lo=500,hi=4200):
    s=np.linspace(0,1,n(t))
    e=np.sin(np.pi*s)**1.5*(1+.6*np.sin(s*u(9,19)+u(0,6)))
    return hiss(t,lo,hi)*e

def mechanisms():
    for i in range(3):
        x=np.zeros(n(.42));add(x,cloth(.2)*.06)
        add(x,metal(.06,1.1,.6),.035,.28)
        add(x,stretch(TAKE['mag_out'],u(.92,1.1)),.05,1.9)
        add(x,slide(.11,900,5200),.085,.10);add(x,cloth(.22,300,2600),.17,.05)
        save(f'mag_out_{i}',level(x,.62))
        x=np.zeros(n(.4));add(x,slide(.07,1100,5200,.8),0,.11)
        add(x,stretch(TAKE['mag_in'],u(.9,1.07)),.055,1)
        add(x,hiss(.12,90,420)*decay(.12,.022),.058,.35)
        add(x,metal(.08,1.5,.5),.06+u(.0,.006),.35)
        save(f'mag_in_{i}',level(x,.80,1.2))
        x=np.zeros(n(.45));add(x,slide(.075,1500,6800,.75),0,.15)
        add(x,metal(.1,1.1,.8),.066,.5)
        add(x,stretch(TAKE['bolt'],u(.94,1.1)),.08,.95)
        add(x,metal(.14,.9,1.1),.112+u(0,.01),.75)
        save(f'bolt_{i}',level(x,.84,1.3))
        # Forend pulled back, then driven home.
        x=np.zeros(n(.62));add(x,slide(.1,700,5200,.8),0,.18)
        add(x,metal(.16,1.45,1.2),.094,.8);add(x,hiss(.1,130,520)*decay(.1,.02),.094,.35)
        gap=u(.2,.225)
        add(x,slide(.085,900,5600,.8),gap,.16)
        add(x,stretch(TAKE['mag_in'],u(.82,.92)),gap+.075,.55)
        add(x,metal(.18,1.2,1),gap+.084,1)
        save(f'pump_{i}',level(x,.84,1.35))
        x=np.zeros(n(.4));add(x,cloth(.3,350,5200),0,.12)
        add(x,metal(.05,.8,.5),u(.06,.1),.12);add(x,metal(.05,1.2,.4),u(.17,.24),.16)
        save(f'swap_{i}',level(x,.36))
    for i in range(4):
        x=np.zeros(n(.3));add(x,slide(.09,900,4200,.6),0,.16)
        add(x,modes(.07,[(640,.009,.7),(1180,.008,.9),(1910,.006,.6),(2900,.005,.4)]),.05,.5)
        add(x,metal(.09,1.25,.6),.105+u(0,.012),.6)
        save(f'shell_{i}',level(x,.62,1.1))
        x=cloth(u(.15,.22),450,u(3000,5200));save(f'cloth_{i}',level(x,.20))
    for i in range(2):
        x=np.zeros(n(.12));add(x,stretch(TAKE['click'],u(1.2,1.4))[:n(.08)],0,.25);add(x,metal(.06,.85,.35),.004,.7)
        save(f'dry_{i}',level(x,.50))
        x=np.zeros(n(.6));add(x,metal(.09,1.2,.7),.01,.5);add(x,slide(.14,700,4200,.6),.05,.14)
        add(x,metal(.22,2.0,1.7),.19,.9);add(x,hiss(.15,120,600)*decay(.15,.03),.19,.35)
        save(f'cover_{i}',level(x,.80,1.2))
        x=np.zeros(n(.75))
        for k in range(15):
            add(x,metal(.05,u(.6,.9),.5),.02+k*.036+u(-.01,.01),u(.1,.4))
        add(x,slide(.5,900,5200,.4),.02,.09)
        save(f'belt_{i}',level(x,.50))
        x=np.zeros(n(.1));add(x,metal(.05,.75,.35),0,.6);save(f'select_{i}',level(x,.34))

# --------------------------------------------------------------------- weapons
def pulse(t,width):
    """Friedlander blast wave."""
    s=np.arange(n(t))/SR/width
    return (1-s)*np.exp(-s)
def shot(punch,width,bark,bright,body,mech,cycle,weight):
    """One cartridge at arm's length. No two takes share phase or balance."""
    t=.62
    x=np.zeros(n(t))
    # Shock front and turbulent gas.
    add(x,pulse(.02,width*u(.9,1.1)),0,1.5)
    gas=hiss(t,380*u(.9,1.1),bright*u(.9,1.12),18)*decay(t,bark*u(.88,1.12),.0002)
    add(x,gas,0,.78)
    add(x,hiss(t,2600,15000)*decay(t,.0052*u(.85,1.2),.0001),0,.55)
    # Recorded cartridge, transposed for the calibre.
    real=stretch(TAKE['blast'],weight*u(.96,1.05))
    k=int(np.argmax(abs(real)>.2))
    real=real[max(0,k-12):]
    add(x,real,0,1.15)
    low=stretch(TAKE["blast"],weight*.5*u(.95,1.06))
    k=int(np.argmax(abs(low)>.2))
    add(x,spectrum(low[max(0,k-20):],[(90,4),(600,0),(2200,-18),(9000,-40)]),.0006,.5)
    # Chest punch: a falling low sine locked to the shock.
    s=np.arange(n(t))/SR
    f=punch*(1+1.5*np.exp(-s/.012))
    add(x,np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-s/body)*np.minimum(1,s/.0011),0,.46)
    add(x,hiss(t,70,260)*decay(t,body*.7,.002),0,.16)
    x=np.tanh(x*1.65)
    # Ground bounce: at 1.5 m the reflection trails the shot by 5 to 8 ms.
    late=spectrum(x,[(300,0),(2500,-7),(9000,-19)])
    y=x.copy();add(y,late,u(.0065,.0085),.36);add(y,late,u(.017,.026),.14)
    # Action cycling, audible from the shooter's position.
    if mech:
        m=np.zeros(n(t))
        add(m,metal(.07,1.1,.5),cycle*.42+u(-.002,.002),.5)
        add(m,metal(.09,.95,.8),cycle+u(-.003,.003),.8)
        add(m,stretch(TAKE['click'],u(1.0,1.25)),cycle+.002,.28)
        y+=mech*spectrum(m,[(700,-5),(2500,0),(9000,0)])
    y=spectrum(y,[(12,-40),(42,-5),(70,0),(250,-1.5),(900,2.5),(2400,0),(6000,-3),(16000,-7)])
    return level(y,.93,1.35)
WEAPONS=[ # punch Hz, pulse s, bark s, brightness Hz, body s, mechanism, cycle s, pitch
    (74,.00042,.034,6200,.060,.20,.052,.80),
    (104,.00030,.024,7200,.036,.24,.036,1.06),
    (56,.00062,.052,5200,.092,.17,.088,.62),
    (49,.00082,.060,3900,.105,0,0,.52),
    (63,.00048,.041,5600,.068,.30,.061,.70),
    (82,.00036,.030,6800,.052,.22,.044,.88)]

def convolve(x,h):
    size=1<<int(np.ceil(np.log2(len(x)+len(h))))
    return np.fft.irfft(np.fft.rfft(x,size)*np.fft.rfft(h,size),size)[:len(h)]
def space(t,taus,echoes,onset):
    """Outdoor impulse response: band-wise decays and discrete reflectors."""
    s=np.arange(n(t))/SR
    h=np.zeros(n(t))
    for (lo,hi),(tau,g) in zip(((45,160),(160,520),(520,1600),(1600,4800),(4800,11000)),taus):
        rough=1+.35*hiss(t,2,14)
        h+=hiss(t,lo,hi)*np.exp(-s/tau)*g*np.clip(rough,.1,3)
    h*=np.clip(s/onset,0,1)**.8
    for at,g,dark in echoes:
        at*=u(.95,1.06);g*=u(.8,1.2)
        burst=noise(.05)*decay(.05,.010)
        add(h,spectrum(burst,[(200,0),(dark,0),(dark*4,-30)]),at,g*3)
    return h
SPACES=[
    # Container yard: hard steel reflectors close by, flutter between stacks.
    (1.5,[(.34,.55),(.32,.85),(.26,1),(.16,.8),(.07,.4)],
     [(.041,.8,4200),(.083,.65,3600),(.137,.6,2900),(.203,.42,2400),(.31,.3,1700),(.46,.2,1300)],.008),
    # Open trenches: earth soaks the treble, a low roll comes back from the tree line.
    (1.9,[(.55,.95),(.45,.95),(.26,.7),(.10,.35),(.03,.12)],
     [(.024,.4,1500),(.29,.35,1100),(.52,.42,900),(.83,.28,700),(1.1,.16,600)],.02),
    # Polar ridge: snow absorbs everything near, the mountain answers late.
    (2.2,[(.6,.8),(.5,.85),(.28,.55),(.09,.22),(.03,.06)],
     [(.018,.22,2600),(.44,.3,1500),(.69,.6,1200),(.98,.42,900),(1.36,.28,650)],.03)]
def weapons():
    takes=[]
    for k,spec in enumerate(WEAPONS):
        for i in range(5):
            x=shot(*spec)
            if i==0:takes.append(x)
            save(f'shot{k}_{i}',x)
    # Reflectors return far less sub-bass than the shooter feels.
    dry=spectrum(takes[0],[(40,-26),(120,-13),(350,-3),(900,0),(5000,0)])
    for k,(t,taus,echoes,onset) in enumerate(SPACES):
        for i in range(3):
            x=convolve(dry,space(t,taus,echoes,onset))
            x[:n(.012)]*=np.linspace(0,1,n(.012))**2
            save(f'tail{k}_{i}',level(x,.80,1.15),24000)
    # Heard from 30 m and beyond: the crack is gone, pressure and echo remain.
    for i in range(5):
        base=takes[(0,4,5,0,2)[i]]
        x=np.zeros(n(1.5));add(x,spectrum(base,[(50,-9),(140,-3),(500,0),(1500,-8),(4000,-24),(9000,-46)]))
        h=space(1.5,[(.34,.8),(.27,1),(.16,.8),(.06,.3),(.02,.06)],[(.06,.5,1500),(.17,.5,1200),(.34,.33,900),(.6,.2,700)],.01)
        tail=convolve(dry,h);add(x,tail/np.max(abs(tail)),0,.55)
        save(f'far_{i}',level(x,.82,1.3),24000)
    for i in range(5):
        # Supersonic round passing the ear: N-wave, then a short torn-air hiss.
        x=np.zeros(n(.30))
        wave_=np.linspace(1,-1,n(.00028))
        add(x,wave_,.001,1.6);add(x,hiss(.1,2500,15000)*decay(.1,.0032,.0001),.001,1)
        s=np.linspace(0,1,n(.22));f0,f1=u(3400,4400),u(1200,1900)
        tone=sum(np.sin(2*np.pi*np.cumsum((f0*(1-s)+f1*s)*(1+.04*q+.02*hiss(.22,8,90)))/SR+q)for q in range(5))/5
        add(x,(tone*.35+hiss(.22,900,5200)*.8)*np.exp(-s*7),.003,.35)
        save(f'whiz_{i}',level(x,.70,1.2))

# --------------------------------------------------------------------- footsteps
def grains(t,count,shape,lo,hi,tau,power=1.6):
    """Independent stones or ice crystals slipping, each one a tiny resonance."""
    x=np.zeros(n(t)+2400)
    when=rng.beta(*shape,count)*t
    size=rng.pareto(power,count)+.18
    size=np.minimum(size/np.mean(size),5)
    for at,g in zip(when,size):
        f=np.exp(u(np.log(lo),np.log(hi)))/(1+.22*g)
        m=n(min(.045,tau*7*(1+.4*g)));s=np.arange(m)/SR
        grain=np.sin(2*np.pi*f*s+u(0,6.3))*np.exp(-s/(tau*(1+.4*g)*u(.6,1.5)))
        grain+=rng.normal(0,.5,m)*np.exp(-s/(tau*.5))
        i=n(at);x[i:i+m]+=grain[:len(x)-i]*g*rng.choice((-1,1))
    return x[:n(t)]
def thud(t,hz,tau,g=1):
    s=np.arange(n(t))/SR
    f=hz*(1+.7*np.exp(-s/.009))*u(.92,1.09)
    return g*(np.sin(2*np.pi*np.cumsum(f)/SR)+.6*hiss(t,hz*.6,hz*2.6))*np.exp(-s/tau)*np.minimum(1,s/.0018)
def concrete(heel):
    x=np.zeros(n(.22))
    take=STEP[rng.integers(2)]
    if heel:
        part=stretch(take[:n(.085)],u(.86,1.12))
        part=fade(part,.045)
        add(x,spectrum(part,[(150,0),(1000,u(-2,2)),(3000,u(-5,1)),(7000,u(-9,-2)),(15000,-20)]),0,.75)
        add(x,thud(.16,u(88,112),.024),0,.24)
        add(x,modes(.05,[(1250,.004,.6),(2150,.003,.5),(3600,.002,.3)],.15),.001,.22)
    else:
        a=u(.05,.12)
        part=fade(stretch(take[n(a):n(a+.16)],u(.88,1.15)),.07,.006)
        add(x,spectrum(part,[(200,-4),(1200,u(-2,2)),(4500,u(-4,2)),(12000,-12)]),0,.9)
        add(x,grains(.13,14,(1.6,3),1800,6500,.0012),0,.10)
        add(x,thud(.1,130,.014),0,.18)
    return x
def gravel(heel):
    t=.26;x=grains(t,150 if heel else 105,(1.3,4.2) if heel else (1.7,3.2),900,6200,.0016)
    x=x/np.max(abs(x))*.75
    x+=hiss(t,350,1700)*decay(t,.035,.004)*.22
    if heel:x+=thud(t,82,.028,.34)
    return x
def mud(heel):
    t=.30;x=np.zeros(n(t))
    if heel:
        x+=thud(t,66,.038,.75)
        x+=hiss(t,180,1300)*decay(t,.028,.005)*.55
    wet=hiss(t,420,2600)*np.clip(1+hiss(t,18,70)*.8,0,4)*decay(t,.045,.012 if heel else .03)
    x+=wet*(.22 if heel else .38)
    # Air pockets closing under the sole, then suction on release.
    for _ in range(rng.integers(5,11)):
        m=n(u(.008,.026));s=np.arange(m)/SR;f=u(330,1150)
        drop=np.sin(2*np.pi*(f*s+f*u(6,18)*s*s))*np.exp(-s/u(.003,.009))*np.minimum(1,s/.0008)
        add(x,drop,u(.01,.15),u(.06,.24))
    return x
def wood(heel):
    t=.30;f=u(.9,1.13)
    x=modes(t,[(h*f,tau,g) for h,tau,g in ((96,.045,1),(171,.036,.9),(262,.028,.7),(418,.02,.5),(655,.014,.34),(1040,.009,.22))],.06)
    x*=.55 if heel else .26
    x+=hiss(t,700,4600)*decay(t,.0075)*(.42 if heel else .3)
    x+=grains(t,24,(1.2,4),1200,5200,.0014)*.04
    if not heel:
        part=fade(stretch(STEP[rng.integers(2)][n(.07):n(.2)],u(.74,.92)),.06,.01)
        add(x,spectrum(part,[(200,0),(1600,-2),(5000,-14)]),0,.22)
    if rng.random()<.4:
        s=np.arange(n(.12))/SR;f0=u(310,520)
        creak=np.sign(np.sin(2*np.pi*np.cumsum(f0*(1+.3*np.sin(s*u(20,40))))/SR))
        add(x,band(creak,500,2600)*np.sin(np.pi*s/.12)**2,.06,.05)
    return x
def snow(heel):
    t=.32;x=grains(t,330 if heel else 230,(1.7,3.4) if heel else (2,2.6),700,4600,.0010,2.6)
    x=x/np.max(abs(x))*.6
    # Cold snow compresses in stick-slip bursts.
    s=np.arange(n(t))/SR
    rate=u(210,330)*(1-.35*s/t)
    gate=np.maximum(0,np.sin(2*np.pi*np.cumsum(rate*(1+.07*hiss(t,30,200)))/SR))**3
    x+=hiss(t,600,3600)*gate*np.sin(np.pi*np.clip(s/t*1.2,0,1))**1.4*.42
    x+=hiss(t,140,640)*decay(t,.06,.016)*(.42 if heel else .2)
    if heel:x+=thud(t,70,.03,.2)
    return x
SURFACES=[('concrete',concrete),('gravel',gravel),('mud',mud),('wood',wood),('snow',snow)]
def equalise(items,rms):
    """Same loudness for every take, with the natural spread of the mixer on top."""
    out=[]
    for x in items:
        x=x-np.mean(x);w=spectrum(x,[(60,-14),(250,-5),(1000,0),(4000,2),(12000,-6)])
        k=np.sqrt(np.mean(w[:n(.12)]**2));out.append(x*rms/k)
    return out
def footsteps():
    for k,(name,make) in enumerate(SURFACES):
        for part in ('heel','toe'):
            for i,x in enumerate(equalise([make(part=='heel') for _ in range(9)],.105 if part=='heel' else .062)):
                save(f'{part}{k}_{i}',np.tanh(x*1.1)/1.1)
        for i in range(2):
            x=np.zeros(n(.5))
            for at in (0,u(.018,.035)):add(x,make(True),at,1)
            add(x,make(False),u(.07,.11),.6);add(x,thud(.3,62,.05),0,.55)
            add(x,cloth(.25,400,3000),.03,.05)
            save(f'land{k}_{i}',np.tanh(equalise([x],.21)[0]))
        t=.78;s=np.linspace(0,1,n(t))
        bed=np.zeros(n(t))
        for at in np.arange(0,.6,.055):add(bed,make(False),at+u(-.012,.012),u(.5,1)*(1-at))
        drag=hiss(t,500,(4200,5200,2100,3600,3800)[k])*np.clip(1+hiss(t,20,120)*.6,.2,3)*np.sin(np.pi*s**.6)**1.2
        save(f'slide{k}_0',level(bed*.8+drag*.35,.55))
    for i in range(7):
        # Sling, pouches and buckles shifting with the body.
        x=np.zeros(n(.26));add(x,cloth(u(.16,.24),350,u(2600,5200)),0,.16)
        for _ in range(rng.integers(1,4)):add(x,metal(.05,u(.55,.9),u(.4,.9)),u(.01,.15),u(.02,.09))
        save(f'gear_{i}',level(x,.17))

# --------------------------------------------------------------- brass and hits
def casings():
    for i in range(6):
        # Bouncing brass tube: intervals shrink with the restitution coefficient.
        x=np.zeros(n(.75));at=0;gap=u(.11,.16);g=1.;f=u(.9,1.14)
        while g>.05 and at<.7:
            ping=modes(.13,[(h*f,tau,a) for h,tau,a in ((3180,.026,.6),(4460,.03,1),(6950,.022,.75),(9240,.015,.5),(12300,.009,.3))],.05)
            ping+=hiss(.13,2600,12000)*decay(.13,.0012)*.8
            add(x,ping,at,g);at+=gap;gap*=u(.55,.74);g*=u(.48,.68)
        save(f'brass_{i}',level(x,.30))
    for i in range(4):
        x=np.zeros(n(.3));add(x,modes(.08,[(1450,.006,.6),(2300,.005,.6),(4300,.006,.4)],.1),0,.5)
        add(x,hiss(.15,250,2200)*decay(.15,.014),0,.5);add(x,grains(.12,12,(1.3,3),900,4200,.0013),.01,.1)
        save(f'brass_soft_{i}',level(x,.17))
    for i in range(3):
        x=np.zeros(n(.5));at=0;g=1
        for gap in (.13,.09,.05,.03):
            add(x,modes(.07,[(820,.008,1),(1430,.007,.8),(2280,.005,.5),(3700,.003,.3)],.09)+hiss(.07,700,4200)*decay(.07,.003)*.6,at,g)
            at+=gap*u(.85,1.2);g*=.55
        save(f'hull_{i}',level(x,.26))
def impacts():
    for i in range(5):
        x=np.zeros(n(.6));add(x,hiss(.2,900,11000)*decay(.2,.006),0,1.2)
        add(x,thud(.2,150,.018),0,.6);add(x,grains(.45,60,(1.1,4.5),1100,6500,.0016),.012,.12)
        save(f'hit_stone_{i}',level(x,.72,1.4))
        x=np.zeros(n(.7));f=u(.72,1.35)
        add(x,modes(.65,[(h*f,tau,g) for h,tau,g in ((310,.13,.5),(684,.11,.7),(1130,.09,.8),(1790,.07,.7),(2640,.05,.6),(3910,.035,.45),(5620,.02,.3))],.08),0,.5)
        add(x,hiss(.1,1200,12000)*decay(.1,.0035),0,1.3)
        save(f'hit_metal_{i}',level(x,.70,1.3))
        x=np.zeros(n(.5));add(x,thud(.25,78,.034),0,1);add(x,hiss(.3,200,1900)*decay(.3,.024,.001),0,.8)
        add(x,grains(.4,45,(1.1,3.6),600,3600,.002),.02,.07)
        save(f'hit_dirt_{i}',level(x,.66,1.2))
    for i in range(3):
        x=np.zeros(n(.4));add(x,modes(.2,[(190,.03,1),(340,.024,.9),(610,.016,.7),(1150,.01,.5)],.09),0,.8)
        add(x,hiss(.2,900,8500)*decay(.2,.006),0,1);add(x,grains(.25,20,(1.2,4),1800,7000,.001),.01,.1)
        save(f'hit_wood_{i}',level(x,.68,1.2))
    for i in range(4):
        t=u(.45,.7);s=np.arange(n(t))/SR
        f=u(2600,4100)*np.exp(-s/u(.35,.6))*(1+.02*np.sin(2*np.pi*u(26,60)*s))
        ph=2*np.pi*np.cumsum(f)/SR
        x=(np.sin(ph)+.5*np.sin(2.02*ph)+.3*np.sin(3.05*ph))*np.exp(-s/.17)*np.minimum(1,s/.004)
        x+=hiss(t,1500,7000)*np.exp(-s/.05)*.35
        save(f'ricochet_{i}',level(x,.36))
    for i in range(5):
        # Round striking a plate carrier: dull slap, no tone.
        x=np.zeros(n(.26));add(x,thud(.2,96,.022),0,1);add(x,hiss(.2,350,2600)*decay(.2,.013),0,.9)
        add(x,hiss(.1,2500,9000)*decay(.1,.003),0,.45);add(x,cloth(.15,400,3000),.02,.06)
        save(f'body_{i}',level(x,.62,1.4))
    for i in range(3):
        x=np.zeros(n(.36));add(x,modes(.25,[(1260,.03,.6),(2130,.026,.7),(3480,.018,.6),(5200,.012,.4)],.06),0,.45)
        add(x,thud(.2,120,.02),0,.8);add(x,hiss(.1,1200,9500)*decay(.1,.004),0,.9)
        save(f'helmet_{i}',level(x,.66,1.3))
        x=np.zeros(n(.5));add(x,thud(.4,54,.065),0,1.2);add(x,hiss(.3,200,1500)*decay(.3,.02),0,.7)
        add(x,cloth(.3,300,2600),.03,.08)
        save(f'hurt_{i}',level(x,.78,1.5))
        x=np.zeros(n(.9));add(x,thud(.4,60,.055),.05,.8);add(x,cloth(.5,250,2400),0,.22)
        add(x,thud(.3,74,.04),.24+u(0,.07),.7);add(x,metal(.14,1.4,1),.3+u(0,.06),.22);add(x,metal(.1,1,.8),.42+u(0,.05),.12)
        save(f'fall_{i}',level(x,.60))

# -------------------------------------------------------------------- ambience
def wind(t,curve,gust,depth):
    """Overlap-add noise frames whose spectrum drifts. The frames wrap, so the loop is seamless."""
    size=8192;hop=size//4;count=int(t*SR/hop);total=count*hop
    f=np.maximum(np.fft.rfftfreq(size,1/SR),1)
    hz,db=zip(*curve);base=np.interp(np.log(f),np.log(hz),db)
    x=np.zeros(total+size);w=np.hanning(size+1)[:size]
    phase=[(k,u(0,6.3),u(.5,1)/k**.6) for k in range(1,9)]
    for i in range(count):
        a=2*np.pi*i/count
        g=sum(v*np.sin(k*a+p) for k,p,v in phase)/2.1
        whistle=0
        for c,wd,h in gust:
            centre=c*(1+.16*np.sin(a*2+c)+.22*g)
            whistle+=h*np.exp(-(np.log2(f/centre)/wd)**2)
        mag=10**((base+whistle*max(0,.4+g)+depth*g*np.clip(np.log2(f/120),0,4)/3)/20)
        spec=mag*(rng.normal(size=len(f))+1j*rng.normal(size=len(f)))
        x[i*hop:i*hop+size]+=np.fft.irfft(spec,size)*w
    x[:size]+=x[total:total+size]
    return x[:total]
def wrap(x,y,at,g):
    i=n(at)
    np.add.at(x,(np.arange(len(y))+i)%len(x),y*g)
def ambience():
    # Dock: traffic-like wind bed, transformer hum, slack chains.
    x=wind(14,[(25,2),(80,0),(250,-9),(900,-20),(3000,-34),(9000,-52)],[(420,.35,7)],4)
    x/=np.max(abs(x));s=np.arange(len(x))/SR;T=len(x)/SR
    for h,g in ((50,.05),(100,.085),(150,.02),(200,.035),(300,.014),(400,.008)):
        x+=g*np.sin(2*np.pi*round(h*T)/T*s+u(0,6))*(1+.2*np.sin(2*np.pi*3/T*s))*.55
    for _ in range(7):wrap(x,metal(.4,u(1.8,3.2),u(3,5)),u(0,T),u(.012,.035))
    save('air0_0',level(x,.62),24000,False)
    # Front: hot ground wind, burning timber and a very distant barrage.
    x=wind(14,[(25,4),(70,2),(200,-7),(700,-19),(2500,-33),(9000,-50)],[(300,.4,5)],5)
    x/=np.max(abs(x));T=len(x)/SR
    for _ in range(420):
        c=hiss(.02,u(900,2500),u(4000,9000))*decay(.02,u(.0006,.0025))
        wrap(x,c/np.max(abs(c)),u(0,T),.028*min(4,rng.pareto(2.2)+.15))
    for _ in range(6):
        b=hiss(1.6,28,95)*decay(1.6,.4,.07);wrap(x,b/np.max(abs(b)),u(0,T),u(.15,.4))
    save('air1_0',level(x,.62),24000,False)
    # Ridge: hard wind with moving whistles around the masts.
    x=wind(14,[(25,-1),(90,0),(300,-5),(900,-14),(2600,-26),(9000,-44)],[(560,.2,16),(930,.16,15),(1480,.14,11)],10)
    save('air2_0',level(x,.66),24000,False)
    for i in range(4):
        # Artillery beyond the horizon.
        x=np.zeros(n(3));s=np.arange(n(3))/SR
        for at,g in ((0,1),(u(.2,.4),.6),(u(.6,1),.4)):
            b=hiss(2,24,150)*decay(2,.38,.03);add(x,b/np.max(abs(b)),at,g)
        save(f'rumble_{i}',level(x,.70),24000)
        # Hull plates and gantries working under load.
        t=u(1.1,1.8);s=np.arange(n(t))/SR;f0=u(95,190)
        slip=np.cumsum(f0*(1+.35*np.sin(2*np.pi*u(.5,1.3)*s+u(0,6))+.12*hiss(t,4,30)))/SR
        saw=2*(slip%1)-1
        x=sum(band(saw,c*.94,c*1.06,30)*g for c,g in ((410*u(.9,1.1),1),(890*u(.9,1.1),.8),(1530*u(.9,1.1),.5),(2350,.25)))
        x*=np.sin(np.pi*s/t)**1.3*np.clip(1+hiss(t,5,25)*.7,.05,3)
        add(x,metal(.4,2.6,3.5),u(.1,t*.6),np.max(abs(x))*.5)
        wet=convolve(x[:n(t)],space(t,SPACES[0][1],SPACES[0][2],.01));x=x/np.max(abs(x))+.5*wet/np.max(abs(wet))
        save(f'creak_{i}',level(x,.50),24000)
        x=wind(3,[(25,-6),(120,0),(500,-6),(1800,-18),(9000,-46)],[(u(600,1200),.18,17)],5)
        s=np.linspace(0,1,len(x));save(f'gust_{i}',level(x*np.sin(np.pi*s)**2,.50),24000)

if __name__=='__main__':
    BANK.mkdir(parents=True,exist_ok=True)
    for make in (mechanisms,weapons,footsteps,casings,impacts,ambience):make()
    for f in BANK.glob('*.wav'):
        if f.name not in expected:f.unlink()
    print(len(expected),'takes',sum(f.stat().st_size for f in BANK.glob('*.wav')),'bytes')
