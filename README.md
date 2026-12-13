# C++ Video Lab

OpenAI Codex（GPT-6.3 Astra）と、**C++で動画のフレームを作る手法**を試す実験集です。1本目は画面をコードで描き、2本目は1枚の絵をセルに分けて動かします。どちらもC++17でフレームを合成し、FFmpegで無音MP4に書き出します。

| 作例 | 手法 | デモ・仕組み |
| --- | --- | --- |
| 理性は幽体離脱（8秒） | Google Flowで生成した動画を構図と動きの参考にして、雲・街・潜水士・気泡をC++で描き直す。元動画のピクセルは本編の描画には使わない。 | [無音デモ](https://github.com/yo4e/cpp-video-lab/releases/tag/v1.0.0) · [作例と再現手順](docs/risei.md) · [描画の解説](docs/rendering.md) |
| 無料送迎バスと金魚（7秒） | 元の静止画を口・まぶた・尾びれ・吊り革・遠景などに分け、セルの切り替えや視差で動かす。別途生成した動画は参照せず、元絵と動きの指示のみを使用。 | [無音デモ](https://github.com/yo4e/cpp-video-lab/releases/tag/goldfish-bus-v1.0.0) · [ソース・セル・再現手順](examples/goldfish-bus/) · [表情比較PNG](examples/goldfish-bus/docs/expression-comparison.png) |

## 見比べる

「理性は幽体離脱」は色や形をコードで組み立てるので、カメラや逆光を描画の段階で調整できます。「無料送迎バスと金魚」は元絵を残すことを優先しています。金魚が二度口を開け、一拍おいて女の子がまねし、最後に笑う。そのタイミングを、元絵に合わせて作った差分セルで指定します。

[![金魚の口の開閉、女の子のまばたき・口まね・笑顔を並べた比較](examples/goldfish-bus/docs/expression-comparison.png)](examples/goldfish-bus/docs/expression-comparison.png)

## 手元で試す

macOSで動作確認。C++17のコンパイラとFFmpegが必要です。

```sh
# 理性は幽体離脱：先頭3フレームで動作確認（リポジトリ直下）
./render.sh --smoke

# 無料送迎バスと金魚：1フレームだけ描画（FFmpeg不要）
cd examples/goldfish-bus
zsh render.command --frame 123 /tmp/goldfish-smile.png

# 全7秒を書き出す
zsh render.command
```

音源と元のFlow動画は収録していません。金魚の作例には、再描画に必要な元の静止画と切り出し済みのセルが含まれます。
