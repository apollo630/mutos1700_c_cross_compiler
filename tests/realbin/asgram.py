#!/usr/bin/env python3
"""asgram.py - an LALR(1) generator for the real as's grammar (yacc's way).

The port of as runs the original's parser tables (in its data image) for
the original mode. With -1 (the 80186/V30 forms, docs/TOOLCHAIN_PLAN.md
section 4) it needs a grammar with a few more rules; this module makes the
tables for that grammar the way v7 yacc does, so that the parser takes
the same steps as the original's on every input that does not use the new
forms:

    - the LR(0) states, LALR(1) lookaheads (the dragon book's propagation
      method), shift/reduce conflicts resolved for the shift, reduce/reduce
      for the earlier rule (yacc's defaults);
    - every state's reduction its default (yydef): taken on any token the
      state does not shift - v7 yacc's tables, where an error is found only
      after the default reductions; a state with more reductions than one
      gets the others in yyexca; a state without shifts reads no token
      (yypact YYFLAG); the accepting state's $end in yyexca;
    - the tables packed as yacc's are read by yaccpar: yyact, yypact,
      yychk, yypgo, yyr1, yyr2, yydef, yyexca.

equivalent() runs two parsers in lockstep on every token sequence the
first one can take up to a depth, with the error recovery, and compares
every step - whether a token is read, the shifts, the reductions, the
errors, the accepts. tests/realbin/astables.py --v30 checks with it that
the generator gives the original's parser for the original grammar, and
that the parser of the grammar with -1's rules takes the original's
steps on everything else.
"""
import collections

ACCEPT = -100           # the start rule's left side, $accept
END = 0                 # $end
ERROR = 256             # error
YYFLAG = -1000


class Grammar:
    """rules[r] = (lhs, rhs) for r = 1..n; nonterminals negative, tokens
    0 ($end), 256 (error) and the others; rules[0] is $accept: start $end."""
    def __init__(self, rules, start):
        self.rules = [(ACCEPT, (start, END))] + [rules[r] for r in range(1, len(rules) + 1)]
        self.start = start
        self.nonterms = sorted({lhs for lhs, _ in self.rules if lhs != ACCEPT}, reverse=True)
        syms = {s for _, rhs in self.rules for s in rhs}
        self.tokens = sorted({s for s in syms if s >= 0} | {ERROR})
        self.by_lhs = collections.defaultdict(list)
        for r, (lhs, _) in enumerate(self.rules):
            self.by_lhs[lhs].append(r)
        self._first()

    def _first(self):
        self.nullable = set()
        self.first = {a: set() for a in self.by_lhs}
        changed = True
        while changed:
            changed = False
            for lhs, rhs in self.rules:
                f = set()
                null = True
                for s in rhs:
                    if s >= 0:
                        f.add(s)
                        null = False
                        break
                    f |= self.first[s]
                    if s not in self.nullable:
                        null = False
                        break
                if not f <= self.first[lhs]:
                    self.first[lhs] |= f
                    changed = True
                if null and lhs not in self.nullable:
                    self.nullable.add(lhs)
                    changed = True

    def first_of(self, seq, la):
        """FIRST(seq la)"""
        out = set()
        for s in seq:
            if s >= 0:
                out.add(s)
                return out
            out |= self.first[s]
            if s not in self.nullable:
                return out
        out.add(la)
        return out


