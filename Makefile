FLAGS = -std=c++17 -O3 -Wall -Wextra -pedantic
WIN = x86_64-w64-mingw32
APP = dist/Frozinha.app
CONTENTS = $(APP)/Contents
EXE = $(CONTENTS)/MacOS/Frozinha
ICNS = $(CONTENTS)/Resources/Frozinha.icns

.PHONY: mac windows check
mac: dist/Frozinha-macOS-arm64.zip
windows: dist/Frozinha.exe
check: build/preview
	./build/preview

build/preview: preview.cpp bouquet.cpp bouquet.hpp
	mkdir -p build
	$(CXX) $(FLAGS) preview.cpp bouquet.cpp -o $@

$(EXE): mac.mm bouquet.cpp bouquet.hpp desktop.hpp
	mkdir -p $(CONTENTS)/MacOS
	clang++ $(FLAGS) -arch arm64 -mmacosx-version-min=11.0 -fobjc-arc -framework Cocoa mac.mm bouquet.cpp -o $@

$(ICNS): assets/lirio.png
	mkdir -p build/Frozinha.iconset $(CONTENTS)/Resources
	set -e; for n in 16 32 128 256 512; do \
		sips -s format png -z $$n $$n $< --out build/Frozinha.iconset/icon_$${n}x$${n}.png >/dev/null; \
		sips -s format png -z $$((2*n)) $$((2*n)) $< --out build/Frozinha.iconset/icon_$${n}x$${n}@2x.png >/dev/null; \
	done
	iconutil -c icns build/Frozinha.iconset -o $@

dist/Frozinha-macOS-arm64.zip: $(EXE) $(ICNS) Info.plist assets/lily.png assets/rose.png
	plutil -lint Info.plist
	cp Info.plist $(CONTENTS)/
	cp assets/lily.png assets/rose.png $(CONTENTS)/Resources/
	codesign --force --sign - $(APP)
	codesign --verify --strict $(APP)
	ditto -c -k --keepParent --norsrc $(APP) $@

assets/lirio.ico: assets/lirio.png
	magick $< -define icon:auto-resize=256,128,64,48,32,24,16 $@

build/icon.o: windows.rc assets/lirio.ico assets/lily.png assets/rose.png
	mkdir -p build
	$(WIN)-windres -i windows.rc -o $@

dist/Frozinha.exe: windows.cpp bouquet.cpp bouquet.hpp desktop.hpp build/icon.o
	mkdir -p dist
	$(WIN)-g++ $(FLAGS) -municode -mwindows -static -s windows.cpp bouquet.cpp build/icon.o -o $@ -lgdi32 -luser32 -lgdiplus -lshlwapi
