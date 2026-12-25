# ビルド・テスト・チェック

人・AI・CI のどれも、`engine\ci\ci.bat` を入口にします（[ADR 0012](../adr/0012-one-command-build-and-test.md)、[ADR 0025](../adr/0025-ci-folder-location.md)）。成否は終了コードで返します。

## 必要なもの

- Visual Studio 2026（clang のコンポーネントを含む）、CMake、Python 3.10 以上
- ビルド済みの外部ライブラリ（環境構築のときに `SetupEngine.bat` でビルドする。`ci.bat` ではビルドしない）

## コマンド

| コマンド | 内容 |
|---|---|
| `ci.bat`（`ci.bat pr`） | チェック、差分ビルド、GPU 不要のテスト |
| `ci.bat nightly` | チェック、フルビルド（Debug・Release）、全テスト、ビルド時間の記録 |
| `ci.bat check` | フォーマット、規約・設計の規則、文書、スクリプト自身のテスト |
| `ci.bat format` | 変更した行を整形する |
| `ci.bat build [ターゲット ...]` | ビルドだけ |
| `ci.bat test [ターゲット ...]` | ビルドしてテスト。`--filter` で絞り込む |

- `--config Debug|Optimize|Release`：構成を選ぶ（既定は Debug）
- `--base <コミット>`：フォーマットの確認で、変更の比較元にするコミット（既定は `HEAD`）
- ログとビルドの成果物は `engine/_workspace/ci/` に出る。フルビルドの時間は、同じ場所の `build_times.csv` に追記する

## チェックの内容

| スクリプト（`engine/ci/`） | 確かめること |
|---|---|
| `format_code.py` | 変更した行が `engine/.clang-format` に合っているか。既存の行は対象にしない |
| `check_rules.py` | 例外の使用、依存の向き、`public/` に出したヘッダ、ほかのライブラリの `private/` の使用、`#pragma once`。依存は [project_design.md](project_design.md) 3章の表と照らし合わせる |
| `check_docs.py` | 文書のリンク切れ、ADR のメタデータと一覧 |
| `guard.py` | AIの操作のうち、止めるもの（編集禁止のフォルダ、コンソール固有のコード、破壊的な git の操作）。フックから呼ぶ |

## 既知の問題

| ファイル（`engine/ci/`） | 内容 | 直したとき |
|---|---|---|
| `rules_baseline.json` | 導入前からある規則の違反の件数。これを超えると失敗にする | `python engine\ci\check_rules.py --update-baseline`（減らす方向にだけ更新される） |
| `known_issues.json` | ビルド・テスト・整形の対象から外しているものと、その理由 | 項目を消す |

どちらも減らしていくものです。新しい違反を通すために増やしません。

## テストを追加する

1. `engine/tests/unit/<ライブラリ>/<分類>/` に、対象のヘッダと同じ分類で `.cpp` を置く。ファイルは自動で拾われる
2. `TEST(<対象のクラス>, <確かめる振る舞い>)` の形で書く。1つのテストで1つの振る舞いを確かめる
3. 実行する順番、時刻、ほかのテストの結果に依存させない。ファイルを書くときは、カレントフォルダの `.tmp/` に置く
4. `ci.bat test <ライブラリ>_unit --filter "<対象>*"` で確かめる
5. 不具合の修正では、直す前に失敗し、直した後に通ることを確かめる

新しいライブラリのテストは、既存の `engine/tests/unit/resource/` の `CMakeLists.txt` と `Main.cpp` を元に作り、`engine/tests/unit/CMakeLists.txt` に加えます。GPU が必要なテストは、`known_issues.json` の `gpu_tests` に名前を加えると、夜間だけ実行します。

## CI

`.github/workflows/ci.yml` から `ci.bat pr` と `ci.bat nightly` を呼びます。使い始めるときは、次を行います。

1. 物理PCに、GitHub Actions のセルフホストランナーを `slug-engine` のラベルを付けて登録する。作業フォルダは、開発で使うフォルダと分ける
   - Python と CMake が PATH にあるユーザーで動かす
   - `AppData` と一時フォルダの中に置かない。ヘッダの変更が差分ビルドで検出されず、古いままのテストが実行される
2. ランナーの作業フォルダ（`_work\SlugEngine\SlugEngine`）にリポジトリをクローンし、外部ライブラリを一度ビルドする
   - クローンの URL は `https://github.com/takashi7220/SlugEngine` にする（末尾に `.git` を付けると、`actions/checkout` が別のリポジトリとみなして中身を消す）
   - 対象は `googletest`、`google_benchmark`、`glm`、`mimalloc`
   - それぞれ `git submodule update --init engine/thirdparty/<名前>/source` の後に、`engine\thirdparty\<名前>\Install.bat` を実行する
   - サブモジュールのコミットを変えたときは、もう一度ビルドする
3. 並列に動かすときは、ランナーを増やす（[ADR 0032](../adr/0032-parallel-ai-work.md)）。1台のランナーは、同時に1つのジョブだけを実行する
   - `C:\github\actions-runner-2` のように別のフォルダに置き、別の名前で登録する。ラベルは同じ `slug-engine` にする
   - ランナーごとに、2 の手順を行う
   - 台数は、CPU とメモリに合わせて決める。ビルドが重なると、それぞれの時間が延びる
   - 夜間のビルド時間の記録（`build_times.csv`）は、実行したランナーの作業フォルダに残る
4. リポジトリの変数 `SLUG_CI_ENABLED` を `true` にする（それまでは実行されない）
