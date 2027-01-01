"""Mock-ups of the e-ink screens (made-up values). Writes screens.png."""
from PIL import Image, ImageDraw, ImageFont
import os
F=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../firmware/fonts/DejaVuSans-Bold.ttf')
f=lambda s: ImageFont.truetype(F,s)
def fit(d,t,mx,w):
    while d.textlength(t,font=f(mx))>w: mx-=1
    return f(mx)
def scr(state,rows,box,alert=False):
    im=Image.new('1',(200,200),1); d=ImageDraw.Draw(im); d.fontmode='1'
    def head(y,t):
        d.rectangle((0,y,199,y+17),fill=0); d.text((100,y+9),t,font=f(14),fill=1,anchor='mm')
    def row(y,r,bold=False):
        if len(r)==1: d.text((100,y),r[0],font=fit(d,r[0],15,194),fill=0,anchor='mm')
        elif len(r)==3:
            w=[d.textlength(t,font=f(13)) for t in r]; gap=(194-sum(w))/2; x=3
            for t,ww in zip(r,w): d.text((round(x),y+5),t,font=f(13),fill=0,anchor='ls'); x+=ww+gap
        else:
            d.text((3,y+5),r[0],font=f(15),fill=0,anchor='ls')
            d.text((197,y+5),r[1],font=fit(d,r[1],15,190-d.textlength(r[0],font=f(15))),fill=0,anchor='rs')
    head(0,'TITAN')
    if alert: d.rectangle((4,21,195,59),fill=0)
    d.text((100,40),state,font=fit(d,state,32,182),fill=1 if alert else 0,anchor='mm')
    for i,r in enumerate(rows): row(72+i*19,r)
    head(122,'POWER BOX')
    for i,r in enumerate(box): row(151+i*19,r)
    return im
ok=[('Internet','OK'),('Public','203.0.113.7'),('Box','192.168.1.50')]
# longest possible public IP is checked in the last screen
T=('Arr 25°','Mutt 25°','SSD 31°')
S=[('Online',scr('ONLINE',[('Heartbeat','23:41'),('Array','OK'),T],ok)),
('Parity check',scr('ONLINE',[('Heartbeat','23:41'),('Array','Parity 42%'),('Arr 38°','Mutt 27°','SSD 34°')],ok)),
('Starting',scr('STARTING',[('Power on','23:04'),('No heartbeat yet',)],ok)),
('No response',scr('NO RESPONSE',[('Last seen','03:19'),('Array','unknown')],ok,True)),
('Off',scr('OFF',[('Off since','22:53')],ok)),
('Internet down',scr('ONLINE',[('Heartbeat','23:41'),('Array','OK'),T],[('Internet','DOWN'),('Since','23:10'),('Box','192.168.1.50')]))]
k=2; c=200*k; g=30
W=Image.new('L',(3*c+4*g,2*(c+40)+3*g),205); d=ImageDraw.Draw(W)
for i,(n,im) in enumerate(S):
    x=g+(i%3)*(c+g); y=g+(i//3)*(c+40+g)
    d.text((x,y),n,font=f(22),fill=0); W.paste(im.convert('L').resize((c,c),0),(x,y+34))
W.save(os.path.join(os.path.dirname(os.path.abspath(__file__)),'screens.png'))