class Automaton:
    """LALR(1) states of a grammar."""
    def __init__(self, g):
        self.g = g
        self._lr0()
        self._lookaheads()
        self._actions()

    def closure0(self, items):
        out = set(items)
        work = list(items)
        while work:
            r, d = work.pop()
            rhs = self.g.rules[r][1]
            if d < len(rhs) and rhs[d] < 0:
                for r2 in self.g.by_lhs[rhs[d]]:
                    if (r2, 0) not in out:
                        out.add((r2, 0))
                        work.append((r2, 0))
        return out

    def _lr0(self):
        start = frozenset([(0, 0)])
        self.kernels = [start]
        self.index = {start: 0}
        self.goto = {}
        self.access = [None]
        i = 0
        while i < len(self.kernels):
            items = self.closure0(self.kernels[i])
            nxt = collections.defaultdict(set)
            for r, d in items:
                rhs = self.g.rules[r][1]
                if d < len(rhs):
                    nxt[rhs[d]].add((r, d + 1))
            # in the order yacc would go: tokens, then nonterminals
            for x in sorted(nxt, key=lambda s: (s < 0, abs(s))):
                if x == END:
                    continue            # $accept: start . $end is the accept
                k = frozenset(nxt[x])
                if k not in self.index:
                    self.index[k] = len(self.kernels)
                    self.kernels.append(k)
                    self.access.append(x)
                self.goto[(i, x)] = self.index[k]
            i += 1

    def closure1(self, items):
        """LR(1) closure of {(r, d, la)}"""
        out = set(items)
        work = list(items)
        while work:
            r, d, la = work.pop()
            rhs = self.g.rules[r][1]
            if d < len(rhs) and rhs[d] < 0:
                for b in self.g.first_of(rhs[d + 1:], la):
                    for r2 in self.g.by_lhs[rhs[d]]:
                        it = (r2, 0, b)
                        if it not in out:
                            out.add(it)
                            work.append(it)
        return out

    def _lookaheads(self):
        DUMMY = -999
        la = {(s, it): set() for s, k in enumerate(self.kernels) for it in k}
        la[(0, (0, 0))].add(END)
        prop = collections.defaultdict(set)
        self.eps = collections.defaultdict(list)    # (state) -> [(r, from kernel item | set)]
        for s, k in enumerate(self.kernels):
            for it in k:
                for r, d, b in self.closure1({(it[0], it[1], DUMMY)}):
                    rhs = self.g.rules[r][1]
                    if d < len(rhs):
                        x = rhs[d]
                        if x == END:
                            continue
                        t = self.goto[(s, x)]
                        if b == DUMMY:
                            prop[(s, it)].add((t, (r, d + 1)))
                        else:
                            la[(t, (r, d + 1))].add(b)
                    elif d == 0:            # an empty rule's item
                        self.eps[s].append((r, it, b))
        changed = True
        while changed:
            changed = False
            for src, dsts in prop.items():
                for dst in dsts:
                    if not la[src] <= la[dst]:
                        la[dst] |= la[src]
                        changed = True
        self.la = la

    def _actions(self):
        """shifts[s] = {token: state}; reds[s] = {rule: set(tokens)}"""
        self.shifts = []
        self.reds = []
        self.accept = None
        self.conflicts = []
        for s, k in enumerate(self.kernels):
            sh = {x: t for (s2, x), t in self.goto.items() if s2 == s and x >= 0}
            rd = collections.defaultdict(set)
            for it in k:
                r, d = it
                rhs = self.g.rules[r][1]
                if d == len(rhs):
                    rd[r] |= self.la[(s, it)]
                elif r == 0 and rhs[d] == END:
                    self.accept = s
            for r, it, b in self.eps[s]:
                rd[r] |= self.la[(s, it)] if b == -999 else {b}
            # yacc: a shift/reduce conflict is the shift's, a reduce/reduce
            # one the earlier rule's
            for r in sorted(rd):
                if rd[r] & set(sh):
                    self.conflicts.append((s, 'shift/reduce', r, sorted(rd[r] & set(sh))))
                rd[r] -= set(sh)
                for r2 in sorted(rd):
                    if r2 < r and rd[r] & rd[r2]:
                        self.conflicts.append((s, 'reduce/reduce', (r2, r),
                                               sorted(rd[r] & rd[r2])))
                        rd[r] -= rd[r2]
            self.shifts.append(sh)
            self.reds.append({r: t for r, t in rd.items() if t or len(rd) == 1})


