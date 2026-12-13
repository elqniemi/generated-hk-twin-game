"""Render short, original PA prompts offline. No speech engine runs in the game."""
from pathlib import Path
import argparse
import zlib

import numpy as np
from scipy.io import wavfile

# Handwritten Cantonese readings keyed by the map's station codes. A second
# field supplies an English translation or selected English pronunciation.
READINGS = """
ADM gam1 zung1 | Admiralty
AIR gei1 coeng4 | Airport
AWE bok3 laam5 gun2 | Asia World Expo
AUS o1 si6 din6 | Austin
CAB tung4 lo4 waan1 | Causeway Bay
CEN zung1 waan4 | Central
CHW caai4 waan1
CKT ce1 gung1 miu2 | Che Kung Temple
CSW coeng4 saa1 waan1
CHH coi2 hung4
CIO dai6 jat1 sing4 | City One
DIH zyun3 sek6 saan1 | Diamond Hill
DIS dik6 si6 nei4 | Disneyland Resort
ETS zim1 dung1 | East zim1 saa1 zeoi2
EXC wui6 zin2 | Exhibition Centre
FAN fan2 leng5
FOT fo2 taan3
FOH paau3 toi4 saan1 | Fortress Hill
HKU hoeng1 gong2 daai6 hok6 | H K U
HAH haang1 hau2
HFC hang6 faa1 cyun1
HEO hang4 on1
HIK hin2 ging3
HOM ho4 man4 tin4
HOK hoeng1 gong2 | Hong Kong
HUH hung4 ham3
JOR zo2 deon1 | Jordan
KAT kai2 dak1 | Kai Tak
KSR gam2 soeng6 lou6 | gam2 soeng6 Road
KET gin1 nei4 dei6 sing4 | Kennedy Town
KOB gau2 lung4 waan1 | Kowloon Bay
KOW gau2 lung4 | Kowloon
KOT gau2 lung4 tong4 | Kowloon Tong
KWF kwai4 fong1
KWH kwai4 hing1
KWT gun1 tong4
LHP hong1 sing4 | Lohas Park
LCK lai6 zi1 gok3
LAK lai6 ging2
LAT laam4 tin4
LET lei6 dung1
LOW lo4 wu4
LOF lok6 fu3
LMC lok6 maa5 zau1
LOP long5 ping4
MOS maa5 on1 saan1
MEF mei5 fu1
MKK wong6 gok3 dung1 | Mong Kok East
MOK wong6 gok3 | Mong Kok
NAC naam4 coeng1
NTK ngau4 tau4 gok3
NOP bak1 gok3 | North Point
OCP hoi2 joeng4 gung1 jyun2 | Ocean Park
OLY ou3 wan6 | Olympic
POA bou2 lam4
PRE taai3 zi2 | Prince Edward
QUB zak1 jyu4 cung1 | Quarry Bay
RAC maa5 coeng4 | Racecourse
SWH sai1 waan1 ho4
SYP sai1 jing4 pun4
SHT saa1 tin4
STW saa1 tin4 wai4
SSP sam1 seoi2 bou2
SKW saau1 gei1 waan1
SKM sek6 gip3 mei5
SHM sek6 mun4
SHS soeng6 seoi2
SHW soeng6 waan4
SIH siu6 hong1
SOH hoi2 ji4 bun3 dou2 | South Horizons
SUW sung3 wong4 toi4
SUN jan1 ou3 | Sunny Bay
TAK taai3 gu2
TAP daai6 bou3 heoi1 | daai6 bou3 Market
TSH daai6 seoi2 haang1
TAW daai6 wai4
TWH daai6 wo1 hau2
TWO taai3 wo4
TIH tin1 hau6
TIS tin1 seoi2 wai4
TIK tiu4 ging2 leng5
TKW tou2 gwaa1 waan1
TKO zoeng1 gwan1 ou3
TST zim1 saa1 zeoi2
TSY cing1 ji1
TSW cyun4 waan1
TWW cyun4 waan1 sai1 | cyun4 waan1 West
TUM tyun4 mun4
TUC dung1 cung1
UNI daai6 hok6 | University
WAC waan1 zai2
WHA wong4 bou3 | Whampoa
WCH wong4 zuk1 haang1
WTS wong4 daai6 sin1
WKS wu1 kai1 saa1
YMT jau4 maa4 dei2
YAT jau4 tong4
YUL jyun4 long5
"""

