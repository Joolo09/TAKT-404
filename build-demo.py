"""Bundle the static download page for offline use. Run from the repository root."""
from pathlib import Path
from base64 import b64encode
import json
root = Path("docs")
def data(path):
    mime = {".ttf":"font/ttf",".png":"image/png",".wav":"audio/wav",".woff2":"font/woff2"}.get(path.suffix,"application/octet-stream")
    return "data:"+mime+";base64,"+b64encode(path.read_bytes()).decode()
page=(root/"index.html").read_text().replace('<link rel="stylesheet" href="style.css">','<style>'+(root/'style.css').read_text()+'</style>')
page=page.replace('<script type="module" src="usb.js"></script>', '').replace('<button id="connect" data-ru="Подключить FM-1" disabled>Connect FM-1</button>', '<a href="https://joolo09.github.io/TAKT-404/#install" data-ru="Открыть онлайн-установщик">Open online installer</a>')
# The video lesson is hosted on Pages.
page=page.split('<section id="lesson">')[0]+page[page.index('<section id="install">'):]
page=page.replace('href="#lesson"', 'href="https://joolo09.github.io/TAKT-404/#lesson"')
js=(root/"app.js").read_text()
for pattern in ("*.ttf","*.woff2","POCKET90.wav","*.zip","*.fwsc"):
    for path in root.glob(pattern):
        if path.suffix!=".fwsc": page=page.replace(path.name,data(path))
        if path.suffix=='.fwsc':
            js=js.replace("fetch('"+path.name+"')","fetch('"+data(path)+"')")
assets={p.relative_to(root).as_posix():data(p) for g in ("*.png","sounds/*.wav") for p in root.glob(g)}
js='const bundled='+json.dumps(assets)+';\n'+js.replace("new Audio('sounds/'+String(v).padStart(2,'0')+'.wav')","new Audio(bundled['sounds/'+String(v).padStart(2,'0')+'.wav'])").replace("src=file+'.png'","src=bundled[file+'.png']")
Path("TAKT-404-Demo.html").write_text(page.replace('<script src="app.js"></script>','<script>'+js+'</script>'))
