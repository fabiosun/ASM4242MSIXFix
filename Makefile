SDK := $(shell xcrun --show-sdk-path)
K := build/ASM4242MSIXFix.kext
FLAGS := -arch x86_64 -mmacosx-version-min=15.5 -isysroot $(SDK) -mkernel -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT -fno-builtin -fno-common -fno-stack-protector -Wall -O2 -I$(SDK)/System/Library/Frameworks/Kernel.framework/Headers

all:
	mkdir -p $(K)/Contents/MacOS
	clang++ $(FLAGS) -std=gnu++17 -fno-exceptions -fno-rtti -fno-use-cxa-atexit -fapple-kext -c ASM4242MSIXFix.cpp -o build/probe.o
	clang $(FLAGS) -c info.c -o build/info.o
	clang++ -arch x86_64 -mmacosx-version-min=15.5 -isysroot $(SDK) -Xlinker -kext -nostdlib -lkmodc++ -lkmod build/probe.o build/info.o -o $(K)/Contents/MacOS/ASM4242MSIXFix
	cp Info.plist $(K)/Contents/Info.plist
	plutil -lint $(K)/Contents/Info.plist

clean:
	rm -rf build
