# 红黑树与英汉词典

山东大学计算机科学与技术学院智能系统综合实践课程项目。项目以红黑树为基础，实现红黑树 ADT、关联式 `map`、操作过程演示，以及一个使用自定义 `map` 的英汉词典。

## 项目功能

- **红黑树 ADT**：在 `gyx` 命名空间中提供有序、唯一键值的红黑树，支持迭代器遍历、查找、插入、删除、边界查询、清空和树间合并。
- **`map`**：以项目自己的红黑树为底层结构，提供键值映射、下标访问、插入、查找、删除、边界查询和合并等操作。
- **红黑树演示**：本机网页展示插入、删除、查找的操作步骤和修复过程，并提供修复案例面板。
- **独立操作演示**：`operation_demo/` 使用 Node.js 服务连接预编译的红黑树程序，在网页中逐步展示插入和删除操作。
- **步骤 JSON 接口**：命令行接收插入、删除和查看命令，将每一步树快照写成 JSON Lines。
- **英汉词典**：通过 `gyx::map` 管理单词和释义，支持增删查改、展示、导入、保存和合并。

## 目录结构

| 路径 | 内容 |
| --- | --- |
| `include/` | 项目容器库头文件，包括红黑树、`map`、迭代器及其依赖的基础组件。 |
| `test/` | 红黑树、红黑树合并、`map` 和 `map` 合并的独立测试程序。 |
| `demo/` | 红黑树本地网页演示、HTTP 服务、案例数据和演示专用红黑树副本。 |
| `operation_demo/` | 另一套红黑树操作网页演示，包含 Express 服务、前端页面和 Node.js 依赖清单；服务复用 `internal_interface/` 中的命令行程序。 |
| `internal_interface/` | 红黑树逐步 JSON 输出命令行程序及其专用实现副本。 |
| `dictionary/` | 英汉词典程序、数据文件和 MinGW 编译脚本。 |
| `third_party/cpp-httplib/` | 网页演示本地 HTTP 服务所用的 header-only `cpp-httplib` 及其许可证。 |

演示和 JSON 接口各自带有步骤追踪逻辑的红黑树副本，不会修改或依赖改写公共实现 `include/red_black_tree.hpp`。

## 环境与构建

项目脚本面向 Windows PowerShell 和 MinGW-w64 `g++`，要求编译器在 `PATH` 中。容器测试和词典使用 C++17；网页演示服务也通过 MinGW 编译。演示所需的 `cpp-httplib` 已包含在仓库中。

### 编译并运行测试

在仓库根目录分别编译、运行测试。例如：

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic .\test\test_rb_tree.cpp -o .\test\test_rb_tree.exe
.\test\test_rb_tree.exe

g++ -std=c++17 -Wall -Wextra -pedantic .\test\test_rbt_merge.cpp -o .\test\test_rbt_merge.exe
.\test\test_rbt_merge.exe

g++ -std=c++17 -Wall -Wextra -pedantic .\test\test_map.cpp -o .\test\test_map.exe
.\test\test_map.exe

g++ -std=c++17 -Wall -Wextra -pedantic .\test\test_map_merge.cpp -o .\test\test_map_merge.exe
.\test\test_map_merge.exe
```

### 红黑树网页演示

从仓库根目录启动：

```powershell
.\demo\run.ps1
```

然后访问 <http://127.0.0.1:8765>。脚本会编译并以前台方式启动本地服务；使用完毕后按 `Ctrl+C` 退出。页面中的普通操作会播放搜索、结构变化和修复步骤；操作案例会先展示初始树，再按设定间隔播放。

更多接口和文件细节见 [`demo/README.md`](demo/README.md)。

### 步骤 JSON 命令行接口

```powershell
.\internal_interface\build.ps1
.\internal_interface\internal_demo.exe
```

支持 `insert <整数>`、`erase <整数>`、`show` 和 `quit`。每条有效命令会更新 `internal_interface/tree.json`，文件内容为一条 JSON 对象一行；插入和删除包含步骤事件及最终完成事件，`show` 输出当前整棵树。

详细说明见 [`internal_interface/README.md`](internal_interface/README.md)。

### 独立操作演示

`operation_demo/` 是一套独立于 `demo/` 的网页演示。它通过 Express 提供前端页面和 HTTP 接口，并启动 `internal_interface/` 中的 `internal_demo.exe`；用户可提交整数插入或删除，服务将树的逐步 JSON 快照交给网页绘制。页面还提供重新加载树状态的操作。

运行需要 Node.js 18 或更高版本和 npm。在仓库根目录执行：

```powershell
cd .\operation_demo
npm install
npm start
```

然后访问 <http://localhost:3000>。服务启动的命令行程序是 [`internal_demo.exe`](internal_interface/internal_demo.exe)，并从 `internal_interface/tree.json` 读取操作步骤；如果需要重新编译该程序，请在仓库根目录运行 `.\internal_interface\build.ps1`。`operation_demo/package.json` 声明了 Express 依赖和启动脚本；`tree.json` 是自动生成的运行数据文件，不需要手动编辑。

### 英汉词典

```powershell
.\dictionary\build.ps1
.\dictionary\dictionary.exe
```

程序提供添加、删除、查询、修改释义、展示、导入、保存和合并功能。默认数据文件为 `dictionary/dictionary.txt`，合并时读取 `dictionary/other.txt`。程序从 `dictionary` 目录启动时按相对路径读写这些数据文件。

## 贡献者

- [gyx114 (Yuxuan Guan)](https://github.com/gyx114/)：实现红黑树以及 `map`，实现基本步骤演示以及内部树结构接口暴露。
- [Silasljy (Li Jinyou)](https://github.com/Silasljy)：实现字典的设计。
- [Lza-114514](https://github.com/Lza-114514)：实现基于暴露接口的红黑树基本操作演示。
