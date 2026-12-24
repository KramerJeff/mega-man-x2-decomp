from collections import defaultdict

from tools.trace import call_targets, successors

A8, B, X, Y, C, Z, N, V = (1 << i for i in range(8))
A = A8 | B
ZN = Z | N
SCRATCH_END = 0x20
EVERYTHING = 0xFF
LOADS = {"LDA": "a", "LDX": "x", "LDY": "y"}
READS_A = {"STA", "ADC", "SBC", "CMP", "AND", "ORA", "EOR", "BIT", "TSB", "TRB"}
SHIFTS = {"ASL": 0, "LSR": 0, "ROL": C, "ROR": C}
BRANCHES = {"BCC": C, "BCS": C, "BEQ": Z, "BNE": Z, "BMI": N, "BPL": N, "BVC": V, "BVS": V}
SIMPLE = {
    "CLC": (0, C), "SEC": (0, C), "CLV": (0, V), "XBA": (0, ZN), "TCD": (A, ZN), "TDC": (0, A | ZN),
    "TSC": (0, A | ZN), "TCS": (A, 0), "TXS": (X, 0), "TSX": (0, X | ZN), "TXY": (X, Y | ZN), "TYX": (Y, X | ZN),
    "INX": (X, X | ZN), "DEX": (X, X | ZN), "INY": (Y, Y | ZN), "DEY": (Y, Y | ZN), "CPX": (X, C | ZN), "CPY": (Y, C | ZN),
    "STX": (X, 0), "STY": (Y, 0), "MVN": (A | X | Y, A | X | Y), "MVP": (A | X | Y, A | X | Y),
    "PLX": (0, X | ZN), "PLY": (0, Y | ZN), "PLB": (0, ZN), "PLD": (0, ZN),
}


def _index(mode):
    if mode in ("direct_x", "direct_x_indirect", "absolute_x", "long_x", "absolute_x_indirect"):
        return X
    if mode in ("direct_y", "direct_indirect_y", "direct_indirect_long_y", "absolute_y", "stack_relative_indirect_y"):
        return Y
    return 0


def effect(instr, m8, x8):
    mn = instr.mnemonic
    a = A8 if m8 else A
    reads = _index(instr.mode)
    if mn in SIMPLE:
        more, writes = SIMPLE[mn]
        return reads | more, writes
    if mn in LOADS:
        return reads, {"LDA": a, "LDX": X, "LDY": Y}[mn] | ZN
    if mn == "AND" and instr.mode == "immediate_m":
        return (A8 if instr.operand & 0xFF else 0) | (B if instr.operand & 0xFF00 and not m8 else 0), a | ZN
    if mn in ("AND", "ORA", "EOR"):
        return reads | a, a | ZN
    if mn in ("ADC", "SBC"):
        return reads | a | C, a | ZN | C | V
    if mn == "CMP":
        return reads | a, ZN | C
    if mn == "BIT":
        return reads | a, Z if instr.mode.startswith("immediate") else ZN | V
    if mn in ("TSB", "TRB"):
        return reads | a, Z
    if mn == "STA":
        in_scratch = instr.mode == "absolute" and instr.operand < SCRATCH_END
        return reads | (A8 if in_scratch else a), 0
    if mn in SHIFTS:
        on_a = instr.mode == "accumulator"
        return reads | SHIFTS[mn] | (a if on_a else 0), (a if on_a else 0) | ZN | C
    if mn in ("INC", "DEC"):
        on_a = instr.mode == "accumulator"
        return reads | (a if on_a else 0), (a if on_a else 0) | ZN
    if mn in ("TAX", "TAY"):
        return A8 if x8 else A, (X if mn == "TAX" else Y) | ZN
    if mn in ("TXA", "TYA"):
        return X if mn == "TXA" else Y, a | ZN
    if mn == "PLA":
        return 0, a | ZN
    if mn in BRANCHES:
        return BRANCHES[mn], 0
    if mn in ("REP", "SEP"):
        bits = instr.operand or 0
        return reads, (C if bits & 1 else 0) | (Z if bits & 2 else 0) | (V if bits & 0x40 else 0) | (N if bits & 0x80 else 0)
    return reads, 0


def _bodies(cm, starts):
    edges = {a: [d for d, is_call in successors(cm, i) if not is_call and d in cm.instrs] for a, i in cm.instrs.items()}
    bodies = {}
    for start in starts:
        seen = set()
        work = [start]
        while work:
            addr = work.pop()
            if addr not in seen and addr in cm.instrs and (addr == start or addr not in starts):
                seen.add(addr)
                work.extend(edges[addr])
        bodies[start] = seen
    return edges, bodies


