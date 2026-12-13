BASE := work/fm1-base
PY := $(if $(wildcard $(BASE)/.venv/bin/python),$(BASE)/.venv/bin/python,python3)
export PYTHONPATH := $(CURDIR)/work/python:$(PYTHONPATH)
CFLAGS := -std=c11 -Wall -Wextra -Werror -ffp-contract=off
.PHONY: test sanitize host target verify
test:
	mkdir -p work
	$(CC) -DPLAT_HOST -std=c11 -ffp-contract=off -O2 delay_test.c app/dsp.c -o work/delay-test
	./work/delay-test
	$(CC) $(CFLAGS) -O2 tests.c -o work/core-test
	./work/core-test
	$(CC) -std=c11 -O2 grid_test.c -o work/grid-test
	./work/grid-test
	$(CC) -std=c11 -O2 timing_test.c -o work/timing-test
	./work/timing-test
	$(CC) -O2 voice_test.c -o work/voice-test
	./work/voice-test
	$(CC) -DPLAT_HOST -std=c11 -ffp-contract=off -O2 layer_test.c app/dsp.c -o work/layer-test
	./work/layer-test
	$(CC) -DPLAT_HOST -std=c11 -ffp-contract=off -O2 effect_test.c app/dsp.c -o work/effect-test
	./work/effect-test
	$(CC) -DPLAT_HOST -std=c11 -ffp-contract=off -O2 dsp_test.c app/dsp.c -o work/dsp-test
	./work/dsp-test

sanitize:
	mkdir -p work
	$(CC) $(CFLAGS) -O1 -g -no-pie -fsanitize=address,undefined tests.c -o work/checked
	./work/checked

host:
	$(PY) $(BASE)/tools/build.py app --host
	app/build/host/schema_host panel.txt work

target:
	$(PY) $(BASE)/tools/build.py app
	$(PY) check_package.py app/build/schema.fwsc

verify: test sanitize host target
.NOTPARALLEL:

.PHONY: release preset-videos
release:
	$(PY) sim/build.py --release

preset-videos:
	$(PY) presets/build_set.py
	$(PY) sim/build.py
	node sim/render_hub.js
	$(PY) presets/render_videos.py
