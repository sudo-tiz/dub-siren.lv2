# SPDX-License-Identifier: GPL-3.0-only
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
LV2DIR ?= $(HOME)/.lv2
BUNDLE = build/dub-siren.lv2

.PHONY: all check install clean
all: $(BUNDLE)/dub_siren.so $(BUNDLE)/manifest.ttl $(BUNDLE)/dub-siren.ttl $(BUNDLE)/presets.ttl $(BUNDLE)/LICENSE

$(BUNDLE):
	mkdir -p $@

$(BUNDLE)/dub_siren.so: src/dub_siren.c | $(BUNDLE)
	$(CC) $(CFLAGS) -std=c11 -fPIC -shared $(shell pkg-config --cflags lv2) $< -o $@ -lm

$(BUNDLE)/manifest.ttl: dub-siren.lv2/manifest.ttl | $(BUNDLE)
	cp $< $@

$(BUNDLE)/dub-siren.ttl: dub-siren.lv2/dub-siren.ttl | $(BUNDLE)
	cp $< $@

$(BUNDLE)/presets.ttl: dub-siren.lv2/presets.ttl | $(BUNDLE)
	cp $< $@

$(BUNDLE)/LICENSE: LICENSE | $(BUNDLE)
	cp $< $@

build/smoke: tests/smoke.c src/dub_siren.c | build
	$(CC) $(CFLAGS) -std=c11 $(shell pkg-config --cflags lv2) $< -o $@ -lm

build:
	mkdir -p $@

check: all build/smoke
	./build/smoke

install: all
	install -d $(DESTDIR)$(LV2DIR)
	cp -r $(BUNDLE) $(DESTDIR)$(LV2DIR)/

clean:
	rm -rf build
