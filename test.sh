#!/bin/bash

# 测试脚本 - 自动触发文件变化来测试协程

echo "========== 协程测试脚本 =========="
echo ""

# 准备环境
echo "1. 准备测试文件..."
mkdir -p tmp
touch tmp/a.txt tmp/b.txt
> tmp/a.txt
> tmp/b.txt
echo "   ✓ tmp/a.txt 和 tmp/b.txt 已清空为 0 字节"
echo ""

# 启动主程序（后台运行）
echo "2. 启动协程程序..."
./main &
MAIN_PID=$!
echo "   ✓ 程序已启动 (PID: $MAIN_PID)"
echo ""

# 等待程序初始化
sleep 1

# 触发 a.txt 变化
echo "3. 等待 3 秒后触发 tmp/a.txt 变化..."
sleep 3
echo "x" > tmp/a.txt
echo "   ✓ 已写入 tmp/a.txt，task1 应该打印 'hello-a'"
echo ""

# 触发 b.txt 变化
echo "4. 等待 3 秒后触发 tmp/b.txt 变化..."
sleep 3
echo "x" > tmp/b.txt
echo "   ✓ 已写入 tmp/b.txt，task1 应该打印 'hello-b'"
echo ""

# 等待程序结束
echo "5. 等待所有任务完成..."
wait $MAIN_PID
echo ""
echo "========== 测试完成 =========="
echo ""
echo "清理测试文件: rm -rf tmp/"
