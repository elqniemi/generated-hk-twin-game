"""Build the portable scene selector and its native screenshot catalogue.

Use --capture to make the photographs (requires a display or xvfb-run).
The guide itself has no runtime dependencies and lives beside Harbour.html.
"""
from argparse import ArgumentParser
import base64
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from urllib.parse import parse_qsl

ROOT = Path(__file__).resolve().parents[1]
GALLERY = ROOT/'web'/'walks'
OUTPUT = ROOT/'dist'/'Harbour-Walks.html'
NATIVE = ROOT/'src'/'scene_list.inc'

# Played in screen order. The local film player uses these same scene
# identifiers and time offsets for its chapter buttons and guide links.
FILM_STOPS = dict(minibus=0, seven=5, street=28, nathan=33, tram=43, flight=49,
                  island=56, arcade=63, gate=72, sailing=80, star=86, wake=115)

# id, district filter, name, Traditional Chinese, subtitle, launcher query, directions.
SCENES = [
    ('harbour','Harbour','Victoria Harbour','維多利亞港','Blue hour',
     'at=357,25,2979,-2.825,.062&weather=0&drone&fov=52',
     'Look across the water from Tsim Sha Tsui. Follow the ferry lights toward Central.'),
    ('nathan','Streets','Nathan Road','彌敦道','Rain on the upper deck',
     'surface=bus-2-2&mode=ride&surface-time=450&yaw=-.258&pitch=-.119&fov=49&weather=5',
     'Ride toward the Star Ferry. On High or Ultra, press 2 to focus on the rain. Press it again to bring the shop signs back into focus.'),
    ('uphill','Streets','Lan Kwai Fong','蘭桂坊','From cool light to neon',
     'ground=-904.6004,4171.6377,-2.198,.06&weather=5&fov=65&walk',
     'Walk straight uphill. Cross Wo On Lane on the stripes and follow the rail to the glowing signs. Turn to look back at the cool light below.'),
    ('street','Streets','Mong Kok','旺角','Neon rain',
     'place=mong-kok&weather=5',
     'Follow the brick pavement past the red bus stop. Press 1 to slow to a walk and B to try the camera lenses.'),
    ('seven','Streets','7-Eleven','便利店','Night shift',
     'place=seven&weather=5&walk',
     'Walk straight through the glass doors. Pass the checkout, follow the coolers and turn back through the same entrance.'),
    ('minibus','Streets','Mong Kok Station','旺角站','27M minibus window',
     'surface=gmb-27m-1&mode=ride&surface-time=14.5&view=1&yaw=-.945&pitch=-.015&weather=5&fov=48',
     'Watch the pavement through the side window as the minibus pulls away. Press C to change seats or E to request a stop.'),
    ('tram','Streets','Des Voeux Road','德輔道中','Tram through Central',
     'surface=tram-kt-skw-1&mode=ride&surface-time=625&view=1&yaw=-.465&pitch=-.115&weather=5&fov=51',
     'Watch the shops glide by from the top of the tram. Turn left to follow the arcade lights. Press T to accelerate between stops.'),
    ('island','Streets','Island bus','港島巴士','Route 5B after dark',
     'surface=bus-5b-1&mode=ride&surface-time=714&view=1&yaw=-1.158&pitch=-.151&weather=5&fov=49',
     'Follow the signs through the side glass. Look forward as the road opens out. Press E to leave at the next stop.'),
    ('driver','Streets','Bus cab','巴士駕駛室','Route 2 in rain',
     'surface=bus-2-2&mode=drive&surface-stop=10&view=1&weather=5',
     'Look through the swept windscreen. Press W to pull away, S to brake and C to switch views. Esc shows the driving controls.'),
    ('grocery','Streets','PARKnSHOP','百佳超級市場','Supermarket',
     'at=308.66653,3.87984,1255.63403,1.80933,.12&weather=5&walk',
     'Step inside and follow an aisle to the chillers. Use Esc to switch between automatic doors and opening them with E.'),
    ('flight','Hills','Mid-Levels','半山','Escalator 19E',
     'ground=-1355.095,4300.315,-1.867,.132&escalator=up&weather=5&walk&fov=76',
     'Step onto 19E and release W. Ride under the green canopy, or walk up on the left. Esc changes the service.'),
    ('arcade','Harbour','Central Pier 7','中環七號碼頭','Clock arcade',
     'ground=-343.4012,3656.0453,.39318,.207&weather=5&time=4732.5&fov=42&walk',
     'Go left along the pavement to the end of the railing. Cross to the arches and turn left for the Star Ferry gates.'),
    ('star','Harbour','Star Ferry','天星小輪','On deck',
     'surface=ferry-star-1&mode=ride&weather=0&walk',
     'Walk in from the gangway. Press X beside an empty seat or C for the upper rail, the wake and the deck again.'),
    ('departure','Harbour','Leaving Central','駛離中環','From the upper rail',
     'surface=ferry-star-1&mode=ride&surface-time=81&view=1&yaw=2.864&pitch=-.068&fov=48&weather=0&walk',
     'Look back at Pier 7 and the wheel from the upper rail. Press C once to see the boat and its wake, then C again to walk the deck.'),
    ('ozone','Harbour','Ozone','環球貿易廣場','Level 118',
     'place=ozone&weather=0&walk',
     'Follow the glowing bar to the windows. Use E at the counter, X by an empty seat or R to return to the street.'),
    ('terrace','Harbour','ICC terrace','西九龍','Harbour lights',
     'at=-445.62,490,1765.25,-3.1,-.155&weather=0&fov=48&walk',
     'Look out for the wheel and the illuminated signs across the harbour. Turn around to walk back into Ozone.'),
    ('gate','Harbour','Central gates','中環碼頭','Pier 7 to Kowloon',
     'ground=-377.4,3577.28,-.031,-.084&time=17&weather=0&walk',
     'Follow the yellow paving between the gates. Press T at the berth to wait for a ferry, then E to board.'),
    ('kowloon','Harbour','Tsim Sha Tsui','尖沙咀','Pier to Central',
     'ground=405.699,2769.640,-2.477,-.14&time=17&weather=0&walk',
     'Face the gates at the Kowloon end. Follow the railings to the gangway and press T if the ferry has already left.'),
    ('sailing','Harbour','Last sailing','尾班船','Star Ferry at night',
     'surface=ferry-star-1&mode=ride&surface-time=235&weather=5&view=2&yaw=-.864&pitch=-.322&fov=47',
     'Orbit the ferry with the mouse. Press C to return to the deck and follow the wooden seats to the rail.'),
    ('wake','Harbour','Harbour crossing','海港夜航','Rain and wake',
     'surface=ferry-star-1&mode=ride&surface-time=235&weather=5&view=2',
     'Look back at the boat and its wake in the rain. Press C to return to the passenger deck.'),
    ('cheung','Harbour','Cheung Chau','長洲','From Pier 5',
     'surface=ferry-cheung-chau-1&mode=ride&weather=1&walk',
     'Walk into the cabin of the fast ferry. Press T to speed up the crossing, then walk ashore at Cheung Chau.'),
    ('cheung-pier','Harbour','Cheung Chau Pier','長洲渡輪碼頭','Island arrival',
     'surface=ferry-cheung-chau-2&mode=visit&time=30&weather=1&walk',
     'Explore the pier and turn inland toward the village. Come back to the gangway for the service to Central.'),
    ('peng','Harbour','Peng Chau','坪洲','From Pier 6',
     'surface=ferry-peng-chau-1&mode=ride&weather=1&walk',
     'Explore the passenger cabin of the island ferry. Press T to accelerate toward Peng Chau and C for the outside view.'),
    ('peng-pier','Harbour','Peng Chau Pier','坪洲渡輪碼頭','Island arrival',
     'surface=ferry-peng-chau-2&mode=visit&time=261&weather=1&walk',
     'Follow the decking out toward the island. Return to this berth and press T to catch the boat back to Central.'),
    ('market','Hills','Central Market','中環街市','Moving walkways',
     'place=mid-levels&weather=1&escalator=up&walk',
     'Board the moving walkway toward Wellington Street. Walk across each landing to continue uphill.'),
    ('descent','Hills','Conduit Road','干德道','Morning descent',
     'place=mid-levels&escalator=down&weather=1&walk',
     'Start at the upper end and board the downhill escalator. Esc → Mid-Levels → Auto restores Hong Kong service hours.'),
    ('steps','Hills','Hillside steps','山徑石級','Stone and concrete',
     'ground=4293.8,4148.2,1.57,.1&weather=1&walk',
     'Follow the flight straight up through the trees. Look down at the worn treads and feel each rise.'),
    ('trail','Hills','Sir Cecil’s Ride','金督馳馬徑','Woodland trail',
     'place=cecil&weather=1&walk',
     'Stay on the trail along the hillside. Look across the level path surface to the falling ground beyond its edge.'),
    ('peak','Hills','Victoria Peak','太平山頂','Clear noon',
     'place=peak&weather=1',
     'Look back over the city from the Peak. Use the wheel to narrow your view or F for a flight across the skyline.'),
    ('lamp','Streets','Side streets','街燈','Amber lamps',
     'ground=-216.22,-1335.26,2.29327,.48096&fov=56&weather=5&walk',
     'Look toward the amber lamp, then lower your view. Watch how light falls across the pavement as you pass.'),
    ('led','Streets','Kowloon at night','九龍','Cooler street lights',
     'ground=593.28,-15.98,2.98053,.45058&fov=56&weather=5&walk',
     'Walk under the cooler LED street light. Press V to compare the rain with a clear evening.'),
    ('lane','Streets','Mong Kok back lane','旺角後巷','Between shop rows',
     'ground=540.466,18.552,2.956,-.191&weather=5&time=17&fov=62&walk',
     'Follow the drainage channel past the tiled returns. Watch the light from the street reach into the passage as you go.'),
    ('shop','Streets','Yiu Fung Store','么鳳士多','Roadside shop',
     'at=-1151.88025,8.36770,3792.65503,-2.40286,.12&weather=5&walk',
     'Go up to the shopfront and step inside. Use L to find more shops or R to return to the pavement.'),
]


