#!/usr/bin/env python3
"""progress_map.py [REPORT] [OUT]: draw the decomp's progress as one self-contained HTML page.

Reads build/GITE01/report.json (objdiff report; run `ninja` first) and writes docs/progress.html (committed, linked from the README): one square per
function in address order, grouped by translation unit, shaded by status (matched / written but not matching yet /
not written), with hover details, a per-unit table and light/dark themes. Contains only names, addresses, sizes and
percentages from the report - no game code or data.
"""
import html, json, os, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rep = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'build/GITE01/report.json')
out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'docs/progress.html')
r = json.load(open(rep))

units = []
for u in r['units']:
    fs = u.get('functions') or []
    cats = (u.get('metadata') or {}).get('progress_categories') or []
    loose = '/auto_' in u['name']   # code dtk has not assigned to any file yet (all of it is library code)
    fs = [f for f in fs if not f['name'].startswith('pad_')] if loose else fs
    if not fs or not (loose or {'game', 'sdk'} & set(cats)):
        continue
    done = bool((u.get('metadata') or {}).get('complete'))
    rows = []
    for f in fs:
        va = int((f.get('metadata') or {}).get('virtual_address') or 0)
        # a complete unit links from C and the DOL is verified byte-identical, so every function in it matches
        # (objdiff scores a few asm-label functions below 100 there: InitMetroTRK, Run, __RAS_* markers)
        p = 100 if done else (f.get('fuzzy_match_percent') or 0)
        rows.append([va, int(f.get('size') or 0), round(p, 1),
                     (f.get('metadata') or {}).get('demangled_name') or f['name']])
    rows.sort()
    name = u['name'].split('/', 1)[-1]
    if loose:
        name = 'not in a file yet (assembly) @ 0x%08X' % rows[0][0]
    units.append({'n': name, 'c': 'game' if 'game' in cats else 'sdk', 'done': done, 'loose': loose, 'f': rows})
units.sort(key=lambda x: x['f'][0][0])

cat = {c['id']: c['measures'] for c in r.get('categories', [])}
def stat(c):
    m = cat.get(c, {})
    return {'mf': m.get('matched_functions', 0), 'tf': m.get('total_functions', 0),
            'cu': m.get('complete_units', 0), 'tu': m.get('total_units', 0),
            'code': round(m.get('matched_code_percent', 0), 1), 'data': round(m.get('matched_data_percent', 0), 1)}
sdk = stat('sdk')
sdk_units = [u for u in units if u['c'] == 'sdk']
sdk['mf'] = sum(1 for u in sdk_units for f in u['f'] if f[2] >= 100)
sdk['tf'] = sum(len(u['f']) for u in sdk_units)
sdk['lf'] = sum(len(u['f']) for u in sdk_units if u['loose'])
data = {'units': units, 'game': stat('game'), 'sdk': sdk, 'when': time.strftime('%Y-%m-%d %H:%M')}

