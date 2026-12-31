"""Compose an original 8-bit soundtrack for a play. Every sample is generated here, nothing is taken from the source."""
import math, random, wave
from array import array
RATE=32000
STEP=.1  # one sixteenth note at 150 bpm
CHORDS=[[57,60,64],[53,57,60],[55,59,62],[52,55,59],[57,60,64],[50,53,57],[55,59,62],[60,64,67]]
LEAD=[0,None,2,None,1,None,None,2,None,0,None,1,2,None,None,None]
FANFARE=[(0,67),(.1,72),(.2,76),(.3,79),(.5,76),(.6,79),(.7,84)]
KICKS={'carry':.45,'pass':.7,'cross':.85,'shot':1,'header':.8,'bicycle':1}
# Crowd reaction to each moment.
SWELLS={'skill':.16,'tackle':.1,'foul':.22,'card':.18,'save':.32,'miss':.26,'cheer':.42}
def compose(plan,duration,path):
    total=round(duration*RATE);mix=array('d',bytes(8*total));rng=random.Random(8)
    events=plan.get('events') or [];moments=plan.get('moments') or []
    ended=strike=math.inf;goal=False
    if events:strike,ended,goal=events[-2][0],events[-1][0],events[-1][1]=='goal'
    swell=[0]*(int(duration*100)+2)
    for at,kind in moments:
        for i in range(int(at*100),len(swell)):swell[i]+=SWELLS.get(kind,0)*min(1,(i/100-at)/.2)*math.exp(-(i/100-at)/1.2)
    def tone(at,length,note,level,duty=.5,slide=0,triangle=False):
        start=int(at*RATE);count=int(length*RATE);phase=0
        base=440*2**((note-69)/12)
        for i in range(max(0,min(count,total-start))):
            phase=(phase+base*2**(slide*i/count)/RATE)%1
            wave_=4*abs(phase-.5)-1 if triangle else (1 if phase<duty else -1)
            mix[start+i]+=wave_*level*min(1,i/60)*(1-i/count)**.6
    def noise(at,length,level,hold):
        start=int(at*RATE);count=int(length*RATE);value=0
        for i in range(max(0,min(count,total-start))):
            if i%hold==0:value=rng.choice((-1,1))
            mix[start+i]+=value*level*(1-i/count)**2
    # Music: chords, bass and hats. It pauses for the goal jingle.
    for k in range(int(duration/STEP)):
        at=k*STEP
        if goal and ended-.05<=at<ended+1.4:continue
        chord=CHORDS[k//16%len(CHORDS)];lift=12 if goal and at>ended else 0
        tone(at,STEP*.9,chord[k%3]+12,.055,.25)
        if k%4==0:tone(at,STEP*3,chord[0]-12,.2,triangle=True)
        if k%4==2:noise(at,.04,.05,2)
        if k%8==4:noise(at,.09,.1,6)
        if LEAD[k%16] is not None and k//32%2:tone(at,STEP*1.8,chord[LEAD[k%16]]+12+lift,.08)
    # Crowd: smoothed noise that builds to the strike and roars at a goal.
    slow=fast=0
    for i in range(total):
        t=i/RATE;level=.1+min(.5,swell[int(t*100)])
        if strike-2.5<t<=ended:level+=.14*min(1,(t-strike+2.5)/2.5)
        if t>ended:level+=(.42 if goal else .2)*min(1,(t-ended)/.25+.35)*math.exp(-(t-ended)/3.5)
        fast+=(rng.uniform(-1,1)-fast)*.16;slow+=(fast-slow)*.02
        mix[i]+=(fast-slow)*level*(2.3+.35*math.sin(t*5.1)+.25*math.sin(t*8.3))
    for at,kind,*_ in events:
        if kind in KICKS:
            tone(at,.12,55,.42*KICKS[kind],slide=-2);noise(at,.05,.2*KICKS[kind],3)
    def notes(at,gap,length,level,*pitches,**kw):
        for k,note in enumerate(pitches):tone(at+k*gap,length,note,level,**kw)
    def whistle(at,length):
        for k in range(int(length/.03)):tone(at+k*.03,.035,98+k%2,.13)
    for at,kind in moments:
        if kind=='kick':tone(at,.12,55,.32,slide=-2);noise(at,.05,.14,3)
        elif kind=='skill':notes(at,.05,.08,.13,76,79,83,88)
        elif kind=='tackle':tone(at,.2,45,.4,slide=-2);noise(at,.18,.3,8)
        elif kind=='foul':tone(at,.18,43,.4,slide=-2);noise(at,.1,.3,5);whistle(at+.3,.5)
        elif kind=='whistle':whistle(at,.6)
        elif kind=='card':notes(at,.16,.22,.17,63,57,51)
        elif kind=='save':tone(at,.15,50,.4,slide=-1);notes(at+.08,.07,.12,.14,72,79,84)
        elif kind=='miss':notes(at,.13,.2,.14,67,66,65,60)
        elif kind=='cheer':notes(at,.1,.18,.15,72,76,79,84)
    for at,*_ in plan.get('callouts') or []:notes(at,.06,.09,.1,84,91)
    if goal:
        for at,note in FANFARE:
            tone(ended+at,.5 if note==84 else .17,note,.15);tone(ended+at,.5 if note==84 else .17,note-12,.1,.25)
    peak=max(.01,max(mix),-min(mix));fade=min(total,int(.25*RATE))
    for i in range(1,fade+1):mix[-i]*=i/fade
    with wave.open(str(path),'wb') as out:
        out.setnchannels(1);out.setsampwidth(2);out.setframerate(RATE)
        out.writeframes(array('h',(round(math.tanh(v/peak*1.5)*26000) for v in mix)).tobytes())
