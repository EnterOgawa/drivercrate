//------------------------------------------------------------------------------
/**
 * @file signed_index_refresh.cpp
 * @brief 固定currentの検証と通常索引の保存、親に結合する専用取得を接続します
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
 * Ver.01.01.00 Shunji Ogawa  2026/11/08  認証した同一currentでは保存本体を全検査して再利用
 * Ver.01.01.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.01.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.00 Shunji Ogawa  2026/11/28  版2索引の個別期限を全体の再認証から分離
 * Ver.01.03.00 Shunji Ogawa  2026/11/29  同じ認証済み親に結ぶ機種別の固定匿名取得を追加
 * Ver.01.04.00 Shunji Ogawa  2026/11/29  親v2と二段リンク規約索引の固定匿名取得を接続
 * Ver.01.05.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引を共通の親結合取得へ接続
 * Ver.01.06.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引を共通の親結合取得へ接続
 * </pre>
 * @note 同期worker内で取得と検査を行い、通常索引の保存排他中に通信しません
 */
//------------------------------------------------------------------------------
#include "platform/signed_index_refresh.h"
#include "platform/signed_index_asset_bytes.h"
#include "platform/signed_index_manifest.h"
#include <algorithm>
#include <cstddef>
#include <new>
#include <utility>
#include <vector>
#include <winhttp.h>

