---
id: "0010"
title: ツールのバージョンの方針
status: accepted
date: 2026-12-17
category: technology
tags: [tooling, dotnet, visual-studio]
---

# 0010. ツールのバージョンの方針

- 関連：[environment.md](../bussiness/05_technology/environment.md) 2章・4章・7章

## 背景

- C# のツール（コード生成ツールなど）ごとに、.NET のバージョンがそろっていなかった
- 使っていない C# のツール（SlugBuffers）があった

## 決定

- C# のツールは、すべて同じ .NET のバージョンを使い、C#／.NET の最新の正式版に追従する
- Sharpmake も同じ .NET のバージョンにそろえる（[0009](0009-sharpmake-build-system.md)）
- Visual Studio 2026 を使う。Windows SDK は最新版に追従する
- SlugBuffers は削除した

## 理由

- バージョンが1つなら、環境構築と更新の手間が減り、ツール間で共通のコードを使える
- 最新に追従し続ければ、まとめて上げるときの大きな移行を避けられる

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| 長期サポート版に固定する | 上げるたびに移行の幅が大きくなる |

## 影響

- .NET を更新するときは、すべてのツールと Sharpmake をまとめて更新する
