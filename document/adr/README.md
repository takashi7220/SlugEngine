# ADR（決定の記録）

決めたことと、その理由を残す場所です。決める人が1人でも、後から自分とAIが「なぜこうなっているか」を読めるようにします（[organization.md](../bussiness/06_organization/organization.md) 4章）。

## 対象

- 技術：アーキテクチャ、開発環境、ハーネス、ツール
- 事業・組織：プロダクトの方針、体制、契約、費用
- 判断の基準：後から「なぜこうなっているのか」と問われそうなもの、変えるとほかに影響が出るもの

## 書き方

- [template.md](template.md) をコピーして書く
- ファイル名：`NNNN-英小文字とハイフン.md`（番号は4桁の連番。欠番にしない）
- 1つのファイルに、1つの決定を書く
- ADR には決定と理由だけを書き、詳細は各文書（[environment.md](../bussiness/05_technology/environment.md) など）に書く

## メタデータ

各 ADR の先頭に、プログラムで読み取るためのメタデータ（YAML）を置きます。サービスやシステムで振り分けるときは、このメタデータを使います。

```yaml
---
id: "0009"                 # 番号（文字列。先頭の0を残すため引用符で囲む）
title: Sharpmake を中心にビルドする
status: accepted           # 下の「ステータス」の値
date: 2026-12-17           # 決めた日
category: technology       # 下の「分類」の値を1つ
tags: [build, sharpmake]   # 下の「タグ」の値を1つ以上
superseded_by: "0020"      # 置換のときだけ書く
---
```

### ステータス

| 値 | 意味 |
|---|---|
| `proposed` | 提案。起票したが、まだ決めていない |
| `accepted` | 承認。決めた。これに従う |
| `deprecated` | 廃止。やめた。代わりの決定はない |
| `superseded` | 置換。新しい ADR に置き換えた（`superseded_by` に番号を書く） |

### 分類

| 値 | 対象 |
|---|---|
| `technology` | アーキテクチャ、開発環境、ビルド、ツール |
| `security` | 秘密情報、外部サービスに送る情報の扱い |
| `product` | プロダクトの方針、機能の範囲 |
| `organization` | 体制、契約、意思決定の仕組み |
| `business` | 収益、費用、提供の時期 |
| `operation` | 文書・記録・開発の進め方 |

### タグ

英小文字とハイフンで書きます。新しいタグを使うときは、先にこの表に加えます。

| 領域 | タグ |
|---|---|
| プラットフォーム | `platform`、`console` |
| 言語・コンパイラ | `language`、`compiler`、`static-analysis` |
| ビルド・CI | `build`、`sharpmake`、`codegen`、`ci`、`test`、`performance` |
| ツール | `tooling`、`dotnet`、`visual-studio` |
| 構成・設計 | `architecture`、`folder-structure`、`thirdparty` |
| エディタ・UI | `editor`、`ui` |
| AI | `ai`、`harness`、`autonomy` |
| 情報の扱い | `confidentiality` |
| 文書 | `docs`、`decision-log` |
| プロダクト | `product-direction` |
| 組織・契約 | `organization`、`contract`、`outsourcing` |
| 事業 | `finance`、`release`、`roadmap` |

## 決まり

- 承認した ADR は書き換えない。決定を変えるときは新しい ADR を書き、古い ADR を `superseded` にする（誤字・リンク・タグの修正は除く）
- 【未決】が決まったら、ADR を書いてから各文書に反映する
- AIは `proposed` で起票してよい。承認は人が行う
- ADR を追加・変更したら、下の一覧も更新する

## 一覧

