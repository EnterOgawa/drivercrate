//------------------------------------------------------------------------------
/**
 * @file provider_worker_index_internal.h
 * @brief 通常workerの固定索引serviceと隔離fixture能力を定義します
 * @version 01.15.00
 * @date 2026/10/11
 * @author Shunji Ogawa
 * @copyright Copyright (c) 2026 EnterSystem CO.,LTD.
 *
 * @par ライセンス
 * SPDX-License-Identifier: Apache-2.0
 * 本ファイルには Apache License, Version 2.0 が適用されます
 * ライセンス全文はプロジェクトルートの LICENSE を参照してください
 * https://www.apache.org/licenses/LICENSE-2.0
 *
 * @par 会社名
 * EnterSystem
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/10/11  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/10/12  同scan取得の固定fixtureと共通HTTP依存を追加
 * Ver.01.02.00 Shunji Ogawa  2026/10/12  同署名索引候補の所有・表示・指定導入境界を接続
 * Ver.01.02.01 Shunji Ogawa  2026/10/12  署名fixture factory型を分離し前置member説明を結合
 * Ver.01.03.00 Shunji Ogawa  2026/10/12  元署名索引の同意・追加形式の安全境界を接続
 * Ver.01.04.00 Shunji Ogawa  2026/10/13  完全依存API fixtureの同worker所有factoryを定義
 * Ver.01.05.00 Shunji Ogawa  2026/10/16  通常索引refreshと非通信worker/UI境界を接続
 * Ver.01.06.00 Shunji Ogawa  2026/10/28  通常検索前の再検出と取得前案内の境界を追加
 * Ver.01.07.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.07.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.07.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.08.00 Shunji Ogawa  2026/11/18  P3同scan fullhost観測と取得直前拒否を接続
 * Ver.01.09.00 Shunji Ogawa  2026/11/20  機種条件付き行の端末型番観測を追加
 * Ver.01.10.00 Shunji Ogawa  2026/11/29  通常検索へASUS基板観測と専用固定取得を追加
 * Ver.01.11.00 Shunji Ogawa  2026/11/29  認証した機種別行を選択時の検査入口へ結合
 * Ver.01.12.00 Shunji Ogawa  2026/11/29  製品の機種別検査を利用者指定ZIPへ接続
 * Ver.01.13.00 Shunji Ogawa  2026/11/29  二段規約索引と認証済み親を同じ端末スキャンへ接続
 * Ver.01.14.00 Shunji Ogawa  2026/11/29  公式Catalog別配布の固定取得を同じ検索に接続
 * Ver.01.15.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の固定取得依存を追加
 * </pre>
 *
 * @note 製品constructorはこの能力を外部入力から作りません
 * @see docs/adr/0329-minimal-index-and-install-binding-contract.md
 */
//------------------------------------------------------------------------------
#pragma once
#include "core/index_capacity_limits.h"
#include "platform/asus_system_identity.h"
#include "platform/inf_dependency_native_internal.h"
#include "platform/provider_worker.h"
#include "platform/signed_index_store.h"
#include "platform/signed_index_refresh.h"
#include "platform/signed_index_asus_model_zip_record.h"
#include "platform/signed_index_acquisition_adapter.h"
#include "platform/official_http_transport.h"
#include "platform/driver_store_inf_transport_internal.h"
#include "platform/driver_package_signature_internal.h"
#include "platform/signed_index_candidate_binding_internal.h"
#include <chrono>
#include <functional>
#include <memory>
#include <optional>

