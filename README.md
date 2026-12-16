# UtiLisp/C

UtiLisp/C 1.15 を現代の macOS・Linux と WebAssembly に移植した版です。添付版の C 処理系と、Lisp で書かれた Lisp-to-C コンパイラを使用しています。Lisp の fixnum は従来どおり符号付き 28 ビットで、一般の整数演算では bignum への昇格が使われます。

[ブラウザで UtiLisp/C Notebook を開く](https://tanakat01.github.io/utilispc/)

## ネイティブ版

CMake 3.18 以降と C コンパイラが必要です。

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --parallel
ctest --test-dir build/native --output-on-failure
./build/native/utilisp -n
```

`-n` でユーザーの `.utilisprc` を読み込まずに起動します。Lisp ファイルを引数で渡すとスクリプトとして実行できます。式を直接評価する場合は `-E '(print (plus 20 22))'` を使います。

既存コンパイラの `compile` は、現在の関数定義から C を生成し、システムの C コンパイラで共有モジュールを作成してロードします。

```lisp
(defun square (x) (times x x))
(compile square)
(codep (getd 'square))
(square 12)
```

`(compfile "example.l" "example.o")` はファイルを共有モジュールに変換し、`(system-code-load "example.o")` で読み込めます。同じコンパイラで生成した `.o` は、そのファイル名を使ってロードしてください。別の C コンパイラを使う場合は、起動前に `CC` を設定するか、Lisp の `cc` に実行ファイル名を設定します。

`(compfile-c "example.l" "example")` は `example.c` と `example.h` を生成します。両方を同じディレクトリに置き、次のようにネイティブモジュールにできます。

```sh
# macOS
cc -std=gnu11 -fno-strict-aliasing -I build/native/share/utilisp/include \
  -dynamiclib -undefined dynamic_lookup -o example.o example.c
# Linux
cc -std=gnu11 -fno-strict-aliasing -I build/native/share/utilisp/include \
  -shared -fPIC -o example.o example.c
```

## WebAssembly ノートブック

Emscripten SDK 4.0.23 を有効にしたシェルでビルドします。Wasm のテストには Node.js が必要です。

```sh
emcmake cmake -S . -B build/wasm -DCMAKE_BUILD_TYPE=Release
cmake --build build/wasm --parallel
ctest --test-dir build/wasm --output-on-failure
python3 -m http.server 8000 --bind 127.0.0.1 --directory build/wasm/site
```

ブラウザで [ローカルのノートブック](http://127.0.0.1:8000/) を開きます。「＋ コード」と「＋ テキスト」は選択中のセルの下に追加します。セルの右上にある **↑／↓** で順序を変更でき、移動後の順序が自動保存、`.ipynb`、Lisp の書き出しに反映されます。「すべて実行」はコードセルを表示順に評価します。

コードはセル左の **▶** または **⌘／Ctrl+Enter** でその場で実行でき、**Shift+Enter** なら実行後に次のセルへ進みます。テキストセルはダブルクリックまたは「編集」で Markdown を編集でき、入力中にプレビューが更新されます。Shift+Enter で整形表示して次のセルへ進みます。 [Google Colab の操作ガイド](https://colab.research.google.com/notebooks/basic_features_overview.ipynb?hl=en-GB)

Markdown には `$ x_0 = x_1 + 1$` のようにインライン数式を記述できます。別行立ての数式は次のように `$$` で囲みます。数式は KaTeX で描画し、`.ipynb` には LaTeX の原文が入ります。ドル記号そのものは `\$` と書けます。

```text
$$
\frac{1}{n}\sum_{i=1}^{n} x_i
$$
```

「ノートブックを保存」と「ノートブックを開く」は Jupyter の `.ipynb` 形式に対応します。セルの種類・順序・本文・実行結果をファイルとブラウザの自動保存に記録します。ファイルを開くと処理系が初期化されます。保存した Lisp の定義や変数はセルを実行して再作成できます。読み込んだ実行結果はテキスト部分を表示し、ほかのデータも `.ipynb` への再保存時に保持します。「Lisp を保存」はコードセルを `.l` ファイルにまとめます。 [Jupyter のノートブック形式](https://nbformat.readthedocs.io/en/latest/format_description.html)

コードセルは同じ処理系の状態を共有します。「C を生成」で選んだセルの `.c` と `.h` をダウンロードできます。ブラウザ内のセル評価にはインタプリタを使い、生成した C のコンパイルと共有モジュールのロードはネイティブ環境で行います。

GitHub リポジトリの **Settings → Pages → Build and deployment → Source** で **GitHub Actions** を選択すると、既定ブランチへの push で `build/wasm/site` が公開されます。 [GitHub Pages の公開元の設定](https://docs.github.com/en/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site)

## 互換性と資料

- 現行のビルドはコピー GC を使用します。旧 Mark and Sweep の `-gctype 1`、固定アドレスのダンプイメージ、旧 32 ビットのコンパイル済みファイルは対象外です。Lisp のソースから再コンパイルしてください。
- AP1000、ULX/X11、旧形式の `program-link`、生アドレスを扱う `address` と `peek` はこのビルドの対象外です。Wasm 版ではシェル実行や OS のシステムコールに制約があります。
- 旧版の Autotools ファイルと資料は `utilispc/` に収録しています。現行版のビルドにはこのページの CMake 手順を使ってください。
- [移植と既知の問題](docs/PORTING.md) · [マニュアル・論文リンク集](docs/REFERENCES.md)

## ライセンス

2026 年の移植部分と、田中哲朗が許諾権限を持つ部分には [MIT License](LICENSE) が適用されます。ULX や旧ビルド補助ファイルには各ファイルの条件が適用されます。対象は [第三者の権利表示](THIRD_PARTY_NOTICES.md) を参照してください。
