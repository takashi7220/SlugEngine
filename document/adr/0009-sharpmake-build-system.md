---
id: "0009"
title: Sharpmake を中心にビルドする
status: accepted
date: 2026-12-17
category: technology
tags: [build, sharpmake, thirdparty, codegen]
---

# 0009. Sharpmake を中心にビルドする

- 関連：[environment.md](../bussiness/05_technology/environment.md) 4章・5章・7章

## 背景

- 既存のビルドは CMake で、コード生成ツールはビルドから呼ばれていなかった
- ビルド時のツールは C# で作っている（[0006](0006-cpp20-and-cpp-editor.md)）

## 決定

- Sharpmake を中心にする。エンジン・エディタ・テストの CMake の設定は Sharpmake に移行する
- 外部ライブラリ（`thirdparty/`）は、各ライブラリ付属の CMake でビルドする。ビルドするのは環境構築時の一度と、外部ライブラリの更新時だけ。Sharpmake のプロジェクトからはビルド済みのものを参照する
- Sharpmake 自体は `thirdparty/` に git clone し、最初の環境構築でビルドして、成果物を別のフォルダにコピーして使う
- コード生成ツールは、Sharpmake の生成やビルドの前処理に組み込み、自動で実行する

## 理由

- プロジェクトの定義を C# で書け、ツール群と言語をそろえられる
- Visual Studio のソリューションを直接生成できる
- 外部ライブラリを日常のビルドから外すと、人とAIの確認のサイクルが速くなる
- Sharpmake をソースからビルドすれば、.NET の最新版への追従（[0010](0010-tool-versions.md)）を自分で対応できる
- コード生成を自動にすれば、生成し忘れによる不整合を防げる

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| CMake を使い続ける | ツール群と言語がそろわない |
| 外部ライブラリも Sharpmake でビルドする | 各ライブラリの CMake を移植する手間がかかる |

## 影響

- 【未決】Sharpmake の成果物のコピー先（案：`engine/tools/bin/Sharpmake/`）
- 【要確認】コード生成ツールが出力するファイルの場所
