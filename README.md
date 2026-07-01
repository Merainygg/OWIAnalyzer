# OWIAnalyzer DLL（Kingst 逻辑分析仪 Analyzer 插件开发）

本工程用于开发 **Kingst 逻辑分析仪** 配套的 **Analyzer 插件 DLL**（基于 KingstVIS Analyzer SDK）。编译生成的 DLL 可被 Kingst 逻辑分析软件加载，用于对采集到的信号进行协议解析与结果展示（当前实现为 OWI 协议解析与仿真）。

## 工程说明

- 工程类型：C++ 动态库（DLL）
- 目标：为 Kingst Analyzer 框架提供一个可加载的 Analyzer 插件
- 解析内容：OWI（单线）时序/bit/字节显示与仿真数据生成

## 目录结构

- `src/`：Analyzer 实现、结果展示、设置项、仿真数据生成
- `vs2013/`：Visual Studio 工程与解决方案文件（实际可用 VS2022 打开）
- `Linux/`、`Mac/`：对应平台的 makefile（如需）

## 构建环境

- Windows + Visual Studio 2022
- MSVC 工具集：v143

## 如何编译

1. 使用 Visual Studio 打开：`vs2013/OWIAnalyzer.sln`
2. 选择配置：
   - `Release|Win32` 或 `Release|x64`
3. 生成解决方案

输出 DLL 位置示例：

- `vs2013/Release/Win32/OWIAnalyzer.dll`
- `vs2013/Release/x64/OWIAnalyzer.dll`

## 插件入口

插件通过以下导出函数与宿主交互（位于 `src/OWIAnalyzer.cpp`）：

- `GetAnalyzerName`
- `CreateAnalyzer`
- `DestroyAnalyzer`

