"""Cache the survey's road surface meshes, separately from bare terrain.

The 01 road models supply the surface triangles. Exclude the textured
variants, which contain undersides, railings, lamp posts and signs.
"""
import concurrent.futures
import sys
import time
from spatial import Sheet
from bit_terrain import priority, load3ds


def assets(variants=('01',)):
    for data in priority():
        sheet = Sheet(data, '3DS')
        # All infrastructure members sort immediately before the terrain.
        # If the directory is incomplete right into the infrastructure,
        # fetch it in full to get all the records.
        if not (sheet.cache/'end.json').exists() and not (sheet.cache/'full.json').exists():
            continue
        sheet.read(full=(sheet.cache/'full.json').exists())
        if next(iter(sheet.records),'').startswith('I') and not (sheet.cache/'full.json').exists():
            try:
                sheet.read(full=True)
            except Exception as e:
                print('directory error', sheet.name, str(e))
        names = [name for name in sheet.records if name.startswith('I') and
                 name[-7:-5] in variants and name.endswith('.3ds')]
        if names:
            yield sheet, names


def download(pair):
    sheet, names = pair
    done = 0
    errors = 0
    for name in names:
        try:
            data = sheet.get(name)
            load3ds(data)
            done += 1
        except Exception as e:
            print('ERROR',sheet.name,name,str(e)[:100], flush=True)
            errors += 1
    return sheet.name, done, errors


if __name__ == '__main__':
    started = time.monotonic()
    files = list(assets(sys.argv[1:] or ('01',)))
    total = sum(len(names) for sheet,names in files)
    print(len(files),'sheet groups,',total,'meshes')
    done = failed = 0
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        for i in range(0,len(files),20):
            errors = 0
            for name, count, bad in pool.map(download, files[i:i+20]):
                done += count
                errors += bad
            failed += errors
            print('ok',done,'/',total,'failed',failed,'elapsed',round(time.monotonic()-started), flush=True)
            if errors > 20:
                raise RuntimeError('Transfers failed, retry later')
