---
id: "0027"
title: AIへの指示の正本を CLAUDE.md にする
status: accepted
date: 2026-12-19
category: technology
tags: [ai, harness, tooling]
---

# 0027. AIへの指示の正本を CLAUDE.md にする

- 関連：[environment.md](../bussiness/05_technology/environment.md) 14章、[0004](0004-no-console-materials-to-external-ai.md)、[0012](0012-one-command-build-and-test.md)、[0022](0022-ai-tool-portability.md)（この ADR で置き換える）

## 背景

[0022](0022-ai-tool-portability.md) では、AIへの指示の正本を `AGENTS.md` とし、`CLAUDE.md` はそれを読み込むだけにすると決めていた。今使っているのは Claude Code だけである。

## 決定

- AIへの指示の正本は `CLAUDE.md` に書く。`AGENTS.md` は作らない
- ほかのAIツールに乗り換えられる形にすることは変えない
  - チェックの中身は `engine/ci/` のスクリプトに置き、AIツールのフックはそれを呼ぶだけにする
  - 作業の手順は `document/` に書き、スキルからはそれを参照する
  - 必ず守らせる規則は、AIツールのフックだけに頼らず、CI でも確かめる
- 新しいAIツールを使う前に、コンソールのフォルダと SDK の読み取りを禁止できることを確かめる。確かめられないツールは、SDK を入れたPCでは使わない

## 理由

- 使うツールが1つの間は、ファイルを2つに分ける利点がない
- 乗り換えるときは、`CLAUDE.md` の内容を新しいツールの形式のファイルに移せばよい。チェックと手順はそのまま使える

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| `AGENTS.md` を正本にし、`CLAUDE.md` から読み込む（0022） | 今は Claude Code しか使わず、ファイルが増えるだけになる |

## 影響

- 乗り換えるとき、または複数のAIツールを同時に使うときは、正本の置き方を見直す
