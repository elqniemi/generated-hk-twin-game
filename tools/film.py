"""Record a native Harbour replay and the game's own stereo soundtrack.

No server, display recorder, microphone, input video or generation service is
used. Run with xvfb-run on a Linux host without an X display. Put game options
after --. See docs/rendering.md for examples and the control track format.
"""
import argparse
import math
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def encoder():
    if ffmpeg := shutil.which("ffmpeg"):
        return ffmpeg
    try:
        from imageio_ffmpeg import get_ffmpeg_exe
        return get_ffmpeg_exe()
    except ImportError:
        raise SystemExit("Install FFmpeg or the optional imageio-ffmpeg Python package.") from None


def controls(options):
    count = round(options.fps * options.seconds)
    if count < 1:
        raise SystemExit("The clip must include at least one frame.")
    if options.track:
        return options.track.read_text()
    steps = []
    for i in range(count):
        def smooth(frame):
            t = max(0., min(1., frame / count))
            return t*t*(3.-2.*t)
        turn = smooth(i+1) - smooth(i)
        yaw = turn*math.radians(options.pan)
        pitch = turn*math.radians(options.tilt)
        keys = 'S' if options.move == 'sprint' else 'Q' if options.move == 'fast' else '-'
        speed = float(options.move != 'still')
        steps.append(f"{speed} 0 0 {yaw:.10f} {pitch:.10f} {keys}")
    return '\n'.join(steps)+'\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary',type=Path,default=ROOT/'build/harbour')
    parser.add_argument('--size',type=int,nargs=2,default=(1280,720),metavar=('W','H'))
    parser.add_argument('--fps',type=int,choices=(24,30,60),default=30)
    parser.add_argument('--trace',action='store_true',help='log position and mode changes')
    parser.add_argument('--seconds',type=float,default=5)
    parser.add_argument('--pan',type=float,default=0,help='relative yaw in degrees')
    parser.add_argument('--tilt',type=float,default=0,help='relative pitch in degrees')
    parser.add_argument('--move',choices=('still','walk','sprint','fast'),default='still')
    parser.add_argument('--track',type=Path,help='use a custom control track')
    parser.add_argument('--hud',action='store_true')
    parser.add_argument('--intermediate',action='store_true',help='retain 4:4:4 video and 24-bit lossless audio for editing')
    parser.add_argument('output',type=Path)
    parser.add_argument('game',nargs=argparse.REMAINDER)
    args=parser.parse_args()
    w,h=args.size
    if w<320 or h<240 or w>8192 or h>8192 or w%2 or h%2:
        parser.error('Choose an even resolution between 320x240 and 8192x8192.')
    args.game=[v for v in args.game if v!='--']
    if {'--size','--film','--capture','--help','-h','--benchmark','--benchmark-walk'} & set(args.game):
        parser.error('Set recording size and duration before the output path.')
    ffmpeg=encoder()
    track=controls(args)
    count=sum(bool(s) and not s.startswith('#') for s in track.splitlines())
    output=args.output.resolve()
    output.parent.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory(prefix='.harbour-',dir=output.parent) as tmp:
        tmp=Path(tmp)
        actions=tmp/'input.txt'
        actions.write_text(track)
        pcm,video=tmp/'sound.f32',tmp/'image.mp4'
        game=[str(args.binary.resolve()),'--size',str(w),str(h),'--film',str(actions),str(pcm)]
        game+=['--film-fps',str(args.fps)]
        if args.trace:game.append('--film-trace')
        if not args.hud:game.append('--no-hud')
        pixel='yuv444p' if args.intermediate else 'yuv420p'
        compression=['-preset','ultrafast','-qp','0'] if args.intermediate else ['-preset','veryfast','-crf','16']
        codec=['-c:a','alac','-sample_fmt','s32p'] if args.intermediate else ['-c:a','aac','-b:a','192k']
        video_args=[ffmpeg,'-nostdin','-loglevel','error','-f','rawvideo','-pix_fmt','rgba',
                    '-video_size',f'{w}x{h}','-framerate',str(args.fps),'-i','pipe:0',
                    '-filter_threads','2','-vf','vflip,scale=in_range=full:out_range=tv:out_color_matrix=bt709,format='+pixel,
                    '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
                    '-c:v','libx264',*compression,'-threads','3',str(video)]
        with subprocess.Popen([*game,*args.game],cwd=ROOT,stdout=subprocess.PIPE) as run:
            try:
                encode=subprocess.Popen(video_args,stdin=run.stdout)
                run.stdout.close()
                if encode.wait():raise SystemExit('Video encoding failed')
                if run.wait():raise SystemExit('Harbour exited before the last frame')
            finally:
                if run.poll() is None:run.terminate()
        if pcm.stat().st_size != count*(48000//args.fps)*2*4:
            raise SystemExit('Unexpected length of stereo track')
        movie=tmp/'film.mp4'
        subprocess.run([ffmpeg,'-nostdin','-loglevel','error','-i',str(video),'-f','f32le',
            '-ar','48000','-ac','2','-i',str(pcm),'-c:v','copy',*codec,
            '-movflags','+faststart',str(movie)],check=True)
        movie.replace(output)
    print(f'{output}    {w}x{h}    {count} frames, {count/args.fps:.2f} s, 48 kHz stereo')


if __name__=='__main__':
    main()
