#!/bin/bash
set -e

PROJECT_NAME="inputforge"
PROJECT_GENERIC_NAME="InputForge"

# building
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# setting up
rm -rf AppDir
mkdir -p AppDir/usr/bin
mkdir -p AppDir/usr/share/applications
mkdir -p AppDir/usr/share/icons/hicolor/scalable/apps

mkdir -p AppDir/usr/share/icons/hicolor/16x16/apps
mkdir -p AppDir/usr/share/icons/hicolor/22x22/apps
mkdir -p AppDir/usr/share/icons/hicolor/24x24/apps
mkdir -p AppDir/usr/share/icons/hicolor/32x32/apps
mkdir -p AppDir/usr/share/icons/hicolor/48x48/apps
mkdir -p AppDir/usr/share/icons/hicolor/64x64/apps
mkdir -p AppDir/usr/share/icons/hicolor/128x128/apps
mkdir -p AppDir/usr/share/icons/hicolor/256x256/apps
mkdir -p AppDir/usr/share/icons/hicolor/512x512/apps

# copying assets
cp build/${PROJECT_NAME} AppDir/usr/bin/
cp assets/${PROJECT_NAME}.desktop AppDir/usr/share/applications/ # .desktop file MUST go into usr/share/applications
cp assets/${PROJECT_NAME}.desktop AppDir/${PROJECT_NAME}.desktop # ALSO copy it to the root (linuxdeploy expects it there)

# cp assets/icons/${PROJECT_NAME}-256.png AppDir/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-16.png AppDir/usr/share/icons/hicolor/16x16/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-22.png AppDir/usr/share/icons/hicolor/22x22/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-24.png AppDir/usr/share/icons/hicolor/24x24/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-32.png AppDir/usr/share/icons/hicolor/32x32/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-48.png AppDir/usr/share/icons/hicolor/48x48/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-64.png AppDir/usr/share/icons/hicolor/64x64/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-128.png AppDir/usr/share/icons/hicolor/128x128/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-256.png AppDir/usr/share/icons/hicolor/256x256/apps/${PROJECT_NAME}.png
# cp assets/icons/${PROJECT_NAME}-512.png AppDir/usr/share/icons/hicolor/512x512/apps/${PROJECT_NAME}.png

# installing linuxdeploy
if [ ! -f "linuxdeploy-x86_64.AppImage" ]; then
  wget -c "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"
  chmod +x linuxdeploy-x86_64.AppImage
fi

# getting an appimage
./linuxdeploy-x86_64.AppImage --appimage-extract-and-run --appdir AppDir --output appimage

# renaming appimage
mv ${PROJECT_GENERIC_NAME}*.AppImage ${PROJECT_NAME}-x86_64.AppImage || true
