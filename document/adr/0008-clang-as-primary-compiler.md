---
id: "0008"
title: clang を主のコンパイラにし、MSVC でのビルドを維持しない
status: accepted
date: 2026-12-17
category: technology
tags: [compiler, platform, static-analysis]
---

# 0008. clang を主のコンパイラにし、MSVC でのビルドを維持しない

- 関連：[environment.md](../bussiness/05_technology/environment.md) 3章

## 背景

- 既存の設定（CMake と旧 CLAUDE.md）は MSVC を主にしていた
- 対象にコンソールを含める（[0003](0003-target-platforms.md)）

## 決定

- clang を主のコンパイラにする
- Windows では、MSVC 互換の clang-cl を使う
- MSVC でのビルドは維持しない
- フォーマッタと静的チェックも clang の仕組み（clang-format・clang-tidy）を使う

## 理由

- コンソールの SDK の多くが clang 系のため、全プラットフォームでコンパイラをそろえられる
- clang-cl なら、Windows SDK と Visual Studio のツール群をそのまま使える
- コンパイラを1つにすれば、警告と挙動の違いに対応する手間が減る

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| MSVC を主にする | コンソールとコンパイラがそろわない |
| MSVC と clang の両方を維持する | 2つの警告と挙動に対応し続ける手間がかかる |

## 影響

- 【要確認】設計文書と旧 CLAUDE.md の「MSVC がプライマリ」という記述を直す
