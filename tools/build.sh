#!/bin/sh
# build/completionist-iii.asi and build/completionist-vc.asi with clang-cl against the MSVC headers and libs in /opt/msvc (x86, static CRT);
# TESTHOOKS=1 builds the test scripts' copies into build/testhooks/ with the P100_* test switches (never released)
set -e
cd "$(dirname "$0")/.."
msvc=${MSVC:-/opt/msvc}
v=$(ls $msvc/vc/tools/msvc | sort -V | tail -1)
k=$(ls $msvc/kits/10/include | sort -V | tail -1)
out=build def=-Wno-unused-function
[ -n "$TESTHOOKS" ] && out=build/testhooks def=/DTESTHOOKS
mkdir -p $out
one() {	# one <source> <name>
	mkdir -p $out/obj-$2
	clang-cl --target=i686-pc-windows-msvc /nologo /O2 /Oy- /MT /EHsc /W3 /GS- -fuse-ld=lld \
		/imsvc $msvc/vc/tools/msvc/$v/include /imsvc $msvc/kits/10/include/$k/ucrt \
		/imsvc $msvc/kits/10/include/$k/um /imsvc $msvc/kits/10/include/$k/shared \
		-D_CRT_SECURE_NO_WARNINGS $def /LD $1 src/patch.cpp /Fo$out/obj-$2/ /Fe$out/$2.asi \
		/link /libpath:$msvc/vc/tools/msvc/$v/lib/x86 /libpath:$msvc/kits/10/lib/$k/ucrt/x86 \
		/libpath:$msvc/kits/10/lib/$k/um/x86 user32.lib kernel32.lib
	rm -f $out/$2.exp $out/$2.lib
	echo $out/$2.asi
}
one iii/completionist-iii.cpp completionist-iii
one vc/completionist-vc.cpp completionist-vc
one sa/completionist-sa.cpp completionist-sa
