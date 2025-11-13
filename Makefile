CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
TARGET = main

all: $(TARGET)

$(TARGET): main.c coroutine.h
	$(CC) $(CFLAGS) -o $(TARGET) main.c

clean:
	rm -f $(TARGET)

# 准备测试环境
prepare:
	@mkdir -p tmp
	@touch tmp/a.txt tmp/b.txt
	@> tmp/a.txt
	@> tmp/b.txt
	@echo "测试文件已准备: tmp/a.txt 和 tmp/b.txt (都是0字节)"

# 运行程序
run: $(TARGET) prepare
	./$(TARGET)

.PHONY: all clean prepare run
