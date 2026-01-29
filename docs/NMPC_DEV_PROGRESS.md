# NMPC 开发阶段总结（v1.16.1 分支 nmpc-dev）

本文记录当前开发阶段已解决的问题、采取的方案与验证方式，便于后续迭代。

## 概览
- 基线版本：PX4 v1.16.1（新建分支 `nmpc-dev`）。
- 远端与子模块：切换为 SSH 拉取，递归初始化子模块，清理残留。
- 示例模块：新增 `src/examples/nmpc_demo`，集成编译并在 SITL 中验证。
- 仿真环境：Gazebo Classic（iris）SITL 启动验证通过。

## 问题与解决方案

### 1) 子模块 HTTPS 超时，无法完整初始化
- 问题：在网络限制场景下，子模块通过 HTTPS（443）拉取超时，影响递归初始化与构建（例如 Micro-CDR、Micro-XRCE-DDS-Client 的依赖）。
- 解决：
  - Git 全局 URL 重写为 SSH：
    ```bash
    git config --global url.ssh://git@github.com/.insteadof https://github.com/
    git config --global url.ssh://git@gitlab.com/.insteadof https://gitlab.com/
    ssh-keyscan -H github.com >> ~/.ssh/known_hosts
    ssh-keyscan -H gitlab.com >> ~/.ssh/known_hosts
    ```
  - 将仓库 `.gitmodules` 中的子模块 URL 统一改为 SSH，并 `git submodule sync --recursive`。
  - 递归更新子模块：
    ```bash
    git submodule update --init --recursive --jobs 4
    ```
  - 清理异常残留（如 `libevents` 未跟踪目录等），确保超级工程干净。

### 2) 新示例模块 `nmpc_demo` 的参数宏编译错误
- 问题：初版将 `PARAM_DEFINE_INT32(NMPC_EN, 0)` 放在 C++ 源文件，导致编译期报错（参数宏期望在 C 源/特定上下文中定义，且需要合适的可见性预处理）。
- 尝试方案：
  - 将参数定义移入独立 C 源文件并纳入编译，仍出现宏展开与包含顺序相关报错。
- 解决：
  - 为保持当前节奏，暂时移除参数依赖，改为“最小可运行”示例：
    - 保留 `ScheduledWorkItem` 循环与 `vehicle_local_position` 订阅；
    - 模块启动后直接在有新数据时打印位置信息（50 Hz 调度）。
  - 后续再用 `ModuleParams + DEFINE_PARAMETERS` 与 `module.yaml` 按规范回引参数。

### 3) 使示例模块参与 SITL 构建
- 变更：
  - 新增目录与文件：
    - `src/examples/nmpc_demo/CMakeLists.txt`
    - `src/examples/nmpc_demo/nmpc_demo.cpp`
    - `src/examples/nmpc_demo/Kconfig`
  - 在 SITL 默认板启用示例（确保内置）：
    - 修改 [boards/px4/sitl/default.px4board](../boards/px4/sitl/default.px4board) 增加 `CONFIG_EXAMPLES_NMPC_DEMO=y`。
- 结果：
  - 构建 `px4_sitl_default` 时生成并链接 `libexamples__nmpc_demo.a`，模块随固件打包。

### 4) Gazebo Classic SITL 启动与验证
- 构建并启动：
  ```bash
  cd /home/idris/PX4-Autopilot
  make px4_sitl_default gazebo-classic_iris
  ```
  - PX4 与 `gzserver` 正常运行，日志提示 Ready for takeoff。
- 后台运行（便于另开终端测试）：
  ```bash
  nohup make px4_sitl_default gazebo-classic_iris > /tmp/px4_sitl_run.log 2>&1 &
  tail -f /tmp/px4_sitl_run.log
  ```
- MAVLink Shell 依赖：安装 `pymavlink`（已安装）。
  ```bash
  python3 -m pip install --user pymavlink
  ```
- 连接 Shell 的几种方式（可二选一）：
  - 监听 PX4 onboard 上行链路：
    ```bash
    cd /home/idris/PX4-Autopilot
    python3 Tools/mavlink_shell.py udpin:0.0.0.0:14540
    # 进入 shell 后执行：
    nmpc_demo start
    ```
  - 直连 PX4 onboard 监听口：
    ```bash
    cd /home/idris/PX4-Autopilot
    python3 Tools/mavlink_shell.py udpout:127.0.0.1:14580
    # 进入 shell 后执行：
    nmpc_demo start
    ```
- 期望输出：出现周期性的本地坐标打印：`[nmpc_demo] x=.. y=.. z=..`。

## 变更清单（关键文件）
- 新增：
  - [src/examples/nmpc_demo/CMakeLists.txt](../src/examples/nmpc_demo/CMakeLists.txt)
  - [src/examples/nmpc_demo/nmpc_demo.cpp](../src/examples/nmpc_demo/nmpc_demo.cpp)
  - [src/examples/nmpc_demo/Kconfig](../src/examples/nmpc_demo/Kconfig)
- 修改：
  - [boards/px4/sitl/default.px4board](../boards/px4/sitl/default.px4board)（启用 `CONFIG_EXAMPLES_NMPC_DEMO=y`）

## 下一步计划
- 参数回引：使用 `ModuleParams + DEFINE_PARAMETERS` 与 `module.yaml` 定义 `NMPC_EN` 等参数，恢复开关式运行。
- 使用文档：在 `src/examples/nmpc_demo/` 增加 README，记录启动、参数与验证方法。
- 自动化验证：添加简单的 SITL 启动脚本或 CI 片段，自动运行与抓取关键日志。
