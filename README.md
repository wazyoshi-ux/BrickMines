# Brick Mines

适用于 TrimUI Brick / NextUI 的简洁扫雷游戏。C99 + SDL2，无需外部素材。

## 开始游戏

启动后直接选择地图尺寸，按 A 确认。

| 尺寸 | 棋盘 | 地雷 |
|---|---|---|
| Tiny | 10 × 6 | 8 |
| Small | 14 × 9 | 18 |
| Medium | 18 × 12 | 32 |
| Large | 22 × 14 | 52 |
| XL | 26 × 17 | 76 |
| XXL | 30 × 19 | 104 |
| Max | 32 × 21 | 132 |

顶部显示当前用时、所选尺寸的最佳用时和剩余雷数。棋盘铺满顶部信息栏以下的区域，格子宽高分别按屏幕尺寸分配，部分尺寸的格子会呈矩形。胜负提示临时覆盖在棋盘中央。

每局随机布雷，首次打开的格子及其周围 8 格不会有地雷。打开数字格显示周围地雷数，空白区域会自动展开。打开所有安全格获胜，踩雷结束。

## 操作

| 操作 | TrimUI Brick | 电脑 |
|---|---|---|
| 移动 | 方向键 | 方向键 / WASD |
| 打开 / 确认 | A / START | 回车 / 空格 |
| 插旗 / 取消旗 | B | F / X |
| 返回尺寸选择 | MENU / SELECT | Esc / Tab |
| 退出 | 在尺寸页按 B | 在尺寸页按 Esc，或按 Q |

结束后按 A 生成同尺寸新地图，按 MENU 返回尺寸选择。计时从首次打开格子开始，胜利或踩雷时停止。每个尺寸单独保存成功的最短用时，尺寸选择页也会显示记录。时间显示为分、秒和十分之一秒。

NextUI 版记录保存在 `Brick Mines.pak/records.txt`。浏览器预览使用本地存储。

## GitHub Actions 编译

将项目内的文件上传到一个新的 GitHub 仓库根目录，包含 `.github/workflows/build-nextui.yml`。已有隐藏工作流上传困难时，可在 GitHub 的 Add file → Create new file 中创建该路径，复制项目中的工作流内容并提交。

进入 Actions → **Build Brick Mines**，打开成功的运行，在 Artifacts 下载 **BrickMines-NextUI**。解压下载文件，再解压其中的 `BrickMines-NextUI.zip`。

将 `Brick Mines.pak` 整个文件夹复制到 SD 卡的 `Tools/tg5040/`。在 NextUI 的 Tools 中启动。

## 本地开发

需要 C 编译器、Make、SDL2 开发库及 pkg-config。

```sh
make test
make desktop
./build/brick-mines
```

可双击 `preview.html` 试玩独立浏览器版本。Windows 交叉编译可运行 `powershell -ExecutionPolicy Bypass -File .\scripts\build-nextui.ps1`，需要 Docker Desktop 的 Linux 容器模式。

`src/mines.c` 包含布雷、翻格、插旗和胜负规则。GitHub 工作流会测试规则、运行 SDL2 桌面冒烟测试并交叉编译 tg5040 安装包。
