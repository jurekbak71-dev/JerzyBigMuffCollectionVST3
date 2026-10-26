#!/usr/bin/env python3
"""Package both RPi4 LV2 ABIs, offline installer, exact project/JUCE sources (GPL)."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import zipfile

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--aarch64',type=Path,required=True)
p.add_argument('--armhf',type=Path,required=True)
p.add_argument('--juce-source',type=Path,required=True)
p.add_argument('--output',type=Path,default=root/'dist/JerzyMuffCollection-RPi4-LV2-0.2.0.zip')
a=p.parse_args()
if not (a.juce_source/'modules/juce_dsp/juce_dsp.cpp').is_file():p.error('Complete JUCE source checkout required for GPL distribution')
header=(a.juce_source/'modules/juce_core/system/juce_StandardHeader.h').read_text()
for macro,expected in [('MAJOR_VERSION',7),('MINOR_VERSION',0),('BUILDNUMBER',12)]:
 match=re.search(r'#define\s+JUCE_'+macro+r'\s+(\d+)',header)
 if not match or int(match.group(1))!=expected:p.error('JUCE source must be version 7.0.12')
commit=subprocess.check_output(['git','-C',root,'rev-parse','HEAD'],text=True).strip()
info={'version':'0.2.0','source_commit':commit,'juce_commit':'4f43011b96eb0636104cb3e433894cda98243626','target':'Raspberry Pi 4B (Cortex-A72), Linux glibc >= 2.31','physical_pi_tested':False,'architectures':{}}
for arch,folder,machine,bits in [('aarch64',a.aarch64,183,2),('armhf',a.armhf,40,1)]:
 raw=(folder/'jerzy_muff.so').read_bytes()
 if raw[:4]!=b'\x7fELF' or raw[4]!=bits or raw[5]!=1 or struct.unpack_from('<H',raw,18)[0]!=machine:raise SystemExit('Wrong ELF architecture: '+arch)
 for name in ['manifest.ttl','jerzy_muff.ttl','presets.ttl','modgui/icon.html','modgui/style.css','modgui/knob.svg']:
  if not (folder/name).is_file():raise SystemExit('Incomplete LV2 bundle: '+str(folder/name))
 if arch=='armhf' and not (struct.unpack_from('<I',raw,36)[0]&0x400):raise SystemExit('ARM binary must use hard-float ABI')
 info['architectures'][arch]={'elf_machine':machine,'sha256':hashlib.sha256(raw).hexdigest()}
a.output.parent.mkdir(parents=True,exist_ok=True)
top='JerzyMuffCollection-RPi4-LV2-0.2.0/'
def add(z,source,destination):
 entry=zipfile.ZipInfo(top+destination)
 entry.compress_type=zipfile.ZIP_DEFLATED
 entry.external_attr=(0o100755 if source.suffix in {'.so','.sh'} else 0o100644)<<16
 z.writestr(entry,source.read_bytes(),compresslevel=6)
with zipfile.ZipFile(a.output,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
 for arch,folder in [('aarch64',a.aarch64),('armhf',a.armhf)]:
  for f in sorted(folder.rglob('*')):
   if f.is_file():add(z,f,arch+'/JerzyMuffCollection.lv2/'+str(f.relative_to(folder)))
 for name in ['install-lv2.sh','register-zynthian-lv2.py']:add(z,root/'scripts'/name,name)
 add(z,root/'docs/LV2_RPI.md','README.md');add(z,root/'LICENSE','LICENSE')
 for name in ['LV2_VALIDATION.md','ANALOG_MODEL.md']:add(z,root/'docs'/name,name)
 for dirname in ['Source','lv2','tests','cmake','scripts','tools','.github']:
  for f in sorted((root/dirname).rglob('*')):
   if f.is_file() and '__pycache__' not in f.parts and f.suffix!='.pyc':add(z,f,'source/project/'+str(f.relative_to(root)))
 for name in ['CMakeLists.txt','LICENSE','README.md','docs/LV2_RPI.md','docs/LV2_VALIDATION.md','docs/ANALOG_MODEL.md']:
  add(z,root/name,'source/project/'+name)
 for f in sorted(a.juce_source.rglob('*')):
  if f.is_file() and '.git' not in f.relative_to(a.juce_source).parts:add(z,f,'source/JUCE/'+str(f.relative_to(a.juce_source)))
 z.writestr(top+'BUILD-INFO.json',json.dumps(info,indent=2)+'\n')
with zipfile.ZipFile(a.output) as z:
 if z.testzip() is not None:raise SystemExit('ZIP integrity failure')
sha=hashlib.sha256(a.output.read_bytes()).hexdigest()
Path(str(a.output)+'.sha256').write_text(sha+'  '+a.output.name+'\n')
print(a.output,a.output.stat().st_size,'bytes',sha)
