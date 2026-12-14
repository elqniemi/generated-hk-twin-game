"""One Frame Ahead. Original instrumental and location-sound mix, stereo 48 kHz.

Forty bars at 80 bpm. The three notes on the paper recur at each match
cut. The last iteration is missing its reply. No sampled instruments.
"""
import argparse
from pathlib import Path
import subprocess as sp
import tempfile

import numpy as np
from scipy import signal
from scipy.io import wavfile

from film import encoder

SR = 48000
SECONDS = 120
N = SECONDS * SR
BEAT = .75
TAU = np.pi * 2
ROOT = Path(__file__).resolve().parents[1]


def time(duration):
    return np.arange(round(duration * SR)) / SR


def gate(t, attack, release):
    return (np.minimum(1, t / attack) ** .68 *
            np.minimum(1, np.maximum(0, t[-1] - t) / release) ** 1.48)


def pitch(note):
    return 440 * 2 ** ((note - 69) / 12)


def shape(x, lo=0, hi=0, order=2):
    if lo and hi:
        sos = signal.butter(order, (lo, hi), 'bandpass', fs=SR, output='sos')
    elif lo:
        sos = signal.butter(order, lo, 'highpass', fs=SR, output='sos')
    else:
        sos = signal.butter(order, hi, 'lowpass', fs=SR, output='sos')
    return signal.sosfilt(sos, x, axis=0).astype('f')


def bus():
    return np.zeros((N, 2), 'f')


def rms(x):
    return float(np.mean(x ** 2, dtype='d') ** .5)


def fade(points):
    return np.interp(np.arange(N) / SR, *zip(*points)).astype('f')[:, None]


def place(track, when, x, level=1., pan=0.):
    start = round(when * SR)
    count = min(len(x), len(track) - start)
    if count <= 0:
        return
    if np.ndim(x) == 1:
        x = x[:count, None]
    else:
        x = x[:count]
    track[start:start+count] += x * np.sqrt([1.-pan, 1.+pan]) * level


def air(rng, t, lo, hi):
    data = shape(rng.standard_normal(len(t), dtype='f'), lo, hi)
    return data / rms(data)


def room(x, rng, length, rolloff, predelay):
    """Two decorrelated, frequency-dependent tails and early wall returns."""
    wet = bus()
    mono = x.mean(axis=1)
    t = time(length)
    for k in range(2):
        ir = air(rng, t, 215, rolloff)
        ir *= np.exp(-6.3*t/length)
        ir *= np.minimum(1., t/.043)
        ir /= np.linalg.norm(ir)
        for i, dt in enumerate([.003, .021, .051, .094, .171]):
            ir[round(SR * (dt + rng.random()*.01))] += (.39 if k != i % 2 else -.28) * .76**i
        n = round(predelay * SR)
        wet[n:, k] = signal.oaconvolve(mono, ir)[:N-n]
    return wet


def strings(notes, bass, rng, duration, level, target, at, bright):
    # The left and right ranks drift independently, like the divide-down
    # oscillators and slow, slightly unequal ensemble lines of an old synth.
    t = time(duration)
    coat = np.sin(.5*np.pi*gate(t, min(duration*.4, 1.63), min(2.06, duration*.49)))**1.36
    for j, n in enumerate(notes):
        freq = pitch(n)
        shift = rng.uniform(-.00087, .00087)
        start = at + rng.uniform(.0, .057)
        amp = level*(1 if j == 0 else .87 if j == 1 else .63)
        for sign in (-1, 1):
            lfo = TAU*rng.random()
            phase = TAU*freq*(1.+shift+sign*.00196)*t + rng.random()*TAU
            phase += freq * (.0011*np.sin(1.71*t+lfo) + .00033*np.sin(4.32*t+.8*lfo))
            tone = np.sin(phase) + .24*np.sin(2*phase+.3)
            overtone = .19*np.sin(3*phase+lfo)+.097*np.sin(4*phase)+.064*np.sin(5*phase+.5)
            tone += bright*overtone*(.72+.28*np.sin(t*2.7+lfo))
            place(target, start, tone*coat, amp*.61, .65*sign)
    phase = TAU*pitch(bass+12)*t+.12*np.sin(2.7*t)
    place(target, at, (np.sin(phase)+.115*np.sin(2*phase))*coat, level*.63)


