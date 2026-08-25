DDPG = ddpg

IDIR =-Iinc -I$(DDPG)/src/mlpc -I$(DDPG)/src/ddpgc
CC=gcc -O3
CFLAGS=$(IDIR)

OUT_DIR = bin
ODIR = obj
SDIR = src

LIBS=$(DDPG)/lib/mlpc.a $(DDPG)/lib/ddpgc.a -lm

#
# Build for Windows
#
ifeq ($(WINDOWS),1)
CFLAGS += -DWINDOWS_BUILD
endif

_OBJ = main.o environment.o decision_tree.o
OBJ = $(patsubst %,$(ODIR)/%,$(_OBJ))

OBJ += $(DDPG)/build/mlpc/*.o

$(ODIR)/%.o: $(SDIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(OUT_DIR)/lgrl-test: $(OBJ)
	$(CC) -Wall -o $@ $^ $(CFLAGS) $(LIBS)

.PHONY: clean

clean:
	rm -f $(ODIR)/*.o *~ core $(INCDIR)/*~ 
