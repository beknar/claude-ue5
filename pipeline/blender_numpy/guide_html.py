"""Write the player's guide's HTML page from its markdown.

python pipeline/blender_numpy/guide_html.py [docs/game-guide.md] [docs/game-guide.html]

The page is one file with its own style (light and dark), a contents list of the
level-2 and level-3 headings after the introduction, every table in a scrolling
box and every picture on a line of its own as a figure with its caption (its alt
text). Links stay as they are in the markdown (other documents' .md files).
Only the markdown the guide uses is read: headings, paragraphs, lists (nested by
indentation, numbered or not), tables, block quotes, rules, pictures, links,
bold, italics and code spans.
"""
import html
import re
import sys

STYLE = """:root{--bg:#fbfaf7;--fg:#1d1b18;--muted:#5e5850;--line:#ddd6cb;--head:#f1ece3;--accent:#8a3b12;--link:#1f5f8b;--code:#efe9df}
@media (prefers-color-scheme: dark){:root:not([data-theme="light"]){--bg:#16140f;--fg:#ebe5da;--muted:#a89f92;--line:#3a352d;--head:#221f19;--accent:#e08a4f;--link:#7fb6e0;--code:#26221b}}
:root[data-theme="dark"]{--bg:#16140f;--fg:#ebe5da;--muted:#a89f92;--line:#3a352d;--head:#221f19;--accent:#e08a4f;--link:#7fb6e0;--code:#26221b}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.55 Georgia,"Times New Roman",serif}
main{max-width:1100px;margin:0 auto;padding:16px}
h1{font-size:2em;color:var(--accent);margin:.4em 0 .2em}
h2{font-size:1.5em;color:var(--accent);border-bottom:2px solid var(--line);padding-bottom:.2em;margin-top:2em}
h3{font-size:1.2em;margin-top:1.6em}
h4{font-size:1.05em;margin-top:1.3em}
a{color:var(--link)}
code{background:var(--code);padding:0 .25em;border-radius:3px;font-size:.88em;font-family:Consolas,Menlo,monospace;overflow-wrap:anywhere}
.tw{overflow-x:auto;margin:.8em 0;border:1px solid var(--line);border-radius:4px}
table{border-collapse:collapse;width:100%;font-size:.86em}
th,td{border-bottom:1px solid var(--line);padding:.35em .5em;text-align:left;vertical-align:top}
th{background:var(--head);position:sticky;top:0}
tbody tr:nth-child(even){background:color-mix(in srgb,var(--head) 45%,transparent)}
figure{margin:1em 0}
figure img,p img{max-width:100%;height:auto;border:1px solid var(--line);border-radius:4px;display:block}
figcaption{color:var(--muted);font-size:.88em;margin-top:.3em}
blockquote{margin:1em 0;padding:.4em 1em;border-left:4px solid var(--accent);background:var(--head)}
nav#toc{background:var(--head);border:1px solid var(--line);border-radius:6px;padding:.4em 1em;margin:1em 0}
nav#toc h2{margin:.3em 0;border:0;font-size:1.2em}
nav#toc ul{margin:.2em 0;padding-left:1.2em}
nav#toc li{margin:.1em 0}
hr{border:0;border-top:1px solid var(--line);margin:2em 0}
@media (max-width:640px){body{font-size:15px}main{padding:12px 16px}table{font-size:.8em}}
"""

IMG_LINE = re.compile(r'^!\[([^\]]*)\]\(([^)\s]+)\)$')
LIST_ITEM = re.compile(r'^(\s*)([-*]|\d+\.)\s+(.*)$')
HEADING = re.compile(r'^(#{1,6})\s+(.*?)\s*#*$')


def slug(text, seen):
    """GitHub's heading anchors: lower case, punctuation dropped, spaces to hyphens."""
    plain = re.sub(r'`([^`]*)`', r'\1', text)
    plain = re.sub(r'\[([^\]]*)\]\([^)]*\)', r'\1', plain)
    plain = plain.replace('**', '').lower()
    s = re.sub(r'[^\w\- ]', '', plain).replace(' ', '-')
    base, n = s, 1
    while s in seen:
        s = f'{base}-{n}'
        n += 1
    seen.add(s)
    return s


def inline(text):
    """Code spans first (their text kept as written), then pictures, links, bold, italics."""
    out = []
    pos = 0
    for m in re.finditer(r'(`+)(.+?)\1', text):
        out.append(_spans(text[pos:m.start()]))
        out.append('<code>' + html.escape(m.group(2).strip(), quote=False) + '</code>')
        pos = m.end()
    out.append(_spans(text[pos:]))
    return ''.join(out)


def _spans(text):
    t = html.escape(text, quote=False)
    t = re.sub(r'!\[([^\]]*)\]\(([^)\s]+)\)',
               lambda m: f'<img src="{m.group(2)}" alt="{html.escape(html.unescape(m.group(1)))}" loading="lazy">', t)
    t = re.sub(r'\[([^\]]+)\]\(([^)\s]+)\)', lambda m: f'<a href="{m.group(2)}">{m.group(1)}</a>', t)
    t = re.sub(r'\*\*(.+?)\*\*', r'<strong>\1</strong>', t)
    t = re.sub(r'(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])', r'<em>\1</em>', t)
    return t


def cells(line):
    line = line.strip()
    if line.startswith('|'):
        line = line[1:]
    if line.endswith('|') and not line.endswith('\\|'):
        line = line[:-1]
    # a | inside a code span does not split the row
    parts, cur, in_code = [], '', False
    for ch in line:
        if ch == '`':
            in_code = not in_code
        if ch == '|' and not in_code:
            parts.append(cur)
            cur = ''
        else:
            cur += ch
    parts.append(cur)
    return [p.strip().replace('\\|', '|') for p in parts]


