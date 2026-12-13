"""Harbour Light • original 120 BPM instrumental for the five-minute gameplay cut.

All times in the arrangement are bars and beats in 4/4. The orchestra, electronic
instruments, kit, room responses and transitions are synthesized here from scratch.
"""
import argparse
import os
from functools import lru_cache
from pathlib import Path

for var in ('OPENBLAS_NUM_THREADS', 'OMP_NUM_THREADS', 'MKL_NUM_THREADS'):
    os.environ[var] = '1'

import numpy as np
from scipy import signal
from scipy.io import wavfile
from scipy.ndimage import maximum_filter1d, uniform_filter1d

SR = 48000
N = SR * 300
TAU = np.pi * 2
DEFAULT = Path(__file__).resolve().parents[1] / 'raw/score/Harbour.wav'


def time(seconds):
    return np.arange(round(seconds * SR), dtype=np.float64) / SR


def filt(x, hz, kind='lowpass', order=2):
    return signal.sosfilt(signal.butter(order, hz, kind, fs=SR, output='sos'), x, axis=0).astype('f')


def noise(rng, t, lo, hi):
    x = filt(rng.standard_normal(len(t)), (lo, hi), 'bandpass')
    return x / x.std()


def decay(t, s):
    return np.exp(-t / s)


def fade(t, attack, length, release):
    return (1 - decay(t, attack)) * decay(np.maximum(t - length, 0), release)


def phase(f):
    return np.cumsum(f, dtype=np.float64) * (TAU / SR)


def pitch(note):
    return 440 * 2 ** ((note - 69) / 12)


# A band-limited saw bank for bowed and brass-like unisons.
@lru_cache(None)
def wave(partials):
    a = np.arange(1, partials + 1)
    return np.fft.irfft(-32768j / a, 65536).astype('f')


