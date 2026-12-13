"""Public parts of local LandsD IMDF archives, in the game's metre grid.

No network, no extraction to disk. Keep source IDs for joins until after the
level, occupant and public-access checks. Do not copy contact or access data.
"""
from collections import Counter, defaultdict
from dataclasses import dataclass, field
import re
from zipfile import ZipFile

import numpy as np
import shapely as sh
from shapely.geometry import shape

from geo import llshape
from venues import features


def clean(text):
    text = ' '.join(str(text or '').replace('|', ' ').split())
    text = ''.join(c for c in text if c.isprintable())
    return '' if text in ('-', '/', 'N/A', 'NIL', 'NULL') else text


def label(name):
    if not isinstance(name, dict):
        return clean(name)
    en = clean(name.get('en'))
    zh = clean(name.get('zh') or name.get('zh-Hant'))
    return zh + '|' + en if en and zh and zh != en else en or zh


def english(name):
    return name.split('|')[-1].upper()


def code(prop):
    text = english(label(prop.get('short_name')) or label(prop.get('name'))).replace(' ', '')
    text = re.sub(r'(?<=.)/?F$', '', text)
    if text in ('G', 'GROUND', 'GROUNDFLOOR', '地下', '0'):
        return 'G'
    return re.sub(r'^M(\d+)$', r'\1M', text)


def altitude(feature):
    coordinates = (feature.get('geometry') or {}).get('coordinates') or []
    while coordinates and isinstance(coordinates[0], list):
        coordinates = coordinates[0]
    z = coordinates[2] if len(coordinates) >= 3 else 0
    return z if isinstance(z, (int, float)) and np.isfinite(z) else 0


def floor_numbers(levels):
    """Align repeated wings and compact sparse ordinals around the signed
    ground datum. Keep separate mezzanines in physical order.
    """
    if not levels:
        return {}
    labels = {}
    ordinals = defaultdict(set)
    heights = defaultdict(list)
    for f in levels:
        p = f['properties']
        key = code(p) or '#' + str(p['ordinal'])
        labels[f['id']] = key
        ordinals[key].add(p['ordinal'])
        heights[key].append(altitude(f))

    # A tower may restart its L1 numbering high above another wing's L1.
    # In this case interleaving the two ordinal series would double-count
    # floors, or even put an above-ground shop below G/F. Use the common
    # survey elevation for such complexes, grouping small slab offsets.
    if ('G' in heights and max(heights['G']) - min(heights['G']) < 1.2 and
            any(max(v) - min(v) > 6 and max(ordinals[k]) - min(ordinals[k]) >= 3
                for k, v in heights.items())):
        bands = {}
        start = None
        number = -1
        ground = 0
        for f in sorted(levels, key=altitude):
            height = altitude(f)
            if start is None or height - start > 1.2:
                start = height
                number += 1
            bands[f['id']] = number
            if labels[f['id']] == 'G':
                ground = number
        return {key: 0 if labels[key] == 'G' else n-ground for key, n in bands.items()}

    # A divided market may label both halves G/F even at different heights.
    # In other archives a mezzanine in just one wing offsets every subsequent
    # ordinal. Align the same label first. Use elevation to break those ties.
    repeats = any(len(ns) > 1 for ns in ordinals.values())
    groups = defaultdict(set)
    for key, ns in ordinals.items():
        rank = min(ns), round(float(np.median(heights[key])), 1) if repeats else 0
        groups[rank].add(key)
    order = sorted(groups)
    ground = next((rank for rank in order if 'G' in groups[rank]), None)
    if ground is None:
        # Some centres start at 1/F (ordinal zero), others count upwards
        # from a basement at zero. Put street entry on the first public deck.
        first = next((rank for rank in order if rank[0] >= 0 and
                      any(not re.fullmatch(r'(?:B|LG|P)\d*', s) for s in groups[rank])), None)
        ground = first if first and groups[first] & {'L1', '1'} else (0, 0)
    offset = int(bool(groups.get(ground, set()) & {'L1', '1'}))
    result = {key: 0 for key in groups.get(ground, ())}
    for sign in (-1, 1):
        previous = 0
        ranks = reversed(order) if sign < 0 else order
        for rank in ranks:
            if rank == ground or (rank < ground) != (sign < 0):
                continue
            # A missing 4/F or 13/F can be intentional. Preserve numeric
            # labels when they fit the intervening decks and the ground datum.
            pattern = r'(?:B|LG)(\d+)' if sign < 0 else r'L?(\d+)'
            numbers = {int(m[1]) - (offset if sign > 0 else 0)
                       for s in groups[rank] if (m := re.fullmatch(pattern, s))}
            number = previous + 1
            if len(numbers) == 1 and number <= min(numbers) <= number + 5:
                number = min(numbers)
            for key in groups[rank]:
                result[key] = sign * number
            previous = number
    return {uid: result[key] for uid, key in labels.items()}


