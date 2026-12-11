# Draws the two Ledger enemies the image model could not (a spreadsheet and a paper tornado) as clean vector art. Run, then crop each PNG to its bbox into data/art/ai/enemies/.
import math, random, sys
from PIL import Image, ImageDraw, ImageFilter
random.seed(7)
def glow(im, col, rad):
    g = Image.new('RGBA', im.size, (0,0,0,0)); a = im.split()[3].filter(ImageFilter.GaussianBlur(rad)); g2 = Image.new('RGBA', im.size, col+(0,)); g2.putalpha(a.point(lambda v: min(255, int(v*0.8)))); return Image.alpha_composite(g2, im)
def spreadsheet():
    W,H=512,768; im=Image.new('RGBA',(W,H),(0,0,0,0)); d=ImageDraw.Draw(im)
    x0,y0,x1,y1=90,120,422,520; d.rounded_rectangle((x0,y0,x1,y1),14,fill=(236,246,240,255),outline=(40,120,90,255),width=8)
    d.rectangle((x0+4,y0+4,x1-4,y0+44),fill=(40,150,100,255))
    cols,rows=4,7; cw=(x1-x0-16)/cols; ch=(y1-y0-60)/rows
    for r in range(rows):
        for c in range(cols):
            xa=x0+8+c*cw; ya=y0+50+r*ch; err=(r*3+c*5)%9==0
            d.rectangle((xa,ya,xa+cw,ya+ch),fill=(255,170,170,255) if err else (250,255,252,255),outline=(70,150,110,255),width=2)
            if err: d.text((xa+cw/2-10,ya+ch/2-6),'#REF',fill=(180,20,20,255))
            else: d.line((xa+8,ya+ch/2,xa+cw-14-random.randint(0,20),ya+ch/2),fill=(60,90,80,255),width=4)
    # eyes
    for ex in (x0+90,x1-90): d.ellipse((ex-22,y0+8,ex+22,y0+42),fill=(255,255,255,255),outline=(0,0,0,255),width=3); d.ellipse((ex-8,y0+16,ex+8,y0+34),fill=(210,20,20,255))
    # arms & legs
    for sx,ang in ((x0,-1),(x1,1)):
        d.line((sx,300,sx+ang*60,360,sx+ang*80,430),fill=(40,40,40,255),width=12); d.ellipse((sx+ang*80-14,416,sx+ang*80+14,444),fill=(250,250,250,255),outline=(0,0,0,255),width=3)
    for lx in (x0+90,x1-90): d.line((lx,y1,lx,y1+110),fill=(40,40,40,255),width=14); d.rounded_rectangle((lx-26,y1+100,lx+26,y1+126),8,fill=(200,40,40,255))
    return glow(im,(90,255,170),22)
def paper():
    W,H=512,768; im=Image.new('RGBA',(W,H),(0,0,0,0)); d=ImageDraw.Draw(im); cx,cy=256,380
    for k in range(70):
        t=k/70; ang=t*math.pi*7; r=30+t*190; x=cx+math.cos(ang)*r*1.0; y=cy+math.sin(ang)*r*1.5-t*40+ (1-t)*0
        w,h=60-20*t+random.randint(-8,8),78-20*t+random.randint(-8,8); a=ang*57.3
        s=Image.new('RGBA',(int(w*2),int(h*2)),(0,0,0,0)); sd=ImageDraw.Draw(s); sd.rectangle((w/2,h/2,w*1.5,h*1.5),fill=(250,246,232,255),outline=(150,140,120,255),width=3)
        for i in range(4): sd.line((w/2+8,h/2+14+i*14,w*1.5-8-random.randint(0,18),h/2+14+i*14),fill=(120,120,130,255),width=2)
        s=s.rotate(-a,expand=True); im.alpha_composite(s,(int(x-s.width/2),int(y-s.height/2)))
    d=ImageDraw.Draw(im)
    for ex in (cx-48,cx+48): d.ellipse((ex-28,cy-40,ex+28,cy+16),fill=(255,250,200,255),outline=(0,0,0,255),width=4); d.ellipse((ex-10,cy-24,ex+10,cy),fill=(220,20,20,255)); d.line((ex-34,cy-58 if ex<cx else cy-70,ex+30,cy-70 if ex<cx else cy-58),fill=(0,0,0,255),width=8)
    d.rectangle((cx-60,cy+36,cx+60,cy+66),fill=(120,130,150,255),outline=(0,0,0,255),width=3)
    for i in range(7): d.polygon([(cx-54+i*17,cy+36),(cx-46+i*17,cy+36),(cx-50+i*17,cy+48)],fill=(240,240,240,255))
    return glow(im,(255,220,120),18)
spreadsheet().save('/tmp/spreadsheet.png'); paper().save('/tmp/paper.png')
