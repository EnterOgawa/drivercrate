//------------------------------------------------------------------------------
/**
 * @file signed_index_refresh.h
 * @brief 固定署名索引のrefreshと非機密な保存観測を定義します
 * @version 01.06.00
 * @date 2026/10/16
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/16  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/08  同一currentの保護cache再認証と通信省略を追加
 * Ver.01.01.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.01.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.00 Shunji Ogawa  2026/11/28  固定入口と署名スキーマを照合する内部依存を追加
 * Ver.01.03.00 Shunji Ogawa  2026/11/29  親v2と機種別索引を結ぶ端末取得境界を追加
 * Ver.01.04.00 Shunji Ogawa  2026/11/29  親v2に結合する二段リンク規約索引の端末取得を追加
 * Ver.01.05.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引の端末取得と専用通信の観測を追加
 * Ver.01.06.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の親付き取得を追加
 * </pre>
 * @note URL・snapshot・候補・grantを通常summaryへ保持しません
 */
//------------------------------------------------------------------------------
#pragma once
#include "platform/official_http_client.h"
#include "platform/signed_index_asus_model_zip.h"
#include "platform/signed_index_manifest_internal.h"
#include "platform/signed_index_records.h"
#include "platform/signed_index_store.h"
#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string_view>

namespace drivercrate {
/** @brief 通信成功、明示cache、停止と拒否を区別します */
enum class IndexRefreshStatus {
	/// 全検査が成功しました。通常索引では保存snapshotも確認済みです
	REFRESHED,
	/// 更新失敗を保持した現在有効なcache観測です
	AUTHENTICATED_CACHE,
	/// 元HTTPまたは通信診断を保持します
	HTTP_FAILED,
	/// 信頼UTCがありません
	TIME_UNAVAILABLE,
	/// 署名・key・時刻・意味の拒否です
	MANIFEST_REJECTED,
	/// 原gzipのsize/hash/展開の拒否です
	ASSET_REJECTED,
	/// 原record/schema/使用時期限の拒否です
	RECORDS_REJECTED,
	/// 最新head再確認または保存の拒否です
	STORE_FAILED,
	/// 同workerの協調停止です。commit事実とは別です
	CANCELLED,
	/// 同refreshの固定期限です
	TIMED_OUT,
	/// 依存欠損・確保・例外を成功にしません
	INTERNAL_FAILURE,
	/// Currentと全再認証済み保存索引が一致し、本体を再取得しませんでした
	UNCHANGED
} ;
/** @brief Snapshot能力を含まないstore結果の要約です */
struct IndexRefreshStoreObservation {
	/// 実store区分です
	IndexStoreStatus						 status{IndexStoreStatus::STATE_REJECTED} ;
	/// 原commit事実です
	IndexStoreCommitDisposition				 commit{IndexStoreCommitDisposition::NO_CHANGE} ;
	/// 元保存診断です
	NativeError								 error{} ;
	/// 元世代/署名拒否です
	std::optional<SignedIndexManifestStatus> manifestStatus ;
	/// 実store由来の高水位です
	std::optional<std::uint64_t>			 persistedGeneration ;
	/// 現在有効なsnapshotを観測した事実だけです。能力ではありません
	bool									 usableSnapshot{} ;
} ;
/** @brief UIへ渡せる非機密な観測です。候補や許可ではありません */
struct IndexRefreshSummary {
	/// 終端区分です
	IndexRefreshStatus							status{IndexRefreshStatus::INTERNAL_FAILURE} ;
	/// Cache利用時も元refresh失敗を保持します
	NativeError									error{} ;
	/// 停止判定後も元HTTP/WinHTTP失敗を独立保持します
	NativeError									httpError{} ;
	/// 最後に実観測したHTTP statusです
	std::uint32_t								httpStatus{} ;
	/// 実送信開始回数です
	std::uint32_t								sends{} ;
	/// 拒否probeを含む原受信数です
	std::uint64_t								receivedBytes{} ;
	/// 原manifest拒否です
	std::optional<SignedIndexManifestStatus>	manifestStatus ;
	/// 原asset拒否です
	std::optional<IndexAssetBytesStatus>		assetStatus ;
	/// 原schema拒否です
	std::optional<IndexRecordsStatus>			recordsStatus ;
	/// 認証したmanifest世代です
	std::optional<std::uint64_t>				attemptedGeneration ;
	/// commitの確定/不確定を独立保持します
	IndexRefreshStoreObservation				store ;
	/// 明示再認証の結果です
	std::optional<IndexRefreshStoreObservation> cache ;
	/// 同一currentの再利用または元HTTP失敗を保持したcache利用です
	bool										usedAuthenticatedCache{} ;
} ;
//------------------------------------------------------------------------------
/**
 * @brief 固定GitHubと固定保護storeだけを同期workerでrefreshします
 * @param[in] cancellation 同worker寿命中の非blocking取消しです。空は取消しなしです
 * @return 元失敗・commit事実・明示cacheを保持する非機密summaryです
 * @note 呼出しはnetwork/保存を行います。UIからURL/path/trustを指定できません
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexRefreshSummary refreshFixedSignedIndex(
	const HttpCancellationCallback &cancellation = {}) noexcept ;

/** @brief 機種別だけの取得結果です。通常索引の有効性とは独立です */
struct AsusModelZipRefreshResult {
	/// 専用取得の終端です。通常のrefresh結果を上書きしません
	IndexRefreshStatus							  status{IndexRefreshStatus::INTERNAL_FAILURE} ;
	/// 原HTTP又はcodecの診断です
	NativeError									  error{} ;
	/// 専用入口で最後に確認したHTTP statusです。送信前の拒否は0です
	std::uint32_t								  httpStatus{} ;
	/// 専用入口とGZipの実送信数です
	std::uint32_t								  sends{} ;
	/// 認証済みの同じ親と同じ現在ポインターへ結ぶ専用本文です
	std::optional<AuthenticatedAsusModelZipIndex> index ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 通常索引の認証済み親v2に結ぶ固定の機種別索引を取得します
 * @param[in] parent 同じ端末操作の通常v2原GZip認証です
 * @param[in] cached 同一マニフェストの場合だけ再利用を許す直前の認証済み本文です
 * @param[in] deadline 同じ操作の共有単調期限です
 * @param[in] cancellation 同じworkerの停止確認です
 * @return 専用取得の原診断と認証済み本文です
 * @note 同期の匿名取得専用です。通常索引のstore・世代下限・候補を変更しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] AsusModelZipRefreshResult refreshFixedAsusModelZipIndex(
	const AuthenticatedIndexAssetBytes &parent, const AuthenticatedAsusModelZipIndex *cached,
	std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback		 &cancellation = {}) noexcept ;

/** @brief 親v2に結合する一用途の取得結果です。通常索引の有効性とは独立です */
struct ParentBoundIndexRefreshResult {
	/// 専用取得の終端です。通常のrefresh結果を上書きしません
	IndexRefreshStatus							 status{IndexRefreshStatus::INTERNAL_FAILURE} ;
	/// 原HTTP又はcodecの診断です
	NativeError									 error{} ;
	/// 最後に試行した専用取得のHTTP statusです。応答前の失敗は0です
	std::uint32_t								 httpStatus{} ;
	/// 専用入口とGZipの実送信数です
	std::uint32_t								 sends{} ;
	/// 同じ親に結合した専用本文の原取得元、原行、展開ハッシュと排他的期限です
	std::optional<IndexConsumerSupplementResult> index ;
	/// 専用ポインターとGZipから実受信した原バイト数です。拒否probeも含みます
	std::uint64_t								 receivedBytes{} ;
	/// 専用署名を拒否した元の検査区分です
	std::optional<SignedIndexManifestStatus>	 manifestStatus ;
	/// 専用GZipの原バイト検査の拒否区分です
	std::optional<IndexAssetSupplementStatus>	 assetStatus ;
	/// 原行と参照の検査を拒否した区分です
	std::optional<IndexRecordsStatus>			 recordsStatus ;
} ;

/** @brief 二段リンク規約索引の専用取得結果です */
using LinkedTermsRefreshResult = ParentBoundIndexRefreshResult ;

/** @brief Catalog追加配布索引の専用取得結果です */
using CatalogOverflowRefreshResult = ParentBoundIndexRefreshResult ;

//------------------------------------------------------------------------------
/**
 * @brief 通常索引の認証済み親v2に結ぶ固定の二段リンク規約索引を取得します
 * @param[in] parent 同じ端末操作の通常v2原GZipと通常本文を認証した不変値です
 * @param[in] deadline 同じ操作の共有単調期限です
 * @param[in] cancellation 同じworkerの停止確認です。空は取消しなしです
 * @return 専用取得の原診断と、同じ親に結合した元取得元・原行・展開ハッシュ・排他的期限です
 * @pre 親の公式Catalog欄にWindows最低buildの根拠がある場合は呼出しworkerをMTAにします
 * @note 同期の匿名取得です。保護storeへの入出力を行わず、個別行の期限は照合と取得で別途確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] LinkedTermsRefreshResult refreshFixedLinkedTermsIndex(
	const IndexRecordsSchemaReceipt &parent, std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation = {}) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 認証済み親v2に結ぶ固定のCatalog追加配布索引を取得します
 * @param[in] parent 同じ端末操作の通常v2原GZipと通常本文を認証した不変値です
 * @param[in] deadline 同じ操作の共有単調期限です
 * @param[in] cancellation 同じworkerの停止確認です。空は取消しなしです
 * @return 専用取得の元診断と、同じ親に結合した元取得元・原行・展開ハッシュ・排他的期限です
 * @pre 公式CatalogのWindows最低buildを照合する呼出しworkerをMTAにします
 * @note 同期の匿名取得です。保存や他の補足の更新を行わず、個別行の期限は利用時に確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] CatalogOverflowRefreshResult refreshFixedCatalogOverflowIndex(
	const IndexRecordsSchemaReceipt &parent, std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation = {}) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 認証済み親v2に結ぶ配置付きSFX専用索引を固定先から匿名取得する
 * @param[in] parent 同じ端末操作で署名と元本文を認証した不変値
 * @param[in] deadline 同じ操作の共有単調期限
 * @param[in] cancellation 同じworkerの停止確認。空は取消しなし
 * @return 専用取得の元診断と同じ親で認証した専用本文
 * @pre 親が公式Catalog欄を持つ場合はWindows照合を行うworkerをMTAにする
 * @note 端末の保護storeを更新しない。行の利用時は元行期限を個別に確認する
 */
//------------------------------------------------------------------------------
[[nodiscard]] ParentBoundIndexRefreshResult refreshFixedCopyInfIndex(
	const IndexRecordsSchemaReceipt &parent, std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation = {}) noexcept ;

namespace signed_index_refresh_detail {
/** @brief 内部非通信fixtureの全依存です。製品設定へ投影しません */
struct Services {
	/// Fixtureでは完全表を必須にします
	std::optional<OfficialHttpTransport>									 transport ;
	/// 信頼UTCです
	std::function<std::optional<std::chrono::sys_seconds>()>				 utcNow ;
	/// 単調時計です
	std::function<std::chrono::steady_clock::time_point()>					 monotonicNow ;
	/// 同一判定用の全再認証です。Snapshotはrefresh worker内だけで所有します
	std::function<IndexStoreResult( std::optional<std::chrono::sys_seconds>)> loadExisting ;
	/// 保存能力はcallback内だけです
	std::function<IndexRefreshStoreObservation( const IndexRecordsSchemaReceipt &, std::string_view,
											   std::span<const std::byte>,
											   std::optional<std::chrono::sys_seconds>)>
																						 commit ;
	/// 現在の再認証です
	std::function<IndexRefreshStoreObservation( std::optional<std::chrono::sys_seconds>)> reload ;
	/// RAM public keyだけを呼出し中借用します
	std::span<const signed_index_detail::TrustKey> fixtureTrust ;
	/// 要求する固定配信の署名スキーマ。認証後の実版と完全一致が必要です
	std::uint32_t								   manifestSchemaVersion{1U} ;
} ;
/** @brief 製品固定入口と完全fixtureを分ける内部接続です */
struct Access {
	/**
	 * @brief 完全fakeの全依存で同じHTTP/codec/glueを実行します
	 * @param[in] services 呼出し中有効な全依存とRAM public trustです
	 * @param[in] cancellation 同fixtureの協調停止です
	 * @return 非機密summaryだけです。snapshotやgrantを作りません
	 */
	[[nodiscard]] static IndexRefreshSummary forTest(
		const Services &services, const HttpCancellationCallback &cancellation = {}) noexcept ;
	/**
	 * @brief 共通実装へ固定clientと検査済み依存を渡します
	 * @param[in,out] client 専用非cache clientです
	 * @param[in] services 固定製品または完全fake依存です
	 * @param[in] cancellation 同workerの停止確認です
	 * @return 元診断を保持する非機密summaryです
	 */
	[[nodiscard]] static IndexRefreshSummary execute(
		OfficialHttpClient &client, const Services &services,
		const HttpCancellationCallback &cancellation) noexcept ;
	/**
	 * @brief 同じ認証型とHTTPで機種別のポインターとGZipを取得します
	 * @param[in,out] client 非cacheの固定clientです
	 * @param[in] services 製品時計又は完全模擬の時計・公開鍵です
	 * @param[in] parent 機種別の原署名と照合する親v2です
	 * @param[in] cached 原マニフェスト一致の場合にだけ再利用する認証済み本文です
	 * @param[in] deadline 親操作が指定した単調時刻の期限です
	 * @param[in] cancellation 同じ親操作の停止確認です
	 * @return 専用HTTPの元診断と同じ親で認証した本文です
	 */
	[[nodiscard]] static AsusModelZipRefreshResult fetchAsusModelZip(
		OfficialHttpClient &client, const Services &services,
		const AuthenticatedIndexAssetBytes &parent, const AuthenticatedAsusModelZipIndex *cached,
		std::chrono::steady_clock::time_point deadline,
		const HttpCancellationCallback		 &cancellation) noexcept ;
	/**
	 * @brief 同じ認証型とHTTPで二段リンク規約索引のポインターとGZipを取得します
	 * @param[in,out] client 非cacheの固定client又は非通信fixtureのclientです
	 * @param[in] services 時計と署名検査に使う製品又はfixtureの依存です
	 * @param[in] parent 専用署名と原GZipを結合する認証済み親v2の通常本文です
	 * @param[in] deadline 親操作が指定した単調時刻の期限です
	 * @param[in] cancellation 同じ親操作の停止確認です
	 * @return 専用HTTPの元診断と同じ親で認証した本文です
	 * @pre 親の公式Catalog欄にWindows最低buildの根拠がある場合は呼出しworkerをMTAにします
	 * @note 保存用の依存を呼び出さず、同じ親に結合できた専用本文だけを渡します
	 */
	[[nodiscard]] static LinkedTermsRefreshResult fetchLinkedTerms(
		OfficialHttpClient &client, const Services &services,
		const IndexRecordsSchemaReceipt &parent, std::chrono::steady_clock::time_point deadline,
		const HttpCancellationCallback &cancellation) noexcept ;
	/**
	 * @brief 同じ認証型とHTTPでCatalog追加配布索引のポインターとGZipを取得します
	 * @param[in,out] client 非cacheの固定client又は非通信fixtureのclientです
	 * @param[in] services 時計と署名検査に使う製品又はfixtureの依存です
	 * @param[in] parent 専用署名と原GZipを結合する認証済み親v2の通常本文です
	 * @param[in] deadline 親操作が指定した単調時刻の期限です
	 * @param[in] cancellation 同じ親操作の停止確認です
	 * @return 専用HTTPの元診断と同じ親で認証した本文です
	 * @pre 公式CatalogのWindows最低buildを照合する呼出しworkerをMTAにします
	 * @note 保存用の依存を呼び出さず、同じ親に結合できた専用本文だけを渡します
	 */
	[[nodiscard]] static CatalogOverflowRefreshResult fetchCatalogOverflow(
		OfficialHttpClient &client, const Services &services,
		const IndexRecordsSchemaReceipt &parent, std::chrono::steady_clock::time_point deadline,
		const HttpCancellationCallback &cancellation) noexcept ;
	/**
	 * @brief 配置付きSFX専用索引の固定先と元署名に結合した圧縮を認証する
	 * @param[in,out] client 非cacheの匿名取得client又は模擬client
	 * @param[in] services UTC・単調時計・試験鍵用の内部依存
	 * @param[in] parent 同じ受信で使う認証済み親v2の元本文
	 * @param[in] deadline 同じ操作の共有単調期限
	 * @param[in] cancellation 同じworkerの停止確認。空は取消しなし
	 * @return 専用HTTPの元診断と認証した元本文
	 * @pre 親が公式Catalog欄を持つ場合はWindows照合を行うworkerをMTAにする
	 * @note 保護storeの入出力を行わず、他領域の取得状態も変更しない
	 */
	[[nodiscard]] static ParentBoundIndexRefreshResult fetchCopyInf(
		OfficialHttpClient &client, const Services &services,
		const IndexRecordsSchemaReceipt &parent, std::chrono::steady_clock::time_point deadline,
		const HttpCancellationCallback &cancellation) noexcept ;
} ;
}
} // namespace drivercrate