# Public programmes only. Unrestricted 'room' also covers flats, refuse
# chambers, fire equipment and other back-of-house functions. Neither a
# missing restriction flag nor an opening alone establishes public access.
PRIVATE = re.compile(
    r'\b(?:DOMESTIC|RESIDENTIAL|FLAT|PRIVATE|STAFF|SERVICE LIFT|SERVICE LOBBY|FIREMAN|FREIGHT|CARGO|'
    r'GOODS LIFT|CAR LIFT|RESTRICTED|CARETAKER|JANITOR|GUARD|SECURITY|MANAGEMENT|EMPLOYEES?|'
    r'STORE ROOM|STOREROOM|STORAGE|HOP RM|HOPPER|REFUSE|PANTRY|PROJECTION|KITCHEN|CLEANER|'
    r'MAIL ROOM|PLANT ROOM|CONTROL ROOM|DUTY ROOM|MAINTENANCE|OFFICE FOR STAFF|'
    r'SAFE DEPOSIT|V[AE]ULT|STRONG ROOM|TREASURY|CASH DISPENSER ROOM|CAPACITOR|'
    r'EXE(?:C(?:U?TIVE)?)?|SENIOR LAV|LOCKER ROOM|CHANGING|DRESSING (?:ROOM|RM)|BATH(?:ROOM)?|'
    r'SHOWER|SAUNA|MASSAGE ROOM|SPA (?:ROOM|RM)|BABYCARE (?:ROOM|RM)|'
    r'COUNSEL(?:L)?(?:OR|ING) ROOM|INTERVIEW (?:ROOM|RM)|VIP ROOM|LECTURER|'
    r'WORKROOM|WORK ROOM|AUTOCLAVE|PREP(?:ARATION)?|SCALDING|POULTRY CAGE|WASTE|'
    r'LIBRARIAN|HOTEL SERVICES|RESIDENTS? ONLY|CLUB HOUSE|CLUBHOUSE|GUEST ROOM|BEDROOM|'
    r'PABX|IPN|WORK SHOP|ELECTRICAL WORKSHOP|HOUSEKEEPING|LINEN|LAUNDRY ROOM|LUGGAGE STORE|'
    r'BAGGAGE STORE|MEMBERS? (?:ONLY|HALL)|CLUB LOUNGE|(?:STEAM|STREAM) (?:RM|ROOM)|'
    r'OPERATING THEATRE|EXAMINATION ROOM|TREATMENT ROOM|CONSULTATION ROOM|SICK ROOM|'
    r'BMS ROOM|SERVER ROOM|METER ROOM|SWITCH ROOM|EQUIPMENT ROOM|PLANT (?:RM|ROOM))\b'
    r'|私人|住宅|員工|職員|商戶專用|非公眾|機房|貨運升降機|消防升降機|工場[|]|保安/控制室|貯存室|垃圾房')
PUBLIC_OFFICE = re.compile(
    r'\b(?:TICKET OFFICE|POST OFFICE|BOOKING OFFICE|ENQUIRY|PUBLIC COUNTER|'
    r'SERVICE COUNTER|INFORMATION (?:CENTRE|DESK)|RECEPTION|BANKING HALL|BANK HALL)\b'
    r'|接待處|詢問處|郵政局|售票處')
PUBLIC_ROOM = re.compile(
    r'\b(?:SHOP(?:S|PING)?|RETAIL|SHOWROOM|KIOSK|STALL|MARKET|SUPERMARKET|'
    r'RESTAURANT|CAFE|COFFEE SHOP|FAST FOOD|FOOD COURT|BANK|PHARMACY|'
    r'LIBRARY|GALLERY|MUSEUM|EXHIBITION|AUDITORIUM|THEATRE|CINEMA|'
    r'PUBLIC HALL|COMMUNITY HALL|SPORTS HALL|GYMNASIUM|SQUASH COURT|'
    r'MULTI[ -]?PURPOSE (?:HALL|ROOM)|FUNCTION ROOM|STUDY ROOM|READING ROOM|'
    r'RECEPTION|ENQUIRY|CUSTOMER SERVICE|INFORMATION (?:DESK|CENTRE)|'
    r'POST OFFICE|TICKET OFFICE|BOOKING OFFICE|PUBLIC COUNTER|WAITING (?:AREA|ROOM|HALL)|'
    r'CLINIC|HEALTH CENTRE|DISPENSARY|OUTPATIENT)\b|商店|商舖|店舖|餐廳|街市|圖書館')