def arguments(query):
    args = []
    for key, value in parse_qsl(query, keep_blank_values=True):
        if key in ('ground','at'):
            args.extend(['--'+key,*value.split(',')])
        elif key == 'focus':
            args.extend(['--window-focus', value])
        elif key == 'mode':
            args.append('--surface-'+value)
        elif key in ('walk','drone','enter','street'):
            args.append('--'+key)
        elif key in ('escalator','surface','surface-time','surface-stop','weather','place','fov','time','view','yaw','pitch'):
            args.extend(['--car-view' if key == 'view' else '--'+key, value])
        else:
            raise ValueError(f'Unsupported guide option {key}')
    return args


def native_scenes():
    """Keep package shortcuts and the browser catalogue on the same starts."""
    data = ['// Generated from tools/walks.py --write-native. Each argument is one token.']
    names = set()
    for name, category, title, zh, label, query, note in SCENES:
        args = arguments(query)
        if name in names or '--scene' in args or any(len(word.split())!=1 for word in args):
            raise ValueError(f'Bad scene arguments for {name}')
        names.add(name)
        record = (name,title+' - '+label,' '.join(args))
        data.append('{'+','.join(json.dumps(value,ensure_ascii=False) for value in record)+'},')
    return '\n'.join(data)+'\n'


