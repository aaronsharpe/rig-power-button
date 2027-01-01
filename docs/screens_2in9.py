"""Draft layout for the 2.9 inch screen (made-up values). Writes screens-2.9in.png."""
from PIL import Image, ImageDraw, ImageFont
import os
HERE=os.path.dirname(os.path.abspath(__file__)); F=os.path.join(HERE,'../firmware/fonts/DejaVuSans-Bold.ttf'); f=lambda s: ImageFont.truetype(F,s)
def scr(time,state,detail,temps,net='203.0.113.77',alert=False):
    im=Image.new('1',(296,128),1); d=ImageDraw.Draw(im); d.fontmode='1'; T=lambda p,t,s,a,c=0:d.text(p,t,font=f(s),fill=c,anchor=a)
    d.rectangle((0,0,295,21),fill=0); T((6,11),'TITAN',17,'lm',1); T((290,11),time,15,'rm',1)
    w=176 if temps else 296; s=36
    while d.textlength(state,font=f(s))>w-12: s-=1
    if alert: d.rectangle((0,25,w-1 if temps else 295,65),fill=0)
    T((w//2,45),state,s,'mm',1 if alert else 0); T((w//2,86),detail,18,'ms')
    if temps:
        for i,(l,t) in enumerate(zip(('Array','Mutt','SSD'),temps)): T((188,43+i*22),l,16,'ls'); T((291,43+i*22),t,18,'rs')
    T((4,106),'Public',12,'ls'); T((4,123),net,16,'ls'); T((292,106),'Box',12,'rs'); T((292,123),'192.168.1.50',16,'rs')
    return im
t=('31°','29°','34°')
S=[('Online',scr('Heartbeat 23:41','ONLINE','Array OK',t)),('Parity check',scr('Heartbeat 23:41','ONLINE','Parity 42%',('38°','31°','36°'))),
('Booting',scr('Power on 23:04','BOOTING','No heartbeat yet',None)),('No response',scr('Power on 23:04','NO RESPONSE','Stuck in BIOS',None,alert=True)),
('Off',scr('Off since 22:53','OFF','Clean shutdown',None)),('Internet down',scr('Heartbeat 23:41','ONLINE','Array OK',t,'OFFLINE'))]
k=2;g=26;W=Image.new('L',(2*592+3*g,3*(256+34)+4*g),205);d=ImageDraw.Draw(W)
for i,(n,im) in enumerate(S):
    x=g+(i%2)*(592+g);y=g+(i//2)*(290+g);d.text((x,y),n,font=f(20),fill=0);W.paste(im.convert('L').resize((592,256),0),(x,y+32))
W.save(os.path.join(HERE,'screens-2.9in.png'))