class Tables:
    """yacc's tables, packed for yaccpar."""
    def __init__(self, a):
        g = a.g
        n = len(a.kernels)
        self.nnonterm = max(-x for x in g.nonterms) + 1
        self.r1 = [0] * len(g.rules)
        self.r2 = [0] * len(g.rules)
        for r, (lhs, rhs) in enumerate(g.rules):
            self.r1[r] = 0 if lhs == ACCEPT else -lhs
            self.r2[r] = len(rhs)
        self.r2[0] = 2
        self.chk = [YYFLAG] + list(a.access[1:])
        self.dfl = [0] * n
        exca = []
        for s in range(n):
            rd = a.reds[s]
            if s == a.accept:
                exca += [-1, s, END, -1, -2, 0]
                self.dfl[s] = -2
                continue
            if not rd:
                continue
            best = max(sorted(rd), key=lambda r: len(rd[r]))
            if len(rd) == 1:
                self.dfl[s] = best
                continue
            self.dfl[s] = -2
            exca += [-1, s]
            for r in sorted(rd):
                if r != best:
                    for t in sorted(rd[r]):
                        exca += [t, r]
            exca += [-2, best]
        self.exca = exca
        # pack: each state's shifts at pact[s] + token; each nonterminal's
        # explicit gotos at pgo[A] + p + 1, its default at pgo[A]
        act = {}
        self.pact = [YYFLAG] * n
        rows = {}
        for s in range(n):
            sh = a.shifts[s]
            if not sh:
                continue
            key = tuple(sorted(sh.items()))
            if key in rows:
                self.pact[s] = rows[key]
                continue
            base = -min(sh)
            used = set(rows.values())
            while base in used or not all(
                    act.get(base + t, sh[t]) == sh[t] for t in sh):
                base += 1
            for t, st in sh.items():
                act[base + t] = st
            self.pact[s] = base
            rows[key] = base
        self.pgo = [0] * self.nnonterm
        for A in range(1, self.nnonterm):
            tg = {p: t for (p, x), t in a.goto.items() if x == -A}
            if not tg:
                continue
            common = collections.Counter(tg.values()).most_common(1)[0][0]
            explicit = {p: t for p, t in tg.items() if t != common}
            base = 0
            while True:
                if base not in act and all(
                        act.get(base + p + 1, t) == t for p, t in explicit.items()):
                    break
                base += 1
            act[base] = common
            for p, t in explicit.items():
                act[base + p + 1] = t
            self.pgo[A] = base
        self.last = max(act) + 1
        self.act = [0] * self.last
        for i, v in act.items():
            self.act[i] = v
        # a slot with no entry must not look like a shift: it holds state
        # 0, whose chk is YYFLAG

    def shift(self, s, t):
        n = self.pact[s] + t
        if self.pact[s] > YYFLAG and 0 <= n < self.last and self.chk[self.act[n]] == t:
            return self.act[n]
        return None

    def goto(self, p, A):
        j = self.pgo[A] + p + 1
        if j < self.last and self.chk[self.act[j]] == -A:
            return self.act[j]
        return self.act[self.pgo[A]]

    def reduction(self, s, t):
        d = self.dfl[s]
        if d == -2:
            i = 0
            while not (self.exca[i] == -1 and self.exca[i + 1] == s):
                i += 2
            i += 2
            while self.exca[i] >= 0 and self.exca[i] != t:
                i += 2
            return self.exca[i + 1]
        return d


def step(tab, stack, t):
    """yaccpar's actions on token t from a stack: the list of steps
    (('read',), ('shift', st), ('reduce', r), ('error',), ('accept',)) and
    the stack after it, or None at an error or an accept."""
    steps = []
    stack = list(stack)
    for _ in range(200):
        s = stack[-1]
        if tab.pact[s] > YYFLAG:
            steps.append(('read',))
            n = tab.shift(s, t)
            if n is not None:
                stack.append(n)
                steps.append(('shift',))
                return steps, stack
        r = tab.reduction(s, t)
        if r < 0:
            steps.append(('accept',))
            return steps, None
        if r == 0:
            steps.append(('error',))
            return steps, None
        steps.append(('reduce', r))
        k = tab.r2[r]
        del stack[len(stack) - k:]
        stack.append(tab.goto(stack[-1], tab.r1[r]))
    raise RuntimeError('a loop of reductions')


def recover(tab, stack):
    """yaccpar's recovery: the states popped until one shifts error"""
    out = []
    stack = list(stack)
    while stack:
        n = tab.pact[stack[-1]] + ERROR
        if 0 <= n < tab.last and tab.chk[tab.act[n]] == ERROR:
            out.append(('error-shift', len(stack)))
            stack.append(tab.act[n])
            return out, stack
        stack.pop()
        out.append(('pop',))
    return out + [('abort',)], None


