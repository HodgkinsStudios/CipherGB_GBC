#!/usr/bin/env python3
"""CP023 self-checked diagnostic bus-phase trace verifier.

Tests recorded *emulator* transitions; never assert that they are DMG-hardware
truth or interpret a trace-only phase annotation as a pin-level measurement.
The matching game ROM is SHA-256-verified upstream by trace_tcycle_ppu_irq.py.
"""
import argparse
import csv
import io
from pathlib import Path

REQUIRED = ('tcycle','pc','stat_mode','stat_irq_line','if','ly','bus_kind',
            'bus_addr','bus_phase','bus_sampled','irq_at_instruction_poll')


def parse(stream):
    rows = list(csv.DictReader(stream))
    if not rows:
        raise ValueError('empty trace')
    if any(key not in rows[0] for key in REQUIRED):
        raise ValueError('missing required trace columns')
    seen = {}
    last = None
    for r in rows:
        tc = int(r['tcycle'])
        if last is not None and tc != last + 1:
            raise ValueError('non-consecutive T-clocks')
        if not (0 <= int(r['bus_phase']) <= 4):
            raise ValueError('invalid annotated bus phase')
        if r['bus_kind'] not in ('F','R','W','I','-'):
            raise ValueError('invalid bus kind')
        if int(r['bus_sampled']) not in (0,1):
            raise ValueError('invalid sample flag')
        if tc in seen:
            raise ValueError('duplicate clock')
        seen[tc] = r
        last = tc
    return seen


def check(rows, scenario):
    if scenario == 'hblank_scx1':
        r0, r1, r2, r3 = (rows[t] for t in (784,785,788,789))
        assert (r0['if'],r0['stat_mode']) == ('00','3'), r0
        assert (r1['if'],r1['stat_mode'],r1['stat_irq_line']) == ('02','0','1'), r1
        assert (r1['bus_kind'],r1['bus_addr'],r1['bus_phase']) == ('F','0209','1'), r1
        assert r1['irq_at_instruction_poll'] == '00', r1
        assert (r2['bus_addr'],r2['bus_phase']) == ('0209','4'), r2
        assert (r3['bus_kind'],r3['irq_at_instruction_poll']) == ('I','02'), r3
    elif scenario == 'line144':
        before, edge, after = (rows[t] for t in (65771,65772,65773))
        assert (before['ly'], before['if']) == ('143','00'), before
        assert (edge['ly'],edge['if'],edge['stat_irq_line']) == ('144','03','1'), edge
        assert (edge['bus_kind'],edge['bus_addr'],edge['bus_phase']) == ('F','01d9','4'), edge
        assert after['irq_at_instruction_poll'] == '02', after
    else:
        raise ValueError('unknown scenario')


def self_test():
    header=','.join(REQUIRED)
    row=lambda t,kind,phase: f'{t},0200,3,0,00,1,{kind},0200,{phase},0,00'
    test=parse(io.StringIO(header+'\n'+row(1,'F',1)+'\n'+row(2,'F',2)+'\n'))
    assert len(test)==2
    for corrupt in (header+'\n'+row(1,'F',1)+'\n'+row(3,'F',2),
                    header+'\n'+row(1,'F',5)):
        try: parse(io.StringIO(corrupt+'\n'))
        except ValueError: pass
        else: raise AssertionError('self-test missed malformed trace')
    print('PASS: synthetic bus trace parser tests (3/3)')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--trace',type=Path)
    p.add_argument('--scenario',choices=['hblank_scx1','line144'])
    a=p.parse_args()
    self_test()
    if a.trace:
        if not a.scenario: p.error('--scenario required with --trace')
        with a.trace.open(newline='') as f: rows=parse(f)
        check(rows,a.scenario)
        print(f'PASS: {a.scenario} emulated bus/IRQ phase checkpoint, {len(rows)} T-clocks')
    elif a.scenario: p.error('--trace required with --scenario')


if __name__=='__main__': main()