PAGE = r'''<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Geist decomp progress</title>
<style>
.viz-root{--surface-1:#ffffff;--surface-2:#f6f6f6;--text-primary:#191919;--text-secondary:#666666;--grid:#e6e6e6;
 --s-none:#84b9f3;--s-part:#257de0;--s-done:#0f4a96;--ring:#191919}
:root[data-theme="dark"] .viz-root{--surface-1:#191919;--surface-2:#222222;--text-primary:#efefef;--text-secondary:#9c9c9c;
 --grid:#333333;--s-none:#1757ac;--s-part:#338ced;--s-done:#b6d5f8;--ring:#efefef}
@media (prefers-color-scheme: dark){:root:not([data-theme="light"]) .viz-root{--surface-1:#191919;--surface-2:#222222;
 --text-primary:#efefef;--text-secondary:#9c9c9c;--grid:#333333;--s-none:#1757ac;--s-part:#338ced;--s-done:#b6d5f8;--ring:#efefef}}
html,body{margin:0}
.viz-root{background:var(--surface-1);color:var(--text-primary);font:14px/1.45 system-ui,-apple-system,"Segoe UI",sans-serif;
 min-height:100vh;padding:24px 28px;box-sizing:border-box}
h1{font-size:20px;margin:0 0 4px}
.sub{color:var(--text-secondary);margin:0 0 18px}
.tiles{display:flex;gap:12px;flex-wrap:wrap;margin-bottom:18px}
.tile{background:var(--surface-2);border-radius:8px;padding:12px 16px;min-width:170px}
.tile .k{color:var(--text-secondary);font-size:12px}
.tile .v{font-size:24px;font-weight:600;font-variant-numeric:tabular-nums}
.tile .s{color:var(--text-secondary);font-size:12px}
.bar{height:8px;border-radius:4px;background:var(--grid);overflow:hidden;display:flex;gap:2px;margin-top:6px}
.bar i{display:block;height:100%}
.controls{display:flex;gap:16px;align-items:center;flex-wrap:wrap;margin:6px 0 12px}
.legend{display:flex;flex-wrap:wrap;gap:8px 14px;color:var(--text-secondary);font-size:13px}
.legend span{white-space:nowrap;display:inline-flex;align-items:center;gap:6px}
.sw{width:12px;height:12px;border-radius:3px;display:inline-block}
.seg button{background:var(--surface-2);color:var(--text-primary);border:1px solid var(--grid);padding:4px 10px;
 font:inherit;font-size:13px;cursor:pointer}
.seg button:first-child{border-radius:6px 0 0 6px}.seg button:last-child{border-radius:0 6px 6px 0}
.seg button[aria-pressed="true"]{background:var(--text-primary);color:var(--surface-1)}
#map{display:flex;flex-wrap:wrap;gap:6px 6px;align-content:flex-start}
.u{display:flex;flex-wrap:wrap;gap:2px;max-width:100%}
.u.done{outline:1px solid var(--s-done);outline-offset:2px;border-radius:2px}
.c{width:9px;height:9px;border-radius:2px;background:var(--s-none)}
.c.p{background:var(--s-part)}.c.d{background:var(--s-done)}
.c:hover,.c.hl{outline:2px solid var(--ring);outline-offset:1px}
#tip{position:fixed;pointer-events:none;background:var(--surface-1);color:var(--text-primary);border:1px solid var(--grid);
 border-radius:6px;padding:8px 10px;font-size:12px;box-shadow:0 4px 14px rgba(0,0,0,.18);display:none;max-width:420px;z-index:9}
#tip b{font-weight:600}#tip .m{color:var(--text-secondary)}
details{margin-top:22px}summary{cursor:pointer;color:var(--text-secondary)}
table{border-collapse:collapse;margin-top:10px;font-size:13px;font-variant-numeric:tabular-nums}
th,td{text-align:left;padding:4px 12px 4px 0;border-bottom:1px solid var(--grid)}
th{color:var(--text-secondary);font-weight:500;cursor:pointer}
td.n{text-align:right}
</style></head>
<body><div class="viz-root">
<h1>Geist decomp progress</h1>
<p class="sub" id="sub"></p>
<div class="tiles" id="tiles"></div>
<div class="controls">
 <div class="legend"><span><i class="sw" style="background:var(--s-done)"></i>Matched</span>
  <span><i class="sw" style="background:var(--s-part)"></i>Written, not matching yet</span>
  <span><i class="sw" style="background:var(--s-none)"></i>Not written</span>
  <span><i class="sw" style="outline:1px solid var(--s-done);background:transparent"></i>Fully matched file</span></div>
 <div class="seg" role="group" aria-label="Code shown"><button data-c="game" aria-pressed="true">Game</button><button data-c="sdk" aria-pressed="false">SDK</button><button data-c="all" aria-pressed="false">All</button></div>
 <div class="seg" role="group" aria-label="Theme"><button data-t="light" aria-pressed="false">Light</button><button data-t="dark" aria-pressed="false">Dark</button></div>
</div>
<div id="map" aria-label="One square per function in address order, grouped by file"></div>
<details><summary>Table view (per file)</summary><table id="tbl"><thead><tr>
<th data-k="n">File</th><th data-k="m" class="n">Matched</th><th data-k="t" class="n">Functions</th><th data-k="pc" class="n">%</th></tr></thead><tbody></tbody></table></details>
<div id="tip"></div>
</div>
<script>
const D = __DATA__;
const $ = s => document.querySelector(s);
let show = 'game';
function hex(v){return '0x'+v.toString(16).toUpperCase().padStart(8,'0')}
function tiles(){
  const g=D.game, s=D.sdk, pct=(a,b)=>b?(100*a/b).toFixed(1):'0';
  const t=[['Game functions matched', g.mf.toLocaleString(), 'of '+g.tf.toLocaleString()+' ('+pct(g.mf,g.tf)+'%)', g.mf/g.tf],
           ['Game files fully matched', g.cu, 'of '+g.tu+' ('+pct(g.cu,g.tu)+'%)', g.cu/g.tu],
           ['Game code bytes matched', g.code+'%', 'data '+g.data+'%', g.code/100],
           ['Library functions matched', s.mf.toLocaleString(), 'of '+s.tf.toLocaleString()+' ('+s.lf+' not in a file yet)', s.mf/s.tf]];
  $('#tiles').innerHTML=t.map(x=>`<div class="tile"><div class="k">${x[0]}</div><div class="v">${x[1]}</div><div class="s">${x[2]}</div><div class="bar"><i style="width:${(100*x[3]).toFixed(2)}%;background:var(--s-done)"></i></div></div>`).join('');
  $('#sub').textContent='Byte-matching decompilation of Geist (GameCube, GITE01). One square per function, in address order, grouped by file. Updated '+D.when+'.';
}
function draw(){
  const m=$('#map'); m.innerHTML='';
  const frag=document.createDocumentFragment();
  D.units.forEach((u,ui)=>{
    if(show!=='all' && u.c!==show) return;
    const d=document.createElement('div'); d.className='u'+(u.done?' done':''); d.dataset.u=ui;
    let h='';
    u.f.forEach((f,fi)=>{h+=`<i class="c${f[2]>=100?' d':(f[2]>0?' p':'')}" data-f="${fi}"></i>`});
    d.innerHTML=h; frag.appendChild(d);
  });
  m.appendChild(frag);
}
const tip=$('#tip');
$('#map').addEventListener('mousemove',e=>{
  const c=e.target.closest('.c'); if(!c){tip.style.display='none';return}
  const u=D.units[c.parentNode.dataset.u], f=u.f[c.dataset.f];
  const done=u.f.filter(x=>x[2]>=100).length;
  const st=f[2]>=100?'Matched':(f[2]>0?'Written, '+f[2]+'% similar':'Not written');
  tip.innerHTML=`<b>${f[3].replace(/</g,'&lt;')}</b><br>${st}<br><span class="m">${hex(f[0])} · ${f[1]} bytes<br>${u.n} · ${done}/${u.f.length} matched${u.done?' · fully matched file':''}</span>`;
  tip.style.display='block';
  const x=Math.min(e.clientX+14, innerWidth-tip.offsetWidth-8), y=Math.min(e.clientY+14, innerHeight-tip.offsetHeight-8);
  tip.style.left=x+'px'; tip.style.top=y+'px';
});
$('#map').addEventListener('mouseleave',()=>tip.style.display='none');
document.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>{show=b.dataset.c;
  document.querySelectorAll('[data-c]').forEach(x=>x.setAttribute('aria-pressed',x===b));draw();table()});
document.querySelectorAll('[data-t]').forEach(b=>b.onclick=()=>{document.documentElement.dataset.theme=b.dataset.t;
  document.querySelectorAll('[data-t]').forEach(x=>x.setAttribute('aria-pressed',x===b))});
let sortK='pc', sortDir=1;
function table(){
  const rows=D.units.filter(u=>show==='all'||u.c===show).map(u=>{const m=u.f.filter(x=>x[2]>=100).length;
    return {n:u.n,m,t:u.f.length,pc:100*m/u.f.length}});
  rows.sort((a,b)=>(a[sortK]>b[sortK]?1:a[sortK]<b[sortK]?-1:0)*sortDir);
  $('#tbl tbody').innerHTML=rows.map(r=>`<tr><td>${r.n}</td><td class="n">${r.m}</td><td class="n">${r.t}</td><td class="n">${r.pc.toFixed(0)}%</td></tr>`).join('');
}
document.querySelectorAll('th[data-k]').forEach(th=>th.onclick=()=>{sortDir=(sortK===th.dataset.k)?-sortDir:1;sortK=th.dataset.k;table()});
tiles(); draw(); table();
</script></body></html>'''

os.makedirs(os.path.dirname(out), exist_ok=True)
open(out, 'w').write(PAGE.replace('__DATA__', json.dumps(data, separators=(',', ':'))))
print('wrote %s (%d files, %d functions)' % (out, len(units), sum(len(u['f']) for u in units)))