namespace drivercrate {
namespace {
//------------------------------------------------------------------------------
/**
 * @brief 署名済みの期限方式に応じて保護snapshotの時刻を再照合します
 * @param[in] receipt 不変の全schema検査結果です
 * @param[in] now 現在の信頼UTCです
 * @return 全体期限内で、版1の場合は既知attestationが全て有効ならtrueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool usableIndexTime( const IndexRecordsSchemaReceipt				&receipt,
								   const std::optional<std::chrono::sys_seconds> now) noexcept
{
	const auto &manifest = receipt.assetBytes().manifest().data() ;	// 同じ原署名の期限と方式です
	// 暗号・構造確認後に時刻が変化しても、全体が有効な場合だけ利用します
	if( !now || *now < manifest.publishedAtUtc || *now >= manifest.expiresAtUtc) {
		return false ;
	}

	// 版2では元確認の現在期限を端末照合と後続の取得・導入で個別に確認します
	if( manifest.schemaVersion == 2U) {
		return true ;
	}

	// 全recordを確認し、先頭一件だけで後続を許可しません
	for( const auto &record : receipt.records()) {
		// UNKNOWN/v1は取得能力を作らず、既知の元期限だけを拒否します
		if( record.acquisitionDescriptor &&
		   record.acquisitionDescriptor->state == IndexDescriptorState::KNOWN) {
			const auto &attestation = record.acquisitionDescriptor->attestation ;	// 元の個別期限です
			// 確認前と期限以上を同じ有効値へ丸めません
			if( !attestation || *now < attestation->checkedAtUtc ||
			   *now >= attestation->validUntilUtc) {
				return false ;
			}
		}
	}

	return true ;
}
//------------------------------------------------------------------------------
/**
 * @brief 実storeのstatusとsnapshot有無を非機密値へ要約します
 * @param[in] result 同呼出し中だけ借用する実store結果です。外へ能力を渡しません
 * @param[in] now 使用時の信頼UTCです
 * @param[in] schemaVersion 要求した固定配信に対応する署名スキーマです
 * @return 元commit事実と現在有効なsnapshot観測だけです
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexRefreshStoreObservation observe( const IndexStoreResult				  &result,
												   std::optional<std::chrono::sys_seconds> now,
												   const std::uint32_t schemaVersion) noexcept
{
	return {result.status,
			result.commit,
			result.error,
			result.manifestStatus,
			result.persistedGeneration,
			result.status == IndexStoreStatus::SNAPSHOT_READY && result.snapshot.has_value() &&
				result.snapshot->schemaReceipt().assetBytes().manifest().data().schemaVersion ==
					schemaVersion &&
				usableIndexTime( result.snapshot->schemaReceipt(), now)} ;
}
//------------------------------------------------------------------------------
/**
 * @brief 明示した一時的通信拒否だけをcache再認証の候補にします
 * @param[in] error 元のHTTPまたはWinHTTP診断です
 * @param[in] status 実観測HTTP statusです
 * @return 暗号/世代/保護/route拒否を含まない場合だけtrueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool transient( const NativeError error, const std::uint32_t status) noexcept
{
	// HTTP拒否は匿名404と有限な一時応答だけを許可します
	if( status == 404U || status == 408U || status == 429U || status == 500U || status == 502U ||
	   status == 503U || status == 504U) {
		return true ;
	}

	return error == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_TIMEOUT)) ||
		   error == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_CANNOT_CONNECT)) ||
		   error == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_CONNECTION_ERROR)) ||
		   error == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_NAME_NOT_RESOLVED)) ;
}
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ取消しと単調期限を再確認します
 * @return 継続0、停止時は最初の元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError SignedIndexHttpControl::checkpoint() noexcept
{
	// 最初の停止理由を後続timeoutや例外で上書きしません
	if( stopped != 0) {
		return stopped ;
	}

	try {
		// 取消しを期限と別の元診断で保持します
		if( cancellation && cancellation()) {
			stopped = HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}
		// 欠損時計からnative時計へfallbackしません
		else if( !monotonicNow) {
			stopped = E_INVALIDARG ;
		}
		// 一度決めた90秒期限を延長しません
		else if( monotonicNow() >= deadline) {
			stopped = HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
		}
	} catch( ...) {
		stopped = E_UNEXPECTED ;
	}

	return stopped ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同期APIのtimeoutを正の残millisecondへ制限します
 * @param[in] maximum 既存phaseの正の上限です
 * @return 継続時の正数。停止時0はAPIへ渡しません
 */
//------------------------------------------------------------------------------
int SignedIndexHttpControl::timeoutMilliseconds( const int maximum) noexcept
{
	// APIへ渡す0は無限になるため、停止か不正上限を先に拒否します
	if( checkpoint() != 0 || maximum <= 0) {
		return 0 ;
	}

	try {
		const auto remaining =
			std::chrono::duration_cast<std::chrono::milliseconds>( deadline - monotonicNow())
				.count() ;	// 同じ単調期限です
		// 正の残millisecondがないAPIは開始しません
		if( remaining <= 0) {
			stopped = HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
			return 0 ;
		}

		return static_cast<int>( std::min<std::int64_t>( remaining, maximum)) ;
	} catch( ...) {
		stopped = E_UNEXPECTED ;
		return 0 ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 共通実装へ固定clientと検査済み依存を渡します
 * @param[in,out] client 専用非cache clientです
 * @param[in] services 固定製品または完全fake依存です
 * @param[in] cancellation 同workerの停止確認です
 * @return 元診断を保持する非機密summaryです
 */
//------------------------------------------------------------------------------
IndexRefreshSummary signed_index_refresh_detail::Access::execute(
	OfficialHttpClient &client, const Services &services,
	const HttpCancellationCallback &cancellation) noexcept
{
	IndexRefreshSummary	   result ;		// 能力を含まない全段階の元診断です
	SignedIndexHttpControl control ;	// この呼出しだけの固定90秒です
	try {
		// 欠損依存を製品HTTPや保護storeへ補完しません
		if( !services.utcNow || !services.monotonicNow || !services.loadExisting ||
		   !services.commit || !services.reload) {
			result.error = E_INVALIDARG ;
			return result ;
		}

		control.cancellation = cancellation ;
		control.monotonicNow = services.monotonicNow ;
		control.deadline	 = services.monotonicNow() + std::chrono::seconds{90} ;
		const auto finish	 = [&]() {
			   result.sends			= control.sends ;
			   result.receivedBytes = control.receivedBytes ;
			   // 停止は成功/cacheより優先し、既commitの事実は独立に残します
			   if( control.checkpoint() != 0) {
				   result.error					 = control.stopped ;
				   result.usedAuthenticatedCache = false ;
				   result.status =
					   control.stopped == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))
						   ? IndexRefreshStatus::CANCELLED
						   : (control.stopped ==
									  static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_TIMEOUT))
								  ? IndexRefreshStatus::TIMED_OUT
								  : IndexRefreshStatus::INTERNAL_FAILURE) ;
			   }

			   return result ;
		} ; // 成功や失敗を返す直前の共通停止です
		// UTC不明では通信・cache・保存を開始しません
		if( !services.utcNow()) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		// 送信前取消しはstoreを変更しません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		std::vector<std::byte> envelope ;	// 原currentだけの有限所有byteです
		std::vector<std::byte> gzip ;		// 署名された元gzipだけです
		auto				   error =
			client.getSignedIndexCurrent( control, envelope, result.httpStatus,
										 services.manifestSchemaVersion) ;	// 固定用途の共通HTTPです
		const auto httpFailure = [&]( const NativeError failure) {
			result.status	 = IndexRefreshStatus::HTTP_FAILED ;
			result.error	 = failure ;
			result.httpError = failure ;
			// 一時通信失敗だけを現在UTCの全cache再認証へ渡します
			if( control.checkpoint() == 0 && transient( failure, result.httpStatus)) {
				result.cache = services.reload( services.utcNow()) ;
				// 署名済みの現在有効snapshot観測だけを明示cache利用にします
				if( result.cache->status == IndexStoreStatus::SNAPSHOT_READY &&
				   result.cache->usableSnapshot) {
					result.status				  = IndexRefreshStatus::AUTHENTICATED_CACHE ;
					result.usedAuthenticatedCache = true ;
				}
			}

			return finish() ;
		} ; // 元失敗を消さないcache分岐です
		// 部分currentやHTTP拒否を署名成功へ渡しません
		if( error != 0) {
			return httpFailure( error) ;
		}