def key(tune, start, note, rng, length, level, pan, touch=1):
    # An FM tine at the attack, with a second slightly flat pickup.
    t = time(length)
    p = TAU*pitch(note)*t + .034*np.sin(35*t)*np.minimum(1., t*2)
    mod = (1.3*np.exp(-t*15.)+.27*np.exp(-t*2.2))*touch*np.sin(2.008*p+.12)
    tine = np.sin(p+mod) + .32*np.sin(p*.997+mod*.53)
    tine += (.163*np.sin(p*2.001)+.071*np.sin(3.981*p))*np.exp(-t*3)
    tine += .056*air(rng, t, 1700, 6200)*np.exp(-t*100.)
    env = gate(t, .009, .28)*(.47*np.exp(-t*3.93)+.53*np.exp(-t*.95))
    place(tune, start, tine*env, level, pan)


def kick(track, start, level):
    t = time(.67)
    p = TAU*(47.5*t+1.67*(1.-np.exp(-t*39))+.44*(1.-np.exp(-t*155)))
    env = np.exp(-t*9.08) * gate(t, .0016, .13)
    place(track, start, np.tanh(1.43*np.sin(p))*env, level)


def low(track, start, note, length, level, slide=0):
    t = time(length)
    p = TAU*pitch(note)*(t+.004*(1.-np.exp(-32*t))*slide)
    env = gate(t, .047, min(.49, length*.59))*(.67+.33*np.exp(-t*5))
    tone = np.sin(p)+.34*np.sin(2*p+.37)+.19*np.sin(3*p)*np.exp(-t*2.1)
    place(track, start, np.tanh(tone*1.11)*env, level)


def brushes(track, start, rng, level, short):
    length = .114 if short else .312
    t = time(length)
    brush = air(rng, t, 6400, 12300) if short else air(rng, t, 750, 4990)
    if not short:
        body = np.sin(TAU*(188*t+.8*(1.-np.exp(-30*t))))
        brush = brush*.72 + 1.13*body + .124*np.sin(TAU*839*t)
    brush *= np.exp(-t*(46 if short else 15)) * gate(t, .006, .04)
    place(track, start, brush, level, rng.uniform(.19, .45) if short else -.17)


# Bass, upper voices, duration in bars, colour. F# minor, suspensions held
# through the change to the relative major. The final C# has no third.
CHANGES = [
    (30, (52, 57, 61, 68), 2, .37), (26, (54, 57, 61, 64), 2, .36),
    (35, (54, 57, 62, 73), 2, .59), (37, (52, 56, 61, 71), 2, .59),
    (30, (52, 57, 61, 68), 2, .80), (26, (54, 57, 61, 64), 1, .88),
    (33, (52, 59, 61, 68), 2, 1.0), (32, (52, 56, 59, 66), 1, .85),
    (30, (52, 57, 61, 68), 1, .87), (28, (52, 56, 59, 66), 1, .81),
    (26, (54, 57, 61, 64), 2, .74), (35, (54, 57, 62, 73), 1, .66),
    (37, (56, 59, 61, 66), 1, .75), (30, (52, 57, 61, 68), 1, .64),
    (26, (54, 57, 61, 64), 1, .48), (35, (54, 57, 62, 73), 1, .60),
    (37, (56, 59, 61, 66), 1, .72), (30, (52, 57, 61, 68), 1, .85),
    (28, (52, 56, 59, 66), 1, .91), (26, (54, 57, 61, 64), 2, 1.0),
    (33, (52, 59, 61, 68), 1, .87), (32, (52, 56, 59, 66), 1, .72),
    (30, (52, 57, 61, 68), 2, .61), (26, (54, 57, 61, 64), 1, .38),
    (37, (56, 59, 61, 66), 3, .35), (35, (54, 57, 62, 73), 2, .47),
    (25, (49, 56, 59, 66), 2, .37),
]

