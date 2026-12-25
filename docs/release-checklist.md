# Release checklist — DriverCrate 1.0.45 App

## アプリの更新確認用ファイル

- 署名付きの製品版を `scripts/package-app-setup.ps1` で作成し、結果の `updateMetadata` が指す `DriverCrate-update.json` を正式リリースに添付する。
- タグ、Setupの固定名、サイズ、SHA-256、配布URLを照合する。公開後は最新版へのリンクからも取得し、添付した内容と一致することを確認する。


対象は利用者向けAppとApp用Setupだけです。私有Collector/収集用Setup/定義/registry、driver本体や実端末情報は公開しません。
この一覧は工程条件であり、未完了項目を過去版の成功で埋めません。最新のrelease指示は必要なsource push/tag/Release登録を含み、
既存Publicへの反映のための汎用再承認flowは追加しません。新たなvisibility変更は別判断です。

変更点は[1.0.45のリリースノート](release-notes-1.0.45.md)に記載します。

## 今回の順序

公開するソース集合を固定し、そのsnapshot自身からbuildと試験を行います。受入した最終Appのコード署名を確認してから、同じsnapshotの手順でZIPとSetupを作成します。Setupの内部engine・解除用EXE・外側EXEも署名し、配布物の受入後にsource/tag/Releaseを公開します。利用者が手動署名する場合も各段階で原byteと署名を検証し、完了連絡だけで合格にしません。旧版の公開assetと索引は保持します。

## Sourceと検証

既存Public mainのconsumer構成を正本とし、署名付き索引と個別候補の期限分離、および回帰試験を含めます。静的閉包、開発中の試験、公開snapshot自身のfresh buildと試験を区別します。

- [ ] CMake正本、VERSIONINFO、package、Release title、tag v1.0.45を一致させる。
- [ ] consumerの明示集合についてpath/mode/checkout byte/SHA-256、include/fixture/文書link、license/noticeを固定する。
- [ ] 私有source/registry/定義、work、鍵、credential、inventory、driver、build/PDB、個人絶対pathを除外する。
- [ ] 公開mainの既履歴を親として保持する。Private履歴の混入・force・root作り直しをしない。
- [ ] 最終snapshot自身から唯一buildでfresh x64 Debug/Releaseのconsumer全targetと固定したunit/UI/関連Python/PSを確認する。
- [ ] format/source規約/DoxygenとRelease静的解析を確認し、原失敗・未実施を保持する。
- [ ] 通常公開profile/公開鍵/policy、実導入同意・復旧・失効・privacyを維持する。

## 署名と配布

- [ ] snapshot/source/cacheの結合を保ち、最終Appの原byte/profileを受入する。
- [ ] 指定SDK hash・証明書・chainを検査し、既helperのApp roleと同じ検証境界で署名する。手動署名では受入済み最終PEだけを渡し、秘密鍵をexportせずPINを保存しない。
- [ ] 署名以外の原byte保持、指定signer、時刻証明、WinVerifyTrustを確認する。
- [ ] 公開snapshot自身のpackage-app-setup.ps1から署名App/profile・公開README/NOTICE・App用issを包装する。Private側scriptとの混成を避ける。
- [ ] Inno SignTool/SignedUninstallerで内部engine/解除EXEとouterを署名し、通常user用Setupの版・発行元・署名・5file展開を確認する。内部PEへAppのAMD64 gateを流用しない。
- [ ] 署名後App/profile/shaを一致させ、五fileだけのZIPを展開照合して最終checksumを計算する。
- [ ] Setup/ZIPのREADME画像・guideを同版tagのURLへ解決し、source版の相対参照も維持する。
- [ ] output直下の固定名を更新し、旧変更byteを外へ保全する。私有配布物と実行時logは保持する。
- [ ] 候補配布物を保全後、唯一buildを通常source/optionsへ戻してD/R復帰を確認する。失敗時もfinallyで復帰する。

## 公開とreadback

- [ ] 新旧の索引入口を同じ公開世代で匿名取得し、旧版と新版でそれぞれ署名と取得結果を検証する。 [ADR 0607](adr/0607-independent-signed-index-record-expiry.md)

- [ ] source/配布物/必要検証と未確認を主担当が受入する。署名前の実績を署名後の実導入成功へ換算しない。
- [ ] 通常commit/pushと明示tagを行い、--verify-tag付きdraft Releaseへ検証済みSetup/checksum・ZIP/checksum・更新情報JSONの五assetの明示pathを添付する。
- [ ] draftの五assetのsize/SHA-256を照合してから正式latestへ公開する。既公開リリースを保持し、受入後に新しい版をlatestへ切り替える。
- [ ] commit/tag/Release/version/asset byteとSHA-256をremoteから確認する。output/*、--clobber、不確定操作の盲目的retryは使わない。

全台帳の同時fresh成功、七日自然運用、全機器への実導入、別PC移設は今回App Releaseの一律前提にしません。
索引の原署名/hash/期限・既公開asset/authorityは維持します。
