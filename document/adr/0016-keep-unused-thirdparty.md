---
id: "0016"
title: 未使用の grpc・glm・tinygltf を残す
status: accepted
date: 2026-12-19
category: technology
tags: [thirdparty, build]
---

# 0016. 未使用の grpc・glm・tinygltf を残す

- 関連：[environment.md](../bussiness/05_technology/environment.md) 6章、[0007](0007-replace-external-libraries.md)、[0009](0009-sharpmake-build-system.md)

## 背景

grpc・glm・tinygltf は `engine/thirdparty/` にあるが、現在はエンジンのライブラリから参照されていない。外すか残すかが決まっていなかった。

## 決定

- grpc・glm・tinygltf は、外さずに `engine/thirdparty/` に残す
- 使うときは、ほかの外部ライブラリと同じ規則（[0007](0007-replace-external-libraries.md)）に従う

## 理由

- 開発者の判断による
- 外部ライブラリのビルドは環境構築時と更新時だけなので（[0009](0009-sharpmake-build-system.md)）、残しても日常のビルド時間には影響しない

## 検討した案

| 案 | 採らなかった理由 |
|---|---|
| 参照されていないので外す | 残すと判断した |

## 影響

- 環境構築の時間は長くなる（特に grpc のビルドが重い）
- 参照されていないことを理由に、AIが削除を提案・実行しない
