"""Stage pinned headless JUCE modules for SDK build without touching original DSP."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import math
root=Path(__file__).resolve().parent
juce=Path(sys.argv[1]).resolve()
sdk=Path(sys.argv[2]).resolve()
assert (juce/'modules/juce_dsp/juce_dsp.cpp').is_file()
# SDK compiles top-level cpp files. Each JUCE module remains a separate translation unit.
for module in ('juce_core','juce_audio_basics','juce_audio_formats','juce_dsp'):
    (root/'src'/f'{module}_module.cpp').write_text(f'#include "{module}/{module}.cpp"\n')
# Patch only the temporary SDK checkout, preserving its packaging and validation.
p=sdk/'tools/build.py'
s=p.read_text()
needle='flags.append("-I" + os.path.join(self.project, "src"))'
assert s.count(needle)==1
defines=['JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1','JUCE_STANDALONE_APPLICATION=1','JUCE_USE_CURL=0','JUCE_WEB_BROWSER=0','JUCE_USE_FLAC=0','JUCE_USE_OGGVORBIS=0','JUCE_USE_MP3AUDIOFORMAT=0','JUCE_MODAL_LOOPS_PERMITTED=0']
s=s.replace(needle,needle+'\n        flags.extend('+repr(['-I'+str(juce/'modules'),'-pthread','-Wno-error=date-time','-Wl,--no-undefined','-lrt','-ldl']+['-D'+d for d in defines])+')')
p.write_text(s)
assets=root/'assets';assets.mkdir(exist_ok=True)
im=Image.new('RGB',(1280,628),(24,25,27));d=ImageDraw.Draw(im)
d.rounded_rectangle((380,5,900,622),22,fill=(221,138,37))
font='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
for y,label,size in [(350,'JERZY MUFF COLLECTION',27),(390,'FUZZ MACHINE',18)]:
    d.text((640,y),label,font=ImageFont.truetype(font,size),fill=(96,34,123),anchor='mm')
im.save(assets/'panel.png')
strip=Image.new('RGBA',(124,124*101))
for i in range(101):
    frame=Image.new('RGBA',(124,124));d=ImageDraw.Draw(frame)
    d.ellipse((9,13,119,123),fill=(0,0,0,100))
    for k in range(55,0,-1):
        col=int(20+35*k/55)
        d.ellipse((62-k,62-k,62+k,62+k),fill=(col,col,col))
    a=math.radians(-135+270*i/100)
    d.line((62+24*math.sin(a),62-24*math.cos(a),62+47*math.sin(a),62-47*math.cos(a)),fill=(255,255,240),width=4)
    strip.paste(frame,(0,124*i))
strip.save(assets/'muff-knob.png')