def _settle(places, step):
    work = set(places)
    while work:
        work.update(step(work.pop()))


def live_outputs(cm, starts, leaks=()):
    callees = {a: [c for c in call_targets(cm, i) if c in cm.instrs] for a, i in cm.instrs.items() if i.mnemonic in ("JSR", "JSL")}
    routines = set(starts) | {c for found in callees.values() for c in found}
    edges, bodies = _bodies(cm, routines)
    effects = {a: effect(i, *cm.flags[a]) for a, i in cm.instrs.items()}
    callers = defaultdict(set)
    before = defaultdict(set)
    owners = defaultdict(set)
    for start, body in bodies.items():
        for addr in body:
            owners[addr].add(start)
    for addr, found in callees.items():
        for callee in found:
            callers[callee].add(addr)
    for addr, found in edges.items():
        for dest in found:
            before[dest].add(addr)
    onward = {a: [d for d in found if d in routines and d not in owners[a]] for a, found in edges.items()}
    ends = defaultdict(set)
    for addr, instr in cm.instrs.items():
        if instr.mnemonic in ("RTS", "RTL") or onward[addr]:
            for start in owners[addr]:
                ends[start].add(addr)

    kills = _kills(cm, edges, effects, callees, callers, before)
    needs = _needs(cm, edges, effects, callees, callers, before, kills, leaks)
    live = dict.fromkeys(cm.instrs, 0)
    out = dict.fromkeys(routines, 0)

    def hand_back(routine, later):
        if not later & ~out[routine]:
            return set()
        out[routine] |= later
        return ends[routine]

    def step(addr):
        changed = set()
        returned = 0
        for start in owners[addr]:
            returned |= out[start]
        later = returned if cm.instrs[addr].mnemonic in ("RTS", "RTL") else 0
        for dest in edges[addr]:
            if dest in onward[addr]:
                later |= needs[dest] | (returned & ~kills[dest])
                changed |= hand_back(dest, returned)
            else:
                later |= live[dest]
        if addr in callees:
            for callee in callees[addr]:
                changed |= hand_back(callee, later)
            value = _through(callees[addr], {} if addr in leaks else needs, kills, later) | effects[addr][0]
        else:
            reads, writes = effects[addr]
            value = reads | _swapped(cm.instrs[addr], later & ~writes)
        value |= live[addr]
        if value != live[addr]:
            live[addr] = value
            changed |= before[addr]
        return changed

    _settle(cm.instrs, step)
    return {start: _names(out[start]) for start in starts}


def _swapped(instr, bits):
    if instr.mnemonic != "XBA":
        return bits
    return bits & ~A | (A8 if bits & B else 0) | (B if bits & A8 else 0)


def _through(callees, needs, kills, later):
    if not callees:
        return later
    value = 0
    for callee in callees:
        value |= needs.get(callee, 0) | (later & ~kills[callee])
    return value


def _needs(cm, edges, effects, callees, callers, before, kills, leaks):
    needs = dict.fromkeys(cm.instrs, 0)

    def step(addr):
        later = 0
        for dest in edges[addr]:
            later |= needs[dest]
        reads, writes = effects[addr]
        value = reads | (_through(callees[addr], {} if addr in leaks else needs, kills, later) if addr in callees else _swapped(cm.instrs[addr], later & ~writes))
        if value == needs[addr]:
            return set()
        needs[addr] = value
        return before[addr] | callers.get(addr, set())

    _settle(cm.instrs, step)
    return needs


def _kills(cm, edges, effects, callees, callers, before):
    must = dict.fromkeys(cm.instrs, EVERYTHING)

    def step(addr):
        mnemonic = cm.instrs[addr].mnemonic
        if mnemonic in ("RTS", "RTL", "PLP"):
            value = 0
        else:
            found = edges[addr]
            value = EVERYTHING
            for dest in found:
                value &= must[dest]
            value = _swapped(cm.instrs[addr], value) | effects[addr][1]
            if callees.get(addr):
                done = EVERYTHING
                for callee in callees[addr]:
                    done &= must[callee]
                value |= done
        if value == must[addr]:
            return set()
        must[addr] = value
        return before[addr] | callers.get(addr, set())

    _settle(cm.instrs, step)
    return must


def _names(bits):
    names = set()
    if bits & B:
        names.add("OUT_A")
    elif bits & A8:
        names.add("OUT_A8")
    for bit, name in ((X, "OUT_X"), (Y, "OUT_Y"), (C, "OUT_CARRY"), (Z, "OUT_ZERO"), (N, "OUT_NEGATIVE"), (V, "OUT_OVERFLOW")):
        if bits & bit:
            names.add(name)
    return names
