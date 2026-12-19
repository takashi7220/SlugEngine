---
id: "0024"
title: プラットフォームのフォルダ名
status: accepted
date: 2026-12-19
category: technology
tags: [platform, console, folder-structure]
---

# 0024. プラットフォームのフォルダ名

- 関連：[environment.md](../bussiness/05_technology/environment.md) 5章、[0003](0003-target-platforms.md)、[0004](0004-no-console-materials-to-external-ai.md)、[0005](0005-platform-code-in-private.md)

## 背景

プラットフォーム固有のコードは `private/<プラットフォーム>/` に置くと決めた（[0005](0005-platform-code-in-private.md)）が、フォルダ名を決めていなかった。AIの読み取り禁止もフォルダ名で設定するため、全ライブラリで同じ名前にする必要がある。

## 決定

| プラットフォーム | フォルダ名 |
|---|---|
| Windows | `win` |
| Xbox Series X\|S | `xbox` |
| PlayStation 5 | `ps5` |
| Nintendo Switch 2 | `switch2` |

- すべてのライブラリで、この名前を使う
- `xbox`・`ps5`・`switch2` は、AIの読み取り・編集を禁止する

## 理由

- `win` は、既存のフォルダですでに使っている
- 短い小文字の名前にすると、ほかのフォルダ名とそろう
- 名前が全ライブラリで同じなら、読み取り禁止を1つのパターンで設定でき、漏れにくい

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| `windows`・`playstation5` のように省略しない | 既存の `win` を変える必要があり、パスも長くなる |

## 影響

- 読み取り禁止の設定は、この3つの名前を対象にする
- 対応するプラットフォームを増やすときは、フォルダ名も ADR で決める
