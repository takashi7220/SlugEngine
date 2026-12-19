---
name: add-library
description: engine/libs に新しいライブラリを追加する、または既存のライブラリを分割するときの手順。
---

[project_design.md](../../../document/program/project_design.md) の11章の手順に従う。依存の規則は4章、フォルダの構成は5章。

- 責務・層・依存先を決めたら、作る前にユーザーに確認する
- `CMakeLists.txt` は `engine/libs/module/resource/` のものを元にし、親の `CMakeLists.txt` に加える
- テストの作り方は [build_and_test.md](../../../document/program/build_and_test.md)
- 最後に `engine\ci\ci.bat` を通す。3章の表とビルドの定義が食い違うと失敗する
