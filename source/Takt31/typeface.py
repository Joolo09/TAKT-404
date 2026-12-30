# SPDX-License-Identifier: MPL-2.0
"""Build FM-1 glyphs and panel artwork from a locally supplied font."""
import os
from pathlib import Path
import sys
from PIL import Image, ImageFont, ImageDraw
from panel_art import build_art

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'base/tools'))
import gen_font as gf

# Line height, cap height, maximum width of a group of tabular figures.
roles = {'T':(12,7,18,3), 'XS':(15,8,16,2), 'S':(16,9,38,4),
         'B':(16,10,20,2), 'M':(24,16,36,2), 'L':(32,22,50,2)}
def raster(role,px,scale,pixel,first,last):
    h,cap,cell,count=roles[role]
    a=face.getbbox('H',anchor='ls')
    fy=cap/(-a[1])
    widest=max(face.getlength(str(d)) for d in range(10))
    fx=min(fy,(cell//count)/widest)
    def advance(ch):
        return max(2,round(fx*(widest if ch.isdigit() else face.getlength(ch))))
    if role=='XS':
        while max(sum(advance(c) for c in label) for label in ('TAKT-404','Preview','Release','Monitor','Sustain'))>64 or sum(advance(c) for c in 'Monitor')>53:
            fx*=.99
    ybase=(h+cap)//2
    glyphs=[]
    for i in range(first,last+1):
        ch=chr(i)
        adv=advance(ch)
        width=adv+2*gf.PAD
        glyph=Image.new('L',(width,h))
        box=face.getbbox(ch,anchor='ls')
        if box[2]>box[0] and box[3]>box[1]:
            src=Image.new('L',(box[2]-box[0],box[3]-box[1]))
            ImageDraw.Draw(src).text((-box[0],-box[1]),ch,font=face,anchor='ls',fill=255)
            ink=src.getbbox()
            if ink:
                src=src.crop(ink)
                top=max(0,ybase+round((ink[1]+box[1])*fy))
                bottom=min(h,ybase+round((ink[3]+box[1])*fy))
                w=min(max(1,adv-1),max(1,round(src.width*fx)))
                src=src.resize((w,max(1,bottom-top)),Image.Resampling.LANCZOS)
                glyph.paste(src,(gf.PAD+(adv-w)//2,top))
        glyphs.append((adv,width,[(v+8)//17 for v in glyph.tobytes()]))
    return h,glyphs

if __name__=='__main__':
    dest=Path(sys.argv[1])
    files=[f for f in Path('.').iterdir() if f.suffix.lower() in {'.otf','.ttf'}]
    if os.getenv('TAKT_FONT'):
        files=[Path(os.environ['TAKT_FONT'])]
    if len(files)!=1 or not files[0].is_file():
        raise SystemExit('Specify TAKT_FONT as an absolute .otf or .ttf path or put one font in Takt6/.')
    face=ImageFont.truetype(str(files[0]),192)
    gf.FONTSET=' '.join(face.getname())
    gf.TRIM=True
    gf.SIZES=[(role,role,cap,1,False,32,126) for role,(_,cap,_,_) in roles.items()]
    gf.render=raster
    gf.main(dest/'felucca_font.h')
    build_art(face,dest/'takt_art.h')
