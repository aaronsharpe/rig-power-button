"""Mock-ups of the e-ink screens (made-up values). Writes screens.png."""
from PIL import Image, ImageDraw, ImageFont
import os
HERE=os.path.dirname(os.path.abspath(__file__))
F=os.path.join(HERE,'../firmware/fonts/DejaVuSans-Bold.ttf')
f=lambda s: ImageFont.truetype(F,s)
def scr(state,rows,temps,net,alert=False):
    im=Image.new('1',(200,200),1); d=ImageDraw.Draw(im); d.fontmode='1'
    W=lambda t,s:d.textlength(t,font=f(s))
    d.rectangle((0,0,199,21),fill=0); d.text((100,11),'TITAN',font=f(18),fill=1,anchor='mm')
    if alert: d.rectangle((0,25,199,61),fill=0)
    d.text((100,43),state,font=f(24 if alert else 34),fill=1 if alert else 0,anchor='mm')
    def row(y,r):
        if len(r)==1: d.text((100,y),r[0],font=f(18),fill=0,anchor='ms'); return
        s=18
        while s>14 and W(r[0],s)+W(r[1],s)>188: s-=1
        d.text((2,y),r[0],font=f(s),fill=0,anchor='ls'); d.text((198,y),r[1],font=f(s),fill=0,anchor='rs')
    for i,r in enumerate(rows): row(82+i*23,r)
    if temps:
        for x,(l,t) in zip((33,100,167),zip(('Array','Mutt','SSD'),temps)):
            d.text((x,128),t,font=f(20),fill=0,anchor='ms'); d.text((x,143),l,font=f(13),fill=0,anchor='ms')
    for i,r in enumerate(net): row(171+i*23,r)
    return im
N=[('Public','203.0.113.77'),('Box','192.168.1.50')]
S=[('Online',scr('ONLINE',[('Heartbeat','23:41'),('Array','OK')],('31°','29°','34°'),N)),
('Parity check',scr('ONLINE',[('Heartbeat','23:41'),('Array','Parity 42%')],('38°','31°','36°'),N)),
('Starting',scr('STARTING',[('Power on','23:04'),('No heartbeat yet',)],None,N)),
('No response',scr('NO RESPONSE',[('Last seen','03:19'),('Array','unknown')],None,N,True)),
('Off',scr('OFF',[('Off since','22:53')],None,N)),
('Internet down',scr('ONLINE',[('Heartbeat','23:41'),('Array','OK')],('31°','29°','34°'),[('Public','OFFLINE'),N[1]]))]
k=2;c=400;g=30
Wd=Image.new('L',(3*c+4*g,2*(c+40)+3*g),205); d=ImageDraw.Draw(Wd)
for i,(n,im) in enumerate(S):
    x=g+(i%3)*(c+g); y=g+(i//3)*(c+40+g)
    d.text((x,y),n,font=f(22),fill=0); Wd.paste(im.convert('L').resize((c,c),0),(x,y+34))
Wd.save(os.path.join(HERE,'screens.png'))