# Beats are relative to the first note of each phrase. A-B-C# then
# G# leaves a ninth suspended over the bass on the return.
PHRASES = [
    (3.5, .47, [(0, 68), (1.5, 64)]),
    (8.5, .52, [(0, 61), (.75, 66), (3, 64)]),
    (14., .77, [(0, 73), (.75, 71), (2, 66), (4.5, 69)]),
    (18.5, .53, [(0, 68), (3., 66), (4.5, 64)]),
    (23.625, .75, [(0, 64), (.5, 69), (1.25, 71), (2, 73), (3.5, 68), (5, 64), (7.5, 61)]),
    (30.375, .59, [(0, 66), (1, 69), (1.75, 71), (3, 73)]),
    (33., .67, [(0, 76), (1.5, 73), (2.5, 71), (4, 69), (6.25, 68), (7.5, 64), (8, 71)]),
    (40.125, .48, [(0, 68), (.75, 66), (2.5, 64)]),
    (43.125, .69, [(0, 69), (.75, 71), (1.5, 73), (3, 68), (4.75, 66), (5.5, 64)]),
    (49., .81, [(0, 73), (.75, 71), (2, 66), (4.5, 69)]),
    (54.75, .54, [(0, 62), (1.5, 66), (2.5, 69), (3.5, 71), (4.5, 68)]),
    (60., .59, [(0, 69), (1, 68), (2.25, 64)]),
    (63., .82, [(0, 73), (.75, 71), (2, 66), (4.5, 69)]),
    (69.75, .49, [(0, 68), (1, 66), (2, 64)]),
    (72., .85, [(0, 69), (.75, 71), (1.5, 73), (3, 68), (3.75, 66), (5, 64), (6.75, 59)]),
    (78., .59, [(0, 66), (.75, 69)]),
    (80., .76, [(0, 73), (.75, 71), (2, 66), (4.5, 69)]),
    (84., .65, [(0, 73), (1.5, 76), (3.5, 71), (5, 68), (7.5, 64)]),
    (91.125, .53, [(0, 61), (.75, 66), (2.75, 69), (4, 68), (6, 64)]),
    (97., .46, [(0, 66), (1, 69), (1.75, 71), (3., 73)]),
    (101.625, .49, [(0, 73), (.75, 71), (2, 66)]),
    (109.875, .57, [(0, 61), (1.5, 66), (3., 69)]),
    (115., .48, [(0, 73), (.75, 71)]),
]


def dub(keys, rng):
    send = shape(keys, 340, 3600)
    tail = bus()
    for echo in range(1, 7):
        delay = round(SR*BEAT*(.75*echo + rng.uniform(-.011, .011)))
        reflected = send[:-delay, ::-1] if echo % 2 else send[:-delay]
        tail[delay:] += .36*.63**(echo-1) * reflected
    return tail