# Original incidental conversation. The mixer uses only distant, overlapping
# fragments of these neutral lines. They never convey route instructions.
CHATTER = [
    'nei5 soeng2 sik6 me1 aa3 ？',
    'hou2 aa3 ， ting1 jat6 gin3 。',
    'm4 goi1 saai3 。',
    'nei5 dang2 ngo5 jat1 zan6 aa3 。',
    'ting1 jat6 jat1 cai4 heoi3 laa1 。',
    'keoi5 dei6 heoi3 zo2 jam2 caa4 。',
    'hai6 aa3 ， tau4 sin1 gin3 dou2 keoi5 。',
    'ni1 go3 gei2 leng3 wo3 。',
    'ngo5 gam1 jat6 jau5 si4 gaan3 。',
    'gwo2 jat6 jat1 cai4 sik6 faan6 。',
    'dei6 fong1 dou1 gei2 daai6 wo3 。',
    'gam1 jat6 hou2 jit6 aa3 。',
]


def prompts():
    codes = {s.split('\t')[0] for s in Path('data/stations.txt').read_text().splitlines() if s}
    result = {}
    for line in READINGS.strip().splitlines():
        code, rest = line.split(' ', 1)
        codes.remove(code)
        hk, _, en = rest.partition(' | ')
        result[code] = f'haa6 jat1 zaam6 ， {hk} 。'
        if en:
            result[code + '_en'] = f'Next station , {en} .'
    if codes:
        raise ValueError(f'Missing station readings for {sorted(codes)}')
    result['CLOSE'] = 'ce1 mun4 zik1 zoeng1 gwaan1 bai3 。'
    result['CLOSE_en'] = 'The doors are closing .'
    result.update({f'TALK{i}': text for i, text in enumerate(CHATTER)})
    return result


def render(opts):
    from canto_tts.backends.onnx_backend import OnnxBackend
    from canto_tts.core.cantophon import jyutping_to_string

    voice = OnnxBackend(str(opts.model), thread_count=1)
    voice.to_phoneme = jyutping_to_string
    opts.work.mkdir(exist_ok=True, parents=True)
    selected = edits() if opts.pack else {}
    for idx, (key, text) in enumerate(prompts().items()):
        if idx % opts.shards != opts.shard or (opts.keys and key not in opts.keys):
            continue
        takes = range(opts.start, opts.start + opts.count)
        if opts.pack:
            takes = sorted({int(spec.split('.')[0]) for name, spec in selected.values() if key == name})
        for take in takes:
            file = opts.work / f'{key}-{take}.wav'
            if file.exists():
                continue
            voice._runtime.rng = np.random.default_rng(zlib.crc32(file.stem.encode()))
            prompt = text
            if take >= 4 and not key.endswith('_en'):
                # Give the decoder more context for short or ambiguous names.
                prompt = text.replace('zaam6 ，', 'zaam6 hai6 ，')
            voice.synthesize(prompt, str(file), max_new_frames=55)
            print(file.name, prompt, flush=True)


# Keep the release takes and edits explicit. Numbers identify the take,
# then the start and optional end in centiseconds. The bilingual PA reuses
# Cantonese places named by romanisation in both languages.
EDITS = """
ADM 2.140 3.124
AIR 1.99 1.211
AWE 2.98 7.112
AUS 0.117 1.189
CAB 1.111 2.118
CEN 1.114 0.132
CHW 3.123
CKT 3.70 2.164
CSW 2.100
CHH 0.148
CIO 1.93 1.152
DIH 7.111 2.205
DIS 0.116 3.121
ETS 5.136 3.111
EXC 0.115 1.110
FAN 2.181
FOT 1.117
FOH 0.98 2.123
HKU 0.127 3.155
HAH 5.211
HFC 5.133
HEO 8.135
HIK 5.162
HOM 6.162
HOK 3.82 5.114
HUH 0.175
JOR 0.105 0.142
KAT 6.164 5.128
KSR 2.116 3.157
KET 1.92 3.137
KOB 0.118 0.178
KOW 0.182 2.121
KOT 0.114 1.185
KWF 3.95
KWH 0.113
KWT 0.123
LHP 3.90 3.174
LCK 3.129
LAK 1.142
LAT 2.98
LET 0.109
LOW 0.109
LOF 1.114.222
LMC 2.84
LOP 8.158
MOS 0.101
MEF 0.122
MKK 6.139 7.205
MOK 6.142 5.158
NAC 1.110
NTK 1.97
NOP 3.107 0.107
OCP 2.94 1.123
OLY 0.105 3.200
POA 3.114
PRE 3.100 0.111
QUB 2.84 3.112
RAC 1.148 1.139
SWH 7.117
SYP 0.145
SHT 0.121
STW 7.113
SSP 0.146
SKW 4.122
SKM 4.110
SHM 0.119
SHS 2.93
SHW 0.159
SIH 0.81
SOH 9.137 2.114
SUW 3.130
SUN 1.140 1.131
TAK 0.99
TAP 9.118 1.93
TSH 3.127
TAW 2.127
TWH 5.165
TWO 1.120
TIH 2.142
TIS 4.116
TIK 2.118
TKW 2.110
TKO 5.145
TST 3.120
TSY 8.113
TSW 1.100
TWW 2.128 1.119
TUM 0.123
TUC 3.99
UNI 0.129 0.132
WAC 2.163
WHA 3.101 2.143
WCH 1.117
WTS 1.100
WKS 3.116
YMT 0.108
YAT 8.170
YUL 1.131
"""


