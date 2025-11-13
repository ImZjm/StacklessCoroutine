# 项目文件清单

## 📂 完整文件列表

```
task/
├── coroutine.h          # 核心协程宏定义（~50行）
├── simple.c             # 简化版示例（仅 task1 + task2）
├── main.c               # 完整版示例（task1 + task2 + task3 + 调度器）
├── Makefile             # 构建脚本
├── test.sh              # 自动化测试脚本
├── README.md            # 详细文档（7.6KB）
├── QUICKSTART.md        # 快速开始指南（6.3KB）
├── PRINCIPLE.md         # 原理详解（10.2KB）
└── INDEX.md             # 本文件 - 项目总览
```

## 🎯 文件说明

### 核心实现文件

#### `coroutine.h` (1.1KB)
- **作用**: 协程宏定义，整个方案的核心
- **内容**: 
  - `coroutine_t` 结构体（8字节）
  - `co_init()`, `co_begin()`, `co_end()` 宏
  - `co_yield()`, `co_wait()` 宏
  - `co_is_finished()` 宏
- **技术**: Duff's Device + `__LINE__` 宏
- **特点**: 纯 C99，无依赖，可单独使用

### 示例程序

#### `simple.c` (3.3KB) ⭐ 推荐新手阅读
- **作用**: 简化版示例，只实现题目要求的 task1 和 task2
- **包含**:
  - Task1: 监控 `/tmp/a.txt` 和 `/tmp/b.txt` 文件大小变化
  - Task2: 随机延迟 N 秒后打印
  - 简单的轮询调度器（直接在 main 中）
- **编译**: `gcc -o simple simple.c`
- **优点**: 代码简洁，易于理解，适合学习

#### `main.c` (5.8KB)
- **作用**: 完整版示例，展示框架的通用性和扩展性
- **包含**:
  - Task1: 文件监控（同 simple.c）
  - Task2: 延迟打印（同 simple.c）
  - Task3: 计数器任务（额外演示）
  - 通用调度器（支持最多 16 个任务）
- **编译**: `make` 或 `gcc -o main main.c`
- **优点**: 展示如何轻松扩展到多个任务

### 构建和测试

#### `Makefile` (0.4KB)
- **目标**:
  - `make` 或 `make all` - 编译 main
  - `make clean` - 清理编译产物
  - `make prepare` - 准备测试文件
  - `make run` - 编译、准备并运行
- **编译选项**: `-Wall -Wextra -std=c99 -O2`

#### `test.sh` (1.0KB)
- **作用**: 自动化测试脚本
- **流程**:
  1. 准备测试文件（清空 `/tmp/a.txt` 和 `/tmp/b.txt`）
  2. 后台启动程序
  3. 等待 3 秒，写入 `/tmp/a.txt`
  4. 等待 3 秒，写入 `/tmp/b.txt`
  5. 等待程序结束
- **使用**: `chmod +x test.sh && ./test.sh`

### 文档

#### `README.md` (7.6KB) 📘 主文档
- **内容**:
  - 题目要求
  - 解决方案概述
  - 核心原理简介
  - 编译运行指南
  - 核心特性
  - 技术细节（局部变量、switch 限制等）
  - 调度策略
  - 参考资料
  - 优势对比
- **适合**: 全面了解项目

#### `QUICKSTART.md` (6.3KB) 🚀 新手指南
- **内容**:
  - 文件说明
  - 快速运行步骤
  - 预期输出
  - 如何添加新任务（手把手教学）
  - 常见问题 FAQ
  - 核心优势总结
- **适合**: 快速上手使用

#### `PRINCIPLE.md` (10.2KB) 🔬 原理深度解析
- **内容**:
  - 核心问题分析
  - 技术原理（Duff's Device、`__LINE__`）
  - 执行流程图
  - 宏展开详解
  - 调度器工作原理
  - 内存分析
  - 局部变量丢失原因
  - 性能分析
