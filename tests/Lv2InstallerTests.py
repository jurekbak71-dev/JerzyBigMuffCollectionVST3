#!/usr/bin/env python3
"""Exercise current/legacy Zynthian registration contracts, including rollback."""
import json
import os
from pathlib import Path
import subprocess
import tempfile

register=Path(__file__).resolve().parents[1]/'scripts/register-zynthian-lv2.py'
for modern in [True,False]:
 with tempfile.TemporaryDirectory() as d:
  root=Path(d);config=root/'config';(config/'jalv').mkdir(parents=True)
  saved=config/('engine_config.json' if modern else 'jalv/plugins.json')
  old={'other':{'URL':'urn:unrelated','ENABLED':False}}
  saved.write_text(json.dumps(old))
  module=root/'api.py'
  records='engines' if modern else 'plugins';generate='generate_engines_config_file' if modern else 'generate_plugins_config_file';save='save_engines' if modern else 'save_plugins';var='ENGINE_CONFIG_FILE' if modern else 'JALV_LV2_CONFIG_FILE'
  module.write_text(f'''import json
from pathlib import Path
{var}={str(saved)!r}
{records}=json.loads(Path({var}).read_text())
def {generate}(refresh=True):
 for kind in ['mono','stereo']:
  {records}[kind]={{'URL':'https://jurekbak71-dev.github.io/plugins/jerzy-muff/'+kind,'ENABLED':False}}
def {save}():Path({var}).write_text(json.dumps({records}))
''')
  env={**os.environ,'ZYNTHIAN_CONFIG_DIR':str(config)}
  subprocess.run(['python3',register,module],check=True,env=env)
  actual=json.loads(saved.read_text());assert actual['other']==old['other']
  assert actual['mono']['ENABLED'] and actual['stereo']['ENABLED']
  backups=list(saved.parent.glob(saved.name+'.before-jerzy-*'));assert len(backups)==1 and json.loads(backups[0].read_text())==old
  # Missing discovery fails and restores the prior cache, rather than claiming success.
  module.write_text(module.read_text().replace("['mono','stereo']","['mono']"))
  saved.write_text(json.dumps(old))
  result=subprocess.run(['python3',register,module],env=env,capture_output=True)
  assert result.returncode!=0 and json.loads(saved.read_text())==old
print('PASS current/legacy Zynthian registration, preserved unrelated settings, backup, rollback')