def render_list(items):
    """items: (indent, ordered, text). Nested by indentation."""
    out, stack = [], []   # stack of (indent, tag)
    for indent, ordered, text in items:
        tag = 'ol' if ordered else 'ul'
        if not stack or indent > stack[-1][0]:
            out.append(f'<{tag}>')
            stack.append((indent, tag))
        else:
            while len(stack) > 1 and indent < stack[-1][0]:
                out.append(f'</li></{stack.pop()[1]}>')
            out.append('</li>')
        out.append('<li>' + inline(text))
    while stack:
        out.append(f'</li></{stack.pop()[1]}>')
    return ''.join(out)


def convert(md):
    lines = md.replace('\r\n', '\n').split('\n')
    seen, body, toc = set(), [], []
    title = 'The player\'s guide'
    i, n = 0, len(lines)
    toc_at = None
    while i < n:
        line = lines[i]
        if not line.strip():
            i += 1
            continue
        h = HEADING.match(line)
        if h:
            level, text = len(h.group(1)), h.group(2)
            anchor = slug(text, seen)
            if level == 1:
                title = re.sub(r'[`*]', '', text)
            if level in (2, 3):
                if toc_at is None and level == 2:
                    toc_at = len(body)
                toc.append((level, anchor, inline(text)))
            body.append(f'<h{level} id="{anchor}">{inline(text)}</h{level}>')
            i += 1
            continue
        if re.match(r'^(-{3,}|\*{3,}|_{3,})\s*$', line):
            body.append('<hr>')
            i += 1
            continue
        m = IMG_LINE.match(line.strip())
        if m:
            alt, src = html.unescape(m.group(1)), m.group(2)
            a = html.escape(alt)
            body.append(f'<figure><a href="{src}"><img src="{src}" alt="{a}" loading="lazy"></a>'
                        f'<figcaption>{html.escape(alt, quote=False)}</figcaption></figure>')
            i += 1
            continue
        if line.lstrip().startswith('|') and i + 1 < n and re.match(r'^\s*\|?\s*:?-{3,}', lines[i + 1]):
            head = cells(line)
            i += 2
            rows = []
            while i < n and lines[i].lstrip().startswith('|'):
                rows.append(cells(lines[i]))
                i += 1
            t = ['<div class="tw"><table><thead><tr>']
            t += [f'<th>{inline(c)}</th>' for c in head]
            t.append('</tr></thead><tbody>')
            for r in rows:
                t.append('<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>')
            t.append('</tbody></table></div>')
            body.append(''.join(t))
            continue
        if line.startswith('>'):
            quote = []
            while i < n and lines[i].startswith('>'):
                quote.append(lines[i][1:].strip())
                i += 1
            body.append('<blockquote>' + inline(' '.join(quote)) + '</blockquote>')
            continue
        if LIST_ITEM.match(line):
            items = []
            while i < n and lines[i].strip():
                lm = LIST_ITEM.match(lines[i])
                if lm:
                    items.append([len(lm.group(1).expandtabs(4)), lm.group(2)[0].isdigit(), lm.group(3)])
                elif items:
                    items[-1][2] += ' ' + lines[i].strip()   # a wrapped line of the item
                i += 1
            body.append(render_list([tuple(x) for x in items]))
            continue
        # the first line is always taken: a line no branch above took (a stray "|", a table with no
        # separator row) would otherwise be refused here too and the loop never move on (PR #308's review)
        para = [lines[i].strip()]
        i += 1
        while i < n and lines[i].strip() and not HEADING.match(lines[i]) and not LIST_ITEM.match(lines[i]) \
                and not lines[i].lstrip().startswith('|') and not lines[i].startswith('>') \
                and not IMG_LINE.match(lines[i].strip()):
            para.append(lines[i].strip())
            i += 1
        body.append('<p>' + inline(' '.join(para)) + '</p>')
    if toc_at is not None:
        nav = ['<nav id="toc"><h2>Contents</h2><ul>']
        open_sub = False
        for k, (level, anchor, text) in enumerate(toc):
            if level == 2:
                if open_sub:
                    nav.append('</ul></li>')
                    open_sub = False
                elif k:
                    nav.append('</li>')
                nav.append(f'<li><a href="#{anchor}">{text}</a>')
            else:
                if not open_sub:
                    nav.append('<ul>')
                    open_sub = True
                nav.append(f'<li><a href="#{anchor}">{text}</a></li>')
        nav.append('</ul></li>' if open_sub else '</li>')
        nav.append('</ul></nav>')
        body.insert(toc_at, ''.join(nav))
    return ('<!doctype html>\n<html lang="en"><head><meta charset="utf-8">'
            '<meta name="viewport" content="width=device-width, initial-scale=1">\n'
            f'<title>{html.escape(title)}</title><style>\n{STYLE}</style></head><body><main>\n'
            + '\n'.join(body) + '\n</main></body></html>\n')


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else 'docs/game-guide.md'
    dst = sys.argv[2] if len(sys.argv) > 2 else 'docs/game-guide.html'
    with open(src, encoding='utf-8') as f:
        page = convert(f.read())
    with open(dst, 'w', encoding='utf-8', newline='\n') as f:
        f.write(page)
    print(f'{dst}: {len(page)} characters')


if __name__ == '__main__':
    main()
