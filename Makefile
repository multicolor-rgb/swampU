#-------------------------------------------------------------------------------
# SwampU — Nintendo Wii U (Aroma .wuhb)
#-------------------------------------------------------------------------------
.SUFFIXES:
#-------------------------------------------------------------------------------

# Wykrywanie toolchainu: $DEVKITPRO -> /opt/devkitpro -> lokalny rootfs w $HOME.
ifeq ($(strip $(DEVKITPRO)),)
  ifneq ($(wildcard /opt/devkitpro/wut/share/wut_rules),)
    DEVKITPRO := /opt/devkitpro
  else ifneq ($(wildcard $(HOME)/devkitpro-rootfs/opt/devkitpro/wut/share/wut_rules),)
    DEVKITPRO := $(HOME)/devkitpro-rootfs/opt/devkitpro
  else ifneq ($(wildcard /tmp/opencode/devkitpro-rootfs/opt/devkitpro/wut/share/wut_rules),)
    DEVKITPRO := /tmp/opencode/devkitpro-rootfs/opt/devkitpro
  endif
endif
export DEVKITPRO

ifeq ($(strip $(DEVKITPPC)),)
  DEVKITPPC := $(DEVKITPRO)/devkitPPC
endif
export DEVKITPPC

export PATH := $(DEVKITPRO)/tools/bin:$(DEVKITPPC)/bin:$(PATH)

ifeq ($(strip $(DEVKITPRO)),)
$(error "Brak toolchainu. Ustaw DEVKITPRO (np. export DEVKITPRO=$HOME/devkitpro-rootfs/opt/devkitpro)")
endif

TOPDIR ?= $(CURDIR)

APP_NAME      := SwampU
APP_SHORTNAME := SwampU
APP_AUTHOR    := SwampU Homebrew

include $(DEVKITPRO)/wut/share/wut_rules

#-------------------------------------------------------------------------------
# Nazwa wyniku, katalogi, zasoby
#-------------------------------------------------------------------------------
TARGET      := SwampU
BUILD       := build
SOURCES     := src
DATA        :=
INCLUDES    := src
CONTENT     := content
ICON        := assets/icon.png
TV_SPLASH   := assets/tv-splash.png
DRC_SPLASH  := assets/drc-splash.png

#-------------------------------------------------------------------------------
# Flagi
#-------------------------------------------------------------------------------
CFLAGS   := -g -Wall -Wextra -O2 -ffunction-sections $(MACHDEP)
CFLAGS   += $(INCLUDE) -D__WIIU__ -D__WUT__

CXXFLAGS := $(CFLAGS) -std=c++17

ASFLAGS  := -g $(ARCH)
LDFLAGS  := -g $(ARCH) $(RPXSPECS) -Wl,-Map,$(notdir $*.map)

LIBS     := -lSDL2 -lwut
LIBDIRS  := $(PORTLIBS) $(WUT_ROOT)

#-------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#-------------------------------------------------------------------------------

export OUTPUT  := $(CURDIR)/$(TARGET)
export TOPDIR  := $(CURDIR)

export VPATH   := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                  $(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
  export LD := $(CC)
else
  export LD := $(CXX)
endif

export OFILES_BIN := $(addsuffix .o,$(BINFILES))
export OFILES_SRC := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES      := $(OFILES_BIN) $(OFILES_SRC)
export HFILES_BIN  := $(addsuffix .h,$(subst .,_,$(BINFILES)))

export INCLUDE   := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                    $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                    -I$(CURDIR)/$(BUILD)

export LIBPATHS  := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

ifneq (,$(strip $(CONTENT)))
  export APP_CONTENT := $(TOPDIR)/$(CONTENT)
endif

ifneq (,$(strip $(ICON)))
  export APP_ICON := $(TOPDIR)/$(ICON)
endif
ifneq (,$(strip $(TV_SPLASH)))
  export APP_TV_SPLASH := $(TOPDIR)/$(TV_SPLASH)
endif
ifneq (,$(strip $(DRC_SPLASH)))
  export APP_DRC_SPLASH := $(TOPDIR)/$(DRC_SPLASH)
endif

.PHONY: $(BUILD) clean all shaders assets

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).wuhb $(TARGET).rpx $(TARGET).elf $(TARGET).map $(TARGET).lst

# Opcjonalne: regeneracja PNG (wymaga python3; bez zewnętrznych bibliotek).
assets:
	@python3 tools/gen_assets.py

# Opcjonalne: rekompilacja GLSL -> content/shaders/*.gsh (wymaga GLSLCOMPILER).
shaders:
	@GLSLCOMPILER="$(GLSLCOMPILER)" ./tools/compile_shaders.sh

#-------------------------------------------------------------------------------
else
#-------------------------------------------------------------------------------
.PHONY: all

DEPENDS := $(OFILES:.o=.d)

all: $(OUTPUT).wuhb

# Zmiana shaderow w content/ lub obrazow w assets/ odbudowuje .wuhb.
SWAMPU_WUHB_EXTRA := $(wildcard $(TOPDIR)/content/shaders/*.gsh) $(wildcard $(TOPDIR)/assets/*.png)

$(OUTPUT).wuhb: $(OUTPUT).rpx $(SWAMPU_WUHB_EXTRA)
$(OUTPUT).rpx: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

$(OFILES_SRC): $(HFILES_BIN)

-include $(DEPENDS)

#-------------------------------------------------------------------------------
endif
#-------------------------------------------------------------------------------
