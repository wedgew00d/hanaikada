# 花筏　Hanaikada　v0.1.1

> GitHub 版はまずリポジトリ直下で `python3 build.py` を実行します。基礎データ `src/valley.bin.xz` を `src/valley.bin` に展開し、単体 HTML を作ります。以下の個別コマンドはその後に `src/` で実行します。自作の `valley.bin` は自動上書きしません。配布版に戻す場合は、作業用データを別の場所へ移してから再ビルドしてください。

2026-12-15　／　水流とファイル容量の改善

ダウンロードした単体 HTML を WebGL 2 と DecompressionStream に対応するブラウザで開きます。インターネット接続は不要です。自動旋回中に「水辺」を選び、A でカメラを止めると、水の流れだけを追いやすくなります。電車は停車したままです。

| 操作 | 内容 |
| --- | --- |
| 3、水辺 | 橋の下から滝と下流までの寄り |
| W | 旧版の水面と今回の水流を切り替え |
| 描画設定の「水面の動き」 | 水流あり、水だけ静止、旧版の水面を選択 |
| A、Space | 自動旋回と時間の再生をそれぞれ切り替え |
| ドラッグ、ホイール、ピンチ | 旋回、ズーム |
| 右ドラッグ、Shift ＋ドラッグ、二本指 | 平行移動 |
| 1、2、4 | 全景、車窓、桜 |
| M、H、F、S | 表示モード、UI、全画面、PNG 保存 |
| R、左右の矢印キー | 冒頭の全景、1フレームずつ移動 |
| ?view=water&fixed | 配布動画と同じ水辺の固定カメラで起動 |
| ?view=water&fixed&frame=65&water=0 | 旧版の水面をフレーム65で静止。water=1 が新版、water=2 が水だけ静止 |

「水だけ静止」は水の時刻を先頭に固定します。カメラを動かしたときの反射の変化は残ります。旧版は水流の比較用に再現したもので、表示品質ごとの粒の間引き方は今回の仕様にそろえています。

## HTML を再生成する

Python 3 と NumPy を使います。この src フォルダで以下の順に実行します。配布時の基礎データ valley.bin を同梱しました。新たに生成される river.bin には水の分類と泡・波紋のための粒が加わります。

```sh
python3 water_data.py
python3 pack.py
```

形状生成を含めてやり直す場合は、作業コピーで先に `g++ -std=c++17 -O3 -march=native -fopenmp grove.cpp -o grove` と `./grove` を実行します。作成環境は GCC 14.2、x86-64 です。コンパイラや CPU によって乱数の評価順や丸めが変わり、木の枝ぶりが変化する場合があります。表現の比較には同梱の valley.bin を推奨します。cover.jpg はロード中の表示にだけ使う初期画像です。

## 動画、検査、PLY

```sh
bash movie.sh
python3 check_loop.py
python3 check_water.py
python3 verify.py desktop mobile
g++ -O3 -std=c++17 -march=native -ffast-math water_export.cpp -o water_export
python3 ply.py --frame 65 --water-only
python3 ply.py --frame 0
```

- 動画は GCC、OpenMP、FFmpeg と libx264 で生成します。引数なしで水辺の固定カメラ、`bash movie.sh wide` で全景の旋回カメラになります。配布動画は水辺の固定カメラです。無音、1080×1080、60 fps、12秒です。
- 検査には Python 版 Playwright と Chromium、Pillow、NumPy を使います。Chromium の実行ファイルを手動指定する場合は環境変数 CHROME を設定します。画像や動画は作業フォルダに生成されます。
- PLY は NumPy と SciPy を使う任意の出力です。水だけの場合は33,665粒、全景では795,072粒です。指定したフレームの水の形・向き・色を固定して出力します。全景の樹木と空中の花びらは基礎データの姿勢です。水面の反射は水辺カメラ基準です。カメラ、時間、被写界深度、グローはファイルに含みません。上方向が逆の環境では `--y-down` で X 軸回りに180度回転できます。容量を抑えるため PLY 本体は同梱していません。

### Houdini での確認用属性

PLY は Y 上、binary little endian、SH 0 次です。元の属性名で取り込まれていれば、Point Wrangle で以下の値を設定できます。通常の点群表示では楕円の半透明合成は別途必要です。外部 DCC での実表示は未確認です。

```c
v@Cd = set(f@f_dc_0, f@f_dc_1, f@f_dc_2) * 0.2820947918 + 0.5;
f@Alpha = 1.0 / (1.0 + exp(-f@opacity));
v@scale = set(exp(f@scale_0), exp(f@scale_1), exp(f@scale_2));
p@orient = set(f@rot_1, f@rot_2, f@rot_3, f@rot_0);
```
