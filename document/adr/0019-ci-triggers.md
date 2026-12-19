---
id: "0019"
title: CI は夜間とプルリクエストごとに実行する
status: accepted
date: 2026-12-19
category: technology
tags: [ci, build, test]
---

# 0019. CI は夜間とプルリクエストごとに実行する

- 関連：[environment.md](../bussiness/05_technology/environment.md) 9章、[0012](0012-one-command-build-and-test.md)、[0017](0017-ci-github-actions-self-hosted.md)、[0018](0018-ci-on-development-pc.md)

## 背景

CI は、開発用のPCと兼ねる物理PCで回す（[0018](0018-ci-on-development-pc.md)）。いつ実行するかが決まっていなかった。

## 決定

- 夜間（1日1回）と、プルリクエストごとに実行する
- プッシュごとには実行しない
- 外部の人が送ったプルリクエストは、自動実行の対象にしない（[0017](0017-ci-github-actions-self-hosted.md)）

## 理由

- プルリクエストごとに確かめれば、壊れた変更が `master` に入る前に気づける
- 夜間は開発の作業と重なりにくく、時間のかかる処理を回せる
- プッシュごとに実行すると、開発用のPCで作業と重なる回数が増える

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| プッシュごとに実行する | 開発の作業と重なりやすい。手元でも同じ入口（[0012](0012-one-command-build-and-test.md)）で確かめられる |

## 影響

- `master` に直接プッシュした変更は、夜間まで CI で確かめられない
- 夜間の実行には、その時間にPCの電源が入っている必要がある
- 【未決】夜間とプルリクエストごとのそれぞれで、何を実行するか
