---
id: "0017"
title: CI は GitHub Actions を使い、物理PCで回す
status: accepted
date: 2026-12-19
category: technology
tags: [ci, build, test]
---

# 0017. CI は GitHub Actions を使い、物理PCで回す

- 関連：[environment.md](../bussiness/05_technology/environment.md) 9章、[0004](0004-no-console-materials-to-external-ai.md)、[0011](0011-build-time-goals.md)、[0012](0012-one-command-build-and-test.md)

## 背景

1コマンドでビルドとテストを行う入口（[0012](0012-one-command-build-and-test.md)）を、どのサービスとマシンで自動実行するかが決まっていなかった。

## 決定

- CI のサービスは GitHub Actions を使う
- 実行するマシンは物理PCにし、GitHub Actions のセルフホストランナーとして登録する
- ワークフローからは `ci/` の bat を呼ぶだけにし、ビルドとテストの手順をワークフローに書かない
- 外部の人が送ったプルリクエストは、物理PCで自動実行しない

## 理由

- リポジトリと同じ GitHub 上で、実行と結果の確認ができる
- 物理PCなら GPU が必要なテストも実行できる
- 外部ライブラリのビルド結果と差分ビルドの成果物を残しておけるため、毎回の環境構築が要らない
- 同じマシンで計測し続けられるため、ビルド時間（[0011](0011-build-time-goals.md)）を比べやすい
- セルフホストランナーは、プルリクエストのコードをそのまま物理PCで実行する。外部からのものを自動実行すると、任意のコードを動かされるおそれがある

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| GitHub が用意するマシンで回す | 標準のマシンには GPU がなく、毎回環境を作り直すことになる |

## 影響

- 物理PCの管理（電源、更新、ディスクの空き）を自分で行う
- 実行のログは GitHub に送られる。コンソールのビルドを同じ仕組みで回すかは、ログや成果物に資料・SDK の内容が含まれないかを確かめてから決める
- 【未決】開発用のPCと兼ねるか、専用のPCを用意するか
