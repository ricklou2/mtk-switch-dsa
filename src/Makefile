# Makefile for mtk-switch-dsa
EXEC  := switch
SRC   := switch_fun.c switch_753x.c switch_mdio.c
OBJ   := $(SRC:.c=.o)

# --- libmnl auto-detection for native builds ---
PKG_CONFIG     ?= pkg-config
HAVE_PKGCONFIG := $(shell command -v $(PKG_CONFIG) >/dev/null 2>&1 && echo y)
ifeq ($(HAVE_PKGCONFIG),y)
MNL_CFLAGS := $(shell $(PKG_CONFIG) --cflags libmnl 2>/dev/null)
MNL_LIBS   := $(shell $(PKG_CONFIG) --libs libmnl 2>/dev/null)
endif

# OpenWrt cross builds pass CC/CFLAGS/LDFLAGS/LDLIBS on the command line.
CFLAGS  ?= -O2 -Wall
CFLAGS  += $(MNL_CFLAGS)
LDLIBS  += $(MNL_LIBS) -lmnl

# Static build:  make STATIC=1
ifeq ($(STATIC),1)
LDFLAGS += -static
endif

all: $(EXEC)

$(EXEC): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $(OBJ) $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(EXEC) $(OBJ)

.PHONY: all clean