		const std::string_view raw{reinterpret_cast<const char *>( envelope.data()),
								   // 原byteを借用する暗号境界です
								   envelope.size()} ;
		auto				   manifest = services.fixtureTrust.empty()
											  ? authenticateSignedIndexManifest( raw, services.utcNow(), std::nullopt)
											  : signed_index_detail::authenticateWithTrustKeys(
									raw, services.utcNow(), std::nullopt,
									services.fixtureTrust) ;	// 内部fixtureだけのRAM trustです
		// 未認証のgeneration/URL/鍵をauthorityにしません
		if( !manifest.manifest) {
			result.status		  = IndexRefreshStatus::MANIFEST_REJECTED ;
			result.error		  = manifest.error ;
			result.manifestStatus = manifest.status ;
			return finish() ;
		}

		// 同じ鍵で署名済みでも、別の配信入口へ結ばれた版を代用しません
		if( manifest.manifest->data().schemaVersion != services.manifestSchemaVersion) {
			result.status		  = IndexRefreshStatus::MANIFEST_REJECTED ;
			result.manifestStatus = SignedIndexManifestStatus::INVALID_MANIFEST ;
			return finish() ;
		}

		result.attemptedGeneration = manifest.manifest->data().generation ;
		// 認証段階間の停止をasset送信より先に確認します
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		auto cached = services.loadExisting( services.utcNow()) ;	// 排他を解放した所有snapshotです
		// 保護storeの再認証中に停止した場合は、本体GETと同一成功へ進みません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		const auto useNow = services.utcNow() ;	// Reload後の元期限とattestationを照合するUTCです
		result.cache	  = observe( cached, useNow, services.manifestSchemaVersion) ;
		// 全再認証済みheadだけをremote世代の照合元にし、scalarだけで省略しません
		if( cached.status == IndexStoreStatus::SNAPSHOT_READY && cached.snapshot) {
			const auto &data = cached.snapshot->schemaReceipt()
								   .assetBytes()
								   .manifest()
								   .data() ;	// 原headの署名値です
			const IndexManifestHighWater highWater{data.generation, data.manifestSha256,
												   data.schemaVersion} ;	// 原headの下限です
			auto						 checked = services.fixtureTrust.empty()
													   ? authenticateSignedIndexManifest( raw, useNow, highWater)
													   : signed_index_detail::authenticateWithTrustKeys(
									 raw, useNow, highWater,
									 services.fixtureTrust) ;	// 共通verifierで原remoteを再照合します
			// Rollbackや同世代の異manifestを有効cacheの成功で隠しません
			if( !checked.manifest) {
				result.status		  = IndexRefreshStatus::MANIFEST_REJECTED ;
				result.error		  = checked.error ;
				result.manifestStatus = checked.status ;
				return finish() ;
			}

			manifest = std::move( checked) ;
			// 原envelopeの完全一致と現在有効な全attestationだけで本体GETを省きます
			if( raw == cached.snapshot->originalEnvelope() && result.cache->usableSnapshot) {
				result.store				  = *result.cache ;
				result.status				  = IndexRefreshStatus::UNCHANGED ;
				result.usedAuthenticatedCache = true ;
				return finish() ;
			}
		}

		// 新版本体を受信する前にlocalの大きな所有byteを解放します
		cached.snapshot.reset() ;
		// Local検査後も同じ固定期限を使い、停止後のasset送信を開始しません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		error = client.getSignedIndexAsset( *manifest.manifest, control, gzip, result.httpStatus) ;
		// Assetの通信失敗も同じ有限cache規則だけを使用します
		if( error != 0) {
			return httpFailure( error) ;
		}

		auto asset = authenticateIndexAssetBytes( *manifest.manifest, gzip,
												 // 実hash/GZip検査です
												 services.utcNow()) ;
		// 原gzipの拒否をcacheで隠しません
		if( !asset.receipt) {
			result.status	   = IndexRefreshStatus::ASSET_REJECTED ;
			result.error	   = asset.error ;
			result.assetStatus = asset.status ;
			return finish() ;
		}

		// 大きなcodec段階間でも同じ停止を確認します
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		auto records =
			// 実record/schema検査です
			readSignedIndexRecords( *asset.receipt, services.utcNow()) ;
		// Schemaと署名本文の時刻方式の両方を保存前に照合します
		if( !records.receipt || !usableIndexTime( *records.receipt, services.utcNow())) {
			result.status		 = IndexRefreshStatus::RECORDS_REJECTED ;
			result.error		 = records.error ;
			result.recordsStatus = records.receipt ? IndexRecordsStatus::EXPIRED : records.status ;
			return finish() ;
		}

