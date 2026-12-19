---
id: "0026"
title: Sharpmake の成果物を engine/tools/bin/Sharpmake/ に置く
status: accepted
date: 2026-12-19
category: technology
tags: [sharpmake, build, tooling, folder-structure]
---

# 0026. Sharpmake の成果物を engine/tools/bin/Sharpmake/ に置く

- 関連：[environment.md](../bussiness/05_technology/environment.md) 4章・5章、[0009](0009-sharpmake-build-system.md)

## 背景

Sharpmake は最初の環境構築でビルドし、成果物を `thirdparty/` とは別のフォルダにコピーして使うと決めた（[0009](0009-sharpmake-build-system.md)）が、コピー先を決めていなかった。

## 決定

- `engine/tools/bin/Sharpmake/` にコピーして使う
- 成果物は git で管理せず、直接編集しない

## 理由

- `engine/tools/bin/` は、ビルド済みのツールを置く場所としてすでに使っている。git の管理外で、編集禁止の対象にもなっている
- 外部ライブラリのソースと、使う成果物が混ざらない

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| `thirdparty/` の中の出力をそのまま使う | 外部ライブラリのフォルダに成果物が混ざる |
| `engine/_workspace/` に置く | ビルド成果物を消して作り直すときに、ツールまで消える |

## 影響

- 環境構築のスクリプトで、ビルドとコピーを行う
- Sharpmake を更新したときは、ビルドとコピーをやり直す
