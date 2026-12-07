Merge2048 环境配置说明

一、环境清单

引擎：cocos2d-x 3.17.2
构建工具：CMake4.5.1
编译器：Visual Studio2026
依赖：Python 2.7（仅用于引擎依赖下载脚本）
注：最好不要直接把2.7写成path，需要时写exe执行即可

二、准备引擎

1. 获取 cocos2d-x 3.17.2 源码，解压到自定义目录。
2. 打开 cmd，进入引擎根目录，执行：


C:\Python27\python.exe download-deps.py


3. 等待脚本执行完成，确认第三方依赖准备完毕。

三、CMake 配置

1. 打开 CMake-GUI
   Where is the source code：选择游戏项目源码目录
   Where to build the binaries：选择 build 输出目录（须自己在游戏项目文件夹中新建）
2. 添加缓存变量（add path)："COCOS2DX_ROOT_PATH"，值设置为本机 cocos2d-x 根目录(最外层目录）
注：路径按自己本机实际位置填写
3. 选择对应的 Visual Studio 生成器
4. 点击 "Configure"，无报错后点击 "Generate"

四、VS 编译运行

1. 点击 "Open Project"，在 Visual Studio 中打开解决方案
2. 在解决方案管理器，将游戏主项目设为启动项目
3. 选择目标配置（Debug / Release）与平台（Win32）
4. 启动调试，编译并运行程序

注意事项

"build"、".vs"、"CMakeCache.txt" 属于本地生成文件，不要提交到版本库
本仓库仅存放环境配置文档，不含引擎源码、游戏业务源码与预编译依赖
若更换电脑，需要重新配置 `COCOS2DX_ROOT_PATH`