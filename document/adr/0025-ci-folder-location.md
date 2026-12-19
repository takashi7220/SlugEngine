---
id: "0025"
title: 1コマンドの入口を engine/ci/ に置く
status: accepted
date: 2026-12-19
category: technology
tags: [ci, build, test, folder-structure]
---

# 0025. 1コマンドの入口を engine/ci/ に置く

- 関連：[environment.md](../bussiness/05_technology/environment.md) 5章・9章、[0012](0012-one-command-build-and-test.md)、[0017](0017-ci-github-actions-self-hosted.md)

## 背景

ビルドとテストを1コマンドで行う bat を `ci/` フォルダに置くと決めた（[0012](0012-one-command-build-and-test.md)）が、フォルダの場所を決めていなかった。

## 決定

- `engine/ci/` に置く
- 人・AI・GitHub Actions のワークフローは、いずれもここの bat を呼ぶ

## 理由

- ビルドとテストの対象（`libs/`・`tests/`・`tools/`）は、すべて `engine/` の中にある
- エンジンに関わるものを `engine/` にまとめ、リポジトリの直下を増やさない

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| リポジトリ直下の `ci/` | エンジンのビルドに関わるものが `engine/` の外に分かれる |

## 影響

- GitHub Actions のワークフローの定義は、GitHub の決まりどおり `.github/workflows/` に置き、`engine/ci/` の bat を呼ぶだけにする