- **适合**: 深入理解技术细节

#### `INDEX.md` (本文件)
- **作用**: 项目导航和文件清单

## 🚀 快速开始

### 1️⃣ 最快速度体验

```bash
gcc -o simple simple.c
touch /tmp/a.txt /tmp/b.txt
> /tmp/a.txt
> /tmp/b.txt
./simple
```

然后在另一个终端：
```bash
echo "x" > /tmp/a.txt
echo "x" > /tmp/b.txt
```

### 2️⃣ 自动化测试

```bash
make
chmod +x test.sh
./test.sh
```

### 3️⃣ 学习路径建议

```
新手推荐路径:
1. QUICKSTART.md  → 快速了解如何使用
2. simple.c       → 阅读简化版代码
3. coroutine.h    → 理解宏定义
4. PRINCIPLE.md   → 深入原理（可选）

深度学习路径:
1. README.md      → 全面了解项目
2. PRINCIPLE.md   → 深入技术原理
3. coroutine.h    → 研究实现细节
4. main.c         → 学习扩展方法
```

## 📊 代码行数统计

| 文件 | 行数 | 说明 |
|------|-----|------|
| `coroutine.h` | ~50 | 核心实现 |
| `simple.c` | ~130 | 简化示例 |
| `main.c` | ~230 | 完整示例 |
| `test.sh` | ~50 | 测试脚本 |
| **总计** | **~460** | **纯代码** |

文档总计约 **24KB**，包含详细说明和示例。

## 🎯 核心技术栈

- **语言**: C99 标准
- **编译器**: GCC (支持 `__LINE__` 宏)
- **平台**: Linux/macOS/POSIX 兼容系统
- **依赖**: 
  - `<stdio.h>` - 标准 I/O
  - `<stdlib.h>` - 标准库
  - `<sys/stat.h>` - 文件状态
  - `<time.h>` - 时间函数
  - `<unistd.h>` - POSIX API

## ✅ 满足题目要求检查表

- [x] 单线程实现
- [x] 不使用多线程
- [x] 不使用多进程
- [x] 不使用 setjmp/longjmp
- [x] 不使用栈切换
- [x] 纯 C 语言（可使用 GCC 扩展）
- [x] 实现 task1（文件监控）
- [x] 实现 task2（延迟打印）
- [x] 两个任务同时运行
- [x] 代码通用化（易于扩展）

## 🏆 项目亮点

1. **极致简洁**: 核心实现仅 50 行
2. **内存高效**: 每个协程仅 8 字节开销
3. **高度可移植**: 纯 C99 标准
4. **易于扩展**: 添加新任务只需几行代码
5. **完善文档**: 3 个文档共 24KB，涵盖使用和原理
6. **自动化测试**: 一键运行完整测试流程

## 🔗 参考资料

- [Simon Tatham - Coroutines in C](https://www.chiark.greenend.org.uk/~sgtatham/coroutines.html)
- [Adam Dunkels - Protothreads](https://dunkels.com/adam/pt/)
- [Duff's Device - Wikipedia](https://en.wikipedia.org/wiki/Duff%27s_device)
- [Russ Cox - On Duff's Device](https://research.swtch.com/duff)

## 📝 版本信息

- **版本**: 1.0
- **日期**: 2025年11月
- **作者**: AI 辅助实现
- **许可**: 教育用途，自由使用和修改

## 🎓 适用场景

这个实现特别适合：
- ✅ 嵌入式系统（内存受限）
- ✅ 事件驱动编程
- ✅ 状态机实现
- ✅ 协议处理
- ✅ 教学示例
- ✅ 面试题解答

## 🤝 后续改进方向

可能的扩展：
1. 添加协程优先级
2. 支持协程间通信（消息队列）
3. 实现协程池
4. 添加超时机制
5. 支持嵌套协程（spawn）
6. 移植到 Windows 平台

---

**Happy Coding! 🚀**

如有问题，请参考对应的文档文件。
