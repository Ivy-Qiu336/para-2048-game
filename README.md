Merge2048（2048 像素公园）使用说明

本项目是 Windows 桌面 2048 游戏，包含经典模式、固定棋盘挑战、存档、排行榜，以及撤销、提示、主题更换和音频等扩展功能。

一、开发环境

操作系统：Windows 11
编程语言：C++11
编译器：Visual Studio 2026
CMake 生成器：Visual Studio 18 2026
构建架构：Win32（x86）
构建类型：Debug / Release，正式运行包使用 Release

注：Win32 生成的 32 位程序可以在 64 位 Windows 上运行。不要选择 x64，本项目使用的引擎预编译库按 Win32 配置。

二、依赖版本

游戏引擎：cocos2d-x 3.17.2
构建工具：CMake 3.16 或兼容的更新版本，本机实际构建使用 CMake 4.3.1
引擎准备脚本：Python 2.7，仅在需要运行官方 download-deps.py 下载引擎依赖时使用
运行依赖：随 EXE 一起提供的 DLL、Resources/audio 中的 5 个 MP3，以及必要时安装的 Microsoft Visual C++ 2012 x86 运行库
界面字体：Windows 系统字体 Microsoft YaHei（微软雅黑）

注：Python 2.7 不参与游戏代码编译和游戏运行，不需要把 Python 2.7 永久加入 PATH；需要运行旧脚本时，可以直接使用 Python 2.7 的完整路径。

三、准备引擎

1. 获取 cocos2d-x 3.17.2 完整 SDK，解压到自定义目录。
2. SDK 根目录应同时包含以下文件或目录：

   cocos/cocos2d.h
   external/CMakeLists.txt
   cmake/Modules/CocosBuildSet.cmake
   licenses/

3. 如果是依赖尚未准备好的官方源码包，打开 cmd，进入引擎根目录，执行：

```bat
C:\Python27\python.exe download-deps.py
git submodule update --init
```

   Python 路径按本机实际位置填写。如果下载的完整 SDK 已经包含所需 external 依赖，则不必重复下载。
4. 引擎 SDK 放在游戏源码目录之外，不需要复制进源码仓库。

四、构建步骤

方式一：使用 CMake GUI

1. 打开 CMake GUI。
2. Where is the source code：选择本 README 所在的游戏源码目录。
3. Where to build the binaries：选择源码目录下新建的 build 文件夹。
4. 点击 Add Entry，添加一个 Path 类型的缓存变量：

   变量名：COCOS2DX_ROOT_PATH
   变量值：本机 cocos2d-x 3.17.2 根目录

5. 点击 Configure，选择 Visual Studio 18 2026 生成器，平台选择 Win32。
6. Configure 无报错后，点击 Generate。
7. 点击 Open Project，在 Visual Studio 中打开生成的解决方案。
8. 配置选择 Release，平台选择 Win32；将 Merge2048 设为启动项目并生成。
9. 正式程序生成在：

   build/bin/Merge2048/Release/Merge2048.exe

方式二：使用 PowerShell

1. 在本 README 所在目录打开 PowerShell。
2. 将下面的 SDK 路径改成本机实际位置，然后依次执行：

```powershell
$sdk = 'D:/paradium-2048-game/sdk/cocos2d-x-3.17.2'
cmake -S . -B build -G 'Visual Studio 18 2026' -A Win32 "-DCOCOS2DX_ROOT_PATH=$sdk"
cmake --build build --config Release --target Merge2048
```

注：生成器名称应与本机安装的 Visual Studio 版本对应。若使用其他受支持的 Visual Studio，需要同时修改生成器名称。如果 CMake 提示 SDK 不完整或版本不符，应检查 COCOS2DX_ROOT_PATH，而不是改用其他引擎版本。若旧版 SDK 工具报告路径错误，可把源码与 SDK 分别复制到较短的纯英文目录，再删除旧的本机构建目录并重新配置。

五、启动方式

方式一：直接运行随提交材料提供的正式版

在本 README 所在目录的上一级，进入：

```text
02_可执行程序运行包/Merge2048/Merge2048.exe
```

双击 Merge2048.exe 即可启动。请保留 Merge2048 文件夹中的 DLL、Resources 和 licenses，不要只把 EXE 单独复制到其他位置。

方式二：运行自己构建的正式版

在 PowerShell 中，从本 README 所在目录执行：

```powershell
& '.\build\bin\Merge2048\Release\Merge2048.exe'
```

也可以在资源管理器中进入 build/bin/Merge2048/Release，双击 Merge2048.exe。

首次运行注意事项：

