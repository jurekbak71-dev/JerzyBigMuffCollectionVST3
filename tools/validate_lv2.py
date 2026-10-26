#!/usr/bin/env python3
"""Discover and verify both LV2 descriptors with the actual Lilv host library."""
import ctypes as C
import ctypes.util
import os
from pathlib import Path
import sys

bundle=Path(sys.argv[1]).resolve()
os.environ['LV2_PATH']=str(bundle.parent)
library=ctypes.util.find_library('lilv-0')
if not library:raise SystemExit('Install liblilv-0-0 / lilv-utils first')
lilv=C.CDLL(library)
def fn(name,restype,*args):
 f=getattr(lilv,name);f.restype=restype;f.argtypes=list(args);return f
ptr=C.c_void_p
new=fn('lilv_world_new',ptr)
load=fn('lilv_world_load_bundle',None,ptr,ptr)
fileUri=fn('lilv_new_file_uri',ptr,ptr,C.c_char_p,C.c_char_p)
instantiate=fn('lilv_plugin_instantiate',ptr,ptr,C.c_double,ptr)
freeInstance=fn('lilv_instance_free',None,ptr)
plugins=fn('lilv_world_get_all_plugins',ptr,ptr)
uri=fn('lilv_new_uri',ptr,ptr,C.c_char_p)
get=fn('lilv_plugins_get_by_uri',ptr,ptr,ptr)
verify=fn('lilv_plugin_verify',C.c_bool,ptr)
num=fn('lilv_plugin_get_num_ports',C.c_uint32,ptr)
port=fn('lilv_plugin_get_port_by_index',ptr,ptr,C.c_uint32)
symbol=fn('lilv_port_get_symbol',ptr,ptr,ptr)
string=fn('lilv_node_as_string',C.c_char_p,ptr)
ranges=fn('lilv_plugin_get_port_ranges_float',None,ptr,C.POINTER(C.c_float),C.POINTER(C.c_float),C.POINTER(C.c_float))
points=fn('lilv_port_get_scale_points',ptr,ptr,ptr)
pointCount=fn('lilv_scale_points_size',C.c_uint,ptr)
freePoints=fn('lilv_scale_points_free',None,ptr)
related=fn('lilv_plugin_get_related',ptr,ptr,ptr)
nodeCount=fn('lilv_nodes_size',C.c_uint,ptr)
freeNodes=fn('lilv_nodes_free',None,ptr)
freeNode=fn('lilv_node_free',None,ptr)
freeWorld=fn('lilv_world_free',None,ptr)
world=new()
try:
 bundleNode=fileUri(world,None,(str(bundle)+'/').encode())
 try:load(world,bundleNode)
 finally:freeNode(bundleNode)
 collection=plugins(world)
 for channels,kind in [(1,'mono'),(2,'stereo')]:
  key=uri(world,('https://jurekbak71-dev.github.io/plugins/jerzy-muff/'+kind).encode())
  try:plugin=get(collection,key)
  finally:freeNode(key)
  assert plugin and verify(plugin),kind+' metadata verification'
  n=2*channels+6;assert num(plugin)==n
  expected=(['in','out'] if channels==1 else ['in_l','in_r','out_l','out_r'])+['volume','tone','sustain','model','enabled','latency']
  actual=[string(symbol(plugin,port(plugin,i))).decode() for i in range(n)]
  assert actual==expected,(actual,expected)
  mins,maxs,defaults=(C.c_float*n)(),(C.c_float*n)(),(C.c_float*n)()
  ranges(plugin,mins,maxs,defaults)
  assert defaults[channels*2+3]==13 and maxs[channels*2+3]==19
  scale=points(plugin,port(plugin,channels*2+3))
  assert scale and pointCount(scale)==20
  freePoints(scale)
  presetType=uri(world,b'http://lv2plug.in/ns/ext/presets#Preset')
  presets=related(plugin,presetType)
  assert presets and nodeCount(presets)==20
  freeNodes(presets);freeNode(presetType)
  instance=instantiate(plugin,48000,None)
  assert instance,kind+' host instantiation'
  freeInstance(instance)
  print('PASS Lilv discovery/metadata:',kind,n,'ports; 20 circuit/legacy choices; default Supa')
finally:freeWorld(world)