def score():
    rng = np.random.default_rng(115629)
    pads, tune, rhythm, percussion = bus(), bus(), bus(), bus()
    bar = 0
    for root, notes, bars, bright in CHANGES:
        start = bar * 3
        strings(notes, root, rng, 3*bars+2.32, .058, pads, start, bright)
        for i in range(bars):
            at = start + i*3
            if at < 12:
                low(rhythm, at+.05, root, 3.4, .041)
            elif at < 24 or 90 <= at <= 99 or 108 <= at <= 114:
                low(rhythm, at+.03, root, 2.92, .112)
                if at < 24:
                    kick(rhythm, at, .117)
            elif 24 <= at < 90:
                drive = .46 if 63 <= at < 72 else .78 if 48 <= at < 57 else 1.
                for beat, level in [(0, 1), (2, .64)]:
                    kick(rhythm, at+beat*BEAT, .283*drive*level)
                if at in (30, 45, 69, 75, 84):
                    kick(rhythm, at+BEAT*3.48, .156*drive)
                if at < 63 or at >= 72:
                    brushes(percussion, at+BEAT*2+.028, rng, .076*drive, False)
                    for beat in (.49, 1.53, 2.49, 3.53):
                        brushes(percussion, at+BEAT*beat+rng.uniform(-.007,.008), rng,
                                (.028 if beat<1 or beat>3 else .018)*drive, True)
                low(rhythm, at+.032, root, 1.51, .179, int(i==0))
                low(rhythm, at+1.49, root, .953, .15*drive)
                low(rhythm, at+2.36, root+(7 if bar%2==0 else 12), .69, .076*drive)
                if at in (24, 27, 30, 33, 36, 39, 42, 45, 57, 60, 72, 75, 78, 81, 84, 87):
                    for j, off in enumerate((.5, 1.22, 2.5, 3.25)):
                        key(tune, at+off*BEAT+.013, notes[j % 3], rng, 1.06, .048, -.33, .45)
            bar += 1
    assert bar == 40
    for i, (start, vol, notes) in enumerate(PHRASES):
        for j, (off, note) in enumerate(notes):
            timing = start+off*BEAT + (0 if j==0 else rng.uniform(-.016, .018))
            amp = .168*vol*(1 if not j else rng.uniform(.72, 1.04))
            key(tune, timing, note, rng, 3.49, amp, .1*np.cos(i*1.21), rng.uniform(.6, 1.07))
            if start in (14., 33., 49., 63., 80., 101.625, 115.):
                key(tune, timing+.028, note-12, rng, 2.72, .49*amp, -.14, .51)
                if not j:
                    key(tune, timing+.043, note+12, rng, 1.76, .19*amp, .41, .5)
    # A slow swell appears backwards at the door, on the bus and when
    # crossing the harbour. The reverb carries over the hard picture cuts.
    for at, note in [(5, 64), (14, 73), (23, 69), (36.65, 73), (49, 73), (63, 73),
                     (76, 71), (80, 73), (91, 69), (101, 66), (108, 61)]:
        t = time(2.07)
        tone = np.sin(TAU*pitch(note)*t + .42*np.sin(8*t))
        tone += .9*np.sin(TAU*pitch(note)*.996*t)
        place(tune, at-2., tone*gate(t, 2., .185)**4, .022, -.39)
    tune += dub(tune, rng)
    blend = pads*.92+tune+percussion*.63
    verb = .54*room(blend, rng, 4.88, 5450, .051)
    music = shape(pads+tune+verb+percussion+rhythm, 29, 15100)
    music *= fade([(0,.0), (1.46,.63), (4.,.78), (11.,.7), (14.,.92), (23.,.86),
                   (24.,1.), (37.,1.02), (48.,.93), (56.,.9), (61.,.99), (64.,.78),
                   (69.,.66), (71.86,1.), (79.,.99), (86.,.96), (91.,.82), (100.,.65),
                   (103.86,.51), (105.85,.057), (106.,0.), (108.5,0.), (109.4,.74),
                   (115.,.82), (119.09,.77), (119.78,.31), (120.,0.)])
    return np.tanh(music*1.29)


