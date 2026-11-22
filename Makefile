export CC      := clang
export CXX     := clang++

# The machine this is built on is shared, so the job count is named here rather
# than left to whatever cmake would pick.
JOBS ?= 16

# An install is for the one user who runs it, and goes where each platform keeps
# such a program. PREFIX takes everything; APPS takes the window, from where the
# platform's launcher lists it.
#
# - Linux: ~/.local, the user's own /usr, where the launcher reads desktop entries
#   from share/applications.
# - macOS: the rest under ~/.local, and the bundle in ~/Applications, as Spotlight
#   leaves hidden directories out.
# - Windows: the user's own Programs folder, with Qt beside the window, and a
#   shortcut in the Start Menu for Start to find it by.
ifeq ($(OS),Windows_NT)
PREFIX ?= $(subst \,/,$(LOCALAPPDATA))/Programs/timelog
APPS   ?= $(PREFIX)
else ifeq ($(shell uname -s),Darwin)
PREFIX ?= $(HOME)/.local
APPS   ?= $(HOME)/Applications
else
PREFIX ?= $(HOME)/.local
APPS   ?= $(PREFIX)
endif

# The debug build carries the sanitizers, and the leak checker reports the same
# three kilobytes of Qt's on every exit. The file names what is the toolkit's, so
# that a leak that is reported is one of ours. Run the binary without this to see
# the whole of what the checker found.
export LSAN_OPTIONS := suppressions=$(CURDIR)/tooling/leaks.supp:print_suppressions=0

run: debug
	./build/Debug/bin/timelog

debug:
	cmake \
		-DCMAKE_BUILD_TYPE=Debug \
		-DCMAKE_INSTALL_PREFIX="$(PREFIX)" \
		-B build/Debug && cmake --build build/Debug -j $(JOBS)

release:
	cmake \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$(PREFIX)" \
		-B build/Release && cmake --build build/Release -j $(JOBS)

test: debug
	./build/Debug/bin/timelog-tests
	QT_QPA_PLATFORM=offscreen ./build/Debug/bin/timelog-qmltests

# The timings of ten years of log, in a release build, since the sanitizers of the debug build
# slow some steps far more than others.
bench: release
	./build/Release/bin/timelog-bench
	QT_QPA_PLATFORM=offscreen ./build/Release/bin/timelog-qmltests -input tests/bench

# An install adds to a bundle and never takes files out of it, so the old bundle goes first.
install: release
ifeq ($(shell uname -s),Darwin)
	rm -rf "$(APPS)/timelog.app"
endif
	cmake --install build/Release --prefix "$(APPS)" --component app
# The linker signs the binary alone, under its file name. Signing the bundle binds its Info.plist
# and bundle identifier, which macOS keeps the Local Network permission against.
ifeq ($(shell uname -s),Darwin)
	codesign --force --sign - "$(APPS)/timelog.app"
endif
	cmake --install build/Release --prefix "$(PREFIX)" --component dist
	cmake --install build/Release --prefix "$(PREFIX)" --component dev

licenses:
	@rm -rf install/share/licenses
	@git submodule foreach --quiet 'echo $$sm_path' | while read -r path; do \
		found=$$(ls "$$path"/LICENSE* "$$path"/LICENCE* "$$path"/COPYING* "$$path"/UNLICENSE* 2>/dev/null | head -1); \
		if [ -n "$$found" ]; then \
			mkdir -p "$(PREFIX)/share/licenses/$$(basename $$path)"; \
			cp "$$found" "$(PREFIX)/share/licenses/$$(basename $$path)/"; \
		else \
			echo "no licence found in $$path"; \
		fi; \
	done

package: clean release licenses
	cmake --install build/Release --prefix "$(PREFIX)" --component app
	cmake --install build/Release --prefix "$(PREFIX)" --component dist
	tar -czvf timelog.tar.gz -C "$(PREFIX)" .

reformat:
	find \
		source/* \
		include/* \
		tests/* \
		-iname '*.hpp' -o \
		-iname '*.cpp' | xargs clang-format -i

clean:
	rm -rf build
	rm -rf timelog.tar.gz
	rm -rf tags
	rm -rf .clangd

update:
	git submodule update --remote --merge

init:
	git submodule update --init --recursive