RETAIL = {'shopping', 'gourmetmarket', 'supermarket', 'conveniencestore', 'bank',
          'travelagent', 'foodstand', 'restaurant'}
PUBLIC = RETAIL | {'cinema', 'gym', 'library', 'eventspace', 'communitycenter',
                   'dancestudio', 'museum', 'postoffice', 'pharmacy'}
GENERIC = {'SHOP', 'SHOPS', 'SHOPPING AREA', 'RETAIL', 'RETAIL AREA', 'NEW SHOP',
           'NEW RETAIL AREA', 'MARKET', 'STALL', 'RESTAURANT', 'BANK', 'SUPERMARKET',
           'FOOD & BEVERAGE', 'F&B', 'CINEMA', 'GYMNASIUM', 'SEATING AREA', 'REST.', 'SHOP AREA',
           'DINING AREA', 'KIOSK', 'FOOD SHOP', 'SHOP PREMISES', 'SHOP SPACE', 'GENERAL RETAIL', 'ROOM',
           '商店', '商舖', '零售店', '店舖', '餐廳'}


def generic(name):
    text = re.sub(r' *\(ZONE [A-Z0-9]+\)$', '', english(name)).replace("'", '')
    return not text or text in GENERIC or bool(re.fullmatch(
        r'(?:SHOP|RETAIL|UNIT|MARKET|STALL) *[A-Z]{1,3}'
        r'|(?:(?:SHOP|RETAIL|UNIT|MARKET|STALL|F&B|RESTAURANT|KIOSK|COMBINED TO) *)?'
        r'[A-Z]{0,3} *[0-9][0-9./& -]*[A-Z]{0,2}'
        r'|(?:LARGE |SMALL |MINI |FISH |MEAT |COOKED FOOD |FRUIT |VEGETABLE |POULTRY )?STALLS?', text))


def kind(category, occupant, name):
    """Space codes in interior_plan.hpp. Unknown brands keep their label."""
    text = english(name)
    if category.startswith('restroom'):
        return 14
    if category == 'library' or occupant == 'library' or re.search('LIBRARY|READING ROOM', text):
        return 17
    if category == 'conferenceroom' or re.search(r'FUNCTION ROOM|MULTI[ -]?PURPOSE|COMMUNITY HALL', text):
        return 11
    if category == 'classroom' or 'STUDY ROOM' in text:
        return 10
    if (category in ('theater', 'auditorium', 'fieldofplay') or
            occupant in ('cinema', 'gym', 'dancestudio', 'museum', 'eventspace', 'communitycenter')):
        return 23
    if re.search('CLINIC|HEALTH CENTRE|OUTPATIENT|DENTAL|診所|牙醫|醫務所', name.upper()):
        return 22
    if category == 'office' or occupant == 'postoffice' or re.search(
            'RECEPTION|ENQUIRY|SERVICE CENTRE|POST OFFICE|INFORMATION|COUNTER', text):
        return 18
    if re.search('GALLERY|EXHIBITION|MUSEUM|WAITING|SPORTS HALL|GYMNASIUM|SQUASH COURT', text):
        return 23
    # Match the bilingual frontage where the English name is just a brand.
    # These are furnishing classes shared with the existing OSM importer.
    full = name.upper()
    if re.search(r'BAKERY|BREAD|PATISSERIE|CAKE|BAKEHOUSE|PASTRY|BAKE SHOP|餅家|餅店|麵包|蛋糕', full):
        return 8
    if occupant == 'foodstand' or re.search(r"MC[ ]?DONALD|KFC|BURGER|FAST FOOD|TAKEAWAY", text):
        return 2
    if category == 'foodservice' or occupant == 'restaurant' or re.search(
            'CAFE|RESTAURANT|COFFEE|FOOD COURT|ICE CREAM|TEAROOM|茶餐廳|餐廳|麵家|冰室|咖啡|壽司', full):
        return 5
    if occupant == 'pharmacy' or re.search(
            r'PHARMAC|DISPENSARY|WATSONS|MANNINGS|BEAUTY|COSMETIC|SA SA|SKIN ?CARE|'
            r'\b(?:AESOP|TONYMOLY|CLINIQUE|KIEHL|SK-II|THE BODY SHOP)\b|藥房|藥行|化妝|護膚', full):
        return 0
    if occupant == 'bank' or re.search(
            r'BANK|JEWEL|WATCH|OPTIC|EYEWEAR|GOLD|DIAMOND|CHOW TAI FOOK|LUKFOOK|CHOW SANG SANG|'
            r'\b(?:MIKIMOTO|HUBLOT|CHOPARD|ROLEX|PIAGET|CHAUMET|IWC|ZOFF|LENSCRAFTERS)\b|'
            r'VAN CLEEF|珠寶|金行|鐘錶|眼鏡|銀行', full):
        return 3
    if re.search(r'TELECOM|ELECTRONIC|FORTRESS|BROADWAY|CHINA MOBILE|COMPUTER|SAMSUNG|'
                 r'APPLE(?: STORE|,)|\b(?:CSL|SMARTONE|XIAOMI|MI-HOME|PHONE|MOBILE)\b|'
                 r'電訊|數碼|手機|電器|電腦', full):
        return 4
    if re.search('FRUIT|VEGETABLE|FLORIST|FISH STALL', text):
        return 6
    if occupant in ('gourmetmarket', 'supermarket', 'conveniencestore') or re.search(
            'MARKET|7-ELEVEN|CIRCLE K|PARKNSHOP|WELLCOME|AEON|759 STORE|STALL|NEWSPAPER KIOSK|便利店|超級市場', full):
        return 1
    return 7