def foley():
    """Everything added to the engine's diegetic track is synthesized here."""
    rng = np.random.default_rng(470611)
    world, effects = bus(), bus()
    # Rain changes perspective from roof to street to metal canopy. The
    # film's interior joins and time jumps still share one weather bed.
    for side in range(2):
        t = time(SECONDS)
        water = air(rng, t, 670, 10020) + air(rng, t, 123, 1730)*.62
        water *= (.91+.057*np.sin(.59*t+side)+.084*np.sin(.83*t))
        world[:, side] = water*.0115
    world *= fade([(0,0.), (.6,.69), (4.87,.88), (5.,1.39), (6.98,1.14),
                   (7.42,.19), (22.81,.18), (23.23,1.34), (32.89,1.42), (33.25,.84),
                   (39.82,.81), (40.2,.09), (42.54,.12), (43.,.63), (49.,1.1),
                   (56.,.7), (62.74,.65), (63.,1.24), (72.,.65), (76.,1.19),
                   (86.,.72), (94.,.66), (101.,.58), (108.,.77), (114.85,.61), (115.,1.)])
    # Isolated beads ping on the ceiling just above the upper deck.
    for begin, duration, level in [(0,5,1.),(33,7,1.18),(43,6,.64),(56,7,.76),(86,29,.49)]:
        for i in range(round(14*duration)):
            start = begin+rng.uniform(0, duration)
            t = time(.068)
            reson = TAU*rng.uniform(620,1790)*t
            drop = np.sin(reson*(1.+.4*np.exp(-78*t)))+.54*air(rng,t,1700,8000)
            drop *= np.exp(-t*rng.uniform(77, 170))*gate(t,.001,.01)
            place(effects, start, drop, rng.uniform(.006,.034)*level, rng.uniform(-.93,.93))
    # Close scanner, door tracks and brief paper scrape.
    for when, duration, freq, level in [(10.45,.123,2150,.052),(73.88,.113,1190,.039)]:
        t = time(duration)
        place(effects, when, np.sin(TAU*freq*t)*gate(t,.007,.012), level, .24)
    for when, duration, level in [(6.33,1.03,.024),(13.69,.55,.033),(15.49,.62,.017),
                                  (24.26,.9,.024),(100.93,.48,.023),(105.36,.41,.018)]:
        t = time(duration)
        paper = air(rng,t,1670,9000)*(.68+.234*np.sin(33*t)+.18*np.sin(79*t))
        place(effects, when, paper*gate(t,.12,duration*.67), level, -.24)
    # Traction air and two sets of wheel contacts on the MTR.
    for at in (40.08,40.93,41.76,42.57):
        for offset in (0., .123):
            t = time(.31)
            rail = .74*air(rng,t,149,970)+np.sin(TAU*146*t)
            place(world, at+offset, rail*np.exp(-21*t)*gate(t,.002,.07), .041, .46)
    # Wet tyres split to either side as a vehicle goes past the window.
    for when, length, speed, volume in [(2.1,2.2,-1,.026),(26.87,2.3,1,.038),(29.3,3.,-1,.048),
                                       (35.2,2.9,1,.03),(44.,3.,1,.032),(59.2,2.8,-1,.038)]:
        t = time(length)
        d = (t/length-.5)*8.
        pan = np.tanh(d*.65)*speed*.82
        doppler = t - np.sqrt(1.+d*d)*.017
        body = np.sin(TAU*105*doppler)+.32*np.sin(TAU*211*doppler)
        tyres = (.69*air(rng,t,420,3580)+.33*body)*gate(t,.23,.33)/np.sqrt(1+d*d)
        place(world, when, tyres[:, None]*np.stack((1.-pan, 1.+pan),axis=1)**.5, volume)
    # One louder mechanical advance in the clock before the rush.
    for i in range(8):
        t = time(.264)
        tick = np.sin(TAU*(1190 if i%2 else 934)*t)+air(rng,t,520,4520)
        place(effects, 63.5+i, tick*np.exp(-t*48)*gate(t,.001,.07),
              .118 if i==7 else .034, .13)
    # Shutter at the three predicted places and the fresh print. Two
    # curtains, a low clack, then the short advance of the motor.
    for when, vol in [(14.,.77),(49.,.69),(63.,.77),(80.,.69),(106.,1.28)]:
        for dt, tone, lev in [(0.,291,.108),(.029,601,.077),(.125,339,.069),(.151,1514,.037)]:
            t = time(.124)
            click = air(rng,t,487,8250)+np.sin(TAU*tone*t)
            click *= gate(t,.00068,.024)*np.exp(-79*t)
            place(effects, when+dt, click, vol*lev, -.16)
        t = time(.242)
        wind = .36*air(rng,t,1310,6480)+np.sin(TAU*(816*t-382*t*t))
        place(effects, when+.186, wind*gate(t,.05,.106), .019*vol, -.16)
    # Wind, water and a low, slightly beating two-reed harbour signal.
    t = time(45.)
    wash = air(rng,t,46,418)+.41*air(rng,t,470,2990)
    wash *= (.73+.25*np.sin(2.2*t)+.19*np.sin(3.64*t))*gate(t,1.5,.4)
    place(world,75,wash,.022,-.31)
    for at, span, lev, pan in [(77.3,2.03,.031,.45),(115.84,1.97,.021,-.32)]:
        t = time(span)
        envelope = gate(t,.28,.59)
        wave = np.zeros_like(t)
        for f, gain in [(137.8,.74),(166.3,.57),(275.2,.41),(411.3,.21),(553.6,.137),(831,.045)]:
            wave += gain*np.sin(TAU*f*(t-.0061*(1.-np.exp(-23*t)))+.113*np.sin(23*t))
        place(effects,at,wave*envelope,lev,pan)
    world += effects + .46*room(effects,rng,2.67,4300,.033)
    return world


