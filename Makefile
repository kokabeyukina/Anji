# compile with $make
# run with $make run
# remove exe with $make clean

CC = gcc
CFLAGS = -Wall -Wextra
IPATH = -I/usr/include/opencc -I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include
LDLIBS = -lopencc -lglib-2.0 -licui18n -licuuc -licudata

TARGET = anji
BUILD_DIR = objs

# Find all .c files and derive their corresponding .o paths in the objs/ directory
SRC = $(wildcard *.c)
OBJ = $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRC))

# Default target
all: $(TARGET)

run: $(TARGET)
	./$(TARGET) "如果这是(一个)无法使用的句子，那Tyler就是条狗。对不对？"

# Link the final target from all object files
$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDLIBS)

# Compile individual .c files into .o files inside objs/
$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(IPATH) $(CFLAGS) -c $< -o $@

# Create the objs directory automatically if it doesn't exist
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
