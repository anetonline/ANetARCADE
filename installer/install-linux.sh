#!/usr/bin/env bash
set -Eeuo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ ${1:-} == --update ]]; then
 DEST=${2:?Installed directory required}
 [[ "$DEST" == /* && -f "$DEST/anetarcade.cfg" && -f "$DEST/.anetarcade-maintenance" ]] || { echo 'Not an installed, gated game directory.' >&2;exit 1; }
 [[ ! -L "$DEST/docs" && ! -L "$DEST/hub" ]] || { echo "Symlinked payload directories are not supported." >&2;exit 1; }
 BACKUP=$(mktemp -d "$DEST/update-backup.XXXXXXXX")
 declare -a COPIED=() EXISTED=()
 rollback(){ trap - ERR; local i rel;for ((i=${#COPIED[@]}-1;i>=0;i--));do rel=${COPIED[i]};if [[ ${EXISTED[i]} == 1 ]];then cp -p -- "$BACKUP/$rel" "$DEST/$rel";else rm -f -- "$DEST/$rel";fi;done;echo "Update failed; restored previous files. Backup: $BACKUP" >&2; }
 trap rollback ERR
 files=(anetarcade README.md FILE_ID.DIZ install-xtrn.ini 'docs/*.txt' release.version)
 for rel in "${files[@]}";do
  if [[ "$rel" == docs/* ]];then
   for file in "$ROOT"/docs/*.txt;do
    sub="docs/$(basename "$file")";mkdir -p "$BACKUP/docs" "$DEST/docs"
    [[ ! -L "$DEST/$sub" && ! -d "$DEST/$sub" ]] || { echo "Invalid target: $sub" >&2;false; }
    existed=0;if [[ -f "$DEST/$sub" ]];then cp -p -- "$DEST/$sub" "$BACKUP/$sub";existed=1;fi
    COPIED+=("$sub");EXISTED+=("$existed");tmp=$(mktemp "$DEST/$sub.tmp.XXXXXX");cp -p -- "$file" "$tmp";mv -f -- "$tmp" "$DEST/$sub"
   done
   continue
  fi
  [[ -f "$ROOT/$rel" && ! -L "$DEST/$rel" && ! -d "$DEST/$rel" ]] || { echo "Invalid file: $rel" >&2;false; }
  existed=0;if [[ -f "$DEST/$rel" ]];then cp -p -- "$DEST/$rel" "$BACKUP/$rel";existed=1;fi
  COPIED+=("$rel");EXISTED+=("$existed");tmp=$(mktemp "$DEST/$rel.tmp.XXXXXX");cp -p -- "$ROOT/$rel" "$tmp";mv -f -- "$tmp" "$DEST/$rel"
 done
 trap - ERR
 echo "Game updated. Existing settings, scores, chat and credentials preserved. Backup: $BACKUP"
 exit 0
fi
ask(){ local value; printf '%s [%s]: ' "$1" "$2" >&2; IFS= read -r value || exit 1; printf '%s' "${value:-$2}"; }
echo "A-Net Arcade $(cat "$ROOT/release.version") setup"
echo 'Stop active door sessions before upgrading.'
DEST=$(ask 'Installation directory (absolute path)' '/sbbs/xtrn/ANetARCADE')
[[ "$DEST" == /* && "$DEST" != / ]] || { echo 'Choose an absolute game directory.' >&2; exit 2; }
mkdir -p "$DEST/data" "$DEST/docs"
copy_file(){ local relative="$1" target="$DEST/$1" backup n=0 temp
 [[ ! -d "$target" && ! -L "$target" ]] || { echo "Invalid destination: $target" >&2; exit 1; }
 if [[ -f "$target" ]]; then
  cmp -s "$ROOT/$relative" "$target" && return 0
  backup="$target.previous"
  while [[ -e "$backup" ]]; do ((n+=1)); backup="$target.previous.$n"; done
  cp -p -- "$target" "$backup"
 fi
 mkdir -p "$(dirname "$target")"
 temp=$(mktemp "$target.tmp.XXXXXX"); cp -p -- "$ROOT/$relative" "$temp"; mv -f -- "$temp" "$target"
}
for rel in anetarcade ANetARCADE-UPDATE release.version README.md FILE_ID.DIZ install-xtrn.ini anetarcade.cfg.example; do copy_file "$rel"; done
for f in "$ROOT"/docs/*; do [[ -f "$f" ]] && copy_file "docs/$(basename "$f")"; done
chmod +x "$DEST/anetarcade" "$DEST/ANetARCADE-UPDATE"
if [[ ! -f "$DEST/anetarcade.cfg" ]]; then (cd "$DEST"; ./anetarcade --arcade-config)
else
 if [[ ! -f "$DEST/scores.json" ]]; then (cd "$DEST"; ./anetarcade --scores-config); fi
 if [[ ! -f "$DEST/chat.json" ]]; then (cd "$DEST"; ./anetarcade --chat-config); fi
fi
echo 'Installed. Existing profiles, scores and configuration retained.'
echo 'Set the BBS door working directory to this folder; see docs/INSTALL.txt.'