def production(timeline, folder):
    shot_sound = bus()
    start = 0.
    for take in timeline:
        pcm = np.fromfile(folder / take.name / 'take.pcm', '<f').reshape(-1, 2)
        assert len(pcm)==round(take.duration*SR) and np.isfinite(pcm).all(), take.name
        # The ramps conceal the native audio resets at each camera cut.
        t = time(take.duration)
        level = .017 if take.name in ('register','strip','notice') else .031
        if take.name in ('gate','aisle','wake','rail','reverse'):
            level = .04
        gain = min(1.33, level / max(.002, rms(pcm)))
        pcm *= gate(t,.127,.162)[:,None]
        place(shot_sound, start, pcm, gain)
        start += take.duration
    assert round(start*SR)==N
    return shape(shot_sound, 35, 15500)


def transfer(x, name):
    assert np.isfinite(x).all()
    # Smooth saturation on the loudest transients, headroom for AAC.
    mix = .872*np.tanh(1.16*x/.872)
    print(f'{name} | peak {np.abs(mix).max():.4f}, RMS {20*np.log10(rms(mix)):.2f} dBFS',flush=True)
    return mix.astype('<f')


def mix(timeline, folder, album, preview=False):
    album.parent.mkdir(exist_ok=True, parents=True)
    source = folder.parent / 'score.wav'
    music = score()
    music *= .126/rms(music)
    master = transfer(music, 'Original score')
    with tempfile.TemporaryDirectory(dir=album.parent) as temp:
        path = Path(temp)/'album.flac'
        sp.run([encoder(), '-loglevel','error','-f','f32le','-ar',str(SR),'-ac','2','-i','-',
                '-metadata','title=One Frame Ahead','-metadata','album=One Frame Ahead (Original Score)',
                '-c:a','flac','-sample_fmt','s32','-compression_level','8',path],input=master.tobytes(),check=True)
        path.replace(album)
    ambience = foley()
    if not preview:
        ambience += production(timeline, folder)
    print('Ambience with effects | RMS %.2f dBFS' % (20*np.log10(rms(ambience))),flush=True)
    mix = (music*.749+ambience*.91) * fade([(0,.0),(.275,1.),(119.71,1.),(119.99,0.)])
    wavfile.write(source, SR, transfer(mix, 'Print mix'))
    return source


if __name__ == '__main__':
    from one_frame import edit, OUT
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--preview', action='store_true', help='omit location sound')
    parser.add_argument('--shoot', type=Path, default=OUT/'shoot')
    parser.add_argument('--album', type=Path, default=ROOT/'dist/One-Frame-Ahead-Score.flac')
    flags = parser.parse_args()
    mix(edit(), flags.shoot, flags.album, flags.preview)
