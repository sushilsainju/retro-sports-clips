"""Compose an original 8-bit soundtrack for a play. Every sample is generated here, nothing is taken from the source."""
import math, random, wave
from array import array
RATE=32000
STEP=.1  # one sixteenth note at 150 bpm
CHORDS=[[57,60,64],[53,57,60],[55,59,62],[52,55,59],[57,60,64],[50,53,57],[55,59,62],[60,64,67]]
LEAD=[0,None,2,None,1,None,None,2,None,0,None,1,2,None,None,None]
FANFARE=[(0,67),(.1,72),(.2,76),(.3,79),(.5,76),(.6,79),(.7,84)]
KICKS={'carry':.45,'pass':.7,'cross':.85,'shot':1,'header':.8,'bicycle':1}
def compose(plan,duration,path):
    total=round(duration*RATE);mix=array('d',bytes(8*total));rng=random.Random(8)
    events=plan['events'];last=events[-1];strike=events[-2][0]
    ended=last[0];goal=last[1]=='goal'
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
        t=i/RATE;level=.1
        if strike-2.5<t<=ended:level+=.14*min(1,(t-strike+2.5)/2.5)
        if t>ended:level+=(.42 if goal else .2)*min(1,(t-ended)/.25+.35)*math.exp(-(t-ended)/3.5)
        fast+=(rng.uniform(-1,1)-fast)*.16;slow+=(fast-slow)*.02
        mix[i]+=(fast-slow)*level*(2.3+.35*math.sin(t*5.1)+.25*math.sin(t*8.3))
    for at,kind,*_ in events:
        if kind in KICKS:
            tone(at,.12,55,.42*KICKS[kind],slide=-2);noise(at,.05,.2*KICKS[kind],3)
    if goal:
        for at,note in FANFARE:
            tone(ended+at,.5 if note==84 else .17,note,.15);tone(ended+at,.5 if note==84 else .17,note-12,.1,.25)
    peak=max(.01,max(mix),-min(mix));fade=min(total,int(.25*RATE))
    for i in range(1,fade+1):mix[-i]*=i/fade
    with wave.open(str(path),'wb') as out:
        out.setnchannels(1);out.setsampwidth(2);out.setframerate(RATE)
        out.writeframes(array('h',(round(math.tanh(v/peak*1.5)*26000) for v in mix)).tobytes())
