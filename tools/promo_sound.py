"""Crossing, a sixteen-bar cue for the Harbour short.

Synthesize the instruments locally with the game's film sound bank. All
notes, the cut effects and the game mix are scheduled at 48 kHz. No music
files, network samples or microphone are needed.
"""
import argparse
import os

for var in ('OPENBLAS_NUM_THREADS','MKL_NUM_THREADS','OMP_NUM_THREADS'):
    os.environ[var]='1'

import numpy as np
from scipy import signal
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from promo import CUTS, RATE, WORK
from score import SR, TAU, decay, drum, fade, filt, loudness, noise, phase, time, voice

BEAT=60/128
N=30*SR
# Low note, then the spread voicing. The ninth is the common tone in the
# first three changes. A major third arrives only after the last street cut.
VOICES=[
    (38,50,57,62,65,76), (34,50,57,62,65,72),
    (29,48,57,60,67,76), (36,48,55,62,64,69),
    (34,46,53,62,65,72), (36,48,55,60,64,74),
    (38,50,57,62,65,76), (33,45,52,61,64,67),
    (38,50,57,62,65,76), (36,48,55,60,64,74),
    (34,46,53,57,62,72), (29,48,57,60,67,76),
    (31,50,55,58,62,69), (33,52,57,61,64,67),
    (38,50,57,62,66,76), (38,50,57,62,66,76)
]


def bus():
    return np.zeros((N,2),'f')


def put(dest,seconds,source,gain,pan=0):
    offset=round(seconds*SR)
    start,stop=max(0,offset),min(N,offset+len(source))
    if stop<=start:
        return
    y=source[start-offset:stop-offset]
    if y.ndim==1:
        y=y[:,None]
    dest[start:stop]+=y*(gain*np.sqrt(np.array([1-pan,1+pan],'f')))


def space(dry,seconds,seed):
    """Short lateral reflections followed by a high-damped, diffuse tail."""
    rng=np.random.default_rng(seed)
    wet=bus()
    for ch in range(2):
        t=time(seconds)
        n=rng.normal(size=len(t))
        ir=filt(n,6400)*decay(t,seconds*.064)+filt(n,2100)*decay(t,seconds*.16)
        ir*=(1-decay(t,.034))
        ir/=np.linalg.norm(ir)
        for delay,gain in ((.021,.39),(.036,-.32),(.061,.24),(.088,.13)):
            ir[int((delay+rng.uniform(-.003,.003))*SR)]+=gain
        wet[:,ch]=signal.oaconvolve(dry[:,ch]+.21*dry[:,1-ch],ir.astype('f'))[:N]
    return wet


