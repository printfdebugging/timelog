# Runs the server as a service of the user, started at boot whether or not anyone logs in.
#
#     make install      copies the script into DIR and starts the service
#     make uninstall    stops the service and takes away what install put in place
#
# The files of the log in DIR are never touched. Starting at boot needs lingering for the user;
# install turns it on only where it was off, and leaves a mark so uninstall turns it off again.

DIR ?= $(HOME)/timelog
override DIR := $(abspath $(DIR))
UNIT := $(HOME)/.config/systemd/user/timelog-server.service
LINGERED := $(DIR)/.lingering-set-by-install

install:
	install -d $(DIR) $(dir $(UNIT))
	install -m 755 timelog-server.py $(DIR)/timelog-server.py
	sed 's|@DIR@|$(DIR)|g' timelog-server.service > $(UNIT)
	systemctl --user daemon-reload
	systemctl --user enable timelog-server.service
	systemctl --user restart timelog-server.service
	if [ "$$(loginctl show-user "$$USER" -p Linger --value)" = no ]; then \
		loginctl enable-linger "$$USER" && touch $(LINGERED); \
	fi

uninstall:
	-systemctl --user disable --now timelog-server.service
	rm -f $(UNIT)
	systemctl --user daemon-reload
	rm -f $(DIR)/timelog-server.py
	if [ -e $(LINGERED) ]; then \
		loginctl disable-linger "$$USER" && rm -f $(LINGERED); \
	fi

.PHONY: install uninstall
