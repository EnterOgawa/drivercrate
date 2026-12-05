//------------------------------------------------------------------------------
/**
 * @file unsigned_index_candidate.h
 * @brief 共通codecを使う未署名配布候補の検査receiptを定義します
 * @version 01.02.00
 * @date 2026/10/23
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/23  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.00.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.01.00 Shunji Ogawa  2026/11/28  公開方式を明示した未署名候補の期限検査を追加
 * Ver.01.02.00 Shunji Ogawa  2026/11/28  公式Catalog追加行を扱う公開用検査を宣言
 * </pre>
 * @note 鍵照会・署名・通信・high-water変更を行いません
 * @see docs/adr/0396-collector-distribution-pipeline-connection.md
 */
//------------------------------------------------------------------------------
#pragma once
#include "platform/signed_index_records.h"
#include <chrono>
#include <optional>
#include <span>
#include <string_view>

namespace drivercrate {
/** @brief 未署名検査の到達段階です。認証成功区分を持ちません */
enum class UnsignedIndexCandidateStatus {
	/// 全byte/schema/qualityと候補用期限規則が成立しました
	VALIDATED,
	/// Manifestの元拒否です
	MANIFEST_REJECTED,
	/// GZip byteの元拒否です
	ASSET_REJECTED,
	/// Record/schema/qualityの元拒否です
	RECORDS_REJECTED,
	/// 内容検査済み取得用途の必要値が欠損しています
	ACQUISITION_PURPOSE_REJECTED,
	/// Manifest期限が全recordの原期限の最小値と一致しません
	MINIMUM_EXPIRY_MISMATCH,
	/// 版2の全体期限が最長の元期限と発行期間上限から定めた期限と一致しません
	INDEPENDENT_EXPIRY_MISMATCH
} ;

/** @brief 候補の値検査実績だけです。認証済み型への変換はありません */
struct UnsignedIndexCandidateReceipt {
	/// 原manifestの未認証値です
	IndexManifestData		 manifest ;
	/// 共通codecで照合した実qualityです
	IndexManifestQuality	 quality ;
	/// 原GZipを展開したbyteの実hashです
	IndexManifestSha256		 expandedSha256{} ;
	/// 全有効レコードのうち最も遅い元確認期限です
	std::chrono::sys_seconds latestRecordExpiryUtc{} ;
} ;

/** @brief 全検査成功時だけ未署名receiptを持つ結果です */
struct UnsignedIndexCandidateResult {
	/// 未署名の到達区分です
	UnsignedIndexCandidateStatus status{UnsignedIndexCandidateStatus::MANIFEST_REJECTED} ;
	/// 既存manifest codecの元拒否だけです。値検査成功時はnulloptです
	std::optional<SignedIndexManifestStatus> manifestFailure{
		SignedIndexManifestStatus::INVALID_MANIFEST} ;
	/// 既存asset codecの元区分です
	IndexAssetBytesStatus						 assetStatus{IndexAssetBytesStatus::GZIP_REJECTED} ;
	/// 既存record codecの元区分です
	IndexRecordsStatus							 recordsStatus{IndexRecordsStatus::INVALID_INDEX} ;
	/// 元API診断です
	NativeError									 error{} ;
	/// 成功時の未署名値receiptです。通常アプリの認証入口には渡せません
	std::optional<UnsignedIndexCandidateReceipt> receipt ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 配布用の実manifest/GZipを署名型を生成せず共通codecで検査します
 * @param[in] manifest 原UTF-8 manifestです。最大64KiBです
 * @param[in] gzip 原GZipです。最大32MiBです
 * @param[in] nowUtc 確認済みUTCです。欠損時は拒否します
 * @param[in] schemaVersion 検査する署名スキーマ。既定は旧配信用の版1です
 * @return 元codec診断と、全成功時だけ未署名receiptを返します
 * @note 配布channelの固定公開key IDだけを照合します。鍵storeは開きません
 */
//------------------------------------------------------------------------------
[[nodiscard]] UnsignedIndexCandidateResult validateUnsignedIndexCandidate(
	std::string_view manifest, std::span<const std::byte> gzip,
	std::optional<std::chrono::sys_seconds> nowUtc, std::uint32_t schemaVersion = 1U) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 自動公開用の原本文と公式Catalog追加欄を、固定配布pinと指定版の期限で検査します
 * @param[in] manifest 最大64KiBの署名前の原マニフェストです
 * @param[in] gzip 同原マニフェストに結合した最大32MiBの圧縮byteです
 * @param[in] nowUtc 発行前には現在UTC、署名の読戻し時には認証済みの原発行UTCです
 * @param[in] schemaVersion 検査を許可する署名形式です
 * @return 元診断と、全検査成功時だけ両欄の最長元期限を含む未署名receiptです
 * @note 収集の完了・公開権限・鍵・署名を検証する前段又は組合せ用途です
 */
//------------------------------------------------------------------------------
[[nodiscard]] UnsignedIndexCandidateResult validateUnsignedPublicationCandidate(
	std::string_view manifest, std::span<const std::byte> gzip,
	std::optional<std::chrono::sys_seconds> nowUtc, std::uint32_t schemaVersion) noexcept ;
} // namespace drivercrate
