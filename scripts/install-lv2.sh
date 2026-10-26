#!/usr/bin/env bash
# Universal RPi4 archive installer. No downloads, prompts, or interactive choices.
set -euo pipefail
mode=auto
prefix=""
arch=""
restart=1
dry=0
while (($#)); do
 case "$1" in
  modep|zynthian|user) mode="$1"; shift ;;
  --prefix) prefix="${2:?Missing prefix}"; shift 2 ;;
  --arch) arch="${2:?Missing architecture}"; shift 2 ;;
  --no-restart) restart=0; shift ;;
  --dry-run) dry=1; shift ;;
  *) echo "Usage: $0 [modep|zynthian|user] [--prefix DIR] [--arch aarch64|armhf] [--no-restart] [--dry-run]" >&2; exit 2 ;;
 esac
done
scriptdir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
if [[ -z "$arch" ]]; then
 # Userland ABI, not uname alone: 32-bit Raspberry Pi OS may use a 64-bit kernel.
 if command -v dpkg >/dev/null 2>&1; then arch="$(dpkg --print-architecture)"; fi
 if [[ -z "$arch" ]]; then
  case "$(uname -m):$(getconf LONG_BIT)" in aarch64:64) arch=aarch64 ;; arm*:32|aarch64:32) arch=armhf ;; esac
 fi
fi
case "$arch" in arm64|aarch64) arch=aarch64 ;; armhf) ;; *) echo "Unsupported userland: $arch. Use an ARM package on Raspberry Pi 4B." >&2; exit 2 ;; esac
bundle="$scriptdir/$arch/JerzyMuffCollection.lv2"
[[ -f "$bundle/jerzy_muff.so" ]] || { echo "Missing bundle: $bundle" >&2; exit 2; }
if [[ "$mode" == auto ]]; then
 if [[ -n "$prefix" ]]; then mode=custom
 elif [[ -d /zynthian/zynthian-ui ]]; then mode=zynthian
 elif [[ -d /var/modep ]]; then mode=modep
 else mode=user; fi
fi
if [[ -z "$prefix" ]]; then
 case "$mode" in
  modep) prefix=/var/modep/lv2 ;;
  zynthian) prefix="${ZYNTHIAN_PLUGINS_DIR:-/zynthian/zynthian-plugins}/lv2" ;;
  user) prefix="${HOME:?}/.lv2" ;;
 esac
fi
[[ "$prefix" == /* ]] || { echo '--prefix must be an absolute path' >&2; exit 2; }
printf 'Install %s LV2 (%s) -> %s/JerzyMuffCollection.lv2\n' "$arch" "$mode" "$prefix"
if ((dry)); then echo 'Dry run: no files or services changed.'; exit 0; fi
libc="$(getconf GNU_LIBC_VERSION)"
python3 - "$libc" <<'PY'
import re,sys
v=tuple(map(int,re.findall(r'\d+',sys.argv[1])[:2]))
if v<(2,31):raise SystemExit('Requires glibc >= 2.31 (Raspberry Pi OS / Debian Bullseye or newer).')
PY
mkdir -p -- "$prefix"
stage="$(mktemp -d "$prefix/.JerzyMuff.XXXXXX")"
backup=""
target="$prefix/JerzyMuffCollection.lv2"
cleanup() {
 if [[ ! -e "$target" && -n "$backup" && -d "$backup" ]]; then mv -- "$backup" "$target"; fi
 rm -rf -- "$stage"
}
trap cleanup EXIT
cp -R -- "$bundle" "$stage/JerzyMuffCollection.lv2"
chmod -R u+rwX,go+rX "$stage/JerzyMuffCollection.lv2"
if [[ -e "$target" ]]; then
 mkdir -p -- "$prefix/../jerzy-muff-backups"
 backup="$prefix/../jerzy-muff-backups/JerzyMuffCollection.lv2-$(date +%Y%m%d-%H%M%S)-$$"
 mv -- "$target" "$backup"
 echo "Previous bundle preserved at $backup"
fi
mv -- "$stage/JerzyMuffCollection.lv2" "$target"
# Include our own destination even with a host-specific LV2_PATH.
export LV2_PATH="$prefix:${LV2_PATH:-/usr/local/lib/lv2:/usr/lib/lv2}"
if [[ "$mode" == zynthian ]]; then
 # Host-provided environment is needed by its installed Python module.
 envfile="${ZYNTHIAN_CONFIG_DIR:-/zynthian/config}/zynthian_envars.sh"
 if [[ -f "$envfile" ]]; then set +u; source "$envfile"; set -u; fi
 export ZYNTHIAN_CONFIG_DIR="${ZYNTHIAN_CONFIG_DIR:-/zynthian/config}"
 export ZYNTHIAN_UI_DIR="${ZYNTHIAN_UI_DIR:-/zynthian/zynthian-ui}"
 export LV2_PATH="$prefix:${LV2_PATH:-/usr/local/lib/lv2:/usr/lib/lv2}"
 python3 "$scriptdir/register-zynthian-lv2.py"
fi
if ((restart)) && [[ "$mode" == modep || "$mode" == zynthian ]]; then
 if [[ "$mode" == modep ]]; then
  systemctl try-restart modep-mod-host.service modep-mod-ui.service
 else
  systemctl try-restart zynthian.service
 fi
fi
printf 'Installed: Jerzy Muff Collection (mono) and (stereo).\n'