@lru_cache(256)
def voice(name, note, variant):
    rng = np.random.default_rng([note, variant, ord(name[0]), 717])
    f = pitch(note)
    t = time(dict(sub=4.5, pick=2.4, keys=4, bow=6, horn=4, pulse=.65)[name])
    s = np.sin
    p = TAU * f * t
    if name == 'sub':
        # The click-free sub and the shorter, driven upper layer share a phase.
        p += .36 * (1 - decay(t, .014))
        y = .73*s(p) + .36*s(2*p) + .21*s(3*p) + .12*s(4*p)
        y += .48 * decay(t, .14) * s(3*p + 2.8*decay(t, .1)*s(p))
        return (.82*np.tanh(y * 1.17)).astype('f')
    if name == 'pulse':
        y = s(p + 2.4*decay(t, .062)*s(p)) + .35*s(2*p)
        return (y * decay(t, .122)).astype('f')
    if name == 'pick':
        # Slightly stiff strings, different pluck points, bridge and body modes.
        p += TAU * f * .00091 * (1 - decay(t, .045))
        y = np.zeros_like(t)
        for k in range(1, min(22, int(11500/f))):
            a = s(k * (.71 + .053*variant)) / k**1.26
            y += a * s(k*p*(1 + k*k*.000052)) * decay(t, .58/k**.66)
        y += .17 * noise(rng, t, 640, 5900) * decay(t, .007)
        return (y + .44*filt(y, (480, 1550), 'bandpass')).astype('f')
    if name == 'keys':
        p += .008*s(35*t)
        bell = s(3.008*p + .42*s(7.03*p)) * decay(t, .16)
        y = s(p + .74*s(2*p)*decay(t, .53) + .32*bell) + .25*s(2.006*p)*decay(t, .6)
        return (np.tanh(y*1.1) * decay(t, 1.24) * (.93 + .07*s(26*t))).astype('f')

    solo = name == 'horn'
    y = np.zeros((len(t), 2), 'f')
    table = wave(min(96, int(12500/f)))
    for i, cents in enumerate((-9, 6, 10, -5, -2, 2)):
        wobble = s(TAU*t*rng.uniform(.36, 1.1) + rng.uniform(0, TAU))
        vibrato = s(TAU*t*rng.uniform(4.5, 5.2)) * (1-decay(t, .42))
        drift = cents + 3*wobble + (9 if solo else 5)*vibrato
        drift -= (30 if solo else 12)*decay(t, .065)
        q = phase(f*(1 + drift*.000578)) + rng.uniform(0, TAU)
        y[:, i % 2] += table[(q*(65536/TAU)).astype('i') & 65535] * (1 + .14*wobble)
    y = filt(y, min(4300, (900 if solo else 400) + f*3.0))
    y += .46 * filt(y, (620, 1250), 'bandpass')
    if solo:
        core = p - .19*s(31*t)*(1-decay(t, .4))
        y += (1.72*s(core) + .57*s(2*core+.25) + .24*s(3*core))[:, None]
    # Keep the solo centre solid and the divided string parts wide.
    y = np.tanh((y + (.23 if solo else .09)*y[:, ::-1]) * (.26 if solo else .34))
    return y * ((.56 if solo else .61) / y[:SR//2].std())


@lru_cache(None)
def drum(name, variant):
    rng = np.random.default_rng([207, variant, sum(map(ord, name))])
    t = time(dict(kick=.7, rim=.31, snare=.6, hat=.18, open=.57, brush=.24,
                  rail=.78, crash=3.5, tom=1.2, boom=4.5)[name])
    s = np.sin
    def n(low, high):
        return noise(rng, t, low, high)
    if name == 'kick':
        p = phase(48 + 106*decay(t, .027) + 145*decay(t, .004))
        y = np.tanh(1.6*(s(p) + .23*s(2*p))*decay(t, .127))
        y += .2*n(1600, 6200)*decay(t, .008)
    elif name == 'snare':
        p = phase(187 + 99*decay(t, .022))
        y = (.9*s(p) + .33*s(1.62*p))*decay(t, .067)
        for d in [0, .011, .026]:
            y += .32*n(760, 7500) * (t>d)*decay(abs(t-d), .031 if d<.02 else .091)
        y = np.tanh(y*1.2)
    elif name == 'rim':
        y = (.51*s(1640*t) + .45*s(2800*t) + .37*s(4685*t))*decay(t, .029)
        y += .33*n(900, 4100)*decay(t, .014)
    elif name in ('hat','open','brush','crash'):
        length = dict(hat=.023, open=.093, brush=.033, crash=.65)[name]
        metal = sum(s(TAU*f*rng.uniform(.96,1.04)*t) for f in (3180, 4235, 5152, 6730, 7788))
        y = n(5300, 13300) + .125*metal
        if name == 'crash':
            y += .61*n(2600, 8800)
        if name == 'brush':
            y *= 1-decay(t, .025)
        y *= .47*decay(t, length)
    elif name == 'rail':
        y = sum(s(TAU*f*t)*decay(t, .134/(1+i)) for i,f in enumerate((697,1053,2040,3521)))
        y = .37*y + .38*n(430, 2500)*decay(t, .027)
    elif name == 'tom':
        p = phase([73.4, 110, 146.8, 92.5][variant] * (1 + .44*decay(t, .048)))
        y = (s(p)+.42*s(1.54*p)+.29*s(2.27*p))*decay(t, .195) + .42*n(160, 3100)*decay(t, .046)
    else:
        p = phase(36.7 + 48*decay(t, .09) + 9.55*decay(t, .83))
        y = (s(p)+.32*s(2*p))*decay(t, .7) + .37*n(70, 480)*decay(t, .43)
        y += .22*n(360, 5100)*decay(t, .65)
    return (y * (1-decay(t, .00065)) * np.minimum(1, (t[-1]-t)*90)).astype('f')


# Bass, inner parts and colour tones. Inversions keep common tones across cuts.
CHORDS = {
    'f': (30, 49, 57, 61, 64, 71),   # F#m11
    'd': (26, 50, 57, 61, 64, 66),   # Dmaj9
    'a': (33, 52, 57, 59, 61, 69),   # Aadd9
    'e': (28, 52, 56, 59, 64, 66),   # Eadd9
    's': (28, 52, 57, 59, 64, 66),   # Esus
    'b': (35, 50, 54, 57, 61, 66),   # Bm9
    'c': (37, 52, 56, 59, 61, 68),   # C#m7
    'i': (37, 52, 57, 61, 64, 69),   # A/C#
    'g': (32, 52, 56, 59, 64, 71),   # E/G#
    'm': (30, 50, 57, 61, 64, 66),   # Dmaj9/F#
    'v': (37, 49, 56, 59, 65, 68),   # C#7
    'j': (33, 52, 56, 59, 61, 64),   # Amaj9
    'h': (28, 50, 56, 61, 64, 66),   # E13
}
# The two-beat lift up a minor third and a tone is the call. Its descending
# answer is stretched, reharmonized and finally left hanging over the harbour.
CALL = [(0,73,.66),(.75,76,.22),(1,78,1.56),(2.75,73,.63),(3.5,71,.41),
        (4,69,1.34),(5.5,66,.42),(6,69,.79)]
ANSWER = [(0,71,.69),(.75,73,.19),(1,76,1.28),(2.5,73,.31),(3,71,.83),
          (4,68,1.27),(5.5,69,.36),(6,71,1.49)]
LIFT = [(0,78,1.26),(1.5,81,.32),(2,83,.68),(2.75,81,.22),(3,78,.75),
        (4,76,1.34),(5.5,73,.4),(6,76,1.25)]
SUSPEND = ANSWER[:5] + [(4,69,1.27),(5.5,66,.36),(6,71,1.49)]
HOME = [(0,73,.59),(.75,71,.2),(1,69,1.42),(2.5,66,.42),(3,64,.55),
        (4,66,2.7)]


class Score:
    def __init__(self):
        self.rng = np.random.default_rng(86430)
        self.kit, self.band, self.front, self.send = (np.zeros((N,2), 'f') for _ in range(4))
        self.duck = np.ones(N, 'f')

    @staticmethod
    def add(bus, start, x, gain, pan=0):
        i = round(start * SR)
        stop = min(N, i + len(x))
        if i >= stop:
            return
        assert i >= 0
        y = x[:stop-i]
        if x.ndim == 1:
            y = y[:, None]
        bus[i:stop] += y * (gain * np.sqrt(np.array([1-pan,1+pan], 'f')))

    def hit(self, b, name, vol, pan=0, variant=None):
        if variant is None:
            variant = int(self.rng.integers(4))
        x = drum(name, variant)
        scale = dict(kick=.83, snare=.89, hat=.84, open=.81, crash=.84, boom=.79).get(name,1.)
        self.add(self.kit, b*.5, x, vol*scale, pan)
        if name == 'kick':
            # Pre-open a small pocket in the bass before each transient.
            i = round(b*.5*SR)
            t = time(.32) - .006
            curve = 1 - min(.59, vol*.68)*np.minimum(1, (t+.006)/.006)*decay(t.clip(0), .094)
            start = i - round(.006*SR)
            off = max(0, -start)
            target = self.duck[start+off:max(0,start+len(t))]
            np.minimum(target, curve[off:off+len(target)], out=target)

    def note(self, b, kind, key, beats, vol, pan=0):
        variant = int(self.rng.integers(4)) if kind in ('pick','bow','horn') else 0
        x = voice(kind, key, variant)
        a,r = dict(bow=(.32,.37), horn=(.065,.128), sub=(.009,.042),
                   pulse=(.003,.038), pick=(.001,.145), keys=(.006,.24))[kind]
        length = beats*.5
        t = time(min(length+6*r, len(x)/SR))
        env = fade(t, min(a,length*.35), length, r)
        env *= np.minimum(1, (t[-1]-t)*56)
        if kind in ('bow','horn'):
            # A soft attack opens into the bow, followed by a quieter sustain.
            env *= (.8 + .2*np.sin(np.pi*t/max(.35,length))) if kind=='bow' else (.83+.17*decay(t,.37))
            env = env[:, None]
        x = x[:len(t)] * env.astype('f')
        lead = kind in ('pick','horn','keys')
        self.add(self.front if lead else self.band, b*.5, x, vol, pan)
        if lead:
            self.add(self.send, b*.5, x, vol*(.42 if kind=='horn' else .78), pan)

    def melody(self, bar, phrase, kind, vol, shift=0, speed=1, pan=0):
        for beat, key, length in phrase:
            v = vol * (.81 if length < .5 else 1) * self.rng.uniform(.94,1.065)
            self.note(bar*4 + beat*speed + self.rng.uniform(.001,.022), kind,
                      key+shift, length*speed, v, pan)

    def sweep(self, end, bars, vol, fall=False):
        t = time(bars*2)
        u = t / t[-1]
        if fall:
            u = 1-u
        for side in (-1,1):
            n = noise(self.rng, t, 300, 2400)*.62 + noise(self.rng, t, 2200, 9800)*u**2*.46
            n += .28 * np.sin(phase(93 * 2**(3.5*u))) * (1-u**6)
            y = n*u**2.2 * (1-decay((1-u)*t[-1], .026))
            self.add(self.kit, (end if fall else end-bars)*2, y.astype('f'), vol, side*.76)

    def chord(self, bar, symbol, pad, bass, groove='', keys=0, length=4):
        root,*notes = CHORDS[symbol]
        b = bar*4
        if pad:
            for i, key in enumerate(notes):
                self.note(b+i*.014, 'bow', key, length-.23, pad*[.95,.8,.67,.67,.57][i],
                          [-.12,.31,-.34,.19,-.22][i])
        if keys:
            for beat, v in ([(0,1),(1.72,.66),(3.48,.78)] if groove=='motor' else
                            [(.48,1),(2.77,.68)] if groove=='market' else [(0,1)]):
                for i,key in enumerate(notes[1:]):
                    self.note(b+beat+i*.016, 'keys', key, .72 if groove else 2.85,
                              keys*v*(1-.07*i), -.46+.25*i)
        if not bass:
            return
        figures = {
            '': [(0,length-.19,0)],
            'neon': [(0,.69,0),(.77,.58,0),(1.52,.32,12),(2,.62,0),
                     (2.76,.46,7 if bar%2 else 12),(3.51,.35,0)],
            'rail': [(0,1.29,0),(1.5,.34,12),(2.5,.88,0),(3.54,.27,12)],
            'market': [(0,1.3,0),(1.52,.61,7),(2.45,.42,12),(3.26,.59,0)],
            'motor': [(0,.55,0),(.76,.44,12),(1.49,.62,0),(2.24,.39,7),
                      (2.77,.4,0),(3.49,.36,12)],
            'rush': [(0,.77,0),(1,.39,0),(1.5,.33,12),(2,.75,0),(3,.38,0),(3.51,.36,12)]
        }
        for off, dur, interval in figures[groove]:
            # Keep pedal tones under the inversions.
            if interval == 7 and symbol in 'igm':
                interval = 12
            self.note(b+off, 'sub', root+interval, dur, bass*(.69 if interval else 1))

    def sequence(self, bar, symbol, style, vol):
        root, *notes = CHORDS[symbol]
        b = bar*4
        if style=='rail':
            for i in range(16):
                if (i+bar)%8 in (2,7):
                    continue
                key = [root+12, notes[0], notes[2], notes[0]][i%4]
                self.note(b+i*.25, 'pulse', key, .21, vol*(1 if i%3==0 else .54), (-1)**i*.42)
            return
        rhythm = dict(neon=[0,.75,1,1.5,2.25,2.5,3,3.5], motor=[0,.5,.75,1.5,2,2.5,2.75,3.5],
                      rush=[0,.5,.75,1,1.5,2,2.5,2.75,3,3.5], market=[.26,1,1.75,2.51,3.25])[style]
        order = ([0,2,1,3,2,4,3,1,3,2], [1,3,2,4,2,3,1,0,1,2], [0,1,3,2,4,1,3,2,1,3])[bar%3]
        for j,off in enumerate(rhythm):
            if bar%4==3 and j==len(rhythm)-2:
                continue
            idx = order[j]
            self.note(b+off+self.rng.uniform(.002,.016), 'pick' if style!='motor' else 'pulse',
                      notes[idx]+(12 if style=='market' else 0), .54,
                      vol*self.rng.uniform(.76,1.13), (-1)**j*.39)

    def beat(self, bar, style, v, fill=False):
        b = bar*4
        kicks = dict(neon=[0,1.5,2,3.25] if bar%2 else [0,.75,2,2.75],
                     rail=[0,2.5], market=[0,1.5,2.75], motor=[0,1,2,3],
                     rush=[0,1,2,3] if bar%4!=1 else [0,.75,1.5,2,3.5],
                     wide=[0,1.5,3], heart=[0,.55,2,2.55])[style]
        for off in kicks:
            if fill and off>=3:
                continue
            self.hit(b+off,'kick', v*(.47 if style=='heart' and off%1 else .82 if off%1 else 1))
        if style=='heart':
            return
        for off in ([2] if style in ('wide','rail') else [1,3]):
            self.hit(b+off+.014, 'rim' if style in ('market','rail') else 'snare', v*.64, .06)
            if style in ('rush','motor'):
                self.hit(b+off+.043, 'rim', v*.31, -.21)
        if style=='wide':
            return
        for i in range(8):
            pos = b+i*.5+self.rng.uniform(.002,.024)
            level = self.rng.uniform(.84,1.14)*v
            if style=='rail':
                if i%4 in (0,3):
                    self.hit(pos,'rail',level*(.155 if i%4 else .09), (-1)**(i//4)*.54)
            else:
                self.hit(pos,'open' if i in (3,7) and style!='market' else 'hat',
                         level*(.17 if i%2 else .074), -.27)
            if i%3!=1 or style in ('rush','motor'):
                self.hit(pos+.25+(.025 if style in ('market','motor') else 0),
                         'brush',level*.175,.41)
        if fill:
            for j, off in enumerate((2.5, 2.75, 3.25, 3.5, 3.75)):
                self.hit(b+off, 'tom', v*(.32+.076*j), .46-j*.19, [2,2,1,3,0][j])
        elif bar%2 and style in ('neon','rush','motor'):
            self.hit(b+2.754,'snare', v*.21, -.18)

    def solo(self, bar, phrase, v):
        # Continuous bow pressure with a little pitch scoop on the string changes.
        # Each event gives the start beat, target pitch, glide in seconds, pressure.
        t = time(phrase[-1][0]*.5+.45)
        knots, keys, pressure = [], [], []
        for off, key, glide, force in phrase:
            if keys:
                knots.append(off*.5-glide)
                keys.append(keys[-1])
                pressure.append(min(force,pressure[-1])*.71)
            knots.append(off*.5)
            keys.append(key)
            pressure.append(force)
        midi = np.interp(t,knots,keys)
        wobble = np.sin(TAU*5.25*t + .84*np.sin(4.3*t))
        amp = np.interp(t, knots, pressure)*(1-decay(t,.059))
        midi += amp*.127*wobble - .64*decay(t,.045) + .022*np.sin(17*t)
        p = phase(pitch(midi))
        y = sum(np.sin(p*k+.18*np.sin(k*2.7)) / k**1.18 for k in range(1,13))
        y += .055*noise(self.rng,t,800,5500)
        y = filt(y,4100) + .62*filt(y,(700,1250),'bandpass') + .41*filt(y,(2100,2800),'bandpass')
        y = (y*amp).astype('f')
        self.add(self.front,bar*2,y,v,-.13)
        self.add(self.send,bar*2,y,v*.86,.28)

    def bloom(self, bar, keys, v, bars=2):
        # Sparkling harmonics bloom out of the attack, in opposite stereo arcs.
        t = time(bars*2)
        u = t/t[-1]
        for side in (-1,1):
            y = np.zeros_like(t)
            for i,key in enumerate(keys):
                drift = .0019*np.sin((2.3+.49*i)*t+side*i)+side*.001
                p = phase(pitch(key)*(1+drift))
                y += np.sin(p+.34*np.sin(2.004*p)) * np.sin(np.pi*u**(1+i*.36))**2
            y += noise(self.rng,t,3600,10000)*np.sin(np.pi*u)*.24
            self.add(self.front,bar*2,y.astype('f'),v,side*.85)

    def fanfare(self, bar, keys, v):
        # Low, broad unison. Filter and pitch fall away together after the accent.
        t = time(2.75)
        for i,key in enumerate(keys):
            p = phase(pitch(key)*(1 + .029*decay(t,.096) + .0018*np.sin(17*t+i)))
            a = wave(62)[(p*(65536/TAU)).astype('i') & 65535]
            y = filt(a,750) + .85*filt(a,(650,4100),'bandpass')*decay(t,.38)
            y = np.tanh(1.37*y)*fade(t,.024,.62,.34)
            self.add(self.band,bar*2,y.astype('f'),v,(i-1)*.52)

    def strum(self, bar, c, volume):
        # Short muted chord upstrokes. Pick direction changes string order and stereo image.
        t = time(.34)
        for i, off in enumerate((.5,1.25,1.53,2.5,3.25) if bar%2 else (.52,1.51,2.25,3.5)):
            order = CHORDS[c][2:5]
            y = np.zeros_like(t)
            for k, key in enumerate(order if i%2 else order[::-1]):
                u = (t-k*.006).clip(0)
                p = TAU*pitch(key)*(u+.00041*(1-decay(u,.021)))
                y += (np.sin(p)+.58*np.sin(2.001*p)+.31*np.sin(4.006*p))*decay(u,.061)
            y += noise(self.rng,t,1700,6800)*.38*decay(t,.014)
            y = filt(np.tanh(y*.97),(350,4200),'bandpass')*fade(t,.001,.108,.028)
            self.add(self.front,bar*2+off*.5,y.astype('f'),volume*(.58 if off%1==.25 else 1),
                     .6 if i%2 else -.45)

    def arrange(self):
        hit, play, note = self.hit, self.melody, self.note
        # The opening hint of the tune is heard through a slowly widening chord.
        for j,c in enumerate('ffddbbse'):
            self.chord(j,c,.047+.007*j,.19 if j>=2 else .11)
            if j>=4:
                for k in range(2**(j-3)):
                    if j==7 and k>=12:
                        break
                    note(j*4+k*4/2**(j-3),'pulse', [42,49,54,61][k%4], .32,.14,(-1)**k*.32)
        play(0,CALL,'pick',.21,-12,2)
        play(4,SUSPEND,'keys',.18,-12,2)
        self.sweep(7.84,3.8,.12)
        for k in range(8):
            hit(24+k*.75,'tom',.14+.055*k,.3-k*.08,k%4)
        for j,c in enumerate('fdae',8):
            self.chord(j,c,.115,.34)
            hit(j*4,'kick',.84)
            if j<11:
                hit(j*4+2.5,'tom',.39,.18,0)
        play(8,CALL,'horn',.235,-12)
        play(10,ANSWER,'pick',.235)
        # Neon. A syncopated break gives way to running sixteenths.
        for j,c in enumerate('fdae' 'fdbe' 'dasf' 'bdse' 'fdbe',12):
            self.chord(j,c,.055 if j<20 else .083,.35,'neon' if j not in (20,21,31) else '')
            if j==31:
                hit(j*4,'kick',.69)
            else:
                self.beat(j,'wide' if j in (20,21) else 'neon',.76,j in (15,23,27))
            if j<20 or 24<=j<31:
                self.sequence(j,c,'neon',.121)
            if 24<=j<31:
                for k in (0,3,6,8,11,14):
                    note(j*4+k*.25,'pulse',CHORDS[c][1]+12,.22,.102,.15)
        play(14,ANSWER,'pick',.18)
        play(16,CALL,'horn',.21,-12)
        play(18,ANSWER,'horn',.2,-12)
        play(20,LIFT,'horn',.22,-12)
        play(22,HOME,'horn',.21,-12)
        play(24,CALL,'pick',.21)
        play(26,ANSWER,'keys',.152)
        play(28,CALL,'horn',.195)
        play(30,ANSWER[:4],'horn',.18)
        # Platform. A distant metallic double-stroke becomes a train rhythm.
        for j,c in enumerate('ffmm' 'bbcc' 'fdbbse',32):
            self.chord(j,c,.035+.004*(j-32),.25,'rail')
            if j>=34:
                self.sequence(j,c,'rail',.082+(j-34)*.006)
            if j>=36:
                self.beat(j,'rail',.54+.022*(j-36),j==43)
            else:
                hit(j*4+.75,'rail',.135,-.46)
                hit(j*4+1,'rail',.08,.56)
        play(32,HOME,'keys',.14,-12,2)
        play(40,CALL,'pick',.15,-12,2)
        for j in range(4):
            hit(180+j*.5, 'tom', .26+j*.06, .23-j*.12,3-j)
        # Leave the centre, especially 1–4 kHz, clear beneath station speech.
        for j,c in enumerate('ffdd' 'bbcc' 'ddii' 'bse',46):
            self.chord(j,c,.031 if j<57 else .044,.14 if j<57 else .18)
            if j%2==0:
                hit(j*4,'kick',.26)
            for k in (0,1.5,2.5):
                note(j*4+k,'pulse',CHORDS[c][0]+12,.35,.064,-.36)
            if j>=56:
                hit(j*4+.75,'rail',.051,.53)
                hit(j*4+1,'rail',.035,-.52)
        play(48,CALL,'keys',.071,-12,2,.34)
        play(54,SUSPEND,'keys',.069,-12,2,-.32)
        # Elevated. The full theme emerges from the tunnel.
        for j,c in enumerate('dasf' 'bdse',61):
            self.chord(j,c,.124,.335,keys=.06)
            self.beat(j,'wide',.71)
        play(61,LIFT,'horn',.221,-12)
        play(63,HOME,'horn',.226,-12)
        play(65,CALL,'horn',.22,-12)
        play(67,ANSWER,'horn',.211,-12)
        play(65,CALL,'pick',.164)
        # Shops and apartments. Brighter offbeats and a smaller room.
        for j,c in enumerate('agfd' 'ibse' 'agfd' 'bc',69):
            self.chord(j,c,.052,.281,'market',.108)
            if j not in (73,82):
                self.beat(j,'market',.57,j==76)
            else:
                hit(j*4,'rim',.34,.33)
            if j not in (73,74,79,80):
                self.sequence(j,c,'market',.112)
        play(71,CALL,'pick',.179)
        play(73,[(0,76,1), (1.5,73,.56),(2.5,69,.81),(4,66,1.6),(6,71,1.3)],'keys',.16)
        play(75,ANSWER,'pick',.166)
        play(79,CALL,'horn',.155,-12)
        # Macchina. Electric piano stabs, octave bass, the motor building up.
        for j,c in enumerate('bvfd' 'bhih' 'fvdj' 'bdfg' 'bse',83):
            self.chord(j,c,.043+.003*(j-83),.31 if j<91 else .35,'motor',.11 if j<95 else .072)
            if j<101:
                self.beat(j,'market' if j<87 else 'motor',.61 if j<91 else .76,j in (90,98))
            if j<99:
                self.strum(j,c,.112 if j<91 else .145)
            if 87<=j<101:
                self.sequence(j,c,'motor',.093 if j<95 else .139)
            if 95<=j<101:
                self.sequence(j,c,'rail',.082)
        turn = [(0,66,.42),(.76,69,.52),(1.5,73,.77),(2.76,69,.21),(3,71,.71),
                (4.5,68,.49),(5.25,71,.45),(6,73,1.2)]
        play(83,turn,'keys',.203)
        play(85,CALL,'pick',.169,-12)
        play(87,turn,'pick',.176)
        play(89,ANSWER,'keys',.16)
        play(91,[(0,69,1.1),(1.5,73,.55),(2.25,71,.65),(3,69,.65),
                 (4,68,1.1),(5.5,71,.38),(6,73,.59),(7,77,.86)],'horn',.181,-12)
        play(93,LIFT,'horn',.18,-12)
        play(95,[(0,78,.78),(1,73,.44),(1.75,71,.45),(2.5,69,.78),(3.5,66,.31),
                 (4,69,1.35),(5.5,73,.25),(6,76,1.32)],'horn',.193,-12)
        play(97,ANSWER,'horn',.197,-12)
        play(99,CALL[:5],'pick',.206)
        play(100,[(0,64,.67),(.75,66,.23),(1,69,.79),(2,71,.75),(3,73,.64),
                  (4,76,.47),(4.5,78,.4),(5,80,.83),(6,83,.92)],'pick',.176)
        for i in range(8):
            hit(402+i*.25,'snare',.09+i*.049,(-1)**i*.26)
        # Hills. Hold the harmony for two bars, then let the strings answer.
        for j,c in enumerate('ddaaffee' 'bbddaa' 'sse',102):
            if j%2==0:
                self.chord(j,c,.092,.218,length=8 if j<118 else 4)
            if 110<=j<118:
                hit(j*4,'tom',.294,-.19,0)
                hit(j*4+2.5,'tom',.17,.33,1)
                self.sequence(j,c,'neon',.086)
        play(102,LIFT,'pick',.193,-12,2)
        play(106,ANSWER,'keys',.169,-12,2)
        play(110,CALL,'horn',.169,-12,2)
        play(114,SUSPEND,'horn',.162,-12,2)
        # Night. A heartbeat, a chase and finally both octaves of the tune.
        for j,c in enumerate('ffmm' 'fbde' 'fdbe' 'dasf' 'bdse' 'fdb',119):
            self.chord(j,c,.04 if j<123 else (.078 if j<131 else .113),
                       .34,'rail' if j<123 else 'rush')
            if j==130:
                for i in range(12):
                    hit(j*4+i*.25,'snare',.13+i*.027,.32*np.sin(i*1.14))
            elif j==141:
                hit(j*4,'kick',.8)
                hit(j*4+1,'tom',.56,-.1,1)
            else:
                style = 'heart' if j<123 else 'wide' if j in (131,132) else 'rush'
                self.beat(j,style,.77 if j<131 else .84,j in (126,138))
            if 121<=j<141 and j!=130:
                self.sequence(j,c,'rail' if j<127 else 'rush',.119)
            if 131<=j<141:
                for k in (0,1.5,2,3.5):
                    note(j*4+k,'pulse',CHORDS[c][1],.46,.136)
        play(119,CALL,'pick',.175,-12,2)
        play(123,turn[:5]+[(4.5,66,.49),(5.25,69,.45),(6,73,1.2)],'horn',.173,-12)
        play(125,ANSWER,'horn',.176,-12)
        crest = [(0,71,.67),(.75,73,.19),(1,76,.78),(2,78,1.54),
                 (4,81,1.88),(6,78,.66),(6.75,76,.21),(7,73,.75)]
        for j, phrase in ((127,CALL),(129,ANSWER),(131,LIFT),(133,HOME),
                          (135,crest),(137,ANSWER),(139,CALL)):
            play(j,phrase,'horn',.249,-12)
            play(j,phrase,'pick',.176)
            if j>=131:
                play(j,phrase,'horn',.117)
        # Sustain the last question into the cut.
        play(141,[(0,71,2.4),(2.5,73,.4),(3,71,.71)],'horn',.193,-12)
        # Return across the water. Resolve to A at 298 seconds.
        for j,c in enumerate('ddiibsea',142):
            self.chord(j,c,.093-.006*(j-142),.213 if j<148 else .14,keys=.066)
        play(142,CALL,'keys',.149,-12,2)
        play(146,[(0,71,1.7),(2,73,1.4),(4,76,2.84),(8,71,1.29),(10,68,1.15),
                  (12,69,2.2)],'pick',.184)
        for j in (8,12,20,28,32,40,61,69,83,91,99,102,119,123,127,131,139,142):
            if j in (8,32,61,102,119,131,142):
                hit(j*4,'boom',.69 if j==8 else .405)
                self.sweep(j,1.55,.085,True)
            if j not in (32,119,142):
                hit(j*4,'crash',.185 if j in (8,61,131) else .118,-.27)
        for j,d,v in ((12,1,.077),(20,2,.06),(28,2,.078),(32,.75,.084),(40,2,.057),
                      (46,1,.044),(61,2,.063),(69,.75,.049),(83,1,.064),(91,2,.064),
                      (99,2,.08),(102,2,.105),(119,.75,.055),(123,1,.063),(127,2,.076),
                      (131,3,.105),(139,1,.075),(142,1,.087)):
            self.sweep(j,d,v)

        # Three exposed solos. Each follows a different harmonic rhythm.
        self.solo(0,[(0,66,0,.24),(3,69,.13,.55),(4,73,.21,.76),
                     (6.5,71,.09,.38),(8,69,.14,.53),(11,66,.23,.7),(14,66,.06,0)],.143)
        self.solo(102,[(0,69,0,.7),(2.75,71,.13,.57),(3,73,.06,.84),(6,76,.3,.85),
                       (8,73,.23,.54),(11.5,71,.15,.4),(12,69,.13,.75),
                       (14.5,68,.08,.54),(16,66,.18,.98),(21,69,.27,.68),
                       (22,73,.11,.73),(24,71,.14,.67),(27,68,.12,.58),
                       (29,66,.17,.42),(31,64,.08,0)],.167)
        self.solo(142,[(0,66,0,.61),(3,69,.19,.53),(4,73,.13,.72),(7.5,71,.22,.71),
                       (8,69,.13,.57),(12,64,.29,.45),(15,64,.06,0)],.127)
        for bar,keys,level in [(0,[73,76,78,85],.021),(6,[71,76,78],.017),
                               (8,[73,78,81,88],.028),(60,[71,76,83],.011),
                               (62,[73,76,81],.024),(102,[73,76,78,81],.021),
                               (108,[71,76,80],.019),(116,[73,76,81],.019),
                               (131,[73,76,78,81],.029),(142,[73,76,78],.021),
                               (148,[71,76,81],.025)]:
            self.bloom(bar,keys,level)
        for j,keys,v in [(8,[42,49,54],.181),(10,[45,52,57],.108),(32,[42,49,54],.081),
                         (61,[38,45,54],.127),(119,[42,49,54],.105),(131,[38,45,54],.146),
                         (135,[47,54,62],.122),(139,[42,49,54],.141),(142,[38,45,54],.089)]:
            self.fanfare(j,keys,v)

    def room(self, x, rt, brightness):
        # Independent diffuse tails, short lateral reflections and a darker late field.
        rng = np.random.default_rng(brightness)
        t = time(rt)
        wet = np.empty_like(x)
        for side in range(2):
            h = rng.standard_normal(len(t))
            h = filt(h, brightness) * decay(t, rt*.086) + filt(h, 1600)*decay(t, rt*.15)
            h *= (1-decay(t,.034)) * np.minimum(1,t/.024)
            h /= np.linalg.norm(h)
            # Tame long ringing modes before adding the first reflections.
            freq = np.fft.rfft(h)
            h = np.fft.irfft(freq / np.sqrt(1 + (abs(freq)/3.3)**2),len(t))
            h *= (1-decay(t,.012)) * (1-decay(rt-t,.15))
            for ms, amp in [(21,.31),(35,-.28),(53,.22),(78,.17),(103,-.126)]:
                h[round((ms+rng.uniform(-4,4))*SR/1000)] += amp
            wet[:,side] = signal.oaconvolve(x[:,side] + .18*x[:,1-side], h.astype('f'))[:N]
        return wet

    def mix(self):
        echo = filt(self.send,(330,4900),'bandpass')
        for i,v in enumerate((.33,.176,.092,.057),1):
            delay = round(i*.375*SR)
            self.front[delay:] += echo[:-delay,::(-1 if i%2 else 1)]*v
        del echo
        self.band *= self.duck[:,None]
        self.send += .47*self.band + .16*self.front
        self.front += .34*self.room(filt(self.send,210,'highpass'),2.88,6500)
        del self.send
        self.kit += .145*self.room(filt(self.kit,235,'highpass'),.87,7800)
        self.front *= (.78+.22*self.duck[:,None])
        self.front += self.band
        self.front += self.kit
        del self.band, self.kit
        # The sides get a little more room above the mono bass range.
        side = filt(self.front[:,0]-self.front[:,1],185,'highpass')*.115
        self.front[:,0] += side
        self.front[:,1] -= side
        # Automation follows the edit, including the station announcements and tail.
        rides = [(0,-48),(.025,1),(14.8,0),(15.65,-8),(15.95,-16),(16,1.6),(19,0),
                 (39,0),(39.88,-4),(40,0),(47,0),(48,1),(52,0),(62,0),(63.9,-6),(64,0),
                 (90,0),(92,-2.5),(119,-2.5),(122,0),(137,0),(138,-.65),(166,-.65),
                 (182,0),(201.5,.4),(203.75,-7),(204,0),(220,0),(236,-1.3),(238,0),
                 (254,0),(260,.45),(261.48,0),(261.91,-11),(262,1),(264,.5),(281,.5),
                 (283.9,-6),(284,0),(298.52,0),(299.38,-17),(299.94,-56),(300,-120)]
        curve = np.interp(np.arange(N)/SR,*zip(*rides))
        self.front *= (10**(curve/20)).astype('f')[:,None]
        return filt(self.front,25,'highpass')


def loudness(x):
    # BS.1770 K-weighting at 48 kHz, 400 ms windows with 75% overlap.
    sos = [[1.53512485958697,-2.69169618940638,1.19839281085285,1,-1.69065929318241,.73248077421585],
           [1,-2,1,1,-1.99004745483398,.99007225036621]]
    y = signal.sosfilt(sos,x,axis=0)
    p = (y*y).reshape(-1,SR//10,2).mean(axis=1).sum(axis=1)
    w = np.convolve(p,np.ones(4)/4,'valid')
    floor = 10**((-70+.691)/10)
    gate = max(floor,.1*w[w>floor].mean())
    return -.691+10*np.log10(w[w>gate].mean())


def master(x):
    # Gentle stereo-linked bus compression followed by 6 ms lookahead peak control.
    rms = np.sqrt(np.mean(x.reshape(-1,480,2)**2,axis=(1,2)))
    env = signal.lfilter([.062],[1,-.938],rms)
    reduction = np.maximum(0,20*np.log10(np.maximum(env,.0001)/.265))*.45
    x *= (10**(-np.interp(np.arange(N)/480,np.arange(len(env)),reduction)/20)).astype('f')[:,None]
    x *= 10**((-17.2-loudness(x))/20)
    peak = np.max(np.abs(x),axis=1)
    ceiling = 10**(-2.45/20)
    gain = ceiling/np.maximum(ceiling,maximum_filter1d(peak,577))
    gain = np.minimum(gain,signal.lfilter([.00035],[1,-.99965],gain,zi=[.99965])[0])
    x *= uniform_filter1d(gain,481).astype('f')[:,None]
    print(f'Integrated {loudness(x):.2f} LUFS, sample peak {20*np.log10(abs(x).max()):.2f} dBFS, '
          f'max limiter reduction {-20*np.log10(gain.min()):.2f} dB')
    return x


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path,nargs='?',default=DEFAULT)
    args = parser.parse_args()
    args.output.parent.mkdir(exist_ok=True,parents=True)
    score = Score()
    score.arrange()
    voice.cache_clear()
    drum.cache_clear()
    x = score.mix()
    del score
    y = master(x)
    assert y.shape == (N,2) and np.isfinite(y).all() and abs(y).max()<1
    tmp = args.output.with_name(f'.{args.output.name}.{os.getpid()}.tmp')
    try:
        wavfile.write(tmp, SR, y)
        tmp.replace(args.output)
    finally:
        tmp.unlink(missing_ok=True)


if __name__ == '__main__':
    main()
