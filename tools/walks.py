"""Build the portable scene selector and its native screenshot catalogue.

Use --capture to make the photographs (requires a display or xvfb-run).
The guide itself has no runtime dependencies and lives beside Harbour.html.
"""
from argparse import ArgumentParser
import base64
import json
from pathlib import Path
import subprocess
from urllib.parse import parse_qsl

ROOT = Path(__file__).resolve().parents[1]
GALLERY = ROOT/'web'/'walks'
OUTPUT = ROOT/'dist'/'Harbour-Walks.html'

# id, district filter, name, Traditional Chinese, subtitle, launcher query, directions.
SCENES = [
    ('harbour','Harbour','Victoria Harbour','維多利亞港','Blue hour',
     'at=357,25,2979,-2.825,.062&weather=0&drone&fov=52',
     'Look across the water from Tsim Sha Tsui. Follow the ferry lights toward Central.'),
    ('street','Streets','Mong Kok','旺角','Neon rain',
     'place=mong-kok&weather=5',
     'Follow the brick pavement past the red bus stop. Press 1 to slow to a walk and B to try the camera lenses.'),
    ('seven','Streets','7-Eleven','便利店','Night shift',
     'place=seven&weather=5&walk',
     'Walk straight through the glass doors. Pass the checkout, follow the coolers and turn back through the same entrance.'),
    ('grocery','Streets','PARKnSHOP','百佳超級市場','Supermarket',
     'at=308.66653,3.87984,1255.63403,1.80933,.12&weather=5&walk',
     'Step inside and follow an aisle to the chillers. Use Esc to switch between automatic doors and opening them with E.'),
    ('flight','Hills','Mid-Levels','半山','Escalator 19E',
     'ground=-1355.095,4300.315,-1.867,.132&escalator=up&weather=5&walk&fov=76',
     'Step onto 19E and release W. Ride under the green canopy, or walk up on the left. Esc changes the service.'),
    ('arcade','Harbour','Central Pier 7','中環七號碼頭','Clock arcade',
     'ground=-339.72,3647.07,.404,.187&weather=1&time=17&walk',
     'Go left along the pavement to the end of the railing. Cross to the arches and turn left for the Star Ferry gates.'),
    ('star','Harbour','Star Ferry','天星小輪','On deck',
     'surface=ferry-star-1&mode=ride&weather=0&walk',
     'Walk in from the gangway. Press X beside an empty seat or C for the upper rail, the wake and the deck again.'),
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
    ('shop','Streets','Yiu Fung Store','么鳳士多','Roadside shop',
     'at=-1151.88025,8.36770,3792.65503,-2.40286,.12&weather=5&walk',
     'Go up to the shopfront and step inside. Use L to find more shops or R to return to the pavement.'),
]


def arguments(query):
    args = []
    for key, value in parse_qsl(query, keep_blank_values=True):
        if key in ('ground','at'):
            args.extend(['--'+key,*value.split(',')])
        elif key == 'mode':
            args.append('--surface-'+value)
        elif key in ('walk','drone','enter','street'):
            args.append('--'+key)
        elif key in ('escalator','surface','surface-time','weather','place','fov','time','view'):
            args.extend(['--car-view' if key == 'view' else '--'+key, value])
        else:
            raise ValueError(f'Unsupported guide option {key}')
    return args


def capture(binary, selected, missing_only):
    GALLERY.mkdir(parents=True, exist_ok=True)
    for name, category, title, zh, label, query, note in SCENES:
        image = GALLERY/(name+'.jpg')
        if selected and name not in selected or missing_only and image.is_file():
            continue
        print('Capturing', title, flush=True)
        cmd = [binary.resolve(), '--no-hud','--mute','--quality','3','--samples','5',
               '--size','1440','810',*arguments(query),'--capture',image]
        subprocess.run(cmd,cwd=ROOT,check=True)
        if not image.read_bytes().startswith(b'\xff\xd8'):
            raise RuntimeError(f'No capture for {title}')


def render():
    def inline(file, mime):
        return f'data:{mime};base64,'+base64.b64encode(file.read_bytes()).decode('ascii')
    cards = []
    for row in SCENES:
        item = dict(zip(('id','section','title','zh','caption','query','note'),row))
        item['picture'] = inline(GALLERY/(row[0]+'.jpg'),'image/jpeg')
        cards.append(item)
    template = (ROOT/'web/walks.html').read_text(encoding='utf-8')
    data = json.dumps(cards,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c')
    return template.replace('@scenes@',data).replace('@icon@',inline(ROOT/'assets/icon.svg','image/svg+xml')).encode()


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('--capture',type=Path,metavar='NATIVE_BINARY')
    parser.add_argument('--only',choices=[s[0] for s in SCENES],action='append')
    parser.add_argument('--missing',action='store_true',help='Only capture missing pictures')
    parser.add_argument('--pictures-only',action='store_true')
    parser.add_argument('output',type=Path,nargs='?',default=OUTPUT)
    options = parser.parse_args()
    if options.capture:
        capture(options.capture,options.only,options.missing)
    if not options.pictures_only:
        options.output.parent.mkdir(exist_ok=True,parents=True)
        options.output.write_bytes(render())
        print(options.output,len(SCENES),'scenes')