class Cue:
    def __init__(self):
        self.rng=np.random.default_rng(128852)
        self.kit,self.band,self.melody,self.ambience=bus(),bus(),bus(),bus()
        self.duck=np.ones(N,'f')

    def hit(self,b,instrument,gain,pan=0,variant=None):
        k=int(self.rng.integers(4)) if variant is None else variant
        put(self.kit,b*BEAT,drum(instrument,k),gain,pan)
        if instrument=='kick':
            i=round(b*BEAT*SR)
            gain=1-min(.63,gain*.85)*decay(time(.31),.094)
            self.duck[i:i+len(gain)]=np.minimum(self.duck[i:i+len(gain)],gain)

    def note(self,b,kind,key,length,gain,pan=0):
        v=int(self.rng.integers(3)) if kind in ('pick','bow','horn') else 0
        src=voice(kind,key,v)
        a,r={'bow':(.26,.39),'horn':(.061,.19),'pulse':(.002,.08),'keys':(.004,.28),
             'pick':(.001,.17),'sub':(.006,.041)}[kind]
        t=time(min(len(src)/SR,length*BEAT+5*r))
        envelope=fade(t,min(a,length*.27),length*BEAT,r)*np.minimum(1,(t[-1]-t)*90)
        if src.ndim==2:
            envelope=envelope[:,None]
        part=src[:len(t)]*envelope.astype('f')
        put(self.band if kind in ('bow','sub','pulse') else self.melody,b*BEAT,part,gain,pan)

    def sweep(self,at,duration,level,side=1,fall=False):
        t=time(duration)
        u=t/t[-1]
        attack=1-u if fall else u
        env=attack**2.5*(1-decay((1-attack)*duration,.023))
        for ch in (-1,1):
            air=noise(self.rng,t,170,1350)+.59*attack**2*noise(self.rng,t,3400,10800)
            engine=np.sin(phase(51*2**(attack*3.48)))*.89
            pan=(1+ch*side*(u*2-1)*.84)**.5
            put(self.ambience,at if fall else at-duration,(air+engine)*env*pan,level,ch)

    def write(self):
        for bar,(root,*chord) in enumerate(VOICES):
            b=4*bar
            # Warm divided strings. The sustained tail bridges the title reveal.
            if bar!=15:
                for i,key in enumerate(chord):
                    self.note(b,'bow',key,6.1 if bar==14 else 3.68,
                              [.09,.087,.078,.069,.061][i]*(1.18 if bar>=12 else 1),(-1)**i*.31)
            if bar in (0,1,7,14):
                self.note(b,'sub',root,2.77,.31)
            elif bar!=15:
                for j,offset in enumerate((0,1.51,2,2.74,3.52)):
                    self.note(b+offset,'sub',root+(12 if j==3 else 0),
                              (.91,.35,.55,.44,.28)[j],(.34,.23,.27,.15,.23)[j])
            if 1<=bar<14:
                for j,i in enumerate((1,2,3,1,4,3,2,0)):
                    self.note(b+j/2,'pulse',chord[i]-(12 if j%2==0 else 0),.38,
                              (.077 if j%2 else .109)*(.62 if bar in (1,7) else 1),(-1)**j*.32)
            if 2<=bar<=13:
                for offset in ((0,1.5,2.75) if bar<6 else (0,1,2,3)):
                    if bar in (7,13) and offset>=2:
                        continue
                    self.hit(b+offset,'kick',.64)
                for offset in (1,3):
                    self.hit(b+offset,'snare',.245 if bar<8 else .29,.04)
                    self.hit(b+offset+.019,'rim',.078,-.29)
                for j in range(8):
                    if bar==7 and j>4:
                        continue
                    self.hit(b+.5*j+.017*(j%2),'open' if j in (3,7) else 'hat',
                             (.116 if j%2 else .078)*self.rng.uniform(.78,1.1),-.29+.51*(j%2))
                if bar%2:
                    for j in range(3):
                        self.hit(b+3.26+j*.25,'tom',.14+.047*j,.42-.37*j,2-j)
            if bar in (0,2,4,6,8,10,12,14):
                self.hit(b,'boom',.37 if bar in (0,8,14) else .21)
                self.hit(b,'crash',.14 if bar in (0,8,14) else .085,.19)
            if bar in (0,8,14):
                self.hit(b,'kick',.54 if bar!=8 else .17)
            if bar in (0,1):
                for i in range(4):
                    self.hit(b+i+.5,'rail',.067+.012*i,-.41+.24*i)
            if bar in (2,4,6,8,9,10,11,12,13):
                for j,k in enumerate([2,4,3,1]):
                    self.note(b+.249+j,'pick',chord[k],.43,.107,(-1)**j*.61)
        # Three-note call. A plucked response leads into the title chord.
        motif=[(0,74,1.22),(1.5,77,.36),(2,81,1.35),(3.5,79,.45),
               (4,77,.75),(5,74,1.15),(6.5,72,.43),(7,69,.65)]
        for start in (0,8,16,24,32,40,48):
            for i,(b,key,duration) in enumerate(motif):
                if start in (8,24,40) and i<3:
                    continue
                if start==48 and i>=5:
                    key=[76,73,69][i-5]
                if start in (16,32,48):
                    self.note(start+b,'horn',key-12,duration,.137)
                self.note(start+b+.008,'keys',key,duration,.172 if start<8 else .126,-.13)
                self.note(start+b,'pick',key,duration*.75,.195 if start<8 else .144,.17)
        for i,k in enumerate((62,69,76,81,86)):
            self.note(56+i*.145,'keys',k,3.7,.157,-.35+.17*i)
            self.note(56+i*.145,'pick',k,2,.19,.3-.13*i)
        for k in (50,57,66):
            self.note(56,'horn',k,2.72,.094)
        for b,v in ((2,.066),(4,.083),(5.5,.146),(6.5,.136),(7.5,.175),
                    (31,.18),(31.5,.16),(31.75,.195),(55,.19),(55.5,.26)):
            self.hit(b,'tom',v,(-1)**int(b*2)*.24)
        # Lens sweeps, the viaduct fly-by, the move under the arch, the taxi.
        for at,d,v in ((.46,.44,.059),(3.75,1.4,.109),(4.97,.56,.153),(7,.49,.089),
                       (9.375,.67,.092),(10.79,.65,.14),(13.125,.36,.081),(15,1.48,.142),
                       (18.292,.47,.084),(21.084,.52,.123),(22.5,.46,.08),
                       (24.369,.45,.154),(26.25,1.35,.17)):
            self.sweep(at,d,v)
            self.sweep(at,d*.77,v*.56,-1,True)
        # Bounce transient in sync with the first visible court contact.
        for t in (7+.438,7+.438+.866):
            self.hit(t/BEAT,'tom',.155,.21,3)
        return self.mix()

    def mix(self):
        echo=filt(self.melody,(340,5100),'bandpass')
        for k,amount in enumerate((.24,.146,.069,.03),1):
            n=round(k*.75*BEAT*SR)
            self.melody[n:]+=echo[:-n,::(-1 if k%2 else 1)]*amount
        self.band*=self.duck[:,None]
        send=self.melody+.33*self.band
        music=self.band+self.melody*(.73+.27*self.duck[:,None])
        music+=.294*space(filt(send,246,'highpass'),2.55,851)
        music+=self.kit+.113*space(filt(self.kit,245,'highpass'),.82,617)
        music+=self.ambience
        s=np.arange(N)/SR
        gain=np.interp(s,[0,.018,3.74,4,10.64,10.82,12.9,13.07,15,24.3,25.8,26.22,26.25,27.8,29.3,30],
                       [-42,0,-.8,0,0,-2.8,-1.7,0,0,0,.4,-4,.8,0,-7,-75])
        return filt(music,27,'highpass')*(10**(gain/20)).astype('f')[:,None]


