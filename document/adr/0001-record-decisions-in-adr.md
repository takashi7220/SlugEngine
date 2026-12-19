---
id: "0001"
title: 決定を ADR で記録する
status: accepted
date: 2026-12-17
category: operation
tags: [docs, decision-log, ai]
---

# 0001. 決定を ADR で記録する

- 関連：[organization.md](../bussiness/06_organization/organization.md) 4章

## 背景

- 1本目の販売までは、開発者1人 + AI で開発する（[0013](0013-solo-development-until-first-sale.md)）。決める人が1人でも、根拠と記録を残す方針にしている
- AIは作業をまたいで記憶を持たない。決定の理由を文書から読めないと、過去の決定に反する提案を繰り返す
- organization.md で、決定ログの形式と置き場所が【未決】だった

## 決定

- 決定は `document/adr/` に、1つの決定につき1つの Markdown ファイルで記録する
- 書き方と決まりは [README.md](README.md) に従う

## 理由

- リポジトリ内のテキストなので、人もAIも同じものを読め、変更の履歴が git に残る
- 1ファイル1決定にすると、決定を変えたときに古い決定と新しい決定の関係を残せる

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| 各文書に経緯を書き込む | 文書が長くなり、今の前提が読み取りにくくなる |
| 外部の課題管理サービスに書く | AIが読むために別の接続が要る。リポジトリと切り離される |

## 影響

- 各文書の【未決】が決まったら、ADR を書いてから文書に反映する
- 作り直す CLAUDE.md から、この ADR の一覧を参照させる
