import bisect
from itertools import product
from .geometry import DIRS, T, box, pick

class Shell:
    def __init__(s): s.ops = []
    def air(s, b, theme): s.ops.append(('air', b, theme))
    def solid(s, b, tex): s.ops.append(('solid', b, tex))

    def brushes(s):
        cs = [sorted({v for _, b, _ in s.ops for v in (b[i], b[i+3])}) for i in range(3)]
        cs = [[c[0] - 32, c[0] - 16] + c[0:] + [c[-1] + 16, c[-1] + 32] for c in cs]
        N = [len(c) - 1 for c in cs]; cell = {}
        for kind, b, t in s.ops:
            r = [range(bisect.bisect_left(cs[i], b[i]), bisect.bisect_left(cs[i], b[i+3])) for i in range(3)]
            for k in product(*r): cell[k] = (kind, t)
        isair = lambda k: cell.get(k, ('void',))[0] == 'air'
        allk = list(product(*(range(n) for n in N)))
        for k in allk:
            if isair(k): assert all(0 < k[i] < N[i] - 1 for i in range(3)), 'air reaches the outside'
        sig = {}
        for k in allk:
            if isair(k): continue
            f = {}
            for d, n in DIRS.items():
                q = tuple(a + b for a, b in zip(k, n))
                if isair(q): f[d] = pick(cell[k][1] if k in cell else cell[q][1], d)
            if not f and not any(isair(tuple(a + b for a, b in zip(k, o))) for o in product((-1, 0, 1), repeat=3)): continue
            names = {T(t).name for t in f.values()}
            sky = 'sky' in names
            assert not (sky and len(names) > 1), ('sky and wall on one cell', [cs[i][k[i]] for i in range(3)], names)
            sig[k] = (sky, f)
        used, brushes = set(), []
        key = lambda t: (T(t).name, T(t).top, T(t).scale)
        def merge(A, B):
            (s, a), (r, b) = A, B
            if s != r: return None
            for d in a.keys() & b.keys():
                if key(a[d]) != key(b[d]): return None
            return (s, {**a, **b})
        for k in sorted(sig, key=lambda k: (k[2], k[1], k[0])):
            if k in used: continue
            lo, hi, S = list(k), [a + 1 for a in k], sig[k]
            grown = True
            while grown:
                grown = False
                for ax in (0, 1, 2):
                    if hi[ax] >= N[ax]: continue
                    r = [range(lo[i], hi[i]) for i in range(3)]; r[ax] = range(hi[ax], hi[ax] + 1); M = S
                    for q in product(*r):
                        M = None if q in used or q not in sig else merge(M, sig[q])
                        if M is None: break
                    if M is not None: S = M; hi[ax] += 1; grown = True
            for q in product(*(range(lo[i], hi[i]) for i in range(3))): used.add(q)
            bb = [cs[i][lo[i]] for i in range(3)] + [cs[i][hi[i]] for i in range(3)]
            brushes.append(box(*bb, 'sky' if S[0] else {'*': 'NULL', 'side': 'NULL', **S[1]}))
        return brushes
