export CC      := clang
export CXX     := clang++

# The machine this is built on is shared, so the job count is named here rather
# than left to whatever cmake would pick.
JOBS ?= 16
PREFIX ?= $(HOME)/.local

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
		-DCMAKE_INSTALL_PREFIX=$(PREFIX) \
		-B build/Debug && cmake --build build/Debug -j $(JOBS)

release:
	cmake \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX=$(PREFIX) \
		-B build/Release && cmake --build build/Release -j $(JOBS)

test: debug
	./build/Debug/bin/timelog-tests

install: release
	cmake --install build/Release --prefix $(PREFIX) --component dist
	cmake --install build/Release --prefix $(PREFIX) --component dev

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
	cmake --install build/Release --prefix $(PREFIX) --component dist
	tar -czvf timelog.tar.gz -C $(PREFIX) .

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
