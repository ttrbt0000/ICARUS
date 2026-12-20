# Third-Party Notices

ICARUSは第三者のテンプレート、ライブラリおよび描画技術を利用しています。各コンポーネントには元のライセンスや利用条件が適用されます。本書は、ICARUS全体に第三者ライセンスを付与するものではありません。

## Direct3D Game VS project templates

- 提供元：Chuck Walbourn / Microsoft
- ライセンス：MIT License
- 用途：Direct3D 11初期化、デバイス・スワップチェーン管理、ゲームループ等の開発基盤
- 関連ファイル（代表例）：`Src/Main.cpp`、`Src/pch.h`、`Src/Framework/Common/DeviceResources.h`、`Src/Framework/Common/DeviceResources.cpp`、`Src/Framework/Common/StepTimer.h`、`Src/Application/Game.h`、`Src/Application/Game.cpp` 等
- 公式プロジェクト：[walbourn/directx-vs-templates](https://github.com/walbourn/directx-vs-templates)
- ライセンス原文：[Direct3D_Template_LICENSE.txt](Licenses/Direct3D_Template_LICENSE.txt)

添付のライセンスは公式リポジトリのmainブランチから取得したものです。実際に使用したテンプレートのリビジョンは未特定のため、元の配布パッケージに含まれていた著作権表示・ライセンスも確認し、差異があれば保持してください。テンプレート由来のファイルは本作品向けに変更・拡張されています。

## DirectX Tool Kit for DirectX 11

- 提供元：Microsoft Corporation
- ライセンス：MIT License
- 使用パッケージ：`directxtk_desktop_win10` Version 2026.5.8.1（`packages.config` および `FlightGame.vcxproj` に記載）
- 用途：SimpleMath、キーボード・マウス入力、SpriteBatch／SpriteFont、WIC画像読み込み、描画補助、オーディオ等
- 公式プロジェクト：[microsoft/DirectXTK](https://github.com/microsoft/DirectXTK)
- パッケージ：[NuGet](https://www.nuget.org/packages/directxtk_desktop_win10/2026.5.8.1)
- ライセンス原文：[DirectXTK_LICENSE.txt](Licenses/DirectXTK_LICENSE.txt)（公式may2026タグ）

依存ライブラリ自体はNuGetパッケージの復元により導入する構成です。実際の配布パッケージに含まれる追加の通知がある場合は、それらも保持してください。

## Open Asset Import Library (Assimp)

- 提供元：Assimp Team
- ライセンス：BSD 3-Clause License（付属コンポーネント・データには個別条件があります）
- 使用バージョン：6.0.4（vcpkgポートリビジョン3、`assimp:x64-windows` 6.0.4#3）
- 用途：FBX等の3Dモデルの読み込み
- 関連ファイル：`Src/Framework/Graphics/Model/Model.h`、`Src/Framework/Graphics/Model/Model.cpp`
- 公式プロジェクト：[assimp/assimp](https://github.com/assimp/assimp)
- ライセンス原文：[Assimp_LICENSE.txt](Licenses/Assimp_LICENSE.txt)（[公式v6.0.4タグ](https://github.com/assimp/assimp/blob/v6.0.4/LICENSE)）

使用バージョンは開発環境の `vcpkg list` により確認しました。ライセンスは公式のv6.0.4タグから取得した原文です。[vcpkgのバージョン定義](https://github.com/microsoft/vcpkg/blob/master/versions/a-/assimp.json) で6.0.4#3に対応するポートの定義を確認し、アップストリームの同じタグとLICENSEを使用することを確認しました。

将来Assimpやその依存ライブラリのバイナリを配布する際は、各パッケージの `share/<package>/copyright` 等の通知を確認し、配布物に必要な原文を同梱してください。

## ACES Filmic Tone Mapping Curve（技術クレジット）

- 著者：Krzysztof Narkowicz
- 参考：[ACES Filmic Tone Mapping Curve](https://knarkowicz.wordpress.com/2016/01/06/aces-filmic-tone-mapping-curve/)（2016年1月6日）
- 用途：HDRからLDRへのトーンマッピング
- 関連ファイル：`Src/Framework/Shaders/PostProcess/ToneMappingCommon.hlsli`
- 紹介記事の近似式と一致する実装が含まれています。記事では掲載HLSLコードの利用条件としてCC0またはMITが示されており、本書ではCC0による利用としてクレジットします。
- CC0原文：[CC0-1.0.txt](Licenses/CC0-1.0.txt)

## Visual Studio .gitignore template

- 提供元：GitHubおよびコントリビューター
- ライセンス：CC0-1.0
- 用途：Visual Studioの生成ファイル等のバージョン管理対象外設定
- 公式プロジェクト：[github/gitignore](https://github.com/github/gitignore)
- ライセンス原文：[CC0-1.0.txt](Licenses/CC0-1.0.txt)

## Windows SDK / DirectX 11

本作品はWindows SDKのAPIおよびライブラリを利用しています。これらにはSDK固有の利用・再配布条件が適用されます。SDK本体を本リポジトリのライセンスの対象とするものではありません。

## 外部アセット

モデル、テクスチャ、効果音等の第三者素材は、個々の配布元が定めるライセンス・利用条件に従います。第三者素材の著作権は各権利者に帰属します。

素材の配布元・権利者・ライセンスは素材ごとに確認し、必要なクレジットを記載してください。