def equivalent(t1, t2, tokens, depth=12, limit=2_000_000):
    """t1 and t2 take the same steps on every sequence of tokens (from
    tokens) of up to depth that t1 can take; errors and their recovery
    included. Returns None, or the first difference."""
    seen = set()
    q = collections.deque([((0,), (0,), ())])
    n = 0
    while q:
        s1, s2, path = q.popleft()
        if (s1, s2) in seen or len(path) > depth:
            continue
        seen.add((s1, s2))
        n += 1
        if n > limit:
            return 'too many configurations'
        for t in tokens:
            a1, n1 = step(t1, s1, t)
            a2, n2 = step(t2, s2, t)
            if a1 != a2:
                return 'after %r, token %r: %r against %r' % (path, t, a1, a2)
            if n1 is not None:
                q.append((tuple(n1), tuple(n2), path + (t,)))
            elif a1[-1] == ('error',):
                r1, m1 = recover(t1, s1)
                r2, m2 = recover(t2, s2)
                if r1 != r2:
                    return 'after %r, token %r: recovery %r against %r' % (
                        path, t, r1, r2)
                if m1 is not None:
                    q.append((tuple(m1), tuple(m2), path + (t, 'error')))
    return None


def state_map(t1, t2, tokens, auto2):
    """A one-to-one map of t1's states onto t2's (t2 made from the automaton
    auto2) under which every shift, every reduction on every token, whether
    a token is read and every goto the items of auto2's states have are the
    same - None and the reason if there is none. With such a map the two
    parsers are the same parser on every input (a goto that no item has is
    never taken: what a table holds for it does not matter)."""
    m = {0: 0}
    work = [0]

    def pair(a, b):
        if a in m:
            return m[a] == b
        m[a] = b
        work.append(a)
        return True

    while work:
        s1 = work.pop()
        s2 = m[s1]
        if (t1.pact[s1] > YYFLAG) != (t2.pact[s2] > YYFLAG):
            return None, 'state %d/%d: reads a token in one only' % (s1, s2)
        for t in tokens:
            a, b = t1.shift(s1, t), t2.shift(s2, t)
            if (a is None) != (b is None):
                return None, 'state %d/%d token %d: a shift in one only' % (s1, s2, t)
            if a is not None and not pair(a, b):
                return None, 'state %d: two images' % a
            if t1.reduction(s1, t) != t2.reduction(s2, t):
                return None, 'state %d/%d token %d: reduction %d against %d' % (
                    s1, s2, t, t1.reduction(s1, t), t2.reduction(s2, t))
        for (p, x), b in auto2.goto.items():
            if p == s2 and x < 0 and not pair(t1.goto(s1, -x), b):
                return None, 'goto %d from %d/%d' % (-x, s1, s2)
    if len(set(m.values())) != len(m):
        return None, 'not one-to-one'
    return m, None


def simulation(t1, t2, auto2, tokens):
    """The pairs of states of t1 and t2 the two parsers can be in together
    (from (0, 0), by the shifts and by the gotos auto2's items have), and
    every pair and token on which they act differently: [(s1, s2, token,
    action of t1, action of t2)], an action being ('shift', state),
    ('reduce', rule) or ('error',); and the pairs where one reads a token
    and the other does not. Two parsers with no such pair take the same
    steps on every input."""
    def act(t, s, tok):
        n = t.shift(s, tok)
        if n is not None:
            return ('shift',)
        r = t.reduction(s, tok)
        return ('error',) if r == 0 else ('reduce', r)
    rel = {(0, 0)}
    work = [(0, 0)]
    diffs = []
    while work:
        s1, s2 = work.pop()
        if (t1.pact[s1] > YYFLAG) != (t2.pact[s2] > YYFLAG):
            diffs.append((s1, s2, None, 'reads', 'reads'))
        nxt = []
        for tok in tokens:
            a1, a2 = act(t1, s1, tok), act(t2, s2, tok)
            if a1 != a2:
                diffs.append((s1, s2, tok, a1, a2))
            elif a1[0] == 'shift':
                nxt.append((t1.shift(s1, tok), t2.shift(s2, tok)))
        for (p, x), b in auto2.goto.items():
            if p == s2 and x < 0:
                nxt.append((t1.goto(s1, -x), b))
        for pr in nxt:
            if pr not in rel:
                rel.add(pr)
                work.append(pr)
    return rel, diffs
