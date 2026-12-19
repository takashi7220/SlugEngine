---
id: "0022"
title: AIツールを乗り換えられるハーネスにする
status: superseded
date: 2026-12-19
category: technology
tags: [ai, harness, tooling]
superseded_by: "0027"
---

# 0022. AIツールを乗り換えられるハーネスにする

- 関連：[environment.md](../bussiness/05_technology/environment.md) 14章、[0004](0004-no-console-materials-to-external-ai.md)、[0012](0012-one-command-build-and-test.md)

## 背景

AIツールは Claude Code を前提にしている。ハーネスを Claude Code 専用に作ると、ほかのツール（Codex など）に変えるときに作り直しになる。

## 決定

- Claude Code を使うが、後からほかのAIツールに乗り換えられる形にする
- AIへの指示の正本は、特定のツールに依存しない `AGENTS.md` に書く。`CLAUDE.md` は `AGENTS.md` を読み込むだけにし、Claude Code 固有のことだけを書き足す
- チェックの中身（フォーマット、規約、ビルド、テスト）は、どこからでも呼べるスクリプトに置く。AIツールのフックは、そのスクリプトを呼ぶだけにする
- 必ず守らせる規則は、AIツールのフックだけに頼らず、CI でも確かめる
- 新しいAIツールを使う前に、コンソールのフォルダと SDK の読み取りを禁止できることを確かめる。確かめられないツールは、SDK を入れたPCでは使わない

## 理由

- `AGENTS.md` は複数のAIツールが対応している共通の形式で、正本を1つにできる
- ツールに固有の部分を薄くしておけば、乗り換えるときに作り直すのは設定だけで済む
- 読み取りの禁止は、ツールごとに設定の方法と効く範囲が違う。移すときに漏れると、資料が外部に送られる（[0004](0004-no-console-materials-to-external-ai.md)）

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| Claude Code 専用に作る | 乗り換えるときに作り直しになる |
| ツールごとに指示の文書を書く | 内容が食い違い、保守の手間が増える |

## 影響

- Claude Code 固有の機能は、なくても作業が成り立つ範囲で使う
