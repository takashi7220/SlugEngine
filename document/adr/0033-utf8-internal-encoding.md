---
id: "0033"
title: 内部の文字コードを UTF-8 とし、変換に Win32 API を使う
status: proposed
date: 2026-12-26
category: technology
tags: [platform, language, architecture]
---

# 0033. 内部の文字コードを UTF-8 とし、変換に Win32 API を使う

- 関連：[0003](0003-target-platforms.md)、[0005](0005-platform-code-in-private.md)、[0008](0008-clang-as-primary-compiler.md)

## 背景

ソースを `/utf-8` でコンパイルするため、`const char*` リテラルは UTF-8 になる。しかし `StringUtility::GetWstring`・`GetString` は `mbstowcs_s`・`wcstombs_s` を使っており、C のロケールに従うため日本語を変換できない。また、終端文字の扱いに誤りがあり、空の変換・クラッシュ・文字化けが起きていた。

## 決定

- `String`（`char` 列）は UTF-8 を内部エンコーディングとする
- `GetWstring`・`GetString` の実装を `private/win/` に移し、`MultiByteToWideChar`・`WideCharToMultiByte`（`CP_UTF8`）を使う
- ファイルパスの `std::ifstream`・`std::ofstream` への渡し方を `GetWstring` 経由のワイド文字列に統一する
- クリップボードは `CF_UNICODETEXT` を使う

## 理由

- Win32 の `MultiByteToWideChar`・`WideCharToMultiByte` は `CP_UTF8` を指定することで確実に UTF-8 を扱える
- `std::filesystem::path` を `const char*` から構築すると Windows では ACP を使うため、明示的にワイド文字列から構築する必要がある
- `CF_UNICODETEXT` はクリップボードの Unicode 標準形式で、日本語を正しく渡せる

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| `std::locale` を設定してから `mbstowcs_s` を使う | グローバル状態を変えるため、スレッドや他のコードへの影響が読みにくい |
| `std::filesystem::u8path` を使う | C++20 で非推奨。`char8_t` への移行が必要になる |

## 影響

- `String` を受け取る公開 API は、UTF-8 を前提とする
- コンソールへ移植するときは、各プラットフォームの `private/<platform>/` に変換の実装を追加する
