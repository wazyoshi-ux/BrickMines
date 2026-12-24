# Brick Mines

适用于 TrimUI Brick / NextUI 的简洁扫雷游戏。C99 + SDL2，无需外部素材。

## 开始游戏

启动后在统一的尺寸选择菜单里挑选地图尺寸，按 A 确认；最后一项 EXIT 可直接退出游戏。

| 尺寸 | 棋盘 | 地雷 |
|---|---|---|
| Tiny | 10 × 6 | 8 |
| Small | 14 × 9 | 18 |
| Medium | 18 × 12 | 32 |
| Large | 22 × 14 | 52 |
| XL | 26 × 17 | 76 |
| XXL | 30 × 19 | 104 |
| Max | 32 × 21 | 132 |

顶部显示当前用时、所选尺寸的最佳用时和剩余雷数。棋盘铺满顶部信息栏以下的区域，格子宽高分别按屏幕尺寸分配，部分尺寸的格子会呈矩形。胜负后统一在菜单面板中显示结算选项。

每局随机布雷，首次打开的格子及其周围 8 格不会有地雷。打开数字格显示周围地雷数，空白区域会自动展开。打开所有安全格获胜，踩雷结束。

## 操作

| 操作 | TrimUI Brick | 电脑 |
|---|---|---|
| 移动 / 菜单上下选择 | 方向键 | 方向键 / WASD |
| 打开格子 / 确认 | A | 回车 / 空格 |
| 插旗 / 取消旗 | B（仅游戏中） | F / X |
| 暂停 / 返回 | START / MENU / SELECT | P / Esc / Tab |
| 退出游戏 | 任意菜单选 EXIT，或尺寸页按 B | Q |

## 统一菜单（本合集 5 款游戏一致）

尺寸选择、暂停、结算与帮助界面使用与其它四款游戏相同的面板几何、行位置和按键逻辑：第一项是主操作，**最后一项固定为 EXIT**，可直接退出游戏回到 NextUI。方向键上下移动光标，A / START 确认，B / SELECT / MENU 返回；在尺寸页按 B 也会退出。菜单面板、行位置、标签、底部提示与按键映射由 `src/brick_menu.h` 统一定义；菜单不再画顶部横线，底部 `A SELECT  B BACK` 在页脚区居中，距上方横线的间距与距底部的间距相同。本作没有音效和音乐，因此菜单中省略了 SOUND / MUSIC 两项，其余保持一致。启动后的尺寸选择页没有游戏背景，直接铺满全屏显示：标题、副标题、列表文字与底部提示均按全屏尺寸放大，五列信息（名称、尺寸、雷数、BEST、记录）均匀铺开，行高、行距与字号配套；同样无顶部横线，页脚上下间距相等、按键逻辑与 EXIT 位置不变。暂停、结算与帮助界面仍使用统一的小面板。

游戏中按 START / MENU / SELECT 打开暂停菜单，可选 RESUME、RESTART、MAP SIZE、HOW TO PLAY 或 EXIT。胜负后进入结算菜单，可选 RETRY、MAP SIZE、HOW TO PLAY 或 EXIT。计时从首次打开格子开始，胜利或踩雷时停止。每个尺寸单独保存成功的最短用时，尺寸选择页也会显示记录。时间显示为分、秒和十分之一秒。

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
