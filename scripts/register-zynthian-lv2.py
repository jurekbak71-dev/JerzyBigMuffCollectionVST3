#!/usr/bin/env python3
"""Refresh supported Zynthian LV2 caches, enabling only the two Jerzy plugins.
Uses the installed Zynthian module API; backs up existing caches before import.
"""
import importlib.util
import json
import os
from pathlib import Path
import shutil
import sys
import time

PREFIX='https://jurekbak71-dev.github.io/plugins/jerzy-muff/'
config=Path(os.environ.get('ZYNTHIAN_CONFIG_DIR','/zynthian/config'))
module_path=Path(sys.argv[1]) if len(sys.argv)>1 else Path(os.environ.get('ZYNTHIAN_UI_DIR','/zynthian/zynthian-ui'))/'zyngine/zynthian_lv2.py'
if not module_path.is_file():raise SystemExit('Installed Zynthian LV2 module not found: '+str(module_path))
stamp=time.strftime('%Y%m%d-%H%M%S')+'-'+str(os.getpid())
backups={}
for path in [config/'engine_config.json',config/'jalv/plugins.json']:
 if path.is_file():
  backup=path.with_name(path.name+'.before-jerzy-'+stamp)
  shutil.copy2(path,backup);backups[path]=backup
try:
 sys.path.insert(0,str(module_path.parent.parent))
 spec=importlib.util.spec_from_file_location('jerzy_zynthian_lv2_registration',module_path)
 module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
 if hasattr(module,'generate_engines_config_file'):
  module.generate_engines_config_file(refresh=True)
  records=module.engines;save=module.save_engines
  saved=Path(module.ENGINE_CONFIG_FILE)
 elif hasattr(module,'generate_plugins_config_file'):
  module.generate_plugins_config_file(refresh=True)
  records=module.plugins;save=module.save_plugins
  saved=Path(module.JALV_LV2_CONFIG_FILE)
 else:raise RuntimeError('Unsupported Zynthian LV2 cache API; use Webconf plugin rescan')
 found=[]
 for record in records.values():
  if record.get('URL') in {PREFIX+'mono',PREFIX+'stereo'}:
   record['ENABLED']=True;found.append(record['URL'])
 if len(set(found))!=2:raise RuntimeError('Zynthian did not discover both plugins; check LV2_PATH and rescan in Webconf')
 save()
 actual=json.loads(saved.read_text())
 enabled={r.get('URL') for r in actual.values() if r.get('ENABLED')}
 if not set(found)<=enabled:raise RuntimeError('Zynthian cache did not save both enabled plugins')
 if hasattr(module,'generate_plugin_presets_cache'):
  for url in found:module.generate_plugin_presets_cache(url, True)
 print('Zynthian: registered and enabled mono + stereo; existing cache backups preserved.')
except BaseException:
 for path,backup in backups.items():shutil.copy2(backup,path)
 raise
