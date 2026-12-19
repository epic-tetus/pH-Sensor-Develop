"""Minimal S-expression reader/writer for KiCad files.

Atoms are kept as Python str. Quoted strings become Q instances so they are re-quoted on output.
"""


class Q(str):
    """A quoted string atom."""


def parse(text):
    tokens = _tokenize(text)
    pos = 0

    def read():
        nonlocal pos
        tok = tokens[pos]
        pos += 1
        if tok == "(":
            lst = []
            while tokens[pos] != ")":
                lst.append(read())
            pos += 1
            return lst
        return tok

    out = []
    while pos < len(tokens):
        out.append(read())
    return out


def _tokenize(text):
    toks = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c in " \t\r\n":
            i += 1
        elif c in "()":
            toks.append(c)
            i += 1
        elif c == '"':
            j = i + 1
            buf = []
            while text[j] != '"':
                if text[j] == "\\":
                    buf.append(text[j + 1])
                    j += 2
                else:
                    buf.append(text[j])
                    j += 1
            toks.append(Q("".join(buf)))
            i = j + 1
        else:
            j = i
            while j < n and text[j] not in ' \t\r\n()"':
                j += 1
            toks.append(text[i:j])
            i = j
    return toks


def _atom(a):
    if isinstance(a, Q):
        return '"' + a.replace("\\", "\\\\").replace('"', '\\"') + '"'
    if isinstance(a, float):
        s = ("%.4f" % a).rstrip("0").rstrip(".")
        return "0" if s in ("-0", "") else s
    return str(a)


def dump(node, indent=0):
    if not isinstance(node, list):
        return _atom(node)
    simple = all(not isinstance(x, list) for x in node)
    if simple:
        return "(" + " ".join(_atom(x) for x in node) + ")"
    pad = "\t" * (indent + 1)
    parts = [_atom(x) if not isinstance(x, list) else None for x in node]
    head = []
    rest = []
    for x in node:
        if not isinstance(x, list) and not rest:
            head.append(_atom(x))
        else:
            rest.append(x)
    s = "(" + " ".join(head)
    for x in rest:
        s += "\n" + pad + dump(x, indent + 1)
    s += "\n" + "\t" * indent + ")"
    return s


def find(node, key):
    """First child list whose head is key."""
    for x in node:
        if isinstance(x, list) and x and x[0] == key:
            return x
    return None


def find_all(node, key):
    return [x for x in node if isinstance(x, list) and x and x[0] == key]


def walk(node, key):
    """All descendant lists whose head is key."""
    out = []
    if isinstance(node, list):
        if node and node[0] == key:
            out.append(node)
        for x in node:
            out.extend(walk(x, key))
    return out
