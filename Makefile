# compile with $make
# run with $make run
# remove exe with $make clean

CC = gcc
CFLAGS = -Wall -Wextra
IPATH = -I/usr/include/opencc -I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include
LDLIBS = -lopencc -lglib-2.0 -licui18n -licuuc -licudata
DFLAGS = -MMD -MP

TARGET = anji
BUILD_DIR = objs
DEPS_DIR = deps

# Find all .c files and derive their corresponding .o paths in the objs/ directory and so on
SRC = $(wildcard *.c)
OBJ = $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRC))
DEP = $(patsubst %.c, $(DEPS_DIR)/%.d, $(SRC))

# Default target
all: $(TARGET)

run: $(TARGET)
	./$(TARGET) "这只是（一个）例句，你可以忽略其含义。仅仅是为了Test不同(的)标点<b>符号</b>吗？例句一【例句二】例句三test2、(test3)例句四「例句五」。"

frun: $(TARGET)
	./$(TARGET) <in >out

# Link the final target from all object files
$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDLIBS)

# Compile individual .c files into .o files inside objs/
# Make ignores timestamps for dependencies after "|"
$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR) $(DEPS_DIR)
	$(CC) $(IPATH) $(CFLAGS) $(DFLAGS) -MF $(DEPS_DIR)/$*.d -c $< -o $@

# Create the objs directory automatically if it doesn't exist
$(BUILD_DIR) $(DEPS_DIR):
	mkdir -p $@

# Adds header dependencies
-include $(DEP)

clean:
	rm -rf $(BUILD_DIR) $(DEPS_DIR) $(TARGET)
