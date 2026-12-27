# Zeichnet das Icon vom SCP-RP-Tool: das Zeichen der SCP Foundation in Weiss auf einer einfarbig dunklen Kachel, ohne Verlauf.
# Zeichen: SCP Foundation (Entwurf far2, Aelanna), Datei von Wikimedia Commons "SCP Foundation (emblem).svg".
# Laut SCP-Wiki CC BY-SA 3.0. Dieses Icon steht deshalb auch unter CC BY-SA 3.0. Braucht Edge und Pillow.
# Aufruf: python zeichne.py arbeitsordner   -> SCP-RP-Tool.ico und SCP-RP-Tool.png neben diesem Skript
import sys, os, math, io, struct, subprocess
from PIL import Image
hier = os.path.dirname(os.path.abspath(__file__)); arbeit = os.path.abspath(sys.argv[1]); EDGE = r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
def kachel(r):
    p = []
    for i in range(360):
        t = 2 * math.pi * i / 360; c, s = math.cos(t), math.sin(t); n = 2 / 5.2
        p.append('%.1f %.1f' % (512 + r * math.copysign(abs(c) ** n, c), 512 + r * math.copysign(abs(s) ** n, s)))
    return 'M' + 'L'.join(p) + 'Z'
AUSSEN = 'm51.9 11.9h31.7l3.07 11.4.944.391c19.4 8.03 32 26.9 32 47.9 0 2.26-.149 4.53-.445 6.77l-.133 1.01 8.37 8.37-15.8 27.4-11.4-3.06-.809.623c-9.06 6.95-20.2 10.7-31.6 10.7-11.4 6e-5-22.5-3.77-31.6-10.7l-.81-.623-11.4 3.06-15.8-27.4 8.37-8.37-.133-1.01c-.296-2.25-.445-4.51-.445-6.77.000141-21 12.6-39.9 32-47.9l.944-.391z'
def svg(stufe):  # 0 gross, 1 bis 32 px, 2 bis 20 px: kraeftigere Linien, weniger Rand
    rand, zoom, a, k, pf = ((456, 5.9, 4.6, 6.4, 0), (490, 6.3, 6.4, 7.6, 1.6), (506, 7.1, 6.6, 7.6, 1.6))[stufe]
    pfeil = '<path id="b%d" d="M64.7 30.6v24h-5.08l8.08 14 8.08-14h-5.08v-24z" fill="#fff" stroke="#fff" stroke-width="%s"/>' % (stufe, pf)
    # Mitte des Zeichens ist (67.7, 68.4)
    return f'''<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="1024" height="1024" viewBox="0 0 1024 1024">
<path d="{kachel(rand)}" fill="#29292C"/><path d="{kachel(rand - 3)}" fill="none" stroke="#fff" stroke-opacity=".16" stroke-width="6"/>
<g transform="translate(512 512) scale({zoom}) translate(-67.7 -68.4)"><circle cx="67.7" cy="71.5" r="33" fill="none" stroke="#fff" stroke-width="{k}"/><path d="{AUSSEN}" fill="none" stroke="#fff" stroke-width="{a}" stroke-linejoin="round"/>
{pfeil}<use transform="rotate(120 67.7 71.5)" xlink:href="#b{stufe}"/><use transform="rotate(240 67.7 71.5)" xlink:href="#b{stufe}"/></g></svg>'''
open(arbeit + '/icon.html', 'w', encoding='utf-8').write('<style>*{margin:0}svg{display:block;float:left}</style>' + ''.join(svg(i) for i in range(3)))
subprocess.run([EDGE, '--headless=new', '--disable-gpu', '--no-first-run', '--user-data-dir=' + arbeit + '/edgeprofil', '--hide-scrollbars', '--default-background-color=00000000', '--window-size=3072,1024', '--screenshot=' + arbeit + '/icon3.png', 'file:///' + arbeit.replace('\\', '/') + '/icon.html'], check=True, timeout=50, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
b = Image.open(arbeit + '/icon3.png').convert('RGBA'); st = [b.crop((i * 1024, 0, i * 1024 + 1024, 1024)) for i in range(3)]; assert b.size == (3072, 1024) and st[0].getpixel((2, 2))[3] == 0
mass = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256); teil = {n: st[2 if n <= 20 else 1 if n <= 32 else 0].resize((n, n), Image.LANCZOS) for n in mass}
ein = []  # kleine Groessen als BMP (versteht jedes Windows), nur 256 als PNG
for n in mass:
    o = io.BytesIO(); teil[n].save(o, format='ICO', sizes=[(n, n)], **({} if n == 256 else {'bitmap_format': 'bmp'})); roh = o.getvalue(); l, wo = struct.unpack('<II', roh[14:22]); ein.append((n, roh[wo:wo + l]))
wo = 6 + 16 * len(ein); kopf = struct.pack('<HHH', 0, 1, len(ein))
for n, r in ein: kopf += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(r), wo); wo += len(r)
open(hier + '/SCP-RP-Tool.ico', 'wb').write(kopf + b''.join(r for _, r in ein)); st[0].resize((512, 512), Image.LANCZOS).save(hier + '/SCP-RP-Tool.png')
v = Image.new('RGB', (1000, 480), (32, 32, 35)); v.paste((236, 237, 240), (0, 240, 1000, 480)); g = st[0].resize((220, 220), Image.LANCZOS)
for y in (10, 250):
    v.paste(g, (10, y), g); x = 250
    for n in (128, 64, 48, 32, 24, 20, 16): v.paste(teil[n], (x, y + 10), teil[n]); x += n + 12
    x = 680
    for n in (16, 24, 32): q = teil[n].resize((96, 96), Image.NEAREST); v.paste(q, (x, y + 110), q); x += 104
v.save(arbeit + '/iconprobe.png')
