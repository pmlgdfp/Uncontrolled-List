#!/bin/bash
# Builds the plug-in:  bash build.sh Radar-Clock      (makes Radar-Clock.dll)
# Needs Python 3 with the Zig compiler (pip install ziglang) and EuroScopePlugIn.h in the folder inc.
set -e; cd "$(dirname "$0")"; N=${1:-Radar-Tools}; Z="python3 -m ziglang"
[ -f inc/EuroScopePlugIn.h ] || { echo "Put EuroScopePlugIn.h (EuroScope plug-in development files) in the folder inc"; exit 1; }
for l in lib/*.def; do $Z dlltool -m i386 -k -d "$l" -l "${l%.def}.lib"; done
F="-target x86-windows-msvc -c -O2 -fno-exceptions -fno-rtti -fno-stack-protector -msse2 -nostdinc -nostdlibinc -Iinc -I. -x c++ -std=c++17 -fms-extensions -fms-compatibility -Wno-ignored-attributes -Wno-microsoft-unqualified-friend -fno-builtin"
$Z cc $F lpfr.cpp -o lpfr.obj; $Z cc $F rt.cpp -o rt.obj
$Z lld-link /dll "/out:$N.dll" /entry:_DllMainCRTStartup@12 /nodefaultlib /machine:x86 /subsystem:windows /safeseh:no /opt:ref lpfr.obj rt.obj lib/EuroScopePlugInDll.lib lib/kernel32.lib lib/user32.lib lib/gdi32.lib lib/wininet.lib
echo "$N.dll"
