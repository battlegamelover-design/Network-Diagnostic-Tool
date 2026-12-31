CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wformat=2 -O2
DEBUG_CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wformat=2 -g -O1 -fsanitize=address,undefined

TARGET = network_diagnostic
DEBUG_TARGET = network_diagnostic_debug
SRC = network_diagnostic.c

.PHONY: all debug test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

debug: $(DEBUG_TARGET)

$(DEBUG_TARGET): $(SRC)
	$(CC) $(DEBUG_CFLAGS) $(SRC) -o $(DEBUG_TARGET)

test: $(DEBUG_TARGET)
	@set -e; \
	out=$$(printf '5\n' | ./$(DEBUG_TARGET)); \
	printf '%s\n' "$$out" | grep -q "Thank you for using Network Diagnostic Tool 2.0!"; \
	out=$$(printf '' | ./$(DEBUG_TARGET)); \
	printf '%s\n' "$$out" | grep -q "Input closed. Exiting safely."; \
	out=$$(printf '0\n6\nabc\n1abc\n\n   \n+1\n+5\n-1\n05\n1 2\n  5  \n' | ./$(DEBUG_TARGET)); \
	count=$$(printf '%s\n' "$$out" | grep -c "Invalid input!"); \
	test "$$count" -eq 11; \
	printf '%s\n' "$$out" | grep -q "Thank you for using Network Diagnostic Tool 2.0!"; \
	long_in=$$(printf '%0300d\n5\n' 0); \
	out=$$(printf '%s\n' "$$long_in" | ./$(DEBUG_TARGET)); \
	test "$$(printf '%s\n' "$$out" | grep -c 'Invalid input!')" -eq 1; \
	out=$$(printf '4\n5\n' | ./$(DEBUG_TARGET)); \
	printf '%s\n' "$$out" | grep -q "NETWORK INFORMATION"; \
	printf '%s\n' "$$out" | grep -q "127.0.0.1"; \
	out=$$(printf '2\n\n2\n   \n2\nlocalhost\n2\n  localhost  \n5\n' | ./$(DEBUG_TARGET)); \
	test "$$(printf '%s\n' "$$out" | grep -c 'Domain name cannot be empty.')" -eq 2; \
	test "$$(printf '%s\n' "$$out" | grep -c 'DNS lookup successful!')" -eq 2; \
	out=$$(printf '2\nnonexistent.invalid\n5\n' | ./$(DEBUG_TARGET) 2>&1); \
	err_line=$$(printf '%s\n' "$$out" | grep -n 'DNS lookup failed:' | cut -d: -f1); \
	bye_line=$$(printf '%s\n' "$$out" | grep -n 'Thank you for using' | cut -d: -f1); \
	test -n "$$err_line" && test -n "$$bye_line" && test "$$err_line" -lt "$$bye_line"; \
	echo "All offline smoke tests passed."

clean:
	rm -f $(TARGET) $(DEBUG_TARGET)
