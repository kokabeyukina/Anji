# compile with $make
# run with $make run
# remove exe with $make clean

CC = gcc
CFLAGS = -Wall -Wextra
IPATH = -I/usr/include/opencc -I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include
LDLIBS = -lopencc -lglib-2.0 -licui18n -licuuc -licudata -lcurl
DFLAGS = -MMD -MP
DEBUGFLAGS = -fsanitize=address -g

TARGET = anji
BUILD_DIR = objs
DEPS_DIR = deps

# Find all .c files and derive their corresponding .o paths in the objs/ directory and so on
SRC = $(wildcard *.c)
OBJ = $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRC))
DEP = $(patsubst %.c, $(DEPS_DIR)/%.d, $(SRC))

# Default target
all: $(TARGET)

pinyin_test: $(TARGET)
	./$(TARGET) "这就是例句，你可以忽略其含义。" "包含<b>加粗文本</b>的句子" "包含дaйфж特殊بلس字符çãô的句子？" " 以空格开头 " "hàn汉字(前后 )的de准确 pīn拼音?"

convert_test: $(TARGET)
	./$(TARGET) "繁體句子" "简体句子" "中文句子" "包含两种漢字的句子"

mao: $(TARGET)
	./$(TARGET) "毛泽东（1893年12月26日—1976年9月9日），字润之（原作咏芝，后改润芝），笔名子任，湖南湘潭人，伟大的马克思主义者，伟大的无产阶级革命家、战略家、理论家，中国共产党、中国人民解放军和中华人民共和国的主要缔造者和领导人。"

file: $(TARGET)
	./$(TARGET) --in --out

# Link the final target from all object files
$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDLIBS) 
#$(DEBUGFLAGS)

# Compile individual .c files into .o files inside objs/
# Make ignores timestamps for dependencies after "|"
$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR) $(DEPS_DIR)
	$(CC) $(IPATH) $(CFLAGS) $(DFLAGS) -MF $(DEPS_DIR)/$*.d -c $< -o $@ 
#$(DEBUGFLAGS)

# Create the objs directory automatically if it doesn't exist
$(BUILD_DIR) $(DEPS_DIR):
	mkdir -p $@

# Adds header dependencies
-include $(DEP)

clean:
	rm -rf $(BUILD_DIR) $(DEPS_DIR) $(TARGET)
