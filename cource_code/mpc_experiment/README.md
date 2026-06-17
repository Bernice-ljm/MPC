# 项目说明

本项目用于“隐私计算与数据合规”课程的实验教学。学生需要在现有框架基础上补充相应代码以完成实验任务。

## 1. 编译方法

本项目需要在Linux系统下编译运行，项目无需更改任何代码即可正常编译。在项目根目录执行：

```bash
mkdir -p build
cd build
cmake ..
make -j
```

编译产物默认生成在 `build/` 目录下。

## 2. 运行方法

可执行程序位于 `build/` 目录中，通常需要多方进程配合运行。推荐通过脚本 `run_test.sh` 启动：

```bash
./run_test.sh <可执行程序名> <参与方个数>
```

例如：

```bash
./run_test.sh usage_net_io 2
```

脚本会根据参与方个数启动对应数量的进程。

本项目通过 CMake 生成以下可执行文件：

- `usage_net_io`：演示基于 NetIO 的两方通信示例。
- `usage_net_io_multi_party`：演示基于 NetIOMP 的多方通信示例。
- `usage_prg`：演示 PRG 伪随机生成器的基本用法。
- `usage_aes`：演示 AES 加解密的使用方法。
- `usage_ot`：演示基于 NetIO 的两方 OT 协议用法。
- `usage_hash`：演示哈希函数相关接口的基本用法。
- `checker1`：实验 1 的自动检查程序，用于验证在 `src/experiment1` 中补全代码后的正确性。
- `checker2`：实验 2 的自动检查程序，用于验证在 `src/experiment2` 中补全代码后的正确性。
- `checker3`：实验 3 的自动检查程序，用于验证在 `src/experiment3` 中补全代码后的正确性。

所有可执行文件均推荐通过 `run_test.sh` 启动。

具体示例：

```bash
# NetIO 两方通信示例
./run_test.sh usage_net_io 2

# NetIOMP 多方通信示例（假设 3 方）
./run_test.sh usage_net_io_multi_party 3

# PRG 示例（单进程，无真实网络交互，可设置为 1 方）
./run_test.sh usage_prg 1

# AES 示例（单进程，无真实网络交互，可设置为 1 方）
./run_test.sh usage_aes 1

# OT 两方示例
./run_test.sh usage_ot 2

# Hash 示例（单进程，无真实网络交互，可设置为 1 方）
./run_test.sh usage_hash 1

# 实验 1 检测程序（按照题目要求设置参与方个数为 2 方）
./run_test.sh checker1 2

# 实验 2 检测程序（按照题目要求设置参与方个数为不低于 3 方）
./run_test.sh checker2 3

# 实验 3 检测程序（按照题目要求设置参与方个数为 2 方）
./run_test.sh checker3 2
```

## 3. 代码结构说明

根目录结构如下：

- `src`：项目代码主体，包含课程实验与示例代码。
- `third_party`：使用的第三方库源码与构建配置。
- `build`：编译生成的中间文件与可执行程序（编译后产生）。
- `log`：存放运行时日志与输出文件（运行后产生）。
- `run_test.sh` / `package.sh`：实验运行脚本与打包脚本。
- `CMakeLists.txt`：项目构建配置文件。

`src` 目录结构如下：

- `experiment1`：实验 1 相关代码。
- `experiment2`：实验 2 相关代码。
- `experiment3`：实验 3 相关代码。
- `usage`：工具与密码学基础模块的使用示例代码。
- `utils`：实验用到的通用工具与网络通信封装。
- `config`：全局配置信息。

## 4. 实验任务说明

本课程实验共分为三个部分，学生需要在学习并理解相关知识，阅读实验已有的代码逻辑的基础上，在以下三个文件中实现核心实现代码，使得协议满足**正确性和半诚实安全性**：

- `src/experiment1/calculation.h`
- `src/experiment2/calculation.h`
- `src/experiment3/garbled_circuit.h`

在实现代码时请注意，不要修改已有的函数声明；可以自定义其它函数或类，但不要将修改存放在这三个文件之外。后续提交实验代码时，仅打包这三个文件（参见“实验代码打包”章节）。

学生在完成上述文件的代码补全后，可以利用对应的检查程序验证实现是否满足给定的功能要求：

- 使用 `checker1` 检查实验 1 中 `src/experiment1` 相关代码的正确性。
- 使用 `checker2` 检查实验 2 中 `src/experiment2` 相关代码的正确性。
- 使用 `checker3` 检查实验 3 中 `src/experiment3` 相关代码的正确性。

检查程序仅用于辅助验证功能正确性，通过检查程序并不能完全保证实现的安全性。因此在编写代码时，请勿以“通过检查程序”为目标。

---
### 实验1：加法分享与Beaver三元组（15分）

**主要内容与知识点：**
- 理解加法秘密分享（Additive Secret Sharing）
- 掌握 Beaver 三元组在加法秘密分享安全乘法中的作用

**需补全的代码：**
- `src/experiment1/calculation.h`：补全加法分享的加法运算、借助 Beaver 三元组进行乘法运算的相关函数

---
### 实验2：Shamir 秘密分享的计算和重构（20分）

**主要内容与知识点：**
- 学习 Shamir 秘密分享（Shamir Secret Sharing）
- 理解拉格朗日插值等数学工具

**需补全的代码：**
- `src/experiment2/calculation.h`：补全 Shamir 分享重构、加法与乘法运算相关函数

---
### 实验3：姚氏混淆电路（25分）

**主要内容与知识点：**
- 学习混淆电路协议的基本原理以及优化方法
- 掌握生成、发送与执行混淆电路的安全实现方法

**需补全的代码：**
- `src/experiment3/garbled_circuit.h`：补全混淆电路的生成、标签分发、执行等相关函数

---
### 实验报告要求

每个实验都需要撰写一份实验报告，最终将三份报告合并为一个 PDF 文件提交，命名为 学号-姓名-实验报告.pdf。

实验报告内容如下：

- 实验目标与实验原理：说明实验要解决的问题、核心目标与背景知识。
- 实验过程与结果：给出测试运行截图或日志，分析结果是否符合预期。
- 协议流程说明：结合实验代码或伪代码，说明协议运行流程，论证协议的正确性与安全性，必要时可结合图片辅助说明。
- 在实验3中，如果使用了姚氏混淆电路的优化方案（包括标识置换，freeXOR，......），请在实验报告中一并说明。




## 5. 实验代码打包

学生可以通过运行根目录下的打包脚本完成实验代码打包，学号与姓名可在脚本内更改：

```bash
./package.sh
```

如果脚本运行失败，请先安装相关工具包：

```bash
sudo apt update
sudo apt install zip unzip
```

若仍无法运行脚本，可手动打包。手动打包要求如下：

- 压缩包命名：`学号-姓名-代码.zip`，例如 `22325799-张三-代码.zip`
- 压缩包内容：包含以下三个文件，压缩包内的文件层级结构如下，勿包含其它文件：

```
学号-姓名-代码.zip
├── src
│   ├── experiment1
│   │   └── calculation.h
│   ├── experiment2
│   │   └── calculation.h
│   └── experiment3
│       └── garbled_circuit.h
```