def game_audio():
    stem=bus()
    start=0
    for name,length in CUTS.items():
        x=np.fromfile(WORK/'takes'/f'{name}.f32',dtype='<f4').reshape(-1,2)
        assert len(x)==length*SR//RATE and np.isfinite(x).all()
        # Taper the original stereo field at hard picture cuts and ride the
        # level of the on-board engine separately from street ambience.
        f=np.linspace(0,np.pi/2,round(.037*SR))
        x[:len(f)]*=np.sin(f)[:,None]
        x[-len(f):]*=np.cos(f)[:,None]
        target={'rails':-20,'aboard':-20,'tunnel':-14,'crossing':-21,
                'taxi':-19,'harbour':-25,'paddock':-24}.get(name,-21)
        level=loudness(x[:len(x)//4800*4800])
        put(stem,start/RATE,x,10**((target-level)/20))
        start+=length
    return filt(stem,46,'highpass')


def master(music,game):
    music=music*(10**((-14.6-loudness(music))/20))
    x=music+game*.57
    x*=10**((-14.2-loudness(x))/20)
    # Stereo-linked lookahead and a little headroom for AAC overshoot.
    peak=maximum_filter1d(np.max(np.abs(x),axis=1),1201)
    gain=np.minimum(1.,.788/np.maximum(.001,peak))
    gain=np.minimum(gain,signal.lfilter([.00065],[1,-.99935],gain,zi=[.99935])[0])
    x*=uniform_filter1d(gain,713)[:,None]
    x[-9600:]*=np.cos(np.linspace(0,np.pi/2,9600))[:,None]
    print(f'Master {loudness(x):.2f} LUFS, peak {20*np.log10(abs(x).max()):.2f} dBFS, '
          f'peak reduction {-20*np.log10(gain.min()):.2f} dB',flush=True)
    return x.astype('f')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--score-only',action='store_true')
    parser.add_argument('--reuse-score',action='store_true')
    args=parser.parse_args()
    WORK.mkdir(parents=True,exist_ok=True)
    track=WORK/'Crossing.wav'
    if args.reuse_score:
        rate,cue=wavfile.read(track)
        assert rate==SR and cue.shape==(N,2)
    else:
        cue=Cue().write()
        print('Score',loudness(cue),'LUFS',flush=True)
        wavfile.write(track,SR,cue.astype('f'))
    if not args.score_only:
        wavfile.write(WORK/'mix.wav',SR,master(cue,game_audio()))