def encode(image, name, gallery=GALLERY):
    """Make two WebPs directly from one lossless framebuffer capture."""
    converter = shutil.which('magick') or shutil.which('convert')
    if not converter:
        raise RuntimeError('ImageMagick with WebP support is required for new guide pictures')
    gallery.mkdir(parents=True,exist_ok=True)
    with TemporaryDirectory(dir=gallery) as tmp:
        large = Path(tmp)/(name+'.webp')
        small = Path(tmp)/(name+'-thumb.webp')
        subprocess.run([converter,image,'-strip','-define','webp:method=5',
                        '-define','webp:use-sharp-yuv=true','-quality','90','-write',large,
                        '-resize','288x162','-quality','83',small],check=True)
        for picture in (large,small):
            if picture.read_bytes()[8:12] != b'WEBP':
                raise ValueError(f'Cannot encode {name} as WebP')
            picture.replace(gallery/picture.name)


def capture(binary, selected, missing_only):
    GALLERY.mkdir(parents=True, exist_ok=True)
    for name, category, title, zh, label, query, note in SCENES:
        existing = all((GALLERY/(name+s)).is_file() for s in ('.webp','-thumb.webp'))
        if selected and name not in selected or missing_only and existing:
            continue
        print('Capturing', title, flush=True)
        # Show the middle of the filmed shot on the guide card. The
        # playable ride starts earlier with manual focus on the street.
        start = ['--scene',name]
        if name == 'nathan':
            start += arguments('surface-time=453.5&yaw=-.089&pitch=-.055&fov=47&focus=glass')
        with TemporaryDirectory() as tmp:
            image = Path(tmp)/'frame.png'
            cmd = [binary.resolve(), '--no-hud','--mute','--quality','3','--samples','5',
                   '--size','1440','810',*start,'--capture',image]
            subprocess.run(cmd,cwd=ROOT,check=True)
            encode(image,name)


