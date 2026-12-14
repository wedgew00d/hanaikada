# 花筏　Hanaikada

> GitHub 版はまずリポジトリ直下で `python3 build.py` を実行します。基礎データ `src/valley.bin.xz` を `src/valley.bin` に展開し、単体 HTML を作ります。以下の個別コマンドはその後に `src/` で実行します。自作の `valley.bin` は自動上書きしません。配布版に戻す場合は、作業用データを別の場所へ移してから再ビルドしてください。

3D Gaussian Splatting Study 01　／　v0.1.0　／　2026-12-15

春の渓谷に停まる一両の電車。石のアーチの奥に見える水面、窓枠と吊り輪の視差、桜の枝が架線の前後を横切る様子を見比べるための小さなジオラマです。動画では視点が動き、車両の位置は固定です。

## 見る

配布版の HTML を WebGL 2 対応ブラウザで開きます。外部通信、ビルド、画像や学習モデルのダウンロードは不要です。ソースだけを展開した場合も、同じフォルダで `python3 pack.py` を実行すると単体 HTML ができます。

| 操作 | 結果 |
| --- | --- |
| ドラッグ | 視点の旋回。自動旋回を解除し、風と水の時間は進み続ける |
| ホイール、ピンチ | 拡大縮小 |
| 右ドラッグ、Shift ＋ドラッグ、二本指の移動 | 平行移動 |
| ダブルクリック、ダブルタップ、1 | 全景 |
| 2、3、4 | 車窓、水辺、桜 |
| Space、下部のスライダー | 再生の切り替え、フレームの指定 |
| 左右キー | 1フレームずつ移動。先に画面本体へフォーカスを戻す |
| A、R | 自動旋回の切り替え、冒頭の全景に戻る |
| M | 3DGS、法線、深度、点群を巡回 |
| H、F、S | UI、全画面、現在の描画を PNG で保存 |
| URL の末尾に `?frame=180` | 3秒で一時停止して開く。指定範囲は 0 から 719 |

## 最初の比較

1. 全景で3秒に止め、2を押して架線と車体側面を確認します。描画設定から法線方向の厚みを切り、同じ角度で戻します。投影後の最小フィルタはどちらも有効です。
2. 時間を止めたまま半径を0.45倍まで下げます。窓枠と桜の花びらで、同じ半径倍率がどれだけ違う結果になるかを見られます。点群表示は位置の確認用で、半径を一定範囲に制限します。
3. 全景の0、180、540フレームで、桜の枝とパンタグラフ、鳥居と車輪の重なりを見比べます。H で画面の文字を隠せます。手動で回したあとに自動軌道を調べるときは R で戻します。

## ソース構成

| ファイル | 役割 |
| --- | --- |
| grove.cpp、shared.h | 形状生成、遮蔽、照明、点の量子化。乱数の初期値は12015 |
| valley.bin | 配布時点の全ガウシアン。形と色を厳密にそろえるときの基準 |
| base.html、control.js | 表示、操作、フレーム指定、撮影 |
| splats.js | WebGL 2 投影、ソート、合成、ポスト処理 |
| cover.jpg、pack.py | 初期表示用の静止画とオフライン配布用ビルド |
| frame.cpp、movie.sh | CPU での決定論的なフレーム生成と MP4 化 |
| export_ply.py、Hanaikada-v010.ply | 3DGS の静止データ書き出しとその実体 |
| Hanaikada-v010.jpg | 2700 × 2700 のレンダー |
| verify.py、bench.py、check_loop.py | ブラウザ操作、ソフトウェア描画の計測、ループ検証 |
| NOTES.md | 調整の理由、計測結果、制約 |

## 作り直す

配布時の valley.bin から HTML を作る作業には Python 3 の標準ライブラリだけを使います。形を作り直す場合には GCC 14 系、OpenMP、動画には FFmpeg と libx264、初期画像の更新には ImageMagick を使いました。別のコンパイラや CPU では乱数の消費順、浮動小数の丸めにより枝ぶりなどが変わる可能性があります。作業コピーで実行してください。

```sh
g++ -O3 -std=c++17 -march=native -fopenmp grove.cpp -o grove
./grove
bash movie.sh
./frame 1080 0 0 | convert -size 1080x1080 -depth 8 rgb:- -quality 94 cover.jpg
python3 pack.py
python3 export_ply.py
python3 check_loop.py
python3 verify.py desktop mobile
python3 bench.py
```

PLY の書き出しには NumPy と SciPy、ループ検査に NumPy、ブラウザ試験に Python 版 Playwright と Chromium を使います。Playwright 管理外のブラウザを使う場合は環境変数 CHROME に実行ファイルのパスを指定します。verify.py は作業フォルダに検査画像を生成します。

## DCC に持ち込む

PLY は binary little endian、Y 上、SH 0次です。位置は未変形、色は遮蔽と静的照明を含みます。動画用の花吹雪、風、水、反射、カメラ、ポスト処理は含みません。画像から学習した視点依存の高次 SH はありません。CV 系で上下が反転する場合は `python3 export_ply.py --y-down` で X 軸に対して180度回転した版を作れます。

Houdini で読み込んだ場合、属性が元の名前で渡れば下記の Point Wrangle で確認用の値を作れます。通常の点群ビューポートではガウシアンの半透明合成は再現されません。Copy to Points を試す場合は点を間引いてください。

```c
v@Cd = set(f@f_dc_0, f@f_dc_1, f@f_dc_2) * 0.2820947918 + 0.5;
f@Alpha = 1.0 / (1.0 + exp(-f@opacity));
v@scale = set(exp(f@scale_0), exp(f@scale_1), exp(f@scale_2));
p@orient = set(f@rot_1, f@rot_2, f@rot_3, f@rot_0);
```

PLY は書き出しと属性の数値照合まで実施しました。Houdini や外部ビューアでの表示は未確認です。