1. 若提示缺少 msvcr110.dll，可安装提交材料“03_环境依赖”中的 vcredist_x86_2012.exe，或按分发说明保留运行目录中的对应 DLL。
2. 若游戏能够启动但没有声音，检查 EXE 所在目录下是否存在 Resources/audio，以及游戏右上角的声音开关是否打开。
3. 运行程序需要的 DLL 和 Resources 必须与 EXE 保持现有相对位置。

六、操作说明

主菜单：

开始经典模式：新开一局经典游戏，会覆盖上一次未结束的经典存档。
继续上次游戏：恢复已保存的经典棋盘、分数和随机状态；没有存档时不可恢复。
挑战 1 / 挑战 2：进入固定棋盘、固定目标及步数上限的挑战。
排行榜：查看已经结算的经典模式成绩，每页 8 条。
积分兑换：查看积分余额、解锁或切换皮肤。
声音开 / 关：打开或关闭背景音乐和音效。

键盘和鼠标操作：

| 操作 | 功能 |
| --- | --- |
| 方向键 / W A S D | 向对应方向移动方块 |
| 鼠标在棋盘上拖动 | 按拖动方向移动方块 |
| Z | 撤销最近一次有效移动 |
| H | 给出一个合法的建议方向 |
| Enter | 在结果页继续或重新挑战 |
| Esc | 返回主菜单 |
| 点击菜单按钮 | 开始、继续、切换页面或执行对应操作 |

七、游戏规则和存档说明

经典模式：

1. 使用 4×4 棋盘，开局随机生成两个方块。
2. 相同数字碰撞后合并，得分增加本步所有新合成方块的数值之和。
3. 一个方块在同一步内最多参与一次合并；无效移动不加分，也不生成新方块。
4. 有效移动后在随机空位生成一个方块，数值为 2 的概率为 90%，为 4 的概率为 10%。
5. 首次合出 2048 时显示提示，仍可继续游戏。
6. 棋盘填满且四个方向都无法移动时结算。自然结束的经典成绩进入本地排行榜，主动放弃或未完成的对局不入榜。

固定棋盘挑战：

1. 提供两组固定初盘；挑战 1 的目标是在 3 步内合出 8，挑战 2 的目标是在 4 步内合出 32。
2. 挑战中不生成新的随机方块，只有有效移动才消耗步数。
3. 达到目标即成功；未达目标且耗尽步数则失败。最后一步达到目标也算成功。
4. 相同操作序列会得到相同结果。挑战结果不进入经典模式排行榜。

撤销和提示：

1. Z 只撤销一级，恢复上一步的棋盘、分数、挑战步数和随机状态；撤销后须再进行一次有效移动，才能再次撤销。
2. 重开、恢复存档和结算后清除撤销资格；已经结算的对局不能通过撤销重复获得积分。
3. H 在挑战中优先搜索剩余步数内的获胜路径；经典模式或找不到获胜路径时，按合并得分和空位数推荐方向。提示不会改变棋盘、分数或随机状态，也不保证经典模式一定获胜。

积分和皮肤：

1. 经典对局自然结束或挑战结束后，按本局得分结算一次积分。
2. 5000 积分可解锁“落日莓果”皮肤，解锁后可免费切换两种配色。
3. 兑换成功时播放兑换音效并显示提示。

存档位置：

```text
%LOCALAPPDATA%\Merge2048\puzzle2048-v1.dat
```

经典存档、排行榜、积分和皮肤保存在同一文件中。文件内部格式为 V2，读取兼容旧版 V1。需要重置本地记录时，请先关闭游戏，再自行备份和处理此文件；不要把个人游戏存档上传到 GitHub。

八、规则测试

在具备 C++ 编译器和 CMake 的环境中，从本 README 所在目录执行：

```powershell
cmake -S . -B build-rules -DPUZZLE2048_BUILD_GUI=OFF
cmake --build build-rules --config Release
ctest --test-dir build-rules -C Release --output-on-failure
```

规则测试不需要 cocos2d-x，覆盖四向合并、挑战成功/失败、经典存档与恢复、2048 后继续、终局入榜、撤销、提示、积分兑换和损坏存档恢复。

九、附带的 Windows 体验版源码

platform/win32/Portable.cpp 提供 Windows GDI 和 MCI 体验版源码，与正式版复用规则和 GameView。当前提交材料没有附带 PixelPark2048.exe；课程正式验收程序仍为 Cocos 版 Merge2048.exe。

如需自行编译体验版，可在安装 MinGW-w64 后，从本 README 所在目录执行：

```powershell
g++ -std=c++11 -O2 -IClasses -municode -mwindows -static -s Classes/rules/Board.cpp Classes/rules/Game.cpp Classes/rules/Storage.cpp Classes/rules/Hint.cpp Classes/ui/Actions.cpp Classes/ui/GameView.cpp Classes/ui/PixelArt.cpp platform/win32/Portable.cpp -lgdi32 -lwinmm -lshell32 -o PixelPark2048.exe
```