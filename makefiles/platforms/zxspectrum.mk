EXEC_SUFFIX = .tap
LIBRARY = $(R2R_PD)/$(PRODUCT_BASE).$(PLATFORM).lib

MWD := $(realpath $(dir $(lastword $(MAKEFILE_LIST)))..)
include $(MWD)/common.mk
include $(MWD)/toolchains/z88dk.mk

# A program is a tape: a BASIC loader and the code at 32768, in the upper 32K of RAM.
ZXSPECTRUM_FLAGS = +zx
CFLAGS += $(ZXSPECTRUM_FLAGS)
LDFLAGS += $(ZXSPECTRUM_FLAGS)
ifneq ($(IS_LIBRARY),1)
  LDFLAGS += -create-app
endif

# appmake writes the .tap beside the binary, so the binary may not be the .tap.
define link-bin
  $(LD) $(LDFLAGS) $2 $(LIBS) -o $(1:.tap=.bin)
endef

r2r:: $(BUILD_EXEC) $(BUILD_LIB) $(R2R_EXTRA_DEPS)
	make -f $(PLATFORM_MK) $(PLATFORM)/r2r-post
