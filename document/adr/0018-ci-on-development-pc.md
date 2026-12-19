---
id: "0018"
title: CI のマシンは開発用のPCと兼ねる
status: accepted
date: 2026-12-19
category: technology
tags: [ci, build, performance]
---

# 0018. CI のマシンは開発用のPCと兼ねる

- 関連：[environment.md](../bussiness/05_technology/environment.md) 9章、[0011](0011-build-time-goals.md)、[0013](0013-solo-development-until-first-sale.md)、[0017](0017-ci-github-actions-self-hosted.md)

## 背景

CI は物理PCで回す（[0017](0017-ci-github-actions-self-hosted.md)）。開発用のPCと兼ねるか、専用のPCを用意するかが決まっていなかった。

## 決定

- CI のマシンは、開発用のPCと兼ねる
- CI の作業フォルダは、開発で使う作業ツリーと分ける

## 理由

- 1人で開発するため（[0013](0013-solo-development-until-first-sale.md)）、追加の機材の費用と管理の手間をかけない
- 作業フォルダを分ければ、作業中の変更が CI の結果に混ざらず、CI が作業中のファイルを壊さない

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| 専用のPCを用意する | 機材の費用と、管理するマシンが増える |

## 影響

- PCの電源が入っていない間は、CI が実行されずに待つ
- 開発の作業と重なると、双方が遅くなる。ビルド時間の計測は、作業と重ならないときに行う
