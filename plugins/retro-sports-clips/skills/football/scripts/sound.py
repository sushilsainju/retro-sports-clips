"""Compose an original 8-bit soundtrack for a play. Every sample is generated here, nothing is taken from the source."""
import math, random, wave
from array import array
RATE=32000
MINOR=(0,3,5,7,10);MAJOR=(0,2,4,7,9)
# Sixteen steps make a bar. bass: r root, f fifth, o octave. stab: chord hits. beat: k drum, h hat. lead: steps where the tune may move.
TUNES={
    'chase':dict(bpm=156,scale=MINOR,chords=[(0,3,7),(-4,0,3),(-2,2,5),(-5,-2,2)],bass='r.o.r.o.r.o.r.o.',stab='',arp=True,beat='k...k...k...k...',lead='x..x..x...x.x...',duty=.25),
    'samba':dict(bpm=124,scale=MAJOR,chords=[(0,4,7),(-3,0,4),(2,5,9),(-5,-1,2)],bass='r..fr...r..fr.f.',stab='..x..x....x..x..',arp=False,beat='k..kh..kk..kh.h.',lead='x.x..x.xx..x.x..',duty=.125),
    'bounce':dict(bpm=138,scale=MAJOR,chords=[(0,4,7),(-5,-1,2),(-3,0,4),(-7,-3,0)],bass='r...f...r...f...',stab='..x...x...x...x.',arp=False,beat='k...h...k...h...',lead='x...x.x.x.....x.',duty=.5),
    'tension':dict(bpm=96,scale=MINOR,chords=[(0,3,7),(0,3,8),(-2,2,5),(-1,2,7)],bass='r.r.r.r.r.r.r.r.',stab='',arp=False,beat='k.......k.k.....',lead='x.....x.....x...',duty=None),
    'funk':dict(bpm=110,scale=MINOR,chords=[(0,3,7),(0,3,7),(5,9,12),(-2,2,5)],bass='r..r..o...f.r.o.',stab='....x..x....x...',arp=False,beat='k.....k.h.k...h.',lead='..x.xx....x.x..x',duty=.25)}
JINGLES=[(7,12,16,19,16,19,24),(12,7,12,16,19,16,24),(0,4,7,12,7,16,24)]
KICKS={'carry':.45,'pass':.7,'cross':.85,'shot':1,'header':.8,'bicycle':1}
# Crowd reaction to each moment.
SWELLS={'skill':.16,'tackle':.1,'foul':.22,'card':.18,'save':.32,'miss':.26,'cheer':.42}
def compose(plan,duration,path,clip=''):
    """Write the soundtrack and return its tune. Each clip gets its own tune, key and melody, and keeps them when its plan is edited."""
    total=round(duration*RATE);mix=array('d',bytes(8*total));rng=random.Random(clip)
    name=rng.choice(sorted(TUNES));name=plan.get('music') or name
    tune=TUNES[name];key=57+rng.randint(-4,4);step=60/tune['bpm']/4
    events=plan.get('events') or [];moments=plan.get('moments') or []
    ended=strike=math.inf;goal=False
    if events:strike,ended,goal=events[-2][0],events[-1][0],events[-1][1]=='goal'
    swell=[0]*(int(duration*100)+2)
    for at,kind in moments:
        for i in range(int(at*100),len(swell)):swell[i]+=SWELLS.get(kind,0)*min(1,(i/100-at)/.2)*math.exp(-(i/100-at)/1.2)
    def tone(at,length,note,level,duty=.5,slide=0,triangle=False):
        start=round(at*RATE);count=int(length*RATE);phase=0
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
    # Two short phrases answer each other (A A B A), so the melody is new for each clip but still repeats like a tune.
    def phrase():
        place=rng.randrange(3,7);notes=[]
        for on in tune['lead']:
            if on=='x':place=max(0,min(9,place+rng.choice((-2,-1,-1,1,1,2))));notes.append(place)
            else:notes.append(None)
        return notes
    first,second=phrase(),phrase()
    for k in range(int(duration/step)):
        at=k*step;bar,i=divmod(k,16)
        if goal and ended-.05<=at<ended+1.4:continue  # room for the goal jingle
        root,*rest=(key+n for n in tune['chords'][bar%4])
        if tune['bass'][i]!='.':tone(at,step*1.8,{'r':root,'f':root+7,'o':root+12}[tune['bass'][i]]-24,.2,triangle=True)
        if tune['arp']:tone(at,step*.9,(root,*rest)[k%3]+12,.045,.25)
        if tune['stab'] and tune['stab'][i]=='x':
            for note in (root,*rest):tone(at,step*.8,note,.04,.25)
        if tune['beat'][i]=='k':tone(at,.09,38,.2,slide=-1.5,triangle=True)
        if tune['beat'][i]=='h':noise(at,.025,.022,2)
        place=(first,first,second,first)[bar%4][i]
        if place is not None:
            note=key+12+12*(place//5)+tune['scale'][place%5]
            if tune['duty'] is None:tone(at,step*5,note,.13,triangle=True)
            else:tone(at,step*1.7,note,.075,tune['duty'])
    # Crowd: a low murmur only around the big moments. A constant bed sounds like static.
    slow=fast=0
    for i in range(total):
        t=i/RATE;level=min(.4,swell[int(t*100)])
        if strike-1.5<t<=ended:level+=.08*min(1,(t-strike+1.5)/1.5)
        if t>ended:level+=(.32 if goal else .14)*min(1,(t-ended)/.25)*math.exp(-(t-ended)/1.1)
        fast+=(rng.uniform(-1,1)-fast)*.07;slow+=(fast-slow)*.02
        mix[i]+=(fast-slow)*level*(1.7+.3*math.sin(t*5.1)+.2*math.sin(t*8.3))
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
        jingle=rng.choice(JINGLES)
        for at,note in zip((0,.1,.2,.3,.5,.6,.7),jingle):
            length=.5 if at==.7 else .17;tone(ended+at,length,key+note,.15);tone(ended+at,length,key+note-12,.1,.25)
    # Take the fizz off the square waves.
    soft=0
    for i in range(total):soft+=(mix[i]-soft)*.7;mix[i]=soft
    peak=max(.01,max(mix),-min(mix));fade=min(total,int(.25*RATE))
    for i in range(1,fade+1):mix[-i]*=i/fade
    with wave.open(str(path),'wb') as out:
        out.setnchannels(1);out.setsampwidth(2);out.setframerate(RATE)
        out.writeframes(array('h',(round(math.tanh(v/peak*1.2)*33000) for v in mix)).tobytes())
    return name