namespace drivercrate::provider_worker_index_detail {
//------------------------------------------------------------------------------
/**
 * @brief 端末内のSMBIOS由来の製造元と製品名だけを読み取ります
 * @return 確認済みの製造元と型番です。読取り不能では不明を返します
 * @note 通信や永続設定の変更は行いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexPlatformMachineIdentity observeIndexPlatformMachine() ;

/** @brief 元lookupと完全scan contextだけをadapter開始へ渡す内部関数型です */
using IndexAcquisitionBegin = std::function<NativeError(
	SignedIndexAcquisitionAdapter &, std::shared_ptr<const SignedIndexRecordLookup>,
	IndexLookupContext, IndexTargetOs, std::optional<std::chrono::sys_seconds>)> ;
/** @brief 同scan fullhostと明示readerだけを既adapterへ渡す内部関数型です */
using IndexHostAcquisitionBegin = std::function<NativeError(
	SignedIndexAcquisitionAdapter &, std::shared_ptr<const SignedIndexRecordLookup>,
	IndexLookupContext, IndexScanHostSnapshot, WindowsHostPlatformObserver,
	std::optional<std::chrono::sys_seconds>)> ;
/** @brief 実member hashを照合する内部署名fixtureの単独所有factory型です */
using PackageSignatureFixtureFactory =
	std::function<std::unique_ptr<driver_package_signature_detail::ScopedFixture>()> ;
/** @brief Worker生成前に固定し、そのworkerだけが呼ぶ非通信serviceです */
struct Services {
	/// 同じ実保護store reloadへ戻る所有callback
	std::function<IndexStoreResult( std::optional<std::chrono::sys_seconds>)> load ;
	/// 信頼UTCを確認できない場合はnulloptを返すcallback
	std::function<std::optional<std::chrono::sys_seconds>()>				 utc ;
	/// 協調期限へ使用する単調時計
	std::function<std::chrono::steady_clock::time_point()>					 monotonic ;
	/// 一operation最大record。固定製品上限以下です
	std::size_t				  maximumRecords{index_capacity::RECORDS} ;
	/// 一operation最大callback。固定製品上限以下です
	std::size_t				  maximumCalls{index_capacity::WHOLE_PUBLIC_IDS} ;
	/// 一operation最大関係tuple。固定製品上限以下です
	std::size_t				  maximumRelations{index_capacity::RETAINED_RELATIONS} ;
	/// 超過後は新規処理を開始しない協調期限。最大30秒です
	std::chrono::milliseconds duration{index_capacity::SCAN_MILLISECONDS} ;
	/// Workerだけが確認するOS条件。不明では取得対象を作りません
	std::function<std::optional<IndexTargetOs>()>							 targetOs ;
	/// 内部createAcquisitionFixtureだけが固定fixture-mainの開始関数を保持します
	IndexAcquisitionBegin													 beginAcquisition ;
	/// 同scanの初回/取得直前に使う明示observerです。空をnativeへ補完しません
	WindowsHostPlatformObserver												 hostPlatform ;
	/// 内部fixtureだけの固定fullhost開始です。既product/fake profileを変更しません
	IndexHostAcquisitionBegin												 beginHostAcquisition ;
	/// 内部fixtureの完全な低位HTTP呼出し表。製品入口は空です
	std::function<OfficialHttpTransport()>									 httpTransport ;
	/// 内部fixtureの回線分類境界。製品入口はWindows標準境界を使用します
	std::function<std::unique_ptr<IOfficialNetworkCostReader>()>			 costReader ;
	/// 内部factoryが全低位Windows表を同worker lifetimeへ固定します。製品は空です
	std::function<std::unique_ptr<driver_store_inf_detail::ScopedFixture>()> driverStoreFixture ;
	/// 実INF/CAT/member hashを全共通処理で検査する固定内部署名表。製品は空です
	PackageSignatureFixtureFactory											 signatureFixture ;
	/// Installer専用の完全Authenticode表を同workerへ固定します。製品は空です
	std::function<std::unique_ptr<driver_package_signature_detail::ScopedAuthenticodeFixture>()>
		authenticodeFixture ;
	/// Installer専用の完全launch表を同workerへ固定します。製品は空です
	std::function<std::unique_ptr<signed_index_candidate_binding_detail::ScopedInstallerFixture>()>
																				  installerFixture ;
	/// 同workerで全五APIを所有する依存検査fixtureです。製品入口は空です
	std::function<std::unique_ptr<inf_dependency_native_detail::ScopedFixture>()> dependencyFixture ;
	/// 製品固定refreshまたは明示完全fakeです。空は既存の純local fixtureで、nativeへ補完しません
	std::function<IndexRefreshSummary( const ProviderScanCancellation &)>		  refresh ;
	/// 通常検索前の再検出です。製品二引数入口だけnative、空のfixtureは補完しません
	std::function<HardwareRefreshResult()>										  hardwareRefresh ;
	/// 機種条件付き索引用の端末内型番観測です。空は不明として扱います
	std::function<IndexPlatformMachineIdentity()>								  platformMachine ;
	/// 機種別ZIPに使う同端末の基板観測です。空のfixtureを補完しません
	std::function<NativeError( AsusSupportPageRequest &, bool &)>				  asusBoard ;
	/// 通常本文の処理後にだけ呼ぶ、同じ認証済み親を借りる固定匿名入口です
	std::function<AsusModelZipRefreshResult(
		const AuthenticatedIndexAssetBytes &, const AuthenticatedAsusModelZipIndex *,
		std::chrono::steady_clock::time_point, const ProviderScanCancellation &)>
		refreshAsusModelZip ;
	/// 親v2を確認した同じ通常スキャンだけで呼ぶ二段規約専用の固定匿名入口です
	std::function<LinkedTermsRefreshResult( const IndexRecordsSchemaReceipt &,
										   std::chrono::steady_clock::time_point,
										   const ProviderScanCancellation &)>
		refreshLinkedTerms ;
	/// 同じ親v2だけを借用する公式Catalog別配布の固定匿名取得です
	std::function<CatalogOverflowRefreshResult( const IndexRecordsSchemaReceipt &,
											   std::chrono::steady_clock::time_point,
											   const ProviderScanCancellation &)>
		refreshCatalogOverflow ;
	/// 通常検索と同じ親v2に結ぶ配置付きSFX専用索引の取得依存
	std::function<ParentBoundIndexRefreshResult( const IndexRecordsSchemaReceipt &,
												std::chrono::steady_clock::time_point,
												const ProviderScanCancellation &)>
		refreshCopyInf ;
	/// 同workerの検査入口です。同一の実タスクと元署名行を同期で借用します。空の場合は閲覧用です
	std::function<OfficialPreparationTransferResult( const AsusModelZipIndexRecord &,
													const OfficialPreparationTask &,
													const PreparationCancellation &)>
		 inspectAsusModelZip ;
	/// 同じ元行に対する利用者指定ZIPを実検査する固定製品入口です。内部fixtureは既定で無効です
	bool asusLocalZipInspection{} ;
} ;
/** @brief Unit専用serviceをprivate worker constructorへ結ぶ内部能力です */
struct Access {
	/**
	 * @brief 実command queueと通常ScanCommandを使用する隔離workerを作ります
	 * @param[in] providerFactory 非通信Providerをworker内で生成する関数
	 * @param[in] restoreFactory 実復旧APIを呼ばない生成関数
	 * @param[in] services 真署名・隔離storeだけを使用するservice
	 * @return 通知Windowを持たない実worker。実native fallbackを許可しません
	 */
	[[nodiscard]] static std::unique_ptr<ProviderWorker> create( ProviderFactory		providerFactory,
																RestorePointFactory restoreFactory,
																Services			services) ;
	/**
	 * @brief 真署名隔離snapshotの固定取得policyへ限定した実workerを作ります
	 * @param[in] providerFactory 同threadの非通信inventory Provider生成関数
	 * @param[in] restoreFactory 実復旧APIを呼ばない生成関数
	 * @param[in] services 同scanの実store再認証・完全fake HTTP・costの依存
	 * @return 任意鍵や許可boolを受けない内部worker。完全fake依存欠損ではnullptrです
	 */
	[[nodiscard]] static std::unique_ptr<ProviderWorker> createAcquisitionFixture(
		ProviderFactory providerFactory, RestorePointFactory restoreFactory, Services services) ;
} ;
} // namespace drivercrate::provider_worker_index_detail
