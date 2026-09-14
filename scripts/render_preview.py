"""Render real demo output as an SVG terminal illustration (standard library only)."""
from html import escape
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
app = Path(sys.argv[1]).resolve()
output = subprocess.run([str(app), "--demo"], check=True, capture_output=True,
                        text=True, encoding="utf-8").stdout
(ROOT / "docs/demo-output.txt").write_text(output, encoding="utf-8")
lines = output.splitlines()
start = next(i for i, line in enumerate(lines) if line.startswith("Средние по студентам"))
end = next(i for i, line in enumerate(lines) if line.startswith("Средние по предметам"))
retakes = next(i for i, line in enumerate(lines) if line.startswith("Пересдачи"))
excerpt = lines[start:end] + [""] + lines[retakes:]
width = 1080
height = 150 + len(excerpt) * 25
svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
       '<title>CPP Gradebook: средние баллы и пересдачи</title>',
       '<desc>Фрагмент реального вывода --demo на вымышленных данных.</desc>',
       f'<rect width="{width}" height="{height}" rx="18" fill="#101e21"/>',
       '<path d="M18 0H1062Q1080 0 1080 18V54H0V18Q0 0 18 0" fill="#1d3034"/>',
       '<circle cx="28" cy="27" r="6" fill="#e18079"/><circle cx="49" cy="27" r="6" fill="#ddba70"/><circle cx="70" cy="27" r="6" fill="#8bddae"/>',
       '<text x="540" y="33" text-anchor="middle" font-family="Menlo,Consolas,monospace" font-size="14" fill="#b2c5c7">CPP GRADEBOOK / DEMO</text>',
       '<text x="30" y="95" font-family="Menlo,Consolas,monospace" font-size="18" fill="#8eedba">$ ./cpp-gradebook --demo</text>']
for index, line in enumerate(excerpt):
    color = '#657e84' if line.startswith('+') else '#e5efed'
    if line.startswith(('Средние', 'Пересдачи', 'Общий')):
        color = '#8eedba'
    svg.append(f'<text x="30" y="{140 + index * 25}" xml:space="preserve" font-family="Menlo,Consolas,monospace" font-size="18" fill="{color}">{escape(line)}</text>')
svg.append('</svg>')
(ROOT / "docs/terminal-preview.svg").write_text('\n'.join(svg) + '\n', encoding="utf-8")
