# Snake Odyssey
#   mingw32-make         build the game for the browser (build/web/index.html)
#   mingw32-make run     build it and serve it on http://localhost:8000
#   mingw32-make test    run the automatic tests of the game rules
#   mingw32-make clean   delete the build folder
#
# raylib is expected in deps/, see README.md. Commands use cmd.exe syntax.

SHELL    := cmd.exe
CC       := gcc
CFLAGS   := -std=c99 -Wall -Wextra -Wpedantic -O2
RAYWEB   := deps/raylib-web
EMSDK    := deps/emsdk
# emcc needs Python; use the copy that emsdk installed.
export EMSDK_PYTHON := $(abspath $(firstword $(wildcard $(EMSDK)/python/*/python.exe)))

SOURCES  := $(wildcard src/*.c)
HEADERS  := $(wildcard src/*.h)
RULES    := src/map.c src/snake.c src/path.c src/game.c

.PHONY: all run test web clean

all: web

build:
	if not exist build mkdir build

run: web
	"$(EMSDK_PYTHON)" -m http.server 8000 --bind 127.0.0.1 --directory build/web

build/test_game.exe: tests/test_game.c $(RULES) $(HEADERS) | build
	$(CC) $(CFLAGS) tests/test_game.c $(RULES) -o $@

test: build/test_game.exe
	build\test_game.exe

web: $(SOURCES) $(HEADERS) web/shell.html | build
	if not exist build\web mkdir build\web
	call "$(abspath $(EMSDK))/upstream/emscripten/emcc.exe" -std=gnu99 -Wall -Wextra -O2 $(SOURCES) -o build/web/index.html -I$(RAYWEB)/include -L$(RAYWEB)/lib -lraylib.web -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 -sEXPORTED_RUNTIME_METHODS=HEAPF32,requestFullscreen --shell-file web/shell.html

clean:
	if exist build rmdir /s /q build
