# breeze-app-poc
Breeze App 先行开发. 作为模块层的原型和实车测试

## 仓库结构

本仓库兼顾总体配置, 工作区配置, 公共代码, 以及各独立小项目和单元测试.

- externals: zephyr拉取的额外文件
- common: 通用构建模块, 通常写模块层的原型
- test: 通用单元测试
- `[机器人名称]`: 具体构型下的原型编写
    - common: 机器人具体的通用模块
    - `[板名称或main]`: 具体到某板子的固件. 比如说上下板.
    - `test/[板名称]`: 板上的单功能测试

## 烧录调试

vscode 新增了跨板和跨调试器支持, 提供了 `Launch` 和 `Attach`.

运行调试时, 会弹出界面显示 `build` 目录下的目标, 选择后会自动读取runner然后触发调试. 理论上喵板,C板, jlink, daplink都适用.

可以参考这种写法, 以编译吊熊上下板为例:

```bash

# 编译上板
west build lob-hero/up -d build/up

# 编译下板
west build lob-hero/down -d build/down

```

编译后, 可以使用`vscode` 直接烧录, 或者west古法烧录:

```bash
west flash -d build/up
```

可以使用这种方式来索引编译数据库:

```bash
jq -s 'add | unique_by(.file)' build/*/compile_commands.json > build/compile_commands.json
```
