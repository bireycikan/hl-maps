import ast
import io
import os
import subprocess
import sys
import tokenize

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def tracked_sources():
    out = subprocess.run(['git', 'ls-files', '--cached', '--others', '--exclude-standard'], cwd=ROOT,
                         capture_output=True, text=True, check=True).stdout.split()
    return [f for f in out if f.endswith(('.py', '.cpp', '.h', '.ps1')) and os.path.isfile(os.path.join(ROOT, f))]


def python_spans(text):
    spans = []
    for tok in tokenize.generate_tokens(io.StringIO(text).readline):
        if tok.type == tokenize.COMMENT:
            spans.append((tok.start, tok.end))
    for node in ast.walk(ast.parse(text)):
        if isinstance(node, (ast.Module, ast.ClassDef, ast.FunctionDef, ast.AsyncFunctionDef)) and node.body:
            first = node.body[0]
            if isinstance(first, ast.Expr) and isinstance(first.value, ast.Constant) and isinstance(first.value.value, str):
                spans.append(((first.lineno, first.col_offset), (first.end_lineno, first.end_col_offset)))
    return spans


def c_like_spans(text, line_comment, block_open, block_close, quotes, escape):
    spans, i, line, col, n = [], 0, 1, 0, len(text)

    def advance(k):
        nonlocal i, line, col
        for ch in text[i:i + k]:
            if ch == '\n':
                line += 1
                col = 0
            else:
                col += 1
        i += k

    while i < n:
        if text.startswith(block_open, i):
            start = (line, col)
            end = text.find(block_close, i + len(block_open))
            advance((n if end < 0 else end + len(block_close)) - i)
            spans.append((start, (line, col)))
        elif text.startswith(line_comment, i):
            start = (line, col)
            end = text.find('\n', i)
            advance((n if end < 0 else end) - i)
            spans.append((start, (line, col)))
        elif text[i] in quotes:
            q = text[i]
            advance(1)
            while i < n and text[i] != q and text[i] != '\n':
                advance(2 if text[i] == escape else 1)
            advance(1)
        else:
            advance(1)
    return spans


def spans_for(path, text):
    if path.endswith('.py'):
        return python_spans(text)
    if path.endswith('.ps1'):
        return c_like_spans(text, '#', '<#', '#>', '"\'', '`')
    return c_like_spans(text, '//', '/*', '*/', '"\'', '\\')


def strip(text, spans):
    lines = text.split('\n')
    for (l0, c0), (l1, c1) in sorted(spans, reverse=True):
        lines[l0 - 1:l1] = [lines[l0 - 1][:c0] + lines[l1 - 1][c1:]]
    touched = {l0 for (l0, _), _ in spans}
    out = []
    for k, ln in enumerate(lines, 1):
        if k in touched:
            if not ln.strip():
                continue
            ln = ln.rstrip()
        out.append(ln)
    return '\n'.join(out)


def main():
    apply = '--apply' in sys.argv
    found = 0
    for rel in tracked_sources():
        path = os.path.join(ROOT, rel)
        with open(path, encoding='utf-8', newline='') as f:
            raw = f.read()
        crlf = '\r\n' in raw
        text = raw.replace('\r\n', '\n')
        spans = spans_for(rel, text)
        if not spans:
            continue
        found += len(spans)
        lines = text.split('\n')
        for (l0, c0), (l1, _) in spans:
            print(f'{rel}:{l0}: {lines[l0 - 1][c0:].strip()[:100]}')
        if apply:
            new = strip(text, spans)
            with open(path, 'w', encoding='utf-8', newline='') as f:
                f.write(new.replace('\n', '\r\n') if crlf else new)
    print(f'{found} comments' + (' removed' if apply and found else ''))
    return 1 if found and not apply else 0


if __name__ == '__main__':
    sys.exit(main())