		// 通信終了後かつcommit直前の停止でのみ保存を開始しません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		result.store = services.commit( *records.receipt, raw, gzip, services.utcNow()) ;
		result.status =
			result.store.status == IndexStoreStatus::SNAPSHOT_READY && result.store.usableSnapshot
				? IndexRefreshStatus::REFRESHED
				: IndexRefreshStatus::STORE_FAILED ;
		result.error		  = result.store.error ;
		result.manifestStatus = result.store.manifestStatus ;
		return finish() ;
	} catch( const std::bad_alloc &) {
		result.error = E_OUTOFMEMORY ;
	} catch( ...) {
		result.error = E_UNEXPECTED ;
	}

	result.status		 = IndexRefreshStatus::INTERNAL_FAILURE ;
	result.sends		 = control.sends ;
	result.receivedBytes = control.receivedBytes ;
	return result ;
}
//------------------------------------------------------------------------------
/**
 * @brief 完全fakeの全依存で同じHTTP/codec/glueを実行します
 * @param[in] services 呼出し中有効な全依存とRAM public trustです
 * @param[in] cancellation 同fixtureの協調停止です
 * @return 非機密summaryだけです。snapshotやgrantを作りません
 */
//------------------------------------------------------------------------------
IndexRefreshSummary signed_index_refresh_detail::Access::forTest(
	const Services &services, const HttpCancellationCallback &cancellation) noexcept
{
	// Fixtureのtransport欠損は製品native clientへfallbackしません
	if( !services.transport) {
		IndexRefreshSummary result ;	// 欠損依存だけの拒否summaryです
		result.error = E_INVALIDARG ;
		return result ;
	}

	OfficialHttpClient client( *services.transport) ;	// 完全fake表だけの非cache clientです
	return execute( client, services, cancellation) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 固定GitHubと固定保護storeだけを同期workerでrefreshします
 * @param[in] cancellation 同worker寿命中の非blocking取消しです。空は取消しなしです
 * @return 元失敗・commit事実・明示cacheを保持する非機密summaryです
 * @note 呼出しはnetwork/保存を行います。UIからURL/path/trustを指定できません
 */
//------------------------------------------------------------------------------
IndexRefreshSummary refreshFixedSignedIndex( const HttpCancellationCallback &cancellation) noexcept
{
	constexpr std::uint32_t PRODUCT_INDEX_SCHEMA =
		2U ;	// 新製品は個別期限用の固定入口だけを利用します
	try {
		signed_index_refresh_detail::Services services ;	// 製品固定の依存だけです
		services.utcNow = []() {
			return std::optional<std::chrono::sys_seconds>{
				std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now())} ;
		} ;
		services.monotonicNow = []() { return std::chrono::steady_clock::now() ; } ;
		services.loadExisting = []( const std::optional<std::chrono::sys_seconds> now) {
			return SignedIndexStore::reloadFixedExisting( now) ;
		} ;
		services.commit = []( const IndexRecordsSchemaReceipt &receipt,
							 const std::string_view envelope, const std::span<const std::byte> gzip,
							 const std::optional<std::chrono::sys_seconds> now) {
			auto opened =
				// HTTP終了後だけ固定rootを開きます
				SignedIndexStore::openFixedProtectedStore() ;
			// 固定rootの拒否を別root/genesisへ回避しません
			if( !opened.store) {
				IndexRefreshStoreObservation result ;	// 固定rootを開けなかった元診断です
				result.status = IndexStoreStatus::IO_FAILURE ;
				result.error  = opened.error ;
				return result ;
			}

			return observe( opened.store->commit( receipt, envelope, gzip, now), now,
						   PRODUCT_INDEX_SCHEMA) ;
		} ;
		services.reload = []( const std::optional<std::chrono::sys_seconds> now) {
			return observe( SignedIndexStore::reloadFixedExisting( now), now, PRODUCT_INDEX_SCHEMA) ;
		} ;
		services.manifestSchemaVersion = PRODUCT_INDEX_SCHEMA ;
		OfficialHttpClient client( false) ;	// 通常metadata cacheとsource ledgerを使用しません
		return signed_index_refresh_detail::Access::execute( client, services, cancellation) ;
	} catch( ...) {
		IndexRefreshSummary result ;	// 境界例外を保持する拒否summaryです
		result.error = E_UNEXPECTED ;
		return result ;
	}
}
//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
AsusModelZipRefreshResult signed_index_refresh_detail::Access::fetchAsusModelZip(
	OfficialHttpClient &client, const Services &services,
	const AuthenticatedIndexAssetBytes &parent, const AuthenticatedAsusModelZipIndex *cached,
	const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback			   &cancellation) noexcept
{
	AsusModelZipRefreshResult result ;	// 専用取得だけの結果です
	SignedIndexHttpControl	  control ;	// 単一取得の期限と通信量です
	try {
		// 呼出し元の時計が揃わない場合は固定入口を開きません
		if( !services.utcNow || !services.monotonicNow) {
			result.error = E_INVALIDARG ;
			return result ;
		}

		control.cancellation = cancellation ;
		control.monotonicNow = services.monotonicNow ;
		control.deadline  = std::min( deadline, services.monotonicNow() + std::chrono::seconds{90}) ;
		const auto finish = [&]() {
			result.sends = control.sends ;
			// 終端の停止時は検査済み本文も呼出し元へ渡しません
			if( control.checkpoint() != 0) {
				result.error = control.stopped ;
				result.index.reset() ;
				result.status = control.stopped == HRESULT_FROM_WIN32( ERROR_CANCELLED)
									? IndexRefreshStatus::CANCELLED
									: (control.stopped == HRESULT_FROM_WIN32( ERROR_TIMEOUT)
										   ? IndexRefreshStatus::TIMED_OUT
										   : IndexRefreshStatus::INTERNAL_FAILURE) ;
			}

			return std::move( result) ;
		} ; // 呼出し中だけ結果と制御を借用し、元診断を返します
		const auto startedAt = services.utcNow() ;	// 時計の欠損と呼出し中の逆行を確認するUTCです
		// 信頼UTCが得られなければ本文の有効期間を評価できません
		if( !startedAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		const auto &base = parent.manifest().data() ;	// 元GZipまで確認した通常索引の時刻です
		// 同時点に有効な親v2だけを専用ポインターの取得根拠とします
		if( base.schemaVersion != 2U || *startedAt < base.publishedAtUtc ||
		   *startedAt >= base.expiresAtUtc) {
			result.status = IndexRefreshStatus::MANIFEST_REJECTED ;
			return finish() ;
		}

		// 送信前の停止を通信失敗と区別します
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		std::vector<std::byte> envelope ;	// 固定ポインターの有限な元バイトです
		result.error = client.getAsusModelZipIndexCurrent( control, envelope, result.httpStatus) ;
		// 専用ポインターに到達できなければ旧本文を使いません
		if( result.error != 0) {
			result.status = IndexRefreshStatus::HTTP_FAILED ;
			return finish() ;
		}

		const auto manifestAt = services.utcNow() ;	// 受信後の署名認証に使うUTCです
		// 取得中にUTCを失った場合と時計逆行を拒否します
		if( !manifestAt || *manifestAt < *startedAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		// UTF-8署名を変換せずHTTPが所有する元バイト範囲で読み取ります
		const std::string_view raw{reinterpret_cast<const char *>( envelope.data()),
								   envelope.size()} ;
		const auto			   manifest = services.fixtureTrust.empty()
											  ? authenticateAsusModelZipIndexManifest( raw, parent, manifestAt)
											  : signed_index_detail::authenticateAsusModelZipIndexWithTrustKeys(
										raw, parent, manifestAt,
										services.fixtureTrust) ;	// 製品または試験専用の認証結果です
		// 元親・期限・用途・署名が一致しないときはGZipへ進みません
		if( !manifest.manifest) {
			result.status = IndexRefreshStatus::MANIFEST_REJECTED ;
			result.error  = manifest.error ;
			return finish() ;
		}

		const auto &data = manifest.manifest->data() ;	// 同じ親に結合後の機種別本文情報です
		// 認証し直した署名対象の全内容が一致する場合だけ再取得を省きます
		if( cached && cached->manifest().manifestBytes == data.manifestBytes) {
			result.index  = *cached ;
			result.status = IndexRefreshStatus::UNCHANGED ;
			return finish() ;
		}

		// 親操作の停止または期限後に追加送信を許可しません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		std::vector<std::byte> gzip ;	// 認証済みマニフェストが指す元GZipです
		result.error =
			client.getAsusModelZipIndexAsset( *manifest.manifest, control, gzip, result.httpStatus) ;
		// 元HTTPの失敗時は本文を発行せず、通常索引の結果を残します
		if( result.error != 0) {
			result.status = IndexRefreshStatus::HTTP_FAILED ;
			return finish() ;
		}

		const auto useAt = services.utcNow() ;	// GZip検査時点の確認済みUTCです
		// 取得途中のUTC欠損と逆行を成功にしません
		if( !useAt || *useAt < *manifestAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		result.index = authenticateAsusModelZipIndex( *manifest.manifest, gzip, *useAt) ;
		// 本文の元バイトや個別行が検査を通過した場合だけ後続へ渡します
		if( !result.index) {
			result.status = IndexRefreshStatus::ASSET_REJECTED ;
			result.error  = HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
			return finish() ;
		}

		result.status = IndexRefreshStatus::REFRESHED ;
		return finish() ;
	} catch( const std::bad_alloc &) {
		result.error = E_OUTOFMEMORY ;
	} catch( ...) {
		result.error = E_UNEXPECTED ;
	}

	result.sends  = control.sends ;
	result.status = IndexRefreshStatus::INTERNAL_FAILURE ;
	result.index.reset() ;
	return result ;
}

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
AsusModelZipRefreshResult refreshFixedAsusModelZipIndex(
	const AuthenticatedIndexAssetBytes &parent, const AuthenticatedAsusModelZipIndex *cached,
	const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback			   &cancellation) noexcept
{
	try {
		signed_index_refresh_detail::Services services ;	// 製品固定時計と製品信頼鍵を使用します
		services.utcNow = []() {
			return std::optional<std::chrono::sys_seconds>{
				std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now())} ;
		} ;
		services.monotonicNow = []() { return std::chrono::steady_clock::now() ; } ;
		OfficialHttpClient client( false) ;	// 通常のmetadata cacheとsource ledgerを使用しません
		return signed_index_refresh_detail::Access::fetchAsusModelZip(
			client, services, parent, cached, deadline, cancellation) ;
	} catch( ...) {
		AsusModelZipRefreshResult result ;	// 通常索引を維持できる専用側の失敗です
		result.error = E_UNEXPECTED ;
		return result ;
	}
}

namespace {

//------------------------------------------------------------------------------
/**
 * @brief 親v2に結合する一用途の固定ポインターと元GZipを取得します
 * @tparam GetCurrent 固定ポインター取得のメンバー関数型です
 * @tparam GetAsset 専用署名の認証型だけを受理する取得のメンバー関数型です
 * @tparam Authenticate 製品固定鍵で専用署名を検査する関数型です
 * @tparam AuthenticateFixture 試験用公開鍵で同じ専用署名を検査する関数型です
 * @tparam ReadIndex 認証した同じ用途のGZipと原行を検査する関数型です
 * @param[in,out] client 非cacheの固定client又は非通信fixtureのclientです
 * @param[in] services 時計と署名検査に使う製品またはfixtureの依存です
 * @param[in] parent 専用署名と原GZipを結合する認証済み親v2の通常本文です
 * @param[in] deadline 親操作が指定した単調時刻の期限です
 * @param[in] cancellation 同じ親操作の停止確認です
 * @param[in] getCurrent 用途別の固定ポインター取得です
 * @param[in] getAsset 同じ用途の認証済み原タグと固定名に結ぶ取得です
 * @param[in] authenticate 同じ用途と親を照合する製品認証です
 * @param[in] authenticateFixture 試験公開鍵だけを使う同じ照合です
 * @param[in] readIndex 同じ用途と親に結合する元GZipと原行の検査です
 * @return 専用通信の実数、元診断と、同じ親で認証した本文です
 * @pre 公式CatalogのWindows最低buildを照合する呼出しworkerをMTAにします
 * @note 一用途の取得だけを行い、保存用の依存を呼び出しません
 */
//------------------------------------------------------------------------------
template <typename GetCurrent, typename GetAsset, typename Authenticate,
		  typename AuthenticateFixture, typename ReadIndex>
[[nodiscard]] ParentBoundIndexRefreshResult fetchParentBoundIndex(
	OfficialHttpClient &client, const signed_index_refresh_detail::Services &services,
	const IndexRecordsSchemaReceipt &parent, const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation, const GetCurrent getCurrent,
	const GetAsset getAsset, const Authenticate authenticate,
	const AuthenticateFixture authenticateFixture, const ReadIndex readIndex) noexcept
{
	ParentBoundIndexRefreshResult result ;	// 専用取得だけの結果です
	SignedIndexHttpControl		  control ;	// 二つの専用取得が共有する停止と実通信数です
	try {
		// 時計の依存が欠ける場合は固定入口にも送信しません
		if( !services.utcNow || !services.monotonicNow) {
			result.error = E_INVALIDARG ;
			return result ;
		}

		control.cancellation = cancellation ;
		control.monotonicNow = services.monotonicNow ;
		control.deadline  = std::min( deadline, services.monotonicNow() + std::chrono::seconds{90}) ;
		const auto finish = [&]() {
			result.sends		 = control.sends ;
			result.receivedBytes = control.receivedBytes ;
			// 終端の停止を優先し、認証済み本文を停止後に渡しません
			if( control.checkpoint() != 0) {
				result.error = control.stopped ;
				result.index.reset() ;
				result.status = control.stopped == HRESULT_FROM_WIN32( ERROR_CANCELLED)
									? IndexRefreshStatus::CANCELLED
									: (control.stopped == HRESULT_FROM_WIN32( ERROR_TIMEOUT)
										   ? IndexRefreshStatus::TIMED_OUT
										   : IndexRefreshStatus::INTERNAL_FAILURE) ;
			}

			return std::move( result) ;
		} ; // 呼出し中だけ専用結果と同じ停止状態を借用して結果を移譲します
		const auto startedAt = services.utcNow() ;	// 親の期限と呼出し中の時計逆行を判定するUTCです
		// 信頼UTCを取得できなければ送信前に停止します
		if( !startedAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		const auto &baseAsset = parent.assetBytes() ;			// 親v2の元圧縮と通常本文に結合した認証です
		const auto &base	  = baseAsset.manifest().data() ;	// 親の署名方式と有効期間です
		// 同時点に有効で公開形式の親だけを匿名取得の根拠とします
		if( base.schemaVersion != 2U || base.manifestBytes.empty() ||
		   baseAsset.expandedBytes().empty() || baseAsset.hasScopedModelsFrame() ||
		   *startedAt < base.publishedAtUtc || *startedAt >= base.expiresAtUtc) {
			result.status = IndexRefreshStatus::MANIFEST_REJECTED ;
			return finish() ;
		}

		// 送信前の停止をHTTP失敗と区別します
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		std::vector<std::byte> envelope ;	// 専用ポインターの有限な原署名バイトです
		result.error = (client.*getCurrent)( control, envelope, result.httpStatus) ;
		// 専用ポインターに到達できない場合も親の認証結果を保持します
		if( result.error != 0) {
			result.status = IndexRefreshStatus::HTTP_FAILED ;
			return finish() ;
		}

		const auto manifestAt = services.utcNow() ;	// 受信後の署名認証に使うUTCです
		// 取得中の時刻欠損と逆行を拒否します
		if( !manifestAt || *manifestAt < *startedAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		// 暗号境界には変換せず受信した原バイト範囲を渡します
		const std::string_view raw{reinterpret_cast<const char *>( envelope.data()),
								   envelope.size()} ;
		const auto			   manifest =
			services.fixtureTrust.empty()
							? authenticate( raw, baseAsset, manifestAt)
							: authenticateFixture(
					  raw, baseAsset, manifestAt,
					  services.fixtureTrust) ;	// 親の原署名と原圧縮に結ぶ専用署名です
		// 同じ親・期限・鍵・署名用途に結合できた場合だけGZipを取得します
		if( !manifest.manifest) {
			result.status		  = IndexRefreshStatus::MANIFEST_REJECTED ;
			result.error		  = manifest.error ;
			result.manifestStatus = manifest.status ;
			return finish() ;
		}

		// 同じ親操作の停止又は期限後の追加送信を許可しません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		std::vector<std::byte> gzip ;	// 専用署名に結合した元GZipだけです
		result.error = (client.*getAsset)( *manifest.manifest, control, gzip, result.httpStatus) ;
		// 専用GZipの通信失敗を専用本文の成功へ読み替えません
		if( result.error != 0) {
			result.status = IndexRefreshStatus::HTTP_FAILED ;
			return finish() ;
		}

		// 受信後の停止時は展開と構造検査を開始しません
		if( control.checkpoint() != 0) {
			return finish() ;
		}

		const auto useAt = services.utcNow() ;	// 元GZipとレコードを評価する現在UTCです
		// 時刻欠損と逆行の際は元期限を評価できません
		if( !useAt || *useAt < *manifestAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		auto verified =
			readIndex( *manifest.manifest, gzip, parent,
					  *useAt) ;	// 共通codecから元取得元・原行・元展開ハッシュ・元期限を受け取ります
		// 元圧縮の拒否と元行・参照の拒否を区別し、どちらも本文を渡しません
		if( verified.contents.transportStatus != IndexAssetSupplementStatus::BYTE_VALIDATED) {
			result.status	   = IndexRefreshStatus::ASSET_REJECTED ;
			result.assetStatus = verified.contents.transportStatus ;
			result.error	   = verified.contents.error != 0 ? verified.contents.error
															  : HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
			return finish() ;
		}

		// 原圧縮が正常でも、元行や参照を検査できなければ本文を返しません
		if( verified.contents.status != IndexRecordsStatus::SCHEMA_VALIDATED) {
			result.status		 = IndexRefreshStatus::RECORDS_REJECTED ;
			result.recordsStatus = verified.contents.status ;
			result.error		 = verified.contents.error != 0 ? verified.contents.error
																: HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
			return finish() ;
		}

		const auto finishedAt = services.utcNow() ;	// 構造検査後も専用本文を返せる時刻か確認します
		// 構造検査中の時刻欠損と逆行を成功にしません
		if( !finishedAt || *finishedAt < *useAt) {
			result.status = IndexRefreshStatus::TIME_UNAVAILABLE ;
			return finish() ;
		}

		// 親又は専用側の排他的期限へ達した場合は本文を渡しません
		if( *finishedAt >= base.expiresAtUtc || *finishedAt >= verified.expiresAtUtc) {
			result.status	   = IndexRefreshStatus::ASSET_REJECTED ;
			result.assetStatus = IndexAssetSupplementStatus::EXPIRED ;
			result.error	   = HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
			return finish() ;
		}

		result.index.emplace( std::move( verified)) ;
		result.status = IndexRefreshStatus::REFRESHED ;
		return finish() ;
	} catch( const std::bad_alloc &) {
		result.error = E_OUTOFMEMORY ;
	} catch( ...) {
		result.error = E_UNEXPECTED ;
	}

	result.sends		 = control.sends ;
	result.receivedBytes = control.receivedBytes ;
	result.status		 = IndexRefreshStatus::INTERNAL_FAILURE ;
	result.index.reset() ;
	return result ;
}

//------------------------------------------------------------------------------
/**
 * @brief 製品の時計と匿名clientで一用途の固定索引を取得します
 * @tparam Fetch 同じ用途の固定HTTPと署名検査を接続する関数型です
 * @param[in] parent 同じ端末操作の通常v2原GZipと通常本文を認証した不変値です
 * @param[in] deadline 同じ操作の共有単調期限です
 * @param[in] cancellation 同じworkerの停止確認です。空は取消しなしです
 * @param[in] fetch 同じ親に結合する一用途の固定取得です
 * @return 一用途の取得の実数、元診断と、認証済み本文です
 */
//------------------------------------------------------------------------------
template <typename Fetch>
[[nodiscard]] ParentBoundIndexRefreshResult refreshFixedParentBoundIndex(
	const IndexRecordsSchemaReceipt &parent, const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation, const Fetch fetch) noexcept
{
	try {
		signed_index_refresh_detail::Services services ;	// 製品固定の時刻と公開鍵だけを使います
		services.utcNow = []() {
			return std::optional<std::chrono::sys_seconds>{
				std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now())} ;
		} ; // 借用状態を持たず、同じworkerで秒精度の現在UTCを確認します
		services.monotonicNow = []() {
			return std::chrono::steady_clock::now() ;
		} ; // 借用状態を持たない期限時計です
		OfficialHttpClient client( false) ;	// 通常のmetadata cacheとsource ledgerを使いません
		return fetch( client, services, parent, deadline, cancellation) ;
	} catch( const std::bad_alloc &) {
		ParentBoundIndexRefreshResult result ;	// 依存構築の確保診断を専用側だけに返します
		result.error = E_OUTOFMEMORY ;
		return result ;
	} catch( ...) {
		ParentBoundIndexRefreshResult result ;	// 通常索引の認証結果を変更しない専用側の失敗です
		result.error = E_UNEXPECTED ;
		return result ;
	}
}
} // namespace

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
LinkedTermsRefreshResult signed_index_refresh_detail::Access::fetchLinkedTerms(
	OfficialHttpClient &client, const Services &services, const IndexRecordsSchemaReceipt &parent,
	const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback			   &cancellation) noexcept
{
	return fetchParentBoundIndex(
		client, services, parent, deadline, cancellation,
		&OfficialHttpClient::getLinkedTermsIndexCurrent,
		&OfficialHttpClient::getLinkedTermsIndexAsset, authenticateLinkedTermsIndexManifest,
		signed_index_detail::authenticateLinkedTermsIndexWithTrustKeys, readSignedLinkedTermsIndex) ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
CatalogOverflowRefreshResult signed_index_refresh_detail::Access::fetchCatalogOverflow(
	OfficialHttpClient &client, const Services &services, const IndexRecordsSchemaReceipt &parent,
	const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback			   &cancellation) noexcept
{
	return fetchParentBoundIndex( client, services, parent, deadline, cancellation,
								 &OfficialHttpClient::getCatalogOverflowIndexCurrent,
								 &OfficialHttpClient::getCatalogOverflowIndexAsset,
								 authenticateCatalogOverflowIndexManifest,
								 signed_index_detail::authenticateCatalogOverflowIndexWithTrustKeys,
								 readSignedCatalogOverflowIndex) ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
ParentBoundIndexRefreshResult signed_index_refresh_detail::Access::fetchCopyInf(
	OfficialHttpClient &client, const Services &services, const IndexRecordsSchemaReceipt &parent,
	const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback			   &cancellation) noexcept
{
	return fetchParentBoundIndex(
		client, services, parent, deadline, cancellation,
		&OfficialHttpClient::getCopyInfIndexCurrent, &OfficialHttpClient::getCopyInfIndexAsset,
		authenticateCopyInfIndexManifest,
		signed_index_detail::authenticateCopyInfIndexWithTrustKeys, readSignedCopyInfIndex) ;
}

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
LinkedTermsRefreshResult refreshFixedLinkedTermsIndex(
	const IndexRecordsSchemaReceipt &parent, const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation) noexcept
{
	return refreshFixedParentBoundIndex( parent, deadline, cancellation,
										signed_index_refresh_detail::Access::fetchLinkedTerms) ;
}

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
CatalogOverflowRefreshResult refreshFixedCatalogOverflowIndex(
	const IndexRecordsSchemaReceipt &parent, const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation) noexcept
{
	return refreshFixedParentBoundIndex( parent, deadline, cancellation,
										signed_index_refresh_detail::Access::fetchCatalogOverflow) ;
}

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
ParentBoundIndexRefreshResult refreshFixedCopyInfIndex(
	const IndexRecordsSchemaReceipt &parent, const std::chrono::steady_clock::time_point deadline,
	const HttpCancellationCallback &cancellation) noexcept
{
	return refreshFixedParentBoundIndex( parent, deadline, cancellation,
										signed_index_refresh_detail::Access::fetchCopyInf) ;
}
} // namespace drivercrate
