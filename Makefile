# SPDX-License-Identifier: GPL-3.0-or-later
# WaveX for the Baofeng DM-32
#   make            firmware: build/wavex-dm32.bin (raw image for 0x0300C000) and build/wavex-dm32-baofeng.bin
#   make sim        the PC simulator: build/sim
#   make test       the APRS tests on the PC (AX.25, FX.25, IL2P, the AFSK demodulator, the APRS formats)
#   make demo       build and serve the local browser emulator
TC     ?= $(HOME)/tc/csky-elf/bin/csky-elf-
DEMO_PORT ?= 8766
CC      = $(TC)gcc
OBJCOPY = $(TC)objcopy
SIZE    = $(TC)size
CFLAGS  = $(EXTRA) -DC2_SCRATCH_EXTERNAL -mcpu=ck803s -Os -g -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter \
          -ffreestanding -fno-builtin -std=gnu11
LDFLAGS = -nostdlib -nostartfiles -Wl,--gc-sections -Wl,-Map=build/wavex-dm32.map -T src/link.ld
SRC     = src/start.S src/irq.S src/cpuprobe.S src/mini.c src/main.c src/led.c src/boot.c src/board.c src/lcd.c src/keys.c src/gfx.c src/ui.c src/gps.c src/geo.c src/region.c src/tonefind.c src/rf.c src/bcast.c src/rds.c src/radio.c src/ssdv.c src/rs8.c src/chans.c src/track.c src/flash.c src/cal.c src/c7000.c src/settings.c src/repeaters.c src/aprs.c src/afsk.c src/fsk48.c src/ax25.c src/fx25.c src/il2p.c src/aprs_fmt.c src/pocsag.c src/flex.c src/same.c src/sstv.c src/sstvtx.c src/sats.c src/sgp4.c src/fmath.c src/codec.c src/ambe.c src/dmr.c src/voice.c src/fsk4.c src/nxdn.c src/p25.c src/p25fec.c src/p25tx.c src/phy.c src/nxdnfec.c src/nxdntx.c src/analog.c src/ysf.c src/ysftx.c src/conceal.c src/wxtext.c src/crypt.c src/iddb.c src/net.c src/port.c src/pcread.c src/hotspot.c src/rf/dmrFec.c src/rf/dmr_lc.c src/rf/dmrDataFrame.c src/t3.c src/m17.c src/m17meta.c src/dstar.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mbe/mbe2400.c src/mbe/mbe2400_frame.c src/mbe/mbe2400_tab.c src/mbe/mbe_dsp.c src/mbe/mbe_est.c src/mbe/mbe_q.c src/mbe/mbe_synth.c src/mbe/mbe_tab.c src/mbe/golay.c src/mbe/imbe_enc.c src/mbe/imbe_tab.c src/mbe/imbe_dec.c src/bandplan.c src/b406.c src/dsc.c src/ysf_gps.c src/dprs.c src/dmr_gps.c src/dlog.c src/dlog_watch.c src/nmea_gen.c src/ais.c src/golay_soft.c src/xplus.c src/adsp.c src/inbox.c
IMBE    = $(wildcard src/imbe/*.c)
# EA7JRS: the signal path built for speed (-O2) and the rest for size (-Os). The demodulators, the FEC and the
# vocoders run all the time in the digital modes (Radio check's DSP %: half the CPU on P25), and the flash has room
# (+12 KB). Loops are not turned into calls to mini.c's byte-at-a-time memset / memcpy
# (1.5: not the DMR path, which stays built as in 1.4: dmr.c, ambe.c, rf/dmrFec.c and the speaker side, voice.c)
FAST    = src/fsk4.c src/golay_soft.c src/p25.c src/p25fec.c src/p25tx.c src/phy.c src/nxdn.c src/nxdnfec.c src/nxdntx.c \
          src/conceal.c src/m17.c src/dstar.c src/ysf.c src/ysftx.c src/afsk.c src/fsk48.c \
          src/analog.c src/gfx.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c \
          src/mbe/mbe2400.c src/mbe/mbe2400_frame.c src/mbe/mbe_dsp.c src/mbe/mbe_est.c src/mbe/mbe_q.c \
          src/mbe/mbe_synth.c src/mbe/golay.c src/mbe/imbe_enc.c src/mbe/imbe_dec.c
FASTOBJ = $(patsubst src/%.c,build/fast/%.o,$(FAST))

all: build/wavex-dm32.bin build/wavex-dm32-baofeng.bin

# the IMBE vocoder (third-party, GPL-3.0): its own object, warnings off
build/imbe.o: $(IMBE) src/imbe/*.h | build
	# one unit at -O2: the many small fixed-point helpers (basicop2.c) inline into the vocoder's loops
	cat $(IMBE) > build/imbe_all.c
	$(CC) -mcpu=ck803s -O2 -ffreestanding -std=gnu11 -w -Isrc/imbe -c -o $@ build/imbe_all.c

build/fast/%.o: src/%.c src/*.h | build
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -O2 -fno-tree-loop-distribute-patterns -Wno-maybe-uninitialized -c -o $@ $<

build/wavex-dm32.elf: $(filter-out $(FAST),$(SRC)) $(FASTOBJ) build/imbe.o src/*.h src/*.inc | build
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(filter-out $(FAST),$(SRC)) $(FASTOBJ) build/imbe.o -lgcc
	$(SIZE) $@

build/wavex-dm32.bin: build/wavex-dm32.elf
	$(OBJCOPY) -O binary $< $@

# The Baofeng firmware file layout: "BFUV32-V2", 0xFF to 0xFD, "END", then the image at 0x100
build/wavex-dm32-baofeng.bin: build/wavex-dm32.bin
	python3 -c "import sys; h=bytearray(b'\xff'*256); h[0:9]=b'BFUV32-V2'; h[0xFD:0x100]=b'END'; \
	open('$@','wb').write(bytes(h)+open('$<','rb').read())"

sim: | build
	gcc $(EXTRA) -O1 -Wall -Wextra -Wno-unused-parameter -o build/sim sim/sim.c sim/sim_hw.c src/rds.c src/gfx.c src/ui.c src/gps.c src/geo.c src/region.c src/tonefind.c src/radio.c src/ssdv.c src/rs8.c src/chans.c src/track.c src/settings.c src/repeaters.c src/aprs.c src/m17meta.c src/afsk.c src/fsk48.c src/ax25.c src/fx25.c src/il2p.c src/aprs_fmt.c src/pocsag.c src/flex.c src/same.c src/sstv.c src/sstvtx.c src/sats.c src/sgp4.c src/fmath.c src/mini.c src/analog.c src/wxtext.c src/crypt.c src/t3.c src/boot.c src/iddb.c src/pcread.c src/bandplan.c src/b406.c src/dsc.c src/nmea_gen.c src/ais.c src/dprs.c src/xplus.c src/adsp.c src/inbox.c

APRS_TEST = src/ax25.c src/fx25.c src/il2p.c src/afsk.c src/fsk48.c src/aprs_fmt.c
# EA7JRS: the WA8LMF TNC Test CD through the APRS receiver (tests/tnc_cd_test.c says how to make its tracks)
tnccd: | build
	gcc -O2 -Wall -Wextra -Isrc -o build/tnc_cd_test tests/tnc_cd_test.c src/afsk.c src/ax25.c src/fx25.c src/il2p.c

# The tests that run on the PC (the ones that need other projects' reference code are not here)
test: sim
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_test tests/aprs_test.c tests/aprs_fmt_test.c $(APRS_TEST) -lm
	./build/aprs_test
	# EA7JRS: APRS FSK 4800 (2FSK, the APRS LoRa+ trackers' G3RUH conventions) against generated signals and the trackers' encoder
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/fsk48_test tests/fsk48_test.c src/fsk48.c src/ax25.c src/fx25.c src/il2p.c -lm
	./build/fsk48_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_core_test tests/aprs_core_test.c src/aprs.c src/ais.c src/dprs.c src/gps.c src/geo.c src/fmath.c $(APRS_TEST) -lm
	./build/aprs_core_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/gps_test tests/gps_test.c src/gps.c
	./build/gps_test
	gcc -O2 -Wall -Wextra -Isrc -o build/geo_test tests/geo_test.c src/geo.c -lm
	./build/geo_test
	gcc -O2 -Wall -Wextra -Isrc -o build/tonefind_test tests/tonefind_test.c src/tonefind.c -lm
	./build/tonefind_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/pocsag_test tests/pocsag_test.c src/pocsag.c src/mini.c
	./build/pocsag_test
	gcc -O2 -Wall -Wextra -Isrc -o build/sats_test tests/sats_test.c src/sats.c src/sgp4.c -lm
	./build/sats_test
	gcc -O2 -Wall -Wextra -Isrc -o build/region_test tests/region_test.c src/region.c
	./build/region_test
	gcc -O2 -Wall -Wextra -Isrc -o build/same_test tests/same_test.c src/same.c src/mini.c
	./build/same_test
	gcc -O2 -Wall -Wextra -Isrc -o build/led_test tests/led_test.c src/led.c
	./build/led_test
	gcc -O2 -Wall -Wextra -Isrc -o build/dstar_gw_test tests/dstar_gw_test.c src/dstar.c src/fsk4.c -lm
	./build/dstar_gw_test
	gcc -O2 -Wall -Wextra -Isrc -o build/fmpre_test tests/fmpre_test.c
	./build/fmpre_test
	gcc -O2 -Wall -Wextra -Isrc -o build/rds_test tests/rds_test.c src/rds.c
	./build/rds_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Wno-int-to-pointer-cast -Isrc -o build/voice_test tests/voice_test.c -lm
	./build/voice_test
	gcc -O2 -Wall -Wextra -Isrc -o build/adsp_test tests/adsp_test.c src/adsp.c -lm
	./build/adsp_test
	gcc -O2 -Wall -Wextra -Isrc -o build/inbox_test tests/inbox_test.c src/inbox.c
	./build/inbox_test
	gcc -O2 -Wall -Wextra -Isrc -o build/ssdv_test tests/ssdv_test.c src/ssdv.c src/rs8.c -lm
	./build/ssdv_test
	gcc -O2 -Wall -Wextra -Isrc -o build/sstvtx_test tests/sstvtx_test.c src/sstvtx.c src/sstv.c -lm
	./build/sstvtx_test
	gcc -O1 -w -Isrc -o build/rf_test tests/rf_test.c src/region.c
	./build/rf_test
	gcc -O1 -w -Isrc -o build/m17_loop tests/m17_loop.c src/m17.c src/m17meta.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17_loop
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/m17meta_test tests/m17meta_test.c src/m17meta.c src/m17.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17meta_test
	gcc -O1 -w -Isrc -o build/chans_test tests/chans_test.c src/chans.c src/mini.c
	./build/chans_test
	gcc -O1 -w -Isrc -o build/dmr_host tests/dmr_host.c tests/dmr_host_c7.c src/dmr_gps.c
	./build/dmr_host
	gcc -O1 -w -Isrc -o build/conceal_test tests/conceal_test.c tests/conceal_stubs.c src/conceal.c src/p25.c src/p25fec.c src/ambe.c src/golay_soft.c src/mini.c
	./build/conceal_test
	gcc -O1 -w -Isrc -o build/txpace_test tests/txpace_test.c src/p25tx.c src/p25fec.c src/mbe/*.c src/mini.c -lm
	./build/txpace_test
	gcc -O1 -w -Isrc -o build/nxdn_loop tests/nxdn_loop.c src/nxdn.c src/nxdntx.c src/nxdnfec.c src/fsk4.c src/ambe.c src/golay_soft.c src/conceal.c src/mini.c -lm
	./build/nxdn_loop
	gcc -O2 -w -DM17_TEST -DNXDN_TEST -DYSF_TEST -Isrc -o build/dig_air_test tests/dig_air_test.c src/m17.c src/m17meta.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/nxdn.c src/nxdntx.c src/nxdnfec.c src/ambe.c src/golay_soft.c src/conceal.c src/ysf.c src/ysf_gps.c src/ysftx.c src/p25fec.c -lm
	./build/dig_air_test -c
	gcc -O2 -Wall -Wextra -Isrc -o build/golay_soft_test tests/golay_soft_test.c src/golay_soft.c src/ambe.c
	./build/golay_soft_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/ysf_gps_test tests/ysf_gps_test.c src/ysf_gps.c $(APRS_TEST) -lm
	./build/ysf_gps_test
	gcc -O2 -w -DYSFTX_TEST -Isrc -o build/ysf_gm_test tests/ysf_gm_test.c src/ysf_gps.c src/ysftx.c src/ambe.c src/golay_soft.c src/conceal.c src/p25fec.c -lm
	./build/ysf_gm_test
	gcc -O2 -w -Isrc -o build/dprs_test tests/dprs_test.c src/dprs.c src/dstar.c src/fsk4.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dprs_test
	gcc -O2 -w -Isrc -o build/dstar_lock_test tests/dstar_lock_test.c src/dstar.c src/fsk4.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dstar_lock_test
	gcc -O2 -w -DDSTAR_TEST -Isrc -o build/dstar_air_test tests/dstar_air_test.c src/dstar.c src/fsk4.c src/golay_soft.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dstar_air_test -c
	gcc -O2 -Wall -Wextra -Isrc -o build/dmr_gps_test tests/dmr_gps_test.c src/dmr_gps.c
	./build/dmr_gps_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/dlog_test tests/dlog_test.c src/dlog.c src/dlog_watch.c
	./build/dlog_test -q
	sh tests/rows_test.sh
	sh tests/scan_test.sh
	sh tests/chmode_test.sh
	sh tests/flex_test.sh
	sh tests/flicker_test.sh
	sh tests/roam_test.sh
	sh tests/keylock_test.sh
	sh tests/call_test.sh
	sh tests/irq_test.sh
	sh tests/vox_test.sh
	gcc -O2 -w -Isrc -o build/sstv_test tests/sstv_test.c src/sstv.c -lm
	./build/sstv_test
	sh tests/autooffs_test.sh
	sh tests/cw_test.sh
	sh tests/dual_test.sh
	sh tests/dgid_test.sh
	sh tests/dstar_refl_test.sh
	sh tests/msgalert_test.sh
	sh tests/dmrplus_test.sh
	sh tests/dscapp_test.sh
	sh tests/nmeaout_test.sh
	sh tests/aprsfreq_test.sh
	gcc -O2 -w -DYSFTX_TEST -Isrc -o build/wiresx_test tests/wiresx_test.c src/ysf_gps.c src/ysftx.c src/ambe.c src/golay_soft.c src/conceal.c src/p25fec.c -lm
	./build/wiresx_test
	gcc -O2 -Wall -Wextra -DXPLUS_TEST -Isrc -o build/xplus_test tests/xplus_test.c src/xplus.c
	./build/xplus_test
	sh tests/aisin_test.sh
	gcc -O2 -Wall -Wextra -Isrc -o build/bandplan_test tests/bandplan_test.c src/bandplan.c
	./build/bandplan_test
	gcc -O2 -Wall -Wextra -Isrc -o build/b406_test tests/b406_test.c src/b406.c src/dsc.c -lm
	./build/b406_test -c
	gcc -O2 -Wall -Wextra -Isrc -o build/dsc_test tests/dsc_test.c src/dsc.c -lm
	./build/dsc_test
	gcc -O2 -Wall -Wextra -Isrc -o build/cat_test tests/cat_test.c
	./build/cat_test
	gcc -O2 -Wall -Wextra -Isrc -o build/nmea_gen_test tests/nmea_gen_test.c src/nmea_gen.c
	./build/nmea_gen_test
	gcc -O2 -Wall -Wextra -Isrc -o build/ais_test tests/ais_test.c src/ais.c src/fmath.c -lm
	./build/ais_test
	gcc -O2 -w -Isrc -o build/dvdata_test tests/dvdata_test.c src/dstar.c src/fsk4.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dvdata_test
	gcc -O2 -w -DP25_AIRTEST -Isrc -o build/p25_air_test tests/p25_air_test.c src/p25.c src/fsk4.c src/p25fec.c src/golay_soft.c src/conceal.c src/mini.c -lm
	./build/p25_air_test -c
	python3 tests/asan_ui.py quick

wasm: | build
	sh wasm/build.sh

demo: wasm
	@echo "Local demo: http://127.0.0.1:$(DEMO_PORT)/local-demo/"
	python3 -u -m http.server $(DEMO_PORT) --bind 127.0.0.1

build:
	mkdir -p build

clean:
	rm -rf build
.PHONY: all sim test demo asan clean tnccd

# the whole interface under the sanitizers, in full (a few minutes); "make test" runs the short form
asan:
	python3 tests/asan_ui.py
