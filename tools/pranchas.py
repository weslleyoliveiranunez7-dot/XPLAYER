#!/usr/bin/env python3
# Gera boards.h: 4 pranchas originais (256x512 cada) lado a lado.
from PIL import Image, ImageDraw
import math, random, io, os
W,H=256,512; K=(10,8,10)
def star(d,cx,cy,R,r,n,fill,edge):
    d.polygon([(cx+math.cos(i*math.pi/n)*(R if i%2==0 else r),cy+math.sin(i*math.pi/n)*(R if i%2==0 else r)) for i in range(2*n)],fill=fill,outline=edge,width=3)
def skull(d,x,y,s):
    P=lambda a,b,c,e:(x+a*s,y+b*s,x+c*s,y+e*s)
    d.ellipse(P(-50,-55,50,35),fill=(196,186,164),outline=K,width=4)
    d.rounded_rectangle(P(-30,15,30,62),10*s,fill=(180,170,150),outline=K,width=4)
    for sx in (-1,1): d.polygon([(x+sx*8*s,y-8*s),(x+sx*38*s,y-20*s),(x+sx*34*s,y+10*s),(x+sx*14*s,y+12*s)],fill=K); d.ellipse(P(sx*22-5,-6,sx*22+5,4),fill=(255,60,30))
    d.polygon([(x,y+10*s),(x-8*s,y+26*s),(x+8*s,y+26*s)],fill=K)
    for i in range(-2,3): d.line(P(i*11,38,i*11,60),fill=K,width=3)
def flames(d,base,n,h,seed):
    r=random.Random(seed)
    for col,k in (((150,24,14),1),((235,100,20),.7),((250,200,50),.4)):
        for i in range(n):
            x=i*W/(n-1); t=h*k*r.uniform(.6,1.2)
            d.polygon([(x-24*k,base),(x-8*k,base-t*.5),(x+14*k,base-t),(x+6*k,base-t*.4),(x+24*k,base)],fill=col)
def bolt(d,x,y,c):
    p=[(x,y),(x-22,y+60),(x,y+55),(x-18,y+130),(x+28,y+40),(x+6,y+46),(x+24,y)]
    d.polygon(p,fill=c,outline=K,width=3)
def b0(d):
    flames(d,512,9,260,1); skull(d,128,230,1.7); star(d,128,70,60,26,8,(120,20,24),(200,170,110))
def b1(d):
    for side in (-1,1):
        for i in range(9):
            y=100+i*34; d.polygon([(128+side*30,y+50),(128+side*(124-i*5),y-40),(128+side*(112-i*6),y+10),(128+side*30,y+84)],fill=(120-i*7,130-i*7,150-i*6),outline=K,width=3)
    bolt(d,132,20,(250,200,50)); skull(d,128,250,1.0); bolt(d,128,350,(250,200,50))
def b2(d):
    for cy in (128,384): star(d,128,cy,150,52,11,(140,28,30),(205,175,115)); skull(d,128,cy,.95)
    for i in range(215,300,18): d.rounded_rectangle((100,i,156,i+11),5,fill=(150,140,120),outline=K,width=2)
def b3(d):
    for i in range(8):
        for j in range(16):
            if (i+j)%2: d.rectangle((i*32,j*32,i*32+31,j*32+31),fill=(70,14,18))
    for cy in (110,390): d.ellipse((48,cy-80,208,cy+80),fill=(20,20,22),outline=(190,190,200),width=8); d.ellipse((96,cy-32,160,cy+32),fill=(60,60,66),outline=K,width=4)
    star(d,128,250,70,30,5,(250,200,50),K)
atlas=Image.new('RGBA',(1024,512))
for i,(fn,bg) in enumerate([(b0,(24,10,10)),(b1,(12,18,30)),(b2,(20,24,20)),(b3,(16,8,8))]):
    im=Image.new('RGB',(W,H),bg); fn(ImageDraw.Draw(im))
    r=random.Random(i); px=im.load()
    for _ in range(2500): x,y=r.randrange(W),r.randrange(H); px[x,y]=tuple(min(255,c+22) for c in px[x,y])
    atlas.paste(im.point(lambda v:int(v*.78)),(i*W,0))
atlas.save('/home/claude/t/pranchas.png')
q=atlas.convert('RGB').quantize(128); b=io.BytesIO(); q.save(b,'PNG',optimize=True)
here=os.path.dirname(os.path.abspath(__file__))
open(os.path.join(here,'..','xplayer','boards.h'),'w').write('// Gerado por tools/pranchas.py\nstatic const unsigned char boards_png[] = {'+','.join(map(str,b.getvalue()))+'};\n')
  
