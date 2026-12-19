# SlugEngine

C++20 の自作ゲームエンジン。人が主体で開発し、AIが補助する。個人開発で、まず自作エンジンで作った PC ゲームを1本販売することを目指す。

このファイルがAIへの指示の正本。詳細は各文書にあるので、作業に関係するものを先に読む（索引：[document/README.md](document/README.md)）。

- コードを書く前：[coding_style.md](document/program/coding_style.md)
- ライブラリ・依存・ファイルの置き場所を変える前：[project_design.md](document/program/project_design.md)
- ビルドとテスト：[build_and_test.md](document/program/build_and_test.md)
- 決定とその理由：[ADR の一覧](document/adr/README.md)

文書には最終的に目指す形を書いているため、今のコードと違うことがある。新しく書くコードは文書に合わせる。既存のコードの食い違いは、頼まれない限り直さない。

## ビルドとテスト

入口は `engine\ci\ci.bat` だけを使う。CMake や MSBuild を直接呼ばない。リポジトリの直下で、PowerShell から実行する。

```
engine\ci\ci.bat test core_unit --filter "Tick*"   # 関係するテストだけ
engine\ci\ci.bat build core                        # ビルドだけ
engine\ci\ci.bat check                             # フォーマット、規約、文書（数秒）
engine\ci\ci.bat                                   # 完了の前に通す：チェック、差分ビルド、テスト
```

- 終了コード 0 が成功。失敗すると、要約したエラーとログの場所を表示する
- `[除外]` は、既知の問題で対象から外しているもの（`engine/ci/known_issues.json`）。作業がそこに関わるなら、確かめられないことを報告する

## 構成

```
engine/libs/<層>/<ライブラリ>/public/<ライブラリ>/   公開ヘッダ
engine/libs/<層>/<ライブラリ>/private/               実装、プラットフォーム固有（private/win/ など）
engine/tests/<種類>/<ライブラリ>/                    unit / integration / smoke / benchmark
engine/ci/                                          ビルド・テスト・チェックの入口
engine/tools/build/                                 C# のツール
```

層は下から、数学 → コア → モジュール → グラフィックス → ゲームエンジン → アプリケーション。

- 依存は上位層から下位層へだけ向ける。数学・コア・モジュールはどの層からも使ってよい。グラフィックス層より上では間を飛ばさない（ゲームエンジン層から `rhi` を直接使わない）
- ライブラリの依存先は project_design.md 3章の表が正本。`check` はこの表を読んで確かめる。依存を変えるときは、先に表の変更を提案する

## コードの要点

- コンパイラは clang-cl。警告はエラーになる
- 例外を使わない。エラーはアサーションか戻り値で伝える
- STL は `slug::core` の型エイリアス（`core::TVector`、`core::String` など）を通して使う
- 所有権は `TReferencePtr`・`TUniquePtr` で持ち、`MakeReference`・`MakeUnique` で作る
- 型・関数は PascalCase、メンバ変数は `m_` + camelCase、テンプレートは `T`、インターフェースは `I` を付ける
- `noexcept`・`const`・`override` を付ける。コピー・ムーブは `= default` か `= delete` を明示する
- `public/` に、OS・グラフィックスAPI・外部ライブラリのヘッダを出さない
- 整形は、編集した行に自動でかかる

## 禁止事項

- **コンソール固有のコード（`private/xbox/`・`private/ps5/`・`private/switch2/`）と、コンソールの SDK・資料を読まない。** 外部のAIサービスに送れないため（ADR 0004）。`engine/` を再帰的に読むシェルのコマンドも使わず、検索には Grep・Glob を使う
- `engine/thirdparty/`・`engine/tools/bin/`・`engine/_workspace/` を編集しない
- 生成されたコードを直接編集しない。生成元を直す
- 強制プッシュ、履歴の書き換え、作業中の変更の破棄をしない
- コミットとプッシュは、頼まれたときだけ行う
- issue に `auto-ai` ラベルを付けない。付けると修正が自動で取り込まれるため、人だけが付ける（ADR 0031）
- チェックやテストを通すために、`rules_baseline.json`・`known_issues.json` に例外を足したり、テストを無効にしたりしない。必要なら理由を添えて提案する

## 完了の定義

次をすべて満たしてから「終わった」と報告する。満たせないものは、そのまま報告する。

- `engine\ci\ci.bat` が成功する
- 新しい機能と不具合の修正に、テストを追加している
- 公開ヘッダの仕様を変えたら、関係する文書も更新している

## 文書

- 日本語で、箇条書きを中心に簡潔に書く。最終的に目指す形を書き、改定の経緯は書かない
- 決定は先に ADR に書き、その後で各文書に反映する。AIは `proposed` で起票し、承認は人が行う
- `document/bussiness/` は、指示がない限り編集しない
- 不具合の issue を作るときは、バグがどのくらい複雑かを「複雑度」の節に文章で書く（[github_ai.md](document/program/github_ai.md) の「不具合の issue の書き方」）
