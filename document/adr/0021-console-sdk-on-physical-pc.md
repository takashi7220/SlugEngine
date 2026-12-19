---
id: "0021"
title: コンソールの SDK は物理PCに直接インストールする
status: accepted
date: 2026-12-19
category: security
tags: [console, confidentiality, ci, build]
---

# 0021. コンソールの SDK は物理PCに直接インストールする

- 関連：[environment.md](../bussiness/05_technology/environment.md) 5章・9章・14章、[0004](0004-no-console-materials-to-external-ai.md)、[0017](0017-ci-github-actions-self-hosted.md)、[0018](0018-ci-on-development-pc.md)

## 背景

コンソールの SDK は外部のサービスに置けない。コンソールのビルドをどこで回すかが決まっていなかった。

## 決定

- コンソールの SDK は、物理PC（開発用のPCと兼ねる。[0018](0018-ci-on-development-pc.md)）に直接インストールし、コンソールのビルドもそのPCで回す
- SDK は、リポジトリ、GitHub Actions のキャッシュ・成果物、クラウドストレージなどの外部のサービスに置かない
- コンソールのビルドの成果物と詳細なログは、物理PCの中にだけ残す。GitHub Actions には成否だけを送る
- SDK のインストール先は、AIツールの読み取りを禁止する（[0004](0004-no-console-materials-to-external-ai.md)）

## 理由

- 物理PCに直接入れれば、SDK が外部のサービスに渡らない
- GitHub Actions のログと成果物は GitHub に保存される。コンパイルエラーには SDK のヘッダの内容やパスが含まれることがあるため、そのまま送らない

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| GitHub が用意するマシンやコンテナに SDK を入れる | SDK を外部のサービスに置くことになる |

## 影響

- コンソールのビルドが失敗したときは、物理PCでログを見て人が調べる。AIには渡さない
- 【未決】コンソール固有のコード（`private/<コンソール>/`）を、GitHub のリポジトリに置いてよいか
