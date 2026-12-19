---
name: record-decision
description: 設計・開発環境・事業の決定を ADR に記録し、各文書に反映するときの手順。文書の【未決】が決まったときにも使う。
---

[ADR の README](../../../document/adr/README.md) の書き方と決まりに従う。

1. `document/adr/template.md` を元に、次の番号で書く。ユーザーが決めたことは `accepted`、AIからの提案は `proposed` にする
2. README の一覧に加える
3. 関係する文書に、決まった内容と ADR へのリンクを書き、【未決】を消す。`document/bussiness/` は、ユーザーが反映を求めているときだけ編集する
4. `engine\ci\ci.bat check` で、リンクと一覧を確かめる
