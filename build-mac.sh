#!/bin/bash
# Builds the universal (Apple silicon + Intel) VST3. Needs Xcode command line tools and python3.
set -e; cd "$(dirname "$0")"; mkdir -p build
SDK=${SDK:-build/vst3sdk}
[ -d "$SDK/pluginterfaces" ] || { mkdir -p "$SDK"; git clone -q --depth 1 https://github.com/steinbergmedia/vst3_pluginterfaces.git "$SDK/pluginterfaces"; }
python3 tools/pack.py
B=build/ThirdEye.vst3; rm -rf $B; mkdir -p $B/Contents/MacOS
F="-std=c++17 -O3 -DNDEBUG -DRELEASE=1 -I$SDK -fvisibility=hidden -fno-exceptions -fno-rtti -ffast-math -fno-finite-math-only -Wall -Wno-nan-infinity-disabled"
for a in arm64 x86_64; do clang++ $F -arch $a -mmacosx-version-min=11.0 -bundle -Wl,-exported_symbol,_GetPluginFactory,-exported_symbol,_bundleEntry,-exported_symbol,_bundleExit src/plugin.cpp src/gui_mac.cpp src/data.S -o build/slw.$a; done
lipo -create build/slw.arm64 build/slw.x86_64 -output $B/Contents/MacOS/ThirdEye
cp src/Info.plist $B/Contents/; printf 'BNDL????' > $B/Contents/PkgInfo; codesign --force --sign - $B; codesign --verify $B
python3 - <<'P'
b=open('build/ThirdEye.vst3/Contents/MacOS/ThirdEye','rb').read()
for f in('build/ui.html',):assert b.count(open(f,'rb').read())==2,f+' is stale or missing in the binary'
print('built, embedded data verified for both architectures')
P
