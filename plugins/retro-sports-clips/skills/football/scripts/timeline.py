"""Compile a validated football event list into the sprite engine's text protocol."""
import math
import re
import textwrap
from bisect import bisect_right

INF = 999999
TOUCH = {'carry','pass','cross','shot','header','bicycle'}
END = {'goal','save','wide','end'}
SKINS = ('light','tan','dark')
HAIR = ('black','brown','blond','red')
MOMENTS = ('kick','skill','tackle','foul','whistle','card','save','miss','cheer')
MUSIC = ('chase','samba','bounce','tension','funk')
def require(ok, msg):
    if not ok:
        raise ValueError(msg)

def bounded(n, low, high, what):
    require(type(n) in (int,float) and math.isfinite(n) and low<=n<=high, f'{what} must be {low}..{high}')
    return n

def screen_track(rows, width, duration, what, area):
    """Check [seconds, percent...] rows and return (ms, x, y) in 0..10000 units of the picture inside any black bars."""
    left,top,wide,tall=area
    require(isinstance(rows,list) and len(rows)>=2,f'{what} needs at least 2 rows')
    result=[]
    for row in rows:
        require(isinstance(row,list) and len(row)==width,f'{what} rows need {width} numbers')
        bounded(row[0],0,duration+.025,f'{what} time')
        for value in row[1:]:bounded(value,0,100,f'{what} position')
        ms=round(row[0]*1000)
        require(not result or ms>result[-1][0],f'{what} times must increase')
        result.append((ms,round((row[1]-left*100)/wide*100),round((row[2]-top*100)/tall*100) if width==3 else 0))
    return result

def lines_of(text, width, what):
    """Split text over at most two lines and return them as engine tokens."""
    require(isinstance(text,str) and re.fullmatch("[A-Z0-9 #!?.,%+:'-]+",text) and text.strip(),f"{what} text needs uppercase ASCII letters, spaces, digits or #!?.,%+:'-")
    parts=textwrap.wrap(text,width,break_long_words=False,break_on_hyphens=False)
    require(len(parts)<=2 and all(len(p)<=width for p in parts),f'{what} text must fit two lines of {width} characters')
    return [p.replace(' ','_') for p in (parts+['',''])[:2]]

def narrative(d, duration, end):
    """Check story panels, callouts and sound moments. Return engine rows for the first two."""
    def rows(name,widths,limit):
        value=d.get(name) or []
        require(isinstance(value,list) and len(value)<=limit and all(isinstance(r,list) and len(r) in widths for r in value),f'{name} needs up to {limit} rows of {widths[-1]} values')
        for r in value:bounded(r[0],0,duration+.025,f'{name} time')
        return value
    tick=lambda sec:min(end,round(sec*25))
    panels=[]
    for start,stop,big,text in rows('story',(4,),20):
        bounded(stop,0,duration+.025,'story time')
        a,b=tick(start),tick(stop)
        require(a<b and (not panels or a>=panels[-1][1]),'story panels need increasing times and must not overlap')
        low=high=-1
        if isinstance(big,list):
            require(len(big)==2 and all(type(n)==int and 0<=n<=99999 for n in big),'A story counter needs two integers from 0 to 99999')
            low,high=big;size=len(str(max(big)));big=''
        else:
            require(isinstance(big,str) and re.fullmatch('[A-Z0-9#!?.%+-]{0,5}',big),'story highlight must be 0-5 characters or a [from, to] counter')
            size=len(big)
        panels.append((a,b,low,high,big or '_',*[t or '_' for t in lines_of(text,16 if size else 26,'story')]))
    shouts=[]
    for at,text,*height in rows('callouts',(2,3),30):
        y=round(bounded(height[0],0,85,'callout height')*3.2) if height else -1
        require(not shouts or tick(at)>shouts[-1][0],'callout times must increase')
        shouts.append((tick(at),y,*[t or '_' for t in lines_of(text,13,'callout')]))
    for _,kind in rows('moments',(2,),60):
        require(isinstance(kind,str) and kind in MOMENTS,'moments must be one of '+', '.join(MOMENTS))
    return panels,shouts

