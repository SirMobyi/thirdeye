#!/bin/bash
# Cross-builds the universal macOS VST3 on Linux (zig + lld), and a Linux VST3 for testing.
set -e; cd "$(dirname "$0")"; SDK=${SDK:-/tmp/vst3sdk}; python3 tools/pack.py >/dev/null
F="-std=c++17 -O3 -DNDEBUG -DRELEASE=1 -DINIT_CLASS_IID -I$SDK -fvisibility=hidden -fno-exceptions -fno-rtti -ffast-math -fno-finite-math-only -fno-threadsafe-statics -Wall -Wno-unused-private-field -Wno-misleading-indentation"
F=${F/-DINIT_CLASS_IID/}
H=$(cat build/ui.html | md5sum | cut -c1-32)   # compilers cache by command line and do not notice .incbin changes
Z=$(python3 -c "import ziglang,os;print(os.path.dirname(ziglang.__file__))")
sed -E 's/arm64e\.x1-[a-z]+(, *)?//g' $Z/lib/libc/darwin/libSystem.tbd > build/libSystem.tbd
for a in aarch64 x86_64; do m=$([ $a = aarch64 ] && echo arm64 || echo x86_64)
 for s in plugin.cpp gui_mac.cpp data.S; do python3 -m ziglang c++ -target $a-macos.11.0 $([ $s = data.S ] && echo -DDATA_$H || echo $F) -fno-stack-protector -fno-sanitize=all -c src/$s -o build/$a.$s.o; done
 ld64.lld-18 -arch $m -platform_version macos 11.0 14.0 -bundle -dead_strip -exported_symbol _GetPluginFactory -exported_symbol _bundleEntry -exported_symbol _bundleExit -adhoc_codesign -o build/slw.$m build/$a.*.o build/libSystem.tbd
done
B=build/ThirdEye.vst3; rm -rf $B; mkdir -p $B/Contents/MacOS; llvm-lipo-18 -create build/slw.arm64 build/slw.x86_64 -output $B/Contents/MacOS/ThirdEye; cp src/Info.plist $B/Contents/; printf 'BNDL????' > $B/Contents/PkgInfo
python3 - <<'P'
u=open('build/ui.html','rb').read()
for f in('build/slw.arm64','build/slw.x86_64'):assert u in open(f,'rb').read(),f+' holds stale data'
print('embedded page verified in both binaries')
P