def classify(p, occupants):
    """Return (role, space, display name), or None for omitted spaces."""
    cat = p.get('category') or ''
    name = label(p.get('name'))
    if (p.get('restriction') or PRIVATE.search(name.upper())
            or english(name).rstrip('.') in {'KIT', 'STORE', 'GENERAL STORE', 'STOR', 'STORE RM'}):
        return None
    # Some industrial units are classed as classrooms despite their
    # published workshop designations. These are not public teaching rooms.
    if cat in ('room', 'classroom', 'office') and (
            re.match(r'^(?:WORK ?SHOP|FACTORY|FLATTED FACTORY|INDUSTRIAL UNIT)\b', english(name))
            or name.startswith(('工場', '工廠'))):
        return None
    if (cat in ('walkway', 'lobby', 'movingwalkway', 'ramp', 'steps')
            or cat == 'room' and english(name) in ('CORRIDOR', 'ARCADE', 'WALKWAY', 'ENTRANCE HALL')
            or cat == 'unenclosedarea' and re.search('FOYER|ATRIUM|ENTRANCE', english(name))):
        return 'hall', 0, ''
    if cat in ('elevator', 'escalator', 'stairs'):
        return 'lift', 15 if cat == 'elevator' else 16, ''
    if cat not in ('room', 'office', 'theater', 'auditorium', 'fieldofplay',
                   'classroom', 'conferenceroom', 'library', 'foodservice') and not cat.startswith('restroom'):
        return None
    choices = [(label(o.get('name')), o['category']) for o in occupants
               if o.get('category') in PUBLIC and not o.get('restriction')
               and not PRIVATE.search(label(o.get('name')).upper())]
    occupant = ''
    if choices:
        # An ATM or a generic POI sharing the same unit must never replace
        # its named shop. Prefer the actual unit when two brands are tied.
        title, occupant = max(choices, key=lambda x: (not generic(x[0]), english(x[0]) == english(name),
                                                      '|' in x[0]))
        if title and (generic(name) or (english(title) == english(name) and '|' in title)):
            name = title
    if cat == 'office' and not PUBLIC_OFFICE.search(name.upper()):
        return None
    # Classroom and meeting-room categories also occur throughout private
    # campuses. Only retain an identified public programme on those units.
    if cat in ('room', 'classroom', 'conferenceroom') and not occupant and not PUBLIC_ROOM.search(name.upper()):
        return None
    if cat == 'fieldofplay' and not (occupant or re.search('HALL|COURT|GYM|ROOM', english(name))):
        return None
    space = kind(cat, occupant, name)
    number = clean(p.get('UnitNumberName') or p.get('unitnumbername'))
    if space <= 8 and (not name or english(name) in GENERIC) and re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9./ -]{0,15}', number):
        name = (name + ' ' + number).strip()
    if not name and space <= 8:
        name = '餐廳|Restaurant' if space == 5 else '商店|Shop'
    return 'room', space, name


def project(feature, tolerance):
    geom = feature.get('geometry')
    if not geom:
        return None
    try:
        g = llshape(shape(geom))
        if g.is_empty or not np.isfinite(g.bounds).all():
            return None
        if not g.is_valid:
            g = sh.make_valid(g)
        if tolerance:
            g = g.simplify(tolerance)
        return None if g.is_empty else g
    except (AttributeError, ValueError, TypeError, IndexError, sh.errors.GEOSException):
        return None


