CC = gcc
CFLAGS = -Wall -g

TARGET = user
OBJDIR = objects

SOURCES = client_main.c net.c ds_client.c parser.c commands.c validation.c peer_server.c
OBJECTS = $(addprefix $(OBJDIR)/, $(SOURCES:.c=.o))
HEADERS = net.h ds_client.h protocol.h client_main.h commands.h messages.h parser.h validation.h peer_server.h

TESTS = tests/test_api tests/test_validation tests/test_net

# Override with e.g. make run PEERPORT=58001 DSIP=127.0.0.1 DSPORT=58999 (DS defaults to the program's own)
PEERPORT ?= 58000

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

# Crude but adequate at this size: rebuild every object if any header changes.
# OBJDIR is an order-only prerequisite (after the |) so that writing a file into
# the directory, which updates its timestamp, does not force a rebuild.
$(OBJDIR)/%.o: %.c $(HEADERS) | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $(OBJDIR)

# The test binaries link only the modules they exercise, not the whole program
tests/test_api: tests/test_api.c ds_client.c net.c validation.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_api.c ds_client.c net.c validation.c

tests/test_validation: tests/test_validation.c validation.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_validation.c validation.c

tests/test_net: tests/test_net.c net.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ tests/test_net.c net.c

test: $(TESTS)
	./tests/test_api
	./tests/test_validation
	./tests/test_net

run: $(TARGET)
	./$(TARGET) -m $(PEERPORT) $(if $(DSIP),-n $(DSIP)) $(if $(DSPORT),-p $(DSPORT))

clean:
	rm -rf $(OBJDIR) $(TARGET) $(TESTS)

.PHONY: all test run clean
