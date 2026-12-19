---
id: "0003"
title: 対象プラットフォーム
status: accepted
date: 2026-12-17
category: technology
tags: [platform, console]
---

# 0003. 対象プラットフォーム

- 関連：[environment.md](../bussiness/05_technology/environment.md) 1章、[roadmap.md](../bussiness/12_roadmap/roadmap.md)

## 背景

ビルド・コンパイラ・抽象化の設計を決める前に、対象のプラットフォームを決める必要があった。

## 決定

- 対象：Windows、Nintendo Switch 2、PlayStation 5、Xbox Series X|S
- Windows から始め、コンソールは Phase 3 で対応する（開発者登録は法人化の後。[0013](0013-solo-development-until-first-sale.md)）
- プラットフォームに依存する機能は、すべて `I` 接頭辞のインターフェースで抽象化する。詳細はライブラリの階層ごとの文書で定める

## 理由

- 1本目のタイトルは PC で販売するため、Windows を先にする
- コンソールを最初から対象に入れておくと、抽象化とコンパイラの選択（[0008](0008-clang-as-primary-compiler.md)）を後から作り直さずに済む

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| Windows だけを対象にする | 後からコンソールに広げるときに、抽象化の作り直しが大きくなる |

## 影響

- コンソールの資料の扱い：[0004](0004-no-console-materials-to-external-ai.md)
- 固有コードの置き場所：[0005](0005-platform-code-in-private.md)