def render(hosted=False):
    def inline(file, mime):
        return f'data:{mime};base64,'+base64.b64encode(file.read_bytes()).decode('ascii')
    cards, pictures = [], []
    for i, row in enumerate(SCENES):
        item = dict(zip(('id','section','title','zh','caption','query','note'),row))
        item['thumb'] = inline(GALLERY/(row[0]+'-thumb.webp'),'image/webp')
        image = inline(GALLERY/(row[0]+'.webp'),'image/webp')
        # A partial response already contains all the routes and controls.
        # Install full-size images as the parser reaches them, one at a time.
        pictures.append(f'<script>installPhoto({i},"{image}")</script>')
        cards.append(item)
    template = (ROOT/'web/walks.html').read_text(encoding='utf-8')
    reel = ','.join(f"{key}:'{t//60}:{t%60:02d}'" for key,t in FILM_STOPS.items())
    template = template.replace('@style@',(ROOT/'web/guide.css').read_text(encoding='utf-8'))
    template = template.replace('@reel@','{'+reel+'}')
    if hosted:
        template = template.replace(' Keep this guide beside <b>Harbour.html</b> for offline play.', '')
    template = template.replace('@launcher@','./' if hosted else 'Harbour.html')
    data = json.dumps(cards,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    template = template.replace('@pictures@','\n'.join(pictures)).replace('@scenes@',data)
    return template.replace('@icon@',inline(ROOT/'assets/icon.svg','image/svg+xml')).encode()


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--capture',type=Path,metavar='NATIVE_BINARY')
    parser.add_argument('--only',choices=[s[0] for s in SCENES],action='append')
    parser.add_argument('--missing',action='store_true',help='Only capture missing pictures')
    parser.add_argument('--pictures-only',action='store_true')
    parser.add_argument('--write-native',action='store_true',help='Regenerate native --scene shortcuts')
    parser.add_argument('--check-native',action='store_true',help='Check the generated native shortcuts')
    parser.add_argument('output',type=Path,nargs='?',default=OUTPUT)
    options = parser.parse_args()
    if options.write_native:
        NATIVE.write_text(native_scenes(),encoding='utf-8')
        print(NATIVE,len(SCENES),'shortcuts')
    if options.check_native or options.capture:
        if NATIVE.read_text(encoding='utf-8') != native_scenes():
            raise SystemExit('Regenerate scene shortcuts with tools/walks.py --write-native, then rebuild')
    if options.capture:
        capture(options.capture,options.only,options.missing)
    if not options.pictures_only and not (options.write_native or options.check_native):
        options.output.parent.mkdir(exist_ok=True,parents=True)
        options.output.write_bytes(render())
        print(options.output,len(SCENES),'scenes')
