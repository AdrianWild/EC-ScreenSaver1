#!/bin/bash
# Installs Light Leak as an XScreenSaver module for the current user.
set -e
cd "$(dirname "$0")"
BIN="$PWD/light-leak"
if ! "$BIN" --help >/dev/null 2>&1; then echo "Building from source..."; make; fi
DEST="$HOME/.local/bin"; mkdir -p "$DEST"
install -m755 "$BIN" "$DEST/light-leak"
ENTRY="  GL: \"Light Leak\" $DEST/light-leak --root \\\\n\\\\"
CONF="$HOME/.xscreensaver"
if [ -f "$CONF" ] && grep -q "^programs:" "$CONF"; then
  if grep -q "light-leak" "$CONF"; then echo "Already listed in $CONF"
  else sed -i "/^programs:/a\\$ENTRY" "$CONF"; echo "Added to the XScreenSaver list in $CONF"; fi
  echo "Open xscreensaver-settings and choose \"Light Leak\"."
else
  echo "Installed to $DEST/light-leak"
  echo "Open xscreensaver-settings once (it creates ~/.xscreensaver), then run this script again"
  echo "to add it to the list - or add this line under 'programs:' yourself:"
  echo "  GL: \"Light Leak\" $DEST/light-leak --root \\n\\"
fi
