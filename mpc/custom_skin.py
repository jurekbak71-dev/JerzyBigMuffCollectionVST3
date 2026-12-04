import sys,json,math
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).parent
sys.path.insert(0,str(Path(sys.argv[1]).resolve()/'tools'))
import gen_ui as g
out=root/'build'/'Jerzy - VST - Jerzy Muff Collection'/'Plugin Skins'
def get(o,k):return next(v for a,v in o if a==k)
def put(o,k,v):
 for i,(a,b) in enumerate(o):
  if a==k:o[i]=(k,v);return
 o.append((k,v))
t=json.loads((out/'TUI.json').read_text(),object_pairs_hook=g.Obj)
pd=get(t,'pageData');tab=get(pd,'tabs')[0];d=get(tab,'componentDefinition')
defs=get(get(pd,'componentDefinitions'),'localComponentDefinitions')
def add(name,c):defs.append(g.obj(('key',name),('value',c)))
font='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def text(dr,xy,s,n,col):dr.text(xy,s,font=ImageFont.truetype(font,n),fill=col,anchor='mm')
scale=0.94;X=396;Y=8
def rect(x,y,w,h):return ' '.join(map(str,(X+round(x*scale),Y+round(y*scale),round(w*scale),round(h*scale))))
def pic(name,img,bounds,cond=None,param=0,frames=1):
 data=g.obj(('version',2),('imageType','FilmStrip' if frames>1 else 'Regular'),('colour','0'),('image',img))
 if frames>1:data.extend([('numFrames',frames),('handleName','Parameter '+str(param))])
 else:data.append(('handleName','Data'))
 return g.entry(name,'Image',data,bounds,'No','Hide' if cond else 'Show','Always',remap=[('Data','Parameter '+str(param))],invalidating=[cond] if cond else None)
def ctrl(name,kind,bounds,p,cond=None):return g.entry(name,kind,g.obj(('version',1),('handleName','Data')),bounds,'Yes','Hide','Always',remap=[('Data','Parameter '+str(p))],invalidating=[cond] if cond else None)
def label(kind,bounds,col='fff5f5ee',size=20):return g.entry('value','Label',g.label_data(kind,col,size,'horizontallyCentred verticallyCentred'),bounds,'No','Show','Always')
inks=[(157,23,27),(106,36,89),(221,101,32),(38,75,97),(217,207,153),(189,34,37)]
children=[]
for i in range(20):
 supa=i==19;ink=(96,34,123) if supa else inks[i%6];body=(221,138,37) if supa else ((53,69,53) if i in (4,15,16) else (210,210,201))
 im=Image.new('RGB',(520,650),(24,25,27));dr=ImageDraw.Draw(im)
 dr.rounded_rectangle((18,12,502,638),22,fill=body)
 for y in range(22,630,3):dr.line((28,y,492,y),fill=tuple(int(c*.88) for c in body))
 for x,y in [(40,36),(480,36),(40,614),(480,614)]:
  dr.ellipse((x-6,y-6,x+6,y+6),fill=(150,153,150));dr.line((x-3,y+3,x+3,y-3),fill=(66,69,66),width=2)
 for x,s in [(112,'VOLUME'),(260,'TONE'),(408,'SUSTAIN')]:text(dr,(x,85),s,18,ink)
 text(dr,(260,280),'SUPA' if supa else 'MUFF',56,ink)
 text(dr,(260,332),'TONE BENDER' if supa else 'COLLECTION',31,ink)
 text(dr,(260,376),'J E R Z Y   /   F U Z Z   M A C H I N E',13,(30,30,30))
 dr.rounded_rectangle((80,405,440,437),4,fill=(38,38,38))
 text(dr,(260,591),'JERZY CUSTOM EFFECTS',12,ink)
 name=f'model-{i}.png';im.resize((489,611),Image.Resampling.LANCZOS).save(out/name)
 children.append(pic('panel '+str(i),name,rect(0,0,520,650),f'IndexedEnabling/{i}/20/Parameter 3'))
