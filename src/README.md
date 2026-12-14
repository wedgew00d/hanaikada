# 花筏　Hanaikada　v0.1.2

> GitHub 版はまずリポジトリ直下で `python3 build.py` を実行します。基礎データ `src/valley.bin.xz` を `src/valley.bin` に展開し、単体 HTML を作ります。以下の個別コマンドはその後に `src/` で実行します。自作の `valley.bin` は自動上書きしません。配布版に戻す場合は、作業用データを別の場所へ移してから再ビルドしてください。

2026-12-15　／　橋を渡る電車と追走カメラ

ダウンロードした単体 HTML を WebGL 2 と DecompressionStream に対応するブラウザで開きます。インターネット接続は不要です。電車は橋の上を12秒で1往復します。線路の両端で1.2秒ずつ停車し、尾灯と前照灯が切り替わります。

全景で A を押すと、電車が桜の後ろを通る様子を固定カメラで確認できます。「追走」は車体に合わせてカメラが動きます。OS で視覚効果の低減を有効にしていると、一時停止で始まる場合があります。再生ボタンで開始できます。

| 操作 | 内容 |
| --- | --- |
| 2、追走 | 自動カメラを有効にし、車両を追いかける |
| T、描画設定の「電車の走行」 | 往復走行と元の位置での停車を切り替え。水や桜は独立して再生 |
| 3、水辺 | 橋の下から滝と下流までの寄り |
| W | 旧版の水面と今回の水流を切り替え |
| 描画設定の「水面の動き」 | 水流あり、水だけ静止、旧版の水面を選択 |
| A、Space | 自動カメラと時間の再生をそれぞれ切り替え |
| ドラッグ、ホイール、ピンチ | 旋回、ズーム |
| 右ドラッグ、Shift ＋ドラッグ、二本指 | 平行移動 |
| 1、4 | 全景、桜 |
| M、H、F、S | 表示モード、UI、全画面、PNG 保存 |
| R、左右の矢印キー | 冒頭の全景、1フレームずつ移動 |
| ?view=train | 追走で起動 |
| ?train=0 | 元の位置に停車した状態で起動 |
| ?fixed&frame=140 | 右端での停車を全景で確認。反対側は frame=500 |
| ?view=water&fixed | 水辺の固定カメラで起動 |
| ?view=water&fixed&frame=65&water=0 | 旧版の水面をフレーム65で静止。water=1 が新版、water=2 が水だけ静止 |

「水だけ静止」は水の時刻を先頭に固定します。カメラを動かしたときの反射の変化は残ります。旧版は水流の比較用に再現したもので、表示品質ごとの粒の間引き方は今回の仕様にそろえています。

## HTML を再生成する

Python 3 と NumPy を使います。この src フォルダで以下の順に実行します。配布時の基礎データ valley.bin を同梱しました。新たに生成される river.bin には水の分類と泡・波紋のための粒が加わります。

```sh
python3 water_data.py
python3 pack.py
```

形状生成を含めてやり直す場合は、作業コピーで先に `g++ -std=c++17 -O3 -march=native -fopenmp grove.cpp -o grove` と `./grove` を実行します。作成環境は GCC 14.2、x86-64 です。コンパイラや CPU によって乱数の評価順や丸めが変わり、木の枝ぶりが変化する場合があります。表現の比較には同梱の valley.bin を推奨します。cover.webp はロード中の表示にだけ使う初期画像です。

## 走行の調整

- `grove.cpp` で車両の部品を分類し、背景と車両の光を分けて焼き込みます。生成したデータは1粒16バイトです。
- `rail.inc` はブラウザと CPU レンダーで共有する時間関数です。片道の走行時間が travel、橋の中心からの距離が reach、加速・減速の時間比が ramp です。片道と停車を合わせて6秒です。線路の端と枝の余裕は現在の設定に合わせています。変更時は停止位置と灯火の切替時刻も確認してください。
- `rail.js` が深度順を求める位置を、`rail.glsl` が描画位置・楕円の向き・色を、`rail.h` が CPU 版の位置・向き・色を計算します。shader と CPU 版の部品変換を変更するときは両方を更新します。
- 動画用の固定カメラは環境変数 FIXED=1、車両の中央停車は STATIONARY=1 です。ループ検査はどちらも未設定で行います。

## 動画、検査、PLY

```sh
bash movie.sh
python3 check_loop.py
python3 check_train.py
python3 check_water.py
python3 verify.py desktop
python3 verify.py mobile
g++ -O3 -std=c++17 -march=native -ffast-math water_export.cpp -o water_export
python3 ply.py --frame 65 --water-only
python3 ply.py --frame 495
```

- 動画は GCC、OpenMP、FFmpeg と libx264 で生成します。引数なしで配布動画と同じ全景の旋回カメラ、`bash movie.sh water` で水辺の固定カメラになります。無音、1080×1080、60 fps、12秒です。
- 検査には Python 版 Playwright と Chromium、Pillow、NumPy を使います。Chromium の実行ファイルを手動指定する場合は環境変数 CHROME を設定します。画像や動画は作業フォルダに生成されます。
- PLY は NumPy と SciPy を使う任意の出力です。水だけの場合は33,665粒、全景では795,072粒です。指定したフレームの電車、線路の陰影、水の形・向き・色を固定して出力します。全景の樹木と空中の花びらは基礎データの姿勢です。水面の反射は水辺カメラ基準です。カメラ、時間、被写界深度、グローはファイルに含みません。上方向が逆の環境では `--y-down` で X 軸回りに180度回転できます。容量を抑えるため PLY 本体は同梱していません。

### Houdini での確認用属性

PLY は Y 上、binary little endian、SH 0 次です。元の属性名で取り込まれていれば、Point Wrangle で以下の値を設定できます。通常の点群表示では楕円の半透明合成は別途必要です。外部 DCC での実表示は未確認です。

```c
v@Cd = set(f@f_dc_0, f@f_dc_1, f@f_dc_2) * 0.2820947918 + 0.5;
f@Alpha = 1.0 / (1.0 + exp(-f@opacity));
v@scale = set(exp(f@scale_0), exp(f@scale_1), exp(f@scale_2));
p@orient = set(f@rot_1, f@rot_2, f@rot_3, f@rot_0);
```
