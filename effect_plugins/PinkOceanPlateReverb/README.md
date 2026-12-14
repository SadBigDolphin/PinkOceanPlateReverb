# Pink Ocean Plate Reverb 0.1.0

Melancholy Dolphin · Windows x64 · VST3 · JUCE 9

## 安装和试听

解压 Win64 压缩包，把整个 `Pink Ocean Plate Reverb.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3\`，在宿主里重新扫描插件。支持单声道进出、立体声进出。

`Audition/Pink Ocean - Comparison.wav` 使用同一段电钢琴。00:00 为干声，00:11 为 01 Pink Ocean，00:22 为 06 Halo。每段按开头 8 秒的双声道 RMS 匹配到 −20 dBFS。三个独立的 48 kHz / 24 bit WAV 保留原始渲染电平。

## 操作

- 顶栏中间点击预设名展开 12 个工厂预设，左右箭头逐个切换。切换会释放 Freeze，保留输入、输出和电源设置。发送轨建议将 Mix 调到 100% 并开启 Mix Lock，切换预设时即可保留当前干湿比。
- 在 Ocean 页面上下拖动太阳或调整 Bloom 滑杆，可以减弱早期反射、推迟能量峰值、增加调制和宽度、柔化高频。Shimmer 调至 0 可关闭移调支路。
- 主面板选择 Classic、Vintage、Modern、Silk、Dark 或 Dream。六种音色共用双通道交叉反馈结构，改变延迟比例、扩散、阻尼、调制和饱和。Decay 标示中频衰减目标，实际长度还受 Size、Bloom、分频衰减和移调反馈影响。
- Tone & Motion 提供输入滤波、低高频衰减倍率、分频点、早期反射比例、饱和、调制和 Ducking。提高 Ducking 会在干声出现时压低湿声。
- Shimmer Lab 调节双声部平衡、移调反馈、颗粒长度、反向微调、滤波和立体声分散度。固定模式显示实际音程。选择 Custom 后可以分别编辑 Pitch A 和 B，范围为上下 24 个半音。
- Freeze 停止向混响网络送入新声音并保留当前尾音，干声仍由 Mix 控制。工程保存参数和预设编号。冻结的音频缓冲区不会保存，重开工程时若 Freeze 仍亮着，请先关闭它来接收新声音。
- 拖动底部 IN 和 OUT 数值调整增益，双击旋钮或滑杆恢复默认值。电源按钮旁通效果。湿声有软限幅，输出增益仍可能使总电平超过 0 dBFS。

| Shimmer 模式 | A / B 半音 |
|---|---|
| Sunrise | +12 / +12 |
| Heaven | +12 / +19 |
| Halo | +7 / +12 |
| Mist | +12 / −12 |
| Moonlight | −12 / −12 |
| Stardust | +24 / +24 |
| Custom | 两个独立音程 |

## 构建与检查

在工作区根目录的同一 PowerShell 会话中运行。最后的对比渲染需要 Python 和 NumPy。

```powershell
./Enter-DevShell.ps1
$p = 'effect_plugins/PinkOceanPlateReverb'
$b = "$p/build"
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64 -DPINK_OCEAN_TESTS=ON
cmake --build $b --config Release --target PinkOceanPlateReverb_VST3 PinkOceanPreview PinkOceanChecks --parallel 1 -- /nr:false
$r = "$b/$p"
$v = "$r/PinkOceanPlateReverb_artefacts/Release/VST3/Pink Ocean Plate Reverb.vst3"
& "$r/PinkOceanChecks_artefacts/Release/PinkOceanChecks.exe" $v "$p/Audition"
& "$r/Release/PinkOceanPreview.exe" "$p/Audition"
python "$p/Tests/compare.py"
```

PinkOceanChecks 使用 JUCE VST3 宿主扫描插件，验证参数恢复、采样率、移调、旁通和自动化。PinkOceanPreview 直接运行处理器，检查预设、音色组合、Mix Lock 与冻结能量，再离屏渲染界面。
