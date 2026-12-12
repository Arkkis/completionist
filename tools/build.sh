#!/bin/sh
# build/completionist-iii.asi and build/completionist-vc.asi with clang-cl against the MSVC headers and libs in /opt/msvc (x86, static CRT)
set -e
cd "$(dirname "$0")/.."
msvc=${MSVC:-/opt/msvc}
v=$(ls $msvc/vc/tools/msvc | sort -V | tail -1)
k=$(ls $msvc/kits/10/include | sort -V | tail -1)
mkdir -p build
one() {	# one <source> <name>
	mkdir -p build/obj-$2
	clang-cl --target=i686-pc-windows-msvc /nologo /O2 /Oy- /MT /EHsc /W3 /GS- -fuse-ld=lld \
		/imsvc $msvc/vc/tools/msvc/$v/include /imsvc $msvc/kits/10/include/$k/ucrt \
		/imsvc $msvc/kits/10/include/$k/um /imsvc $msvc/kits/10/include/$k/shared \
		-D_CRT_SECURE_NO_WARNINGS /LD $1 src/patch.cpp /Fobuild/obj-$2/ /Febuild/$2.asi \
		/link /libpath:$msvc/vc/tools/msvc/$v/lib/x86 /libpath:$msvc/kits/10/lib/$k/ucrt/x86 \
		/libpath:$msvc/kits/10/lib/$k/um/x86 user32.lib kernel32.lib
	rm -f build/$2.exp build/$2.lib
	echo build/$2.asi
}
one iii/completionist-iii.cpp completionist-iii
one vc/completionist-vc.cpp completionist-vc