strip=Image.open(out/'muff-knob.png');small=Image.new('RGBA',(113,113*101))
for i in range(101):small.paste(strip.crop((0,i*124,124,(i+1)*124)).resize((113,113),Image.Resampling.LANCZOS),(0,i*113))
small.save(out/'pedal-knob.png')
add('pedalKnob',g.component_definition(g.control_actions('knob overlay'),[g.entry('knob','Knob',g.knob_filmstrip_data('pedal-knob.png',101),'0 0 113 113','No','Show','Always')],'00000000'))
for i,x in enumerate((52,200,348)):
 if i!=2:children.append(ctrl(('Volume','Tone','Sustain')[i],'pedalKnob',rect(x,100,120,120),i))
 else:
  for m in range(20):
   if m!=13:children.append(ctrl('Sustain '+str(m),'pedalKnob',rect(x,100,120,120),2,f'IndexedEnabling/{m}/20/Parameter 3'))
  small.crop((0,50*113,113,51*113)).save(out/'disabled.png')
  children.append(pic('Sustain disabled','disabled.png',rect(x,100,120,120),'IndexedEnabling/13/20/Parameter 3'))
add('pedalModel',g.component_definition(g.control_actions('menu overlay'),[label('Value','0 0 338 30',size=17)],'00000000'))
children.append(ctrl('Circuit','pedalModel',rect(80,405,360,32),3))
for active in (False,True):
 im=Image.new('RGBA',(73,66));dr=ImageDraw.Draw(im)
 pts=[(36+29*math.cos(i*math.pi/3),33+29*math.sin(i*math.pi/3)) for i in range(6)]
 dr.polygon(pts,fill=(148,153,154));dr.ellipse((15,12,57,54),fill=(64,69,72));dr.ellipse((19,15,53,49),fill=(152,158,159) if active else (224,225,219))
 im.save(out/('foot-on.png' if active else 'foot-off.png'))
add('pedalFoot',g.component_definition(g.control_actions('menu overlay',False),[g.entry('switch','Button',g.button_data('foot-on.png','foot-off.png',1,1),'0 0 73 66','No','Show','Always')],'00000000'))
children.append(ctrl('Bypass','pedalFoot',rect(221,493,78,70),4))
led=Image.new('RGBA',(13,26));dr=ImageDraw.Draw(led);dr.ellipse((0,0,12,12),fill=(255,57,48));dr.ellipse((0,13,12,25),fill=(82,37,35));led.save(out/'led.png')
children.append(pic('LED','led.png',rect(253,460,14,14),param=4,frames=2))
# Independent Peak/RMS bars from actual DSP; deliberately avoid experimental Meter widget.
bg=Image.new('RGB',(1280,628),(24,25,27));dr=ImageDraw.Draw(bg)
for x,title in [(135,'INPUT'),(1030,'OUTPUT')]:
 text(dr,(x+50,100),title,22,(235,235,230))
 for i,s in enumerate(('L P','L R','R P','R R')):text(dr,(x+i*28+10,490),s,12,(230,230,225))
 text(dr,(x+50,520),'-60 ... +6 dBFS',13,(210,210,205))
bg.save(out/'meter-background.png')
meter=Image.new('RGBA',(20,360*61))
for i in range(61):
 frame=Image.new('RGBA',(20,360),(45,46,48));dd=ImageDraw.Draw(frame)
 for j in range(i):
  y=359-j*6;col=(78,202,115) if j<48 else ((240,187,66) if j<55 else (238,76,68))
  dd.rectangle((1,y-4,18,y),fill=col)
 meter.paste(frame,(0,360*i))
meter.save(out/'meter-strip.png')
for i in range(8):
 x=(135 if i<4 else 1030)+(i%4)*28
 children.append(pic('Meter '+str(i),'meter-strip.png',f'{x} 120 20 360',param=5+i,frames=61))
put(d,'componentsData',children);put(d,'backgroundData',g.background_data('ff18191b','meter-background.png'))
put(tab,'qlinkBoundsData',[rect(40,70,440,160),rect(70,395,380,50),rect(210,480,100,90)])
(out/'TUI.json').write_text(g.dump_json(t)+'\n')
for name in g.referenced_images(t,set()):assert (out/name).is_file(),name
assert g.dump_json(json.loads((out/'TUI.json').read_text(),object_pairs_hook=g.Obj))==g.dump_json(t)
print('20 original-model colour layouts; exact-size assets; meter bindings; ordered JSON verified')
