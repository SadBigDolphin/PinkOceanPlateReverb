# Pink Ocean Plate Reverb

Melancholy Dolphin · Windows x64 · VST3 · v0.1.0

[下载 Windows VST3 安装包](https://github.com/SadBigDolphin/PinkOceanPlateReverb/releases/tag/v0.1.0) · [使用说明与构建步骤](effect_plugins/PinkOceanPlateReverb/README.md)

这款立体声板式混响提供六种 Plate 音色、七种双声部 Shimmer 模式及十二个工厂预设。拖动落日调整 Bloom，或用 Freeze 保持当前尾音。

## 从源码构建

将 JUCE 放在本仓库根目录的 `JUCE/` 中，确保存在 `JUCE/CMakeLists.txt`。本版本使用 JUCE 9.0.7、Visual Studio 2026 x64 和 CMake 构建。打开 PowerShell 并在仓库根目录运行以下命令。

```powershell
./Enter-DevShell.ps1
$b = "effect_plugins/PinkOceanPlateReverb/build"
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64
cmake --build $b --config Release --target PinkOceanPlateReverb_VST3 --parallel 1 -- /nr:false
```

使用说明中的试听文件及界面预览可通过运行测试生成。
