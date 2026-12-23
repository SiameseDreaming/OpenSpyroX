NXDK_CFLAGS += -ffile-prefix-map=$(abspath $(CURDIR)/../..)=.
NXDK_CFLAGS += -DCD_FILM_disc
NXDK_LDFLAGS += -wrap:wasm_rt_trap
NXDK_LDFLAGS += -wrap:xbox_memory_guest_valid
NXDK_LDFLAGS += -wrap:xbox_memory_guest_checked
NXDK_LDFLAGS += -map:$(CURDIR)/openspyro.map
# Separate build directory: does not overwrite the original XBE.
XBE_TITLE = Spyro\ the\ Dragon
NXDK_DIR ?= $(abspath $(CURDIR)/../../../nxdk)
XBOX_BUILD ?= release
ifeq ($(XBOX_BUILD),dev)
OUTPUT_DIR = ../host-build/dev
NXDK_CFLAGS += -DOPENSPYROX_DEV
else ifeq ($(XBOX_BUILD),xemu)
OUTPUT_DIR = ../host-build/xemu
$(CURDIR)/audio.obj: NXDK_CFLAGS += -DOPENSPYROX_XEMU
else ifeq ($(XBOX_BUILD),release)
OUTPUT_DIR = bin
else
$(error XBOX_BUILD must be release, xemu or dev)
endif
SRCS = $(CURDIR)/audio.c $(CURDIR)/platform_native.c $(CURDIR)/main.c $(CURDIR)/campaign.c $(CURDIR)/memory_wrap.c $(CURDIR)/loader_wrap.c $(CURDIR)/scalar_wrap.c $(CURDIR)/memory_adapter_wrap.c $(CURDIR)/platform_module_wrap.c $(CURDIR)/platform_imports_wrap.c $(CURDIR)/platform_gpu.c $(CURDIR)/platform_texture.c $(CURDIR)/platform_decode.c
SHADER_OBJS = vs.inl ps.inl actor.inl native.inl tex_vs.inl tex_ps.inl
NXDK_SDL = y
NXDK_CFLAGS += -DX_resident_RESIDENT -DX_live_ATLAS_COST -DX_live_SUBPIXEL -DX_live_TALL -DX_live_SHARED_FLAME -DX_live_LIVE_VIEW -DX_live_DIRECT_TEXTURES -DX_live_DIRTY_TILES -I$(abspath $(CURDIR)/../../build/native) -I$(CURDIR)/.. -I$(abspath $(CURDIR)/../../build/upstream/src/native/host) -I$(abspath $(CURDIR)/../../build/native-tools/wasm2c-runtime) -O2
include $(NXDK_DIR)/Makefile

# Link the actual Open-Spyro game, GOT, data-image, and wasm2c runtime objects.
# nxdk/Makefile constructs its main.exe prerequisites while it is included,
# so appending to OBJS *after* the include does NOT add objects to the link.
# Instead, add another prerequisite-only rule. GNU make merges prerequisites,
# and nxdk's recipe uses $^, which includes these additional objects.
# Importantly, this does NOT put generated prebuilt objects into nxdk's
# `make clean` list; they remain preserved for subsequent build iterations.
GAME_BUILD := $(abspath $(CURDIR)/../host-build)
GAME_CORE_OBJS := $(GAME_BUILD)/game_worker.obj \
                  $(GAME_BUILD)/spyro_w_got.obj \
                  $(GAME_BUILD)/data_image.obj \
                  $(GAME_BUILD)/platform_wasm_rt_impl.obj \
                  $(GAME_BUILD)/platform_wasm_rt_mem_impl.obj
main.exe: $(GAME_CORE_OBJS)

# nxdk shares main.obj and audio.obj between configurations and does not track flag changes.
.PHONY: check_build_mode
$(CURDIR)/main.obj $(CURDIR)/audio.obj: $(GAME_BUILD)/launch-mode
$(GAME_BUILD)/launch-mode: check_build_mode
	@mkdir -p "$(GAME_BUILD)"
	@echo "$(XBOX_BUILD)" | cmp -s - "$@" || echo "$(XBOX_BUILD)" > "$@"

$(GAME_BUILD)/game_worker.obj:
	@test -s "$@" || { echo "Run xbox/build.sh with a retail CUE first"; exit 1; }

# CXBE uses a shared sample ID. Keep dashboard saves stable across revisions.
.PHONY: profile_identity
all: profile_identity
profile_identity: $(OUTPUT_DIR)/default.xbe
	python3 title_id.py "$<"
