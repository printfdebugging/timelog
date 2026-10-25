# Runs the server in this directory as a service of the user, started at boot whether or not
# anyone logs in. The log, the tasks and the configuration live here beside it.
#
#     make install      starts the service
#     make uninstall    stops the service and takes away what install put in place
#
# Starting at boot needs lingering for the user. Install turns it on only where it was off, and
# leaves a mark so that uninstall turns it off again.

UNIT := $(HOME)/.config/systemd/user/timelog-server.service
LINGERED := $(CURDIR)/.lingering-set-by-install

install:
	install -d $(dir $(UNIT))
	sed 's|@DIR@|$(CURDIR)|g' timelog-server.service > $(UNIT)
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
	if [ -e $(LINGERED) ]; then \
		loginctl disable-linger "$$USER" && rm -f $(LINGERED); \
	fi

.PHONY: install uninstall
