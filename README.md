# Brick Mines

适用于 TrimUI Brick / NextUI 的简洁扫雷游戏。C99 + SDL2，无需外部素材。

## 开始游戏

启动后直接选择地图尺寸，按 A 确认。

| 尺寸 | 棋盘 | 地雷 |
|---|---|---|
| Small | 9 × 9 | 10 |
| Medium | 14 × 11 | 25 |
| Large | 20 × 15 | 60 |

每局随机布雷，首次打开的格子及其周围 8 格不会有地雷。打开数字格显示周围地雷数，空白区域会自动展开。打开所有安全格获胜，踩雷结束。

## 操作

| 操作 | TrimUI Brick | 电脑 |
|---|---|---|
| 移动 | 方向键 | 方向键 / WASD |
| 打开 / 确认 | A / START | 回车 / 空格 |
| 插旗 / 取消旗 | B | F / X |
| 返回尺寸选择 | MENU / SELECT | Esc / Tab |
| 退出 | 在尺寸页按 B | 在尺寸页按 Esc，或按 Q |

结束后按 A 生成同尺寸新地图，按 MENU 返回尺寸选择。顶部只显示剩余旗位数量，无分数或计时系统。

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