| 番号 | タイトル | 分類 | タグ | ステータス |
|---|---|---|---|---|
| [0001](0001-record-decisions-in-adr.md) | 決定を ADR で記録する | operation | docs, decision-log, ai | accepted |
| [0002](0002-human-led-with-ai-assist.md) | 人主体 + AI補助を基本にする | product | product-direction, ai, autonomy | accepted |
| [0003](0003-target-platforms.md) | 対象プラットフォーム | technology | platform, console | accepted |
| [0004](0004-no-console-materials-to-external-ai.md) | コンソールの資料・SDK・固有コードを外部のAIサービスに送らない | security | console, confidentiality, ai, harness | accepted |
| [0005](0005-platform-code-in-private.md) | プラットフォーム固有のコードを各層の private に置く | technology | platform, console, folder-structure | accepted |
| [0006](0006-cpp20-and-cpp-editor.md) | C++20 を使い、エディタも C++ で作る | technology | language, editor, ui | accepted |
| [0007](0007-replace-external-libraries.md) | 外部ライブラリは将来自作に置き換える | technology | thirdparty, architecture | accepted |
| [0008](0008-clang-as-primary-compiler.md) | clang を主のコンパイラにし、MSVC でのビルドを維持しない | technology | compiler, platform, static-analysis | accepted |
| [0009](0009-sharpmake-build-system.md) | Sharpmake を中心にビルドする | technology | build, sharpmake, thirdparty, codegen | accepted |
| [0010](0010-tool-versions.md) | ツールのバージョンの方針 | technology | tooling, dotnet, visual-studio | accepted |
| [0011](0011-build-time-goals.md) | ビルド時間の目標 | technology | build, performance | accepted |
| [0012](0012-one-command-build-and-test.md) | 1コマンドでビルドとテストを行う入口を用意する | technology | build, test, ci, harness | accepted |
| [0013](0013-solo-development-until-first-sale.md) | 1本目の販売までは個人で開発する | organization | organization, contract, outsourcing | accepted |
| [0014](0014-no-funding-and-external-release-after-sale.md) | 資金調達をせず、外部への提供は販売後にする | business | finance, release, roadmap | accepted |
| [0015](0015-generated-code-location.md) | 生成コードを _workspace に出力し、プロジェクトに登録しない | technology | codegen, build, sharpmake, folder-structure | accepted |
| [0016](0016-keep-unused-thirdparty.md) | 未使用の grpc・glm・tinygltf を残す | technology | thirdparty, build | accepted |
| [0017](0017-ci-github-actions-self-hosted.md) | CI は GitHub Actions を使い、物理PCで回す | technology | ci, build, test | accepted |
| [0018](0018-ci-on-development-pc.md) | CI のマシンは開発用のPCと兼ねる | technology | ci, build, performance | accepted |
| [0019](0019-ci-triggers.md) | CI は夜間とプルリクエストごとに実行する | technology | ci, build, test | accepted |
| [0020](0020-ci-contents.md) | CI で実行する内容をタイミングごとに分ける | technology | ci, build, test, performance, static-analysis | accepted |
| [0021](0021-console-sdk-on-physical-pc.md) | コンソールの SDK は物理PCに直接インストールする | security | console, confidentiality, ci, build | accepted |
| [0022](0022-ai-tool-portability.md) | AIツールを乗り換えられるハーネスにする | technology | ai, harness, tooling | superseded |
| [0023](0023-layers-and-dependency-rules.md) | 6層の構成と、層をまたぐ依存の規則 | technology | architecture, folder-structure | accepted |
| [0024](0024-platform-folder-names.md) | プラットフォームのフォルダ名 | technology | platform, console, folder-structure | accepted |
| [0025](0025-ci-folder-location.md) | 1コマンドの入口を engine/ci/ に置く | technology | ci, build, test, folder-structure | accepted |
| [0026](0026-sharpmake-output-location.md) | Sharpmake の成果物を engine/tools/bin/Sharpmake/ に置く | technology | sharpmake, build, tooling, folder-structure | accepted |
| [0027](0027-claude-md-as-source.md) | AIへの指示の正本を CLAUDE.md にする | technology | ai, harness, tooling | accepted |
| [0028](0028-harness-checks-in-python.md) | ハーネスのスクリプトを Python で書き、既存の違反は記録して新しい違反だけを止める | technology | harness, ci, tooling, static-analysis | accepted |
| [0029](0029-measure-ai-work.md) | AIの精度を、評価タスクセットと手動の記録で測る | operation | ai, harness | accepted |
| [0030](0030-ai-from-github-comments.md) | GitHub のコメントからAIに作業を頼めるようにする | technology | ai, harness, ci, autonomy | accepted |
| [0031](0031-auto-merge-simple-bug-fixes.md) | 条件を満たす不具合の修正だけを、自動で取り込む | technology | ai, harness, ci, autonomy | accepted |
| [0032](0032-separate-ai-and-ci-runners.md) | AIの作業と CI を、同じPCの別のランナーで動かす | technology | ai, harness, ci | accepted |
| [0033](0033-utf8-internal-encoding.md) | 内部の文字コードを UTF-8 とし、変換に Win32 API を使う | technology | platform, language, architecture | proposed |
