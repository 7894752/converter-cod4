"""Cumulative per-TU VC7.1 build and strict COFF-to-PE verifier for CoD4 converter.exe."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import conv_lane

ROOT = conv_lane.ROOT
SRC = ROOT / 'src'

MANIFEST_PATH = ROOT / 'tools/data/tu_manifest.json'


def match_symbol(syms: dict, spec: str) -> str | None:
    if spec in syms:
        return spec
    # prefix / substring fallback for adjustor thunks or templates (skip EH handlers/funclets)
    cands = [k for k in syms if spec in k and not k.startswith('__ehhandler$') and not k.startswith('__unwindfunclet$')]
    if len(cands) == 1:
        return cands[0]
    if len(cands) > 1:
        # prefer exact prefix
        p = [k for k in cands if k.startswith(spec)]
        if len(p) == 1:
            return p[0]
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--only', nargs='*', help='Check only these TU filenames')
    ap.add_argument('--verbose', action='store_true')
    args = ap.parse_args()

    manifest = json.loads(MANIFEST_PATH.read_text(encoding='utf-8'))
    img = conv_lane.TargetImage()

    total_funcs = 0
    exact_funcs = 0
    total_bytes = 0
    exact_bytes = 0
    tu_exact = 0
    tu_total = 0

    for entry in manifest['tus']:
        tu = entry['tu']
        if args.only and tu not in args.only:
            continue
        tu_total += 1
        flags = entry.get('flags', 'o2_ob2_gs_ehsc_nogy')
        obj = conv_lane.compile_tu(SRC / tu, flags)
        syms = conv_lane.parse_coff(obj)
        t_ok = 0
        t_tot = len(entry['functions'])
        t_bytes = 0
        for f in entry['functions']:
            va = int(f['va'], 16)
            sym_spec = f['symbol']
            explicit_sz = f.get('size')
            total_funcs += 1
            if explicit_sz is not None:
                sz = explicit_sz
            else:
                _, sz = img.get_func_span(va)
            total_bytes += sz
            sym = match_symbol(syms, sym_spec)
            if sym is None:
                print(f'  [MISS] {tu} {sym_spec} @ {va:#010x}')
                continue
            r = conv_lane.compare_func(img, syms[sym], va, target_size=explicit_sz, verbose=args.verbose)
            if r['exact']:
                exact_funcs += 1
                exact_bytes += sz
                t_ok += 1
                t_bytes += sz
            else:
                if not args.verbose:
                    print(f"  [DIFF] {tu} {sym} @ {va:#010x}: cand={r['cand_size']} target={r['target_size']} diffs={r['fixed_diffs']}")
        if t_ok == t_tot:
            tu_exact += 1
        print(f'  {tu:24s} [{flags}]: {t_ok:2d}/{t_tot:2d} EXACT ({t_bytes:5d} B)')

    print(f'\nVERIFY_ALL: {tu_exact}/{tu_total} TUs clean | {exact_funcs}/{total_funcs} functions EXACT | {exact_bytes}/{total_bytes} bytes EXACT')


if __name__ == '__main__':
    main()
