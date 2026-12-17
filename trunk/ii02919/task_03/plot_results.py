import csv
from pathlib import Path

source = Path("result.csv")
target = Path(__file__).resolve().parent / "doc" / "images" / "plot.svg"
rows = []
with source.open(newline="", encoding="utf-8") as file:
    rows = list(csv.DictReader(file))
if not rows:
    raise SystemExit("result.csv не содержит результатов")

times = [float(row["time"]) for row in rows]
series = {
    "Уставка r": ([float(row["setpoint"]) for row in rows], "#25803b", "6,5"),
    "Выход y": ([float(row["output"]) for row in rows], "#1769aa", ""),
    "Управление u": ([float(row["control"]) for row in rows], "#c43d3d", "6,5"),
}
width, height = 960, 560
left, right, top, bottom = 92, 28, 58, 78
plot_w, plot_h = width-left-right, height-top-bottom
values = [value for values, _, _ in series.values() for value in values]
y_min, y_max = min(values), max(values)
pad = (y_max-y_min)*0.08 or 1.0
y_min, y_max = y_min-pad, y_max+pad
x_min, x_max = min(times), max(times)
def px(t): return left + (t-x_min)/(x_max-x_min or 1)*plot_w
def py(v): return top + (y_max-v)/(y_max-y_min)*plot_h
parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">', '<rect width="100%" height="100%" fill="white"/>', '<text x="480" y="32" text-anchor="middle" font-family="Arial,sans-serif" font-size="22" font-weight="bold">Переходный процесс модели 1.7 с ПИД-регулятором</text>']
for i in range(6):
    value=y_min+(y_max-y_min)*i/5
    y=py(value)
    parts.append(f'<line x1="{left}" y1="{y:.2f}" x2="{width-right}" y2="{y:.2f}" stroke="#d9e0e8"/>')
    parts.append(f'<text x="{left-10}" y="{y+5:.2f}" text-anchor="end" font-family="Arial" font-size="13" fill="#425466">{value:.2f}</text>')
parts += [f'<line x1="{left}" y1="{top}" x2="{left}" y2="{height-bottom}" stroke="#52606d"/>', f'<line x1="{left}" y1="{height-bottom}" x2="{width-right}" y2="{height-bottom}" stroke="#52606d"/>', f'<text x="{(left+width-right)/2}" y="{height-24}" text-anchor="middle" font-family="Arial" font-size="15">Время, с</text>', f'<text x="22" y="{height/2}" transform="rotate(-90 22 {height/2})" text-anchor="middle" font-family="Arial" font-size="15">Значение</text>']
for label,(values,color,dash) in series.items():
    points=' '.join(f'{px(t):.2f},{py(v):.2f}' for t,v in zip(times,values))
    dash_attr=f' stroke-dasharray="{dash}"' if dash else ''
    parts.append(f'<polyline points="{points}" fill="none" stroke="{color}" stroke-width="2.5"{dash_attr}/>')
for i,(label,(_,color,dash)) in enumerate(series.items()):
    x=left+20+i*230
    parts.append(f'<line x1="{x}" y1="{height-bottom+44}" x2="{x+32}" y2="{height-bottom+44}" stroke="{color}" stroke-width="3"/>')
    parts.append(f'<text x="{x+40}" y="{height-bottom+49}" font-family="Arial" font-size="14">{label}</text>')
parts.append('</svg>')
target.parent.mkdir(parents=True,exist_ok=True)
target.write_text('\n'.join(parts),encoding="utf-8")
