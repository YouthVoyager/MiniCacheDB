# MiniCacheDB

![Language](https://img.shields.io/badge/language-C%2B%2B17-blue)
![Platform](https://img.shields.io/badge/platform-Linux-lightgrey)
![Build](https://img.shields.io/badge/build-CMake%20%2B%20Ninja-0f766e)
![Status](https://img.shields.io/badge/status-WIP-orange)

一个基于 `C++17 / Linux` 实现的轻量级高性能 KV 存储服务。

我做这个项目，不是想“复刻一个完整版 Redis”，而是想围绕校招/实习常见考察点，从零手写一个系统类项目，把下面这些能力真正落到代码里：

- Linux 网络编程
- I/O 多路复用与事件驱动
- 并发模型与线程协作
- 内存数据结构与缓存管理
- WAL / 快照 / 故障恢复
- 工程化构建、测试与基准压测

我希望把整体工作量控制在约 3 个月，做出一个能跑、能测、能讲、能持续迭代的单机 KV 服务。

## 项目背景

很多校招项目要么偏业务，要么只停留在“写了个聊天室 / Web 服务”。我更想做一个偏底层、能自然展开操作系统和网络话题的项目，所以开始写 `MiniCacheDB`：

- 从 socket、epoll、非阻塞 I/O 开始搭建服务端骨架
- 设计请求协议、连接管理和命令执行链路
- 在内存结构之上逐步加入持久化、TTL、淘汰和恢复机制
- 在工程上补齐日志、测试、Benchmark、Sanitizer 等基础设施

我希望它最后不只是一个“能运行的 Demo”，而是一个能让我在简历和面试里自然聊到 `OS / 网络 / 存储 / 并发 / 性能优化` 的项目。

## 项目目标

首期版本聚焦单机场景，优先做深基础能力，而不是盲目铺大功能面。

### 计划支持

- 基于 TCP 的 KV 服务
- 基本命令：`PING`、`GET`、`SET`、`DEL`
- 过期时间：`EXPIRE`、`TTL`
- 内存存储引擎
- WAL 持久化
- 快照与重启恢复
- 基础 Benchmark 与单元测试

### 首版暂不做

- 分布式一致性 / Raft
- 主从复制 / 集群分片
- 事务系统
- 复杂数据结构（List / Set / ZSet）
- SQL 或查询优化器一类的更重能力

## 当前进度

目前我先把工程骨架搭起来了，已经完成的内容主要是：

- [x] CMake 工程初始化
- [x] `C++17` 编译选项配置
- [x] `Clang + Ninja` 构建预设
- [x] TOML 配置加载与 CLI 覆盖
- [x] 统一日志初始化与封装
- [x] Phase 0 启动脚手架跑通
- [x] 基础 CTest 冒烟测试
- [ ] TCP Server 框架
- [ ] 事件循环与连接管理
- [ ] 协议解析
- [ ] 命令执行器
- [ ] 存储引擎
- [ ] 持久化与恢复
- [ ] 压测体系与性能报告

现在程序已经具备完整的启动链路：`CLI 解析 -> 配置加载 -> 配置校验 -> 日志初始化 -> App 启动`。下一步会优先补齐 TCP Server、事件循环和命令处理主链路。

## 核心关注点

我会重点把下面几类能力点做到代码里。

### 1. 网络与 I/O

- `socket` 编程
- 非阻塞 I/O
- `epoll` 事件循环
- 粘包 / 半包处理
- 连接生命周期管理
- 读写缓冲区设计

### 2. 并发与系统基础

- Reactor 模型
- 单线程事件循环 vs 多线程工作池
- 共享状态访问与锁竞争
- 定时任务与超时处理
- Linux 下的性能观测与问题定位

### 3. 存储与可靠性

- 内存索引结构设计
- `WAL` 追加写日志
- 快照落盘
- 崩溃恢复
- TTL 与淘汰策略

### 4. 工程化

- `CMake` 构建
- 单元测试
- Benchmark
- `ASan / UBSan`
- 代码风格和目录组织

## 预期架构

首版我会先采用单机、事件驱动、以内存为主并辅以磁盘持久化的方案。

```text
+---------+      +-------------------+      +------------------+
| Client  | ---> | TCP Server / I/O  | ---> | Command Parser   |
+---------+      | epoll event loop  |      +------------------+
                 +-------------------+                |
                                                     \|/
                                           +----------------------+
                                           | Command Executor     |
                                           +----------------------+
                                              |              |
                                              |              |
                                             \|/            \|/
                                   +----------------+   +----------------+
                                   | MemTable / TTL |   | WAL / Snapshot |
                                   +----------------+   +----------------+
                                              |              |
                                              +-------> Recovery
```

后面如果基础链路跑顺了，我再逐步引入更细的线程模型、后台刷盘、统计指标和更丰富的数据结构。

## 开发路线

每个阶段都尽量有能跑起来、能展示、能复盘的结果。

| 阶段 |  目标 |
| --- |  --- |
| Phase 0 |  完成工程初始化、日志、配置、基础脚手架 |
| Phase 1 |  搭建 TCP Server、epoll 事件循环、连接管理 |
| Phase 2 |  实现协议解析、命令分发、`GET/SET/DEL` 主链路 |
| Phase 3 |  加入 TTL、定时清理、基础并发模型 |
| Phase 4 |  实现 WAL、快照、重启恢复 |
| Phase 5 |  做压测、热点分析、性能优化 |
| Phase 6 |  完善测试、文档、项目总结与简历表达 |

## 目录规划

当前仓库已经整理成适合继续迭代的基础结构，后面会在这个骨架上继续往网络层和存储层扩展：

```text
MiniCacheDB/
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── conf/
│   └── minicachedb.toml
├── include/
│   └── minicachedb/
├── src/
│   ├── app/
│   ├── common/
│   ├── config/
│   ├── main.cpp
│   ├── server/
│   ├── net/
│   ├── protocol/
│   └── storage/
├── tests/
├── bench/
└── docs/
```

## 开发环境

- OS: Linux / WSL2
- Compiler: `clang++`
- Build System: `CMake 3.20+`
- Generator: `Ninja`
- Standard: `C++17`

仓库里已经配好了 `debug-clang` 和 `asan-clang` 两套预设，日常开发我会优先用 `debug-clang`，排查内存问题时切到 `asan-clang`。

## 构建与运行

```bash
cmake --preset debug-clang
cmake --build --preset build-debug-clang
./build/debug-clang/minicachedb
```

当前版本运行后的输出：

```text
[2026-03-20 23:29:46.312] [info] MiniCacheDB 0.1.0 starting up
[2026-03-20 23:29:46.312] [info] effective configuration: server=127.0.0.1:6380, log_level=info, log_console=true, log_file=<disabled>, data_dir=var
[2026-03-20 23:29:46.312] [info] server bootstrap placeholder prepared for 127.0.0.1:6380
[2026-03-20 23:29:46.312] [info] bootstrap ready
```

如果你想顺手验证 Sanitizer 版本：

```bash
cmake --preset asan-clang
cmake --build --preset build-asan-clang
ctest --test-dir build/asan-clang --output-on-failure
```

## 配置说明

当前版本使用 `TOML` 配置文件，默认会尝试读取 `./conf/minicachedb.toml`。如果文件不存在且你没有显式传 `--config`，程序会回退到内建默认值；如果显式指定了 `--config` 但文件缺失或格式错误，则启动失败。

示例配置如下：

```toml
[server]
bind_host = "127.0.0.1"
port = 6380

[logging]
level = "info"
console = true
file = ""

[storage]
data_dir = "var"
```

目前支持的字段只有：

- `server.bind_host`
- `server.port`
- `logging.level`
- `logging.console`
- `logging.file`
- `storage.data_dir`

命令行参数支持对关键配置做覆盖：

```bash
./build/debug-clang/minicachedb --config ./conf/minicachedb.toml --port 6390
./build/debug-clang/minicachedb --bind 0.0.0.0 --log-level debug --data-dir ./tmp/data
```

覆盖优先级固定为：

```text
内建默认值 < 配置文件 < CLI 参数
```

## 为什么这个项目适合校招

我希望这个项目最终不只是“把功能做出来”，还要能在面试里自然展开下面这些问题：

- 为什么选择 `epoll`，它和 `select/poll` 的差别是什么
- 连接很多时，线程模型怎么设计更合理
- WAL 为什么能提升可靠性，它和快照分别解决什么问题
- 崩溃恢复链路怎么设计
- 为什么某些优化能提升吞吐，但可能伤害尾延迟
- C++ 在系统项目里如何管理资源、对象生命周期和并发安全

对我来说，这个项目不只是为了堆代码量，也是一次系统性梳理底层知识、把很多零散概念真正写进代码的过程。

## Roadmap

- [x] 初始化工程骨架
- [ ] 实现基础服务端
- [ ] 完成请求协议与命令处理
- [ ] 引入内存存储结构
- [ ] 实现 TTL
- [ ] 实现 WAL
- [ ] 实现快照与恢复
- [ ] 增加测试覆盖
- [ ] 增加压测脚本与性能报告
- [ ] 输出设计文档与优化记录