def tracks(d, duration, frames, fps, area=(0,0,1,1)):
    require(isinstance(d,dict), 'Expected a JSON object')
    labels = d.get('teams',['HOM','AWY'])
    colors = d.get('kits',['F22A42','61CFFF'])
    score = d.get('score',[-1,-1])
    for pair in [labels, colors, score]:
        require(isinstance(pair,list) and len(pair)==2, 'teams, kits and score must be pairs')
    require(all(isinstance(s,str) and re.fullmatch('[A-Z]{3}',s) for s in labels),'Use two 3-letter uppercase team codes')
    require(all(isinstance(s,str) and re.fullmatch('#?[0-9A-Fa-f]{6}',s) for s in colors),'Use 6-digit hex kit colors')
    require(all(type(i)==int and -1<=i<=9 for i in score),'Use integer scores or -1')
    side=d.get('attack',0)
    require(type(side)==int and side in [0,1],'attack must be 0 or 1')
    half=d.get('half',1)
    require(type(half)==int and half in [0,1,2],'half must be 0, 1 or 2')
    for name in ('scoreboard','power'):require(type(d.get(name,False))==bool,f'{name} must be true or false')
    require(d.get('view') in (None,'wide','fill'),'view must be wide or fill')
    require(d.get('music') in (None,*MUSIC),'music must be one of '+', '.join(MUSIC))
    clock=d.get('clock','')
    require(isinstance(clock,str) and re.fullmatch("|[0-9]{2}:[0-5][0-9]|[1-9][0-9]?'|1[01][0-9]'|120'",clock),"Use MM:SS, or a match minute such as 45'")
    if not clock:elapsed=INF
    elif clock.endswith("'"):elapsed=-int(clock[:-1])
    else:
        elapsed=int(clock[:2])*60+int(clock[3:])
        require(elapsed+duration<6000,'Clock would overflow. Use elapsed time from 00:00.')
    caption=d.get('caption','')
    require(isinstance(caption,str) and re.fullmatch('[A-Z0-9 #!?-]{0,15}',caption),'Use 0-15 uppercase ASCII letters, spaces, digits, #, !, ? or -')
    seq=d.get('events')
    if seq is None or seq==[]:
        require(any(d.get(k) for k in ('story','callouts','moments')),'Describe the clip with events, story, callouts or moments')
        # Arcade draws the footage itself, so it needs no ball path.
        seq=[[0,'carry',1,50,50],[duration,'end',0,50,50]]
    require(isinstance(seq,list) and 2<=len(seq)<=500, 'Need 2 to 500 events')
    end=max(1,round((frames-1)*25/fps))
    panels,shouts=narrative(d,duration,end)
    strike=finish=scored=INF
    bike=biker=head=header=-1
    plays=[]; owners={}; active=[]; charges=[]
    for j,item in enumerate(seq):
        require(isinstance(item,list) and len(item)==5, f'Event {j} needs [seconds,action,shirt,x,y]')
        sec,kind,no,u,v=item
        bounded(sec,0,duration+.025,'event time')
        t=min(end,round(sec*25))
        require((j==0 and t==0) or (j>0 and t>plays[-1][0]),'Start at 0 and use increasing event times, at least 0.04s apart')
        require(isinstance(kind,str) and kind in (END if j==len(seq)-1 else TOUCH|{'bounce'}),f'Invalid event {j} action or ending')
        require(type(no)==int and (1<=no<=99 if kind in TOUCH else no==0),f'Invalid shirt at event {j}')
        bounded(u,0,100,'x'); bounded(v,0,100,'y')
        y=round(115+1.57*v)
        x=round(5.4*u+.78*(y-168))
        arc={'pass':5,'cross':44,'carry':1,'bounce':10,'shot':4,'header':3,'bicycle':2}.get(kind,0)
        z={'header':47,'bicycle':42,'bounce':4}.get(kind,5)
        if kind in END:
            if kind=='end':require(strike==INF,'Use pass before an unconfirmed end')
            finish=t
            if kind!='end':
                require(strike<finish,'Place a shot, header or bicycle before the outcome')
                if kind=='goal':
                    require(score[side]<9, 'Use unknown score for a double-digit total')
                    scored=t
                    y=max(143,min(177,y)); x=round(540+.78*(y-168)); z=22
                elif kind=='save':
                    x=488; y=max(146,min(183,y)); z=24
                else:
                    y=114 if v<34 else 210
                    x=round(540+.78*(y-168)); z=12
        if kind in TOUCH:
            if kind in ['shot','header','bicycle']:
                require(strike==INF and j==len(seq)-2,'Use one final shot directly before the outcome')
                strike=t
            idx=list(owners).index(no) if no in owners else len(owners)
            owners.setdefault(no,[]).append((t,x,y,kind,j))
            active.append((t,idx,0))
            if kind!='carry':
                charges.append((t,17 if kind=='cross' or t==strike else 10,12 if t==strike else 9 if kind=='cross' else 6))
            if kind=='bicycle':bike,biker=t,idx
            if kind=='header':head,header=t,idx
        plays.append([t,x,y,z,arc])
    require(1<=len(owners)<=10,'Use 1 to 10 distinct attacking shirts')
    looks=d.get('looks') or {}
    require(isinstance(looks,dict) and all(k in map(str,owners) and isinstance(v,list) and len(v)==2 and v[0] in SKINS and v[1] in HAIR for k,v in looks.items()),f"looks needs a shirt from events with [skin, hair], from {', '.join(SKINS)} and {', '.join(HAIR)}")
    replay=(INF,0,0)
    if d.get('replay'):
        value=d['replay']
        require(isinstance(value,list) and len(value)==3,'replay needs [start, from, to] seconds')
        replay=tuple(min(end,round(bounded(v,0,duration+.025,'replay time')*25)) for v in value)
        start,a,b=replay
        require(a<b<=start and finish<=start,'replay must start after the outcome and repeat an earlier part of the play')
        require(start+3*(b-a)<=end,'replay runs at a third of the speed and does not fit in the video')
    if finish<end:
        t,x,y,z,_=plays[-1]
        if scored<INF:
            for dt,dx,h,lob in [(4,14,11,2),(16,6,4,6),(31,13,4,2)]:
                if t+dt<=end:plays.append([t+dt,x+dx,y,h,lob])
        elif seq[-1][1]=='wide':
            plays.append([min(t+12,end),x+30,y,4,0])
        if plays[-1][0]<end:plays.append([end,*plays[-1][1:4],0])
    ticks=[p[0] for p in plays]
    def at(t):
        i=min(len(plays)-2,max(0,bisect_right(ticks,t)-1))
        a,b=plays[i:i+2]
        f=(t-a[0])/(b[0]-a[0])
        return tuple(round((1-f)*a[k]+f*b[k]) for k in (1,2))
    # Smooth camera acceleration but never lose the ball in a fast pass.
    ball=[at(i)[0] for i in range(end+1)]
    camera=[]
    for i,x in enumerate(ball):
        xx=sum(ball[min(end,max(0,i+j))]*(10-abs(j)) for j in range(-9,10))/100
        lead=10 if ball[min(i+6,end)]>x+8 else -10 if ball[min(i+6,end)]<x-8 else 0
        cx=max(x-134,min(x-46,round(xx)-90+lead))
        camera.append((i,min(449,cx),0))
    actors=[]
    def actor(team,number,path,kicks,direction):
        idx=len(actors)
        actors.append([team,number,idx%3,(idx+1)%4,direction,sorted((i,*p) for i,p in path.items()),kicks])
    for idx,(number,contacts) in enumerate(owners.items()):
        path={}; hits=[]
        for t,x,y,kind,j in contacts:
            sign=1 if plays[j+1][1]>=x else -1
            pos=(x+12 if kind=='bicycle' else x if kind=='header' else x-sign*8,y)
            path[t]=pos
            if kind in ['pass','shot','cross']:hits.append(t)
            if kind=='bicycle':
                path[min(end,t+22)]=(x+16,y)
                if t>10:path.setdefault(t-10,(x+10,y+2))
        a,b=min(path),max(path)
        x,y=path[a]
        path.setdefault(0,(x-min(125,a), max(116,min(265,y+(-1)**idx*24))))
        if a>=25:path.setdefault(a-22,(x-19,y+(-1)**idx*8))
        x,y=path[b]
        path.setdefault(end,(min(485,x+min(145,end-b)),max(118,min(272,y+(-1)**idx*12))))
        actor(side,number,path,hits,1)
        if str(number) in looks:
            skin,hair=looks[str(number)]
            actors[-1][2:4]=SKINS.index(skin),HAIR.index(hair)
    samples=sorted(set([0,end]+list(range(0,end,10))))
    def support(team,num,offset,lane,pace):
        path={}
        for t in samples:
            base=ball[0]+(ball[min(end,finish)]-ball[0])*min(1,t/max(1,finish))
            x=round(base+offset+pace*math.sin(.031*t+num))
            x=min(x,round(465+.65*(lane-168)))
            y=round(lane+9*math.sin(.046*t+num))
            path[t]=(x,y)
        actor(team,num,path,[],1 if team==side else -1)
    for j,num in enumerate([k for k in [11,9,8,7,6] if k not in owners][:max(0,4-len(owners))]):
        support(side,num,[50,-62,85][j],[130,243,200][j],15)
    for num,offset,lane in [(5,56,181),(4,-41,147),(2,111,227),(19,156,133),(6,-105,221)]:
        support(1-side,num,offset,lane,21)
    # Place goalkeeper at the ball's depth for a save. Clear the scoring path otherwise.
    target=at(finish)[1]
    gy=target if seq[-1][1]=='save' else max(149,min(target+17,183))
    keeper={0:(488,166),max(0,finish-36):(487,171),finish:(488,gy),end:(488,gy)}
    actor(2,1,keeper,[],-1)
    support(3,0,-140,133,11)
    # Reserve space around every contact. Only inferred support runs can move.
    def point(track,t):
        keys=[k[0] for k in track]
        i=min(len(track)-2,max(0,bisect_right(keys,t)-1))
        a,b=track[i:i+2]
        return tuple(round(a[k]+(b[k]-a[k])*(t-a[0])/(b[0]-a[0])) for k in (1,2))
    fixed=[a[5] for a in actors[:len(owners)]]+[actors[-2][5]]
    for actor in actors[len(owners):]:
        if actor[0]==2:continue
        path=[]
        for t,x,y in actor[5]:
            occupied=[point(track,t) for track in fixed]
            occupied.append(at(t))
            if strike<INF and abs(t-strike)<24:occupied.append(at(strike))
            def cost(v):
                a,b=v
                crowd=sum(max(0,1-((a-u)/28)**2-((b-w)/41)**2)**2 for u,w in occupied)
                motion=0 if not path else ((a-path[-1][1])**2+(b-path[-1][2])**2)*.5
                return 12000*crowd+(a-x)**2+(b-y)**2+motion
            choices=[(x+dx,y+dy) for dx in range(-60,61,15) for dy in range(-66,67,22)
                     if 117<=y+dy<=277 and x+dx<493]
            path.append((t,*min(choices,key=cost)))
        actor[5]=path
        fixed.append(path)
    lines=[]
    def row(*args):lines.append(' '.join(map(str,args)))
    def block(group):
        row(len(group))
        for entry in group:row(*entry)
    row(frames,fps,end,*labels,*score,side,half,elapsed,*[int(v.strip('#'),16) for v in colors],strike,finish,scored,bike,biker,head,header,caption.replace(' ','_') or '_')
    row(int(d.get('scoreboard',False)),int(d.get('power',False)),*replay)
    for a in [panels,shouts,camera,active,charges,plays]:block(a)
    row(len(actors))
    for team,no,skin,hair,direction,path,hits in actors:
        row(team,no,skin,hair,direction)
        block(path);row(len(hits),*hits)
    # Screen tracks for the arcade style. The sprite engine stops reading before these.
    focus=d.get('focus',[])
    block(screen_track(focus,2,duration,'focus',area) if focus else [])
    for name in ('ball','cursor','hide'):
        segments=d.get(name,[])
        require(isinstance(segments,list) and len(segments)<=100,f'{name} must be a list of tracks')
        parsed=sorted(screen_track(s,3,duration,name,area) for s in segments)
        require(all(a[-1][0]<b[0][0] for a,b in zip(parsed,parsed[1:])),f'{name} tracks must not overlap')
        row(len(parsed))
        for s in parsed:block(s)
    return ('\n'.join(lines)+'\n').encode('ascii')