def edits():
    clips = {'NEXT': ('MOK', '0.0.112'), 'NEXT_en': ('PRE_en', '0.0.110'),
             'CLOSE': ('CLOSE', '6.0'), 'CLOSE_en': ('CLOSE_en', '3.0')}
    for i, take in enumerate([2, 1, 0, 1, 1, 0, 0, 2, 2, 1, 0, 0]):
        name = f'TALK{i}'
        clips[name] = (name, f'{take}.0')
    for line in EDITS.strip().splitlines():
        code, hk, *en = line.split()
        clips[code] = (code, hk)
        if en:
            clips[code + '_en'] = (code + '_en', en[0])
    if {key for key, _ in clips.values()} != set(prompts()):
        raise ValueError('Station script mismatch')
    return clips


def process(work, source, spec):
    from scipy import signal
    take, start, *end = map(int, spec.split('.'))
    file = work / f'{source}-{take}.wav'
    rate, pcm = wavfile.read(file)
    if rate != 48000 or pcm.ndim != 2 or pcm.dtype != np.int16:
        raise ValueError(f'Unexpected codec output for {source}')
    wave = pcm[start*480:end[0]*480 if end else None].mean(axis=1)/32768.
    # Limit bandwidth before decimation and trim the carrier phrase. Preserve
    # low level consonants just outside the active 10 ms speech frames.
    bp = signal.butter(4, [120, 6100], fs=rate, btype='bandpass', output='sos')
    x = signal.resample_poly(signal.sosfilt(bp, wave), 1, 3)
    if len(x) < 160 or len(x) % 160:
        raise ValueError(f'Expected full 10 ms frames in {file}')
    rms = np.sqrt(np.mean(x.reshape(-1, 160)**2, axis=1))
    active = np.where(rms > rms.max()*.028)[0]
    if not len(active):
        raise ValueError(f'Silent clip in {file}')
    x = x[max(0, active[0]-4)*160:(active[-1]+6)*160]
    if not 3200 <= len(x) <= 64000:
        raise ValueError(f'Bad edit for {file}')
    # Light compression prevents a loud initial consonant from masking the
    # next word. PA coloration stays in the pack rather than the mixer.
    x = x/np.sqrt(np.mean(x*x))
    x = .68*np.tanh(.202*x)
    x *= min(.167/np.sqrt(np.mean(x*x)), .82/np.max(np.abs(x)))
    x[:96] *= np.linspace(0, 1, 96)
    x[-336:] *= np.linspace(1, 0, 336)
    if abs(x).max() >= 1:
        raise ValueError(f'Clipping {file}')
    q = np.rint(127*np.sign(x)*np.log1p(255*np.abs(x))/np.log(256))
    return (q+128).astype('uint8').tobytes()


def pack(opts):
    import struct
    import hashlib

    clips = edits()
    payload = bytearray()

    def append(key):
        raw = process(opts.work, *clips[key]) if key in clips else b''
        payload.extend(struct.pack('<I', len(raw)))
        payload.extend(raw)

    for name in ['NEXT', 'NEXT_en', 'CLOSE', 'CLOSE_en']:
        append(name)
    for line in Path('data/stations.txt').read_text().splitlines():
        code = line.split('\t')[0]
        payload.extend(code.encode('ascii'))
        append(code)
        append(code + '_en')
    for i in range(len(CHATTER)):
        append(f'TALK{i}')
    digest = 2166136261
    for byte in payload:
        digest = ((digest ^ byte)*16777619) & 0xffffffff
    data = struct.pack('<4sI', b'HPA2', digest) + payload
    temporary = opts.pack.with_name(opts.pack.name + '.tmp')
    temporary.write_bytes(data)
    temporary.replace(opts.pack)
    print(opts.pack, len(data), hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--model', type=Path)
    p.add_argument('--work', type=Path, required=True)
    p.add_argument('--pack', type=Path)
    p.add_argument('--count', type=int, default=1)
    p.add_argument('--start', type=int, default=0)
    p.add_argument('--shards', type=int, default=1)
    p.add_argument('--shard', type=int, default=0)
    p.add_argument('--keys', nargs='*')
    opts = p.parse_args()
    if not opts.pack and not opts.model:
        p.error('Choose a local --model and/or --pack output')
    if not 0 <= opts.shard < opts.shards or opts.start < 0 or opts.count < 1:
        p.error('Invalid shard or take range')
    if opts.model and not (opts.model / 'browser_poc_manifest.json').is_file():
        p.error('Choose a local canto-tts-nano ONNX directory')
    if opts.model:
        render(opts)
    if opts.pack:
        pack(opts)
