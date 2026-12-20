# ICARUS

高速で飛ぶことの爽快感を追求した3Dフライトゲーム。

戦闘機を自由に操り、広大な地形を高速で駆け抜ける飛行体験を目指して制作しています。機体の速度だけに頼らず、直感的な飛行操作、追従カメラ、地形描画、各種エフェクトを組み合わせてスピード感を表現しています。

本リポジトリは、就職活動・作品審査における実装内容の確認を目的としたソースコード公開用リポジトリです。現在は開発中です。

## 作品情報

| 項目 | 内容 |
| --- | --- |
| 作品名 | ICARUS |
| ジャンル | 3Dフライトゲーム |
| 制作人数 | 1人（個人制作） |
| 対応環境 | Windows PC |
| 開発言語 | C++17 / HLSL |
| 描画API | DirectX 11 |
| 開発環境 | Visual Studio 2022（MSVC v143）/ Windows SDK |
| バージョン管理 | Git / GitHub |

## 主な実装内容

- **3D飛行制御**：Quaternionによる機体の姿勢管理、マウス入力のデッドゾーン処理、速度に応じた飛行挙動と入力の平滑化。
- **カメラ制御**：機体に追従するカメラ、コックピット視点、速度に応じた視野角制御、タイトル画面のカメラ演出。
- **モーションブラー**：地形を対象とするモーションブラーとフレーム時間に応じた強度補正。
- **機体エフェクト**：排気炎・発光・熱歪み・翼端ベイパーなどの飛行状態に連動する表現。
- **地形描画**：ハイトマップを用いた地形生成、地形の描画・高度取得・衝突判定。
- **大気散乱**：太陽方向や高度に応じた空の描画、トランスミッタンス、空の色、多重散乱、遠景の大気遠近法に関するLUT処理。
- **シャドウマップ**：Cascaded Shadow Maps（CSM）による距離に応じた影の描画。
- **ゲームシステム**：シーン管理、敵機AI、武装・投射物・衝突判定、HUD、タイトル・ゲーム・リザルト間の画面遷移。

## 操作方法

現在のソースコードに基づく操作です。開発の進行により変更される場合があります。

| 操作 | 入力 |
| --- | --- |
| ゲーム開始 | Space / Enter |
| 機体の旋回・ピッチ | マウス移動 |
| 加速 / 減速 | W / S |
| 機銃 | マウス左ボタン |
| ミサイル | Space |
| カメラ切り替え | V |
| 後方確認（TPS視点） | C（長押し） |
| リザルトからタイトルへ | Space / Enter |
| 終了 | Esc |

## ディレクトリ構成

```text
ICARUS/
├── Assets/                      # モデル、テクスチャ、効果音、シェーダー
├── Src/
│   ├── Application/             # ゲーム固有の処理
│   │   ├── Camera/
│   │   ├── Config/
│   │   ├── Controllers/
│   │   ├── DebugTools/
│   │   ├── Effects/
│   │   ├── Rendering/
│   │   ├── Scenes/
│   │   ├── Systems/
│   │   ├── UI/
│   │   └── World/
│   ├── Framework/               # 汎用的な基盤処理
│   │   ├── Common/
│   │   ├── Graphics/
│   │   ├── Input/
│   │   ├── Shaders/
│   │   └── Sound/
│   ├── Main.cpp
│   └── pch.h
├── FlightGame.sln
├── FlightGame.vcxproj
├── packages.config
├── Licenses/
├── THIRD_PARTY_NOTICES.md
└── README.md
```

## ビルド方法

実行ファイルは同梱していません。ビルドには以下の環境と依存ライブラリが必要です。

### 必要環境

- Windows PC
- Visual Studio 2022（C++によるデスクトップ開発、MSVC v143、Windows SDK）
- DirectX 11対応のグラフィックス環境
- DirectX Tool Kit（NuGet: `directxtk_desktop_win10` 2026.5.8.1）
- Assimp 6.0.4（vcpkg: `assimp:x64-windows` 6.0.4#3、MSBuild統合）

### 手順

1. リポジトリを取得し、`FlightGame.sln` をVisual Studioで開きます。
2. ソリューションの構成を `Release`、プラットフォームを `x64` に設定します（開発時は `Debug | x64` でも可）。
3. ソリューションのNuGetパッケージを復元します。`packages.config` に記載されたバージョンのDirectX Tool Kitが必要です。
4. vcpkgでAssimp（`assimp:x64-windows`）を導入し、Visual Studio（MSBuild）との統合を設定します。開発環境では6.0.4#3を使用しています。別のPCでは、以下をvcpkgのインストール済みフォルダで実行できます。ただし、取得するバージョンはvcpkgのポート定義に依存するため、同じバージョンで再現するには対応するポート定義を使用してください。

   ```cmd
   vcpkg.exe install assimp:x64-windows
   vcpkg.exe integrate install
   ```

5. ソリューションをビルドします。`MeshContentTask` が見つからない場合は、Visual Studioのインストール環境で対応するビルドカスタマイズが利用できるか確認してください。
6. Visual Studioから起動します。アセット参照はプロジェクトルートを基準とする相対パスであるため、必要に応じて作業ディレクトリをプロジェクトルートに設定してください。

別のPCでのクリーンビルドは未検証です。使用環境によっては外部ライブラリの導入設定やランタイムDLLの配置が必要になります。

## 制作者

**東 幸助**

専門学校HAL大阪 ゲーム4年制学科  
3D・XRゲームプログラマー専攻  
ゲームプログラマー志望

## クレジット・ライセンス

本作品は、Chuck Walbourn氏によるDirect3D Game VS project templatesを土台に、ゲーム固有の機能を追加・拡張しています。

本リポジトリの制作者独自のコードには、オープンソースライセンスを付与していません。第三者のコード、ライブラリおよび素材には、それぞれのライセンス・利用条件が適用されます。

詳しくは [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) および [Licenses/](Licenses/) を参照してください。