@dataclass
class Deck:
    number: int
    title: str
    outline: object
    rooms: list = field(default_factory=list)
    halls: list = field(default_factory=list)
    lifts: list = field(default_factory=list)
    doors: list = field(default_factory=list)


def extract(filename):
    """Read each layer once. Return only eligible public geometry."""
    stats = Counter()
    with ZipFile(filename) as archive:
        if any(f['properties'].get('restriction') for f in features(archive, 'venue')):
            return {}, Counter(restricted_venue=1)
        levels = features(archive, 'level')
        numbers = floor_numbers(levels)
        private = {f['id'] for f in features(archive, 'building') if f['properties'].get('restriction')}
        decks = {}
        for f in levels:
            p = f['properties']
            n = numbers[f['id']]
            if (p.get('restriction') or p.get('outdoor') or not -15 <= n <= 140
                    or private.intersection(p.get('building_ids') or [])):
                stats['excluded_levels'] += 1
                continue
            g = project(f, .12)
            if g is not None and g.area > 5:
                decks[f['id']] = Deck(n, label(p.get('short_name')), g)
        anchors = {f['id']: f['properties'].get('unit_id') for f in features(archive, 'anchor')}
        occupants = defaultdict(list)
        for f in features(archive, 'occupant'):
            p = f['properties']
            unit = anchors.get(p.get('anchor_id')) or p.get('unit_id')
            if unit and (not p.get('unit_id') or unit == p['unit_id']):
                occupants[unit].append(p)
        domestic = set()
        for f in features(archive, 'unit'):
            p = f['properties']
            level = p.get('level_id')
            deck = decks.get(level)
            if deck is None:
                continue
            if re.search(r'\b(?:DOMESTIC|RESIDENTIAL|FLAT(?! ROOF)|DWELLING|APARTMENT)\b', english(label(p.get('name')))):
                domestic.add(level)
            observation = classify(p, occupants[f['id']])
            if not observation:
                stats['excluded_units'] += 1
                continue
            role, space, name = observation
            g = project(f, .075 if role == 'room' else .14)
            if g is None or g.area < .5:
                stats['invalid_units'] += 1
                continue
            if role == 'room':
                deck.rooms.append((f['id'], space, name, g))
            elif role == 'hall':
                deck.halls.append((f['id'], g))
            else:
                deck.lifts.append((f['id'], space, g.representative_point()))
        for f in levels:
            key = f['id']
            if key not in decks:
                continue
            d = decks[key]
            # Some factory surveys include an en-suite washroom inside
            # every private workshop. Require shared circulation and, at
            # frontage selection, a usable door facing that circulation.
            if any(r[1] == 14 for r in d.rooms):
                paths = sh.STRtree([g for _, g in d.halls])
                keep = [r for r in d.rooms if r[1] != 14 or
                        len(paths.query(r[-1], predicate='dwithin', distance=.55))]
                stats['unverified_washrooms'] += len(d.rooms) - len(keep)
                d.rooms = keep
            if ((key in domestic and not any(r[1] < 9 for r in d.rooms))
                    or (not d.rooms and (f['properties'].get('category') == 'parking' or not d.halls))):
                del decks[key]
        locked = defaultdict(list)
        for f in features(archive, 'opening'):
            p = f['properties']
            deck = decks.get(p.get('level_id'))
            if deck is None:
                continue
            controlled = bool(p.get('access_control') or p.get('restriction'))
            if not controlled and p.get('category') not in ('pedestrian', 'pedestrian.principal'):
                continue
            line = project(f, 0)
            if line is None or line.geom_type not in ('LineString', 'MultiLineString') or line.length < .40:
                continue
            if line.geom_type == 'MultiLineString':
                line = max(line.geoms, key=lambda g: g.length)
            point = line.interpolate(.5, normalized=True)
            if controlled:
                locked[p['level_id']].append(point)
            else:
                deck.doors.append((f['id'], point, line.length, p['category'] == 'pedestrian.principal'))
        # A controlled entrance must not be replaced by an inferred public
        # opening. These points are discarded here, never cached or packed.
        for key, points in locked.items():
            d = decks[key]
            blocked = sh.STRtree(points)
            regular = sh.STRtree([p for _, p, _, _ in d.doors])
            retained = []
            for room in d.rooms:
                boundary = room[-1].boundary
                if (len(blocked.query(boundary, predicate='dwithin', distance=.25)) and
                        not len(regular.query(boundary, predicate='dwithin', distance=.25))):
                    stats['controlled_only'] += 1
                else:
                    retained.append(room)
            d.rooms = retained
        stats['source_rooms'] = sum(len(d.rooms) for d in decks.values())
        stats['source_decks'] = len(decks)
        return decks, stats
