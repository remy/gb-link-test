GBDK_HOME ?= /opt/gbdk
LCC = $(GBDK_HOME)/bin/lcc

BIN = link-test.gb

all: $(BIN)

$(BIN): main.c
	$(LCC) -o $@ $<

clean:
	rm -f *.o *.lst *.map *.gb *.rel *.cdb *.ihx *.lnk *.sym *.asm *.noi *.rst
