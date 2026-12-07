#!/bin/bash
# Builds "Eclectic Designs.saver" using only Apple's Command Line Tools (no Xcode project needed).
#   ./build.sh             build into ./build
#   ./build.sh --install   build and install for the current user
# If clang is missing, macOS will offer to install the Command Line Tools (or run: xcode-select --install).
set -euo pipefail
cd "$(dirname "$0")"
NAME="Eclectic Designs"
OUT="build/$NAME.saver"
rm -rf build
mkdir -p "$OUT/Contents/MacOS" "$OUT/Contents/Resources"
sed -e 's/\$(EXECUTABLE_NAME)/'"$NAME"'/' \
    -e 's/\$(PRODUCT_BUNDLE_IDENTIFIER)/com.eclecticdesigns.screensaver/' \
    EclecticDesigns/Info.plist > "$OUT/Contents/Info.plist"
cp ../web/index.html "$OUT/Contents/Resources/"
clang -bundle -fobjc-arc -O2 -arch x86_64 -arch arm64 -mmacosx-version-min=11.0 \
  -framework Cocoa -framework ScreenSaver -framework WebKit \
  -o "$OUT/Contents/MacOS/$NAME" EclecticDesigns/EclecticDesignsView.m
codesign --force --sign - "$OUT"
echo "Built: $OUT"
if [[ "${1:-}" == "--install" ]]; then
  mkdir -p "$HOME/Library/Screen Savers"
  rm -rf "$HOME/Library/Screen Savers/$NAME.saver"
  cp -R "$OUT" "$HOME/Library/Screen Savers/"
  echo "Installed. Choose it in System Preferences > Desktop & Screen Saver > Screen Saver."
fi
