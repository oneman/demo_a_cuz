# make        build the X11 program (needs a C compiler and libxcb: apt install libxcb1-dev)
# make run    build it and start it
# make web    serve the web page on http://localhost:8000 (or just open web/index.html)
# make gen    rebuild rig.js, rig.h and WIRING.md after editing model/rig.json
# make test   check that both programs answer every console command the same way
CC     ?= cc
CFLAGS ?= -O2
WARN    = -std=c11 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Wall -Wextra -Wno-misleading-indentation
SRC     = xcb/main.c xcb/draw.c xcb/video.c xcb/core.c
HDR     = xcb/model.h xcb/rig.h xcb/core.h xcb/video.h xcb/draw.h

build/demo: $(SRC) $(HDR)
	@mkdir -p build
	$(CC) $(WARN) $(CFLAGS) $(SRC) -o $@ -lxcb -lm

build/console: tests/console.c xcb/core.c $(HDR)
	@mkdir -p build
	$(CC) $(WARN) $(CFLAGS) tests/console.c xcb/core.c -o $@ -lm

run: build/demo
	./build/demo
web:
	python3 -m http.server 8000 -d web
gen:
	python3 tools/gen.py
test: build/console
	tests/parity.sh
clean:
	rm -rf build
.PHONY: run web gen test clean
