---
id: "0005"
title: プラットフォーム固有のコードを各層の private に置く
status: accepted
date: 2026-12-17
category: technology
tags: [platform, console, folder-structure]
---

# 0005. プラットフォーム固有のコードを各層の private に置く

- 関連：[environment.md](../bussiness/05_technology/environment.md) 5章、[0004](0004-no-console-materials-to-external-ai.md)

## 背景

- 複数のプラットフォームに対応する（[0003](0003-target-platforms.md)）
- コンソールのコードは、AIの読み取りを禁止する必要がある（[0004](0004-no-console-materials-to-external-ai.md)）

## 決定

- プラットフォーム固有のコードは、各層のライブラリの `private/<プラットフォーム>/` に置く
- `public/` には、プラットフォームに依存しないインターフェースだけを置く
- 固有コードだけを集めた別のライブラリは作らない

## 理由

- 固有コードが外部から見えなければ、ほかのライブラリが固有の型に依存しない
- フォルダで分かれていれば、AIの読み取り禁止をフォルダ単位で設定できる

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| 固有コードを1つのライブラリに集める | 層の構成と合わず、各層の実装が分散する |

## 影響

- 【未決】プラットフォームのフォルダ名
- 【要確認】既存の固有コードが `public/` にある（`core/public/core/window/win/`、`rhi/public/rhi/d3d12/`）
