---
id: "0030"
title: GitHub のコメントからAIに作業を頼めるようにする
status: proposed
date: 2026-12-20
category: technology
tags: [ai, harness, ci, autonomy]
---

# 0030. GitHub のコメントからAIに作業を頼めるようにする

- 関連：[github_ai.md](../program/github_ai.md)、[0002](0002-human-led-with-ai-assist.md)、[0004](0004-no-console-materials-to-external-ai.md)、[0012](0012-one-command-build-and-test.md)、[0017](0017-ci-github-actions-self-hosted.md)、[0018](0018-ci-on-development-pc.md)、[0027](0027-claude-md-as-source.md)

## 背景

- 不具合と改善点を GitHub の issue に登録している。issue から直接AIに修正を頼めると、手元の作業を止めずに進められる
- リポジトリは公開されていて、誰でも issue とコメントを書ける。書かれた文章は、AIへの指示として働くおそれがある

## 決定

- issue・プルリクエストのコメントに `@claude` と書くと、Claude Code が作業するようにする
- 開発用のPCのセルフホストランナーで動かし、ビルドとテストまで行う
- 動かせるのはリポジトリの所有者だけにし、所有者が作った issue・プルリクエストだけを対象にする。ほかの人のコメントはAIに渡さない
- AIには、ファイルの編集と `ci.bat` の実行だけを任せる。コミット、プッシュ、プルリクエストの作成、返信は `engine/ci/github_agent.py` が行う
- プルリクエストは、頼まれたときに作る。取り込みは人が行う
- `.github/`、`.claude/`、`engine/ci/` は、コメントからの作業では変えさせない

## 理由

- ビルドとテストには、Visual Studio 2026 とビルド済みの外部ライブラリが要る。開発用のPCなら、どちらもそろっている
- AIが確かめながら直せるため、ビルドできない変更が上がってくるのを減らせる
- GitHub のトークンをAIに渡さず、プッシュ先をスクリプトが決めれば、`master` やほかのブランチを書き換えられない
- 取り込みを人が行えば、人が採否を決める方針（[0002](0002-human-led-with-ai-assist.md)）を保てる

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| GitHub が用意するマシンで動かす | 外部ライブラリのビルドが必要で、ビルドとテストまで行えない |
| `anthropics/claude-code-action` を使う | AIの実行環境に、書き込み権限のあるトークンが入る |
| AIが取り込みまで行う | 人が採否を決められない |

## 影響

- AIが書いたコードが、テストとして開発用のPCで実行される。中身までは制限できないため、動かせる人と、AIに渡す文章を絞って守る
- 公開リポジトリにランナーを登録するため、外部の人のプルリクエストは、承認するまでワークフローを実行しない設定にする
- 作業中はPCに負荷がかかり、開発の作業と CI が遅くなる
- AIの利用枠を使う
