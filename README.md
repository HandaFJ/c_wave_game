# 擬似オシロスコープ 波形合わせゲーム

<img width="932" height="704" alt="app" src="https://github.com/user-attachments/assets/05406dc6-8ead-42b0-9739-58a59765e2dd" />

オシロスコープの操作感覚に親しみながら、目標波形とプレイヤー波形の整合度を高める GTK3 製のインタラクティブアプリです。波形計算・トリガ検出ロジックを UI から分離し、将来の実波形抽出・解析ロジックへの拡張を見据えた構成にしています。

## ディレクトリ構成

```text
.
├── .gitignore
├── CMakeLists.txt  # CMake ビルド設定
├── README.md
├── wave_core.c     # 波形評価・トリガ検出・一致率算出コア
├── wave_core.h     # コアモジュール公開インターフェース
└── wave_game.c     # GTK3 / Cairo 描画・スライダー操作・ステージ進行
```

## 動作要件

本アプリは GTK4 および Cairo を動的リンクして動作します。

配布バイナリを実行する場合（ランタイムのみ）
Ubuntu / Debian 系:

```Bash
sudo apt-get update && sudo apt-get install -y libgtk-4-1
```

macOS（Homebrew）:

```Bash
brew install gtk4
```

ソースからビルドする場合（開発ライブラリ・ビルドツール）

- C99 対応コンパイラ（`gcc` / `clang`）
- CMake（3.16 以上）および `pkg-config`
- GTK4 開発ライブラリ
  - Ubuntu / Debian 系: `sudo apt-get install -y cmake pkg-config libgtk-4-dev`
  - macOS（Homebrew）: `brew install cmake pkg-config gtk4`

## ビルドと実行

GTK4 開発ライブラリと pkg-config が利用できる環境でビルドします。

```Bash
cc -std=c11 -Wall -Wextra wave_game.c wave_core.c $(pkg-config --cflags --libs gtk4) -lm -o wave_game
./wave_game
```

---

CMake を使う場合

```Bash
cc -std=c11 -Wall -Wextra wave_game.c wave_core.c $(pkg-config --cflags --libs gtk4) -lm -o wave_game
./wave_game
```

## 主な機能・操作項目

- 信号パラメータ調整: 振幅・周波数をスライダーで調整し、目標波形へ近づけます。
- オシロスコープ操作要素:
  - Volt/Div: 縦軸スケール（1 目盛りあたりの電圧幅）を変更します。
  - Time/Div: 横軸スケール（1 目盛りあたりの時間幅）を変更します。
  - Trigger Level: 立ち上がりエッジ検出の閾値を調整し、表示基準を同期します。
- ステージ進行: 一致率が規定値に達すると次の問題へ進めます。
