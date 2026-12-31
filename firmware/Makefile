# Copyright (C) 2026 by Mike WG5EEK (DVMEGA-Multimode)
# Copyright (C) 2026 by MW0MWZ
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   make multimode-host     the firmware: multimode-host.hex (AVR-GCC 7.3.0)
#   make test               every native test in test/ (host g++, ASan/UBSan)
#   make clean
#
# MEGA=1 builds for the shield on an Arduino Mega (ATmega2560); the default
# is the ATmega328P (Raspberry Pi boards, Arduino Uno). JAPAN=1 builds the
# Japan image (430-440 MHz). The firmware has no other build switches. The native tests may set two, only
# for themselves: TEST_NO_RF (the modem without the radio transport) and
# TEST_NO_HOST_WATCHDOG (without the host watchdog).

AVR_PREFIX ?= avr-
JAPAN ?= 0
MEGA ?= 0
MCU = $(if $(filter 1,$(MEGA)),atmega2560,atmega328p)
# The Uno image must end below 0x7800, where a 2 KiB boot section would
# start (the DVMEGA's bootloader itself is at 0x7E00): the link fails if not.
FLASH_LIMIT = $(if $(filter 1,$(MEGA)),,-Wl,--defsym=__TEXT_REGION_LENGTH__=0x7800)
REGION_FLAGS = $(if $(filter 1,$(JAPAN)),-DDVMEGA_JAPAN)
PROTO = DStarRX.cpp DStarTX.cpp DMRDMORX.cpp DMRDMOTX.cpp DMRSlotType.cpp YSFRX.cpp YSFTX.cpp P25RX.cpp P25TX.cpp NXDNRX.cpp NXDNTX.cpp DPMRRX.cpp DPMRTX.cpp M17RX.cpp M17TX.cpp SerialRB.cpp Utils.cpp
MODEM = rf_profile.cpp modem.cpp $(PROTO)
RF = adf_rx_plan.cpp $(MODEM)

# The version the firmware reports; CI sets it from the release tag. Unset,
# modem.cpp supplies the default.
FW_VERSION ?=
FW_FLAG = $(if $(FW_VERSION),-DFW_VERSION='"$(FW_VERSION)"')

# Commit ID and date for the image's description (zeros without git).
GITVERSION ?= $(or $(shell git -c safe.directory='*' rev-parse --short=7 HEAD 2>/dev/null),0000000)
GITDATE ?= $(or $(shell git -c safe.directory='*' log -1 --format=%cd --date=format:%Y%m%d 2>/dev/null),00000000)

multimode-host:
	$(AVR_PREFIX)g++ -I. -mmcu=$(MCU) -DF_CPU=16000000UL -DGITVERSION='"$(GITVERSION)"' -DGITDATE='"$(GITDATE)"' $(FW_FLAG) $(REGION_FLAGS) -std=gnu++11 -Os -flto -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -Wall -Wextra $(RF) rf_tx_plan.cpp radio.cpp -Wl,--gc-sections,-Map=$@.map $(FLASH_LIMIT) -o $@.elf
	$(AVR_PREFIX)size -C --mcu=$(MCU) $@.elf
	$(AVR_PREFIX)objcopy -O ihex -R .eeprom $@.elf $@.hex
	$(if $(filter 1,$(MEGA)),,$(STACK_CHECK))

# The Uno's 2 KB: the worst-case stack (stack_audit.py) must leave at least
# STACK_MARGIN bytes of the RAM that .data, .bss and .noinit do not use.
STACK_MARGIN = 64
define STACK_CHECK
$(AVR_PREFIX)objdump -d $@.elf > $@.dis
python3 stack_audit.py $@.dis `$(AVR_PREFIX)size -A $@.elf | awk -f ramfree.awk` $(STACK_MARGIN)
endef

# Each test: its build switches, then its sources.
NO_RF = -DTEST_NO_RF -DTEST_NO_HOST_WATCHDOG
NO_WD = -DTEST_NO_HOST_WATCHDOG
T_integration          = $(NO_RF) $(MODEM) test/integration_test.cpp
T_rf                   = $(NO_RF) $(RF) test/rf_test.cpp
T_tx-clock             = $(NO_WD) $(RF) test/tx_clock_test.cpp
T_edge                 = test/rf_edge_test.cpp
T_tx-plan              = rf_tx_plan.cpp adf_rx_plan.cpp rf_profile.cpp test/rf_tx_plan_test.cpp
T_edge-integration     = $(NO_WD) $(RF) rf_tx_plan.cpp test/edge_integration_test.cpp
T_streaming            = $(NO_WD) $(RF) test/streaming_test.cpp
T_uart-ingress         = test/uart_ingress_test.cpp
T_p25-fifo             = $(NO_WD) $(RF) test/p25_fifo_test.cpp
T_rf-bus               = rf_tx_plan.cpp adf_rx_plan.cpp rf_profile.cpp test/rf_bus_test.cpp
T_rx-guard             = adf_rx_plan.cpp rf_profile.cpp test/rx_guard_test.cpp
T_host-levels          = $(NO_RF) $(RF) rf_tx_plan.cpp test/host_levels_test.cpp
T_host-watchdog        = $(RF) rf_tx_plan.cpp test/host_watchdog_test.cpp
T_stock-clock          = adf_rx_plan.cpp rf_profile.cpp rf_tx_plan.cpp test/stock_clock_test.cpp
T_rf-shift             = test/rf_shift_test.cpp
T_rf-hw                = adf_rx_plan.cpp rf_profile.cpp rf_tx_plan.cpp test/rf_hw_sequence_test.cpp
T_physical-integration = $(NO_WD) $(RF) rf_tx_plan.cpp test/physical_integration_test.cpp
T_rx-latch-timing      = test/rx_latch_timing_test.cpp
T_ms-clock             = test/ms_clock_test.cpp
T_compat               = $(NO_RF) $(RF) rf_tx_plan.cpp test/compat_test.cpp
T_dvrptr               = $(NO_RF) $(MODEM) test/dvrptr_test.cpp
T_pocsag               = $(NO_WD) $(RF) rf_tx_plan.cpp test/pocsag_test.cpp
T_cal                  = $(NO_RF) $(MODEM) test/cal_test.cpp
T_band                 = adf_rx_plan.cpp rf_profile.cpp test/band_test.cpp
T_band-japan           = -DDVMEGA_JAPAN adf_rx_plan.cpp rf_profile.cpp test/band_test.cpp
T_vhf                  = $(NO_RF) $(RF) rf_tx_plan.cpp test/vhf_test.cpp
T_slot-type            = DMRSlotType.cpp Utils.cpp test/slot_type_test.cpp
T_dpmr                 = $(NO_WD) $(RF) rf_tx_plan.cpp test/dpmr_test.cpp
TESTS = $(patsubst T_%,%,$(filter T_%,$(.VARIABLES)))

test: $(addprefix test-,$(sort $(TESTS)))
test-%:
	@mkdir -p build
	g++ -I. -Itest -std=c++11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie $(T_$*) -o build/$*
	./build/$*

clean:
	rm -rf build multimode-host.elf multimode-host.map multimode-host.hex multimode-host.dis

.PHONY: multimode-host test clean
