//------------------------------------------------------------------------------
/**
 * @file signed_index_asus_model_zip.h
 * @brief ASUS機種別ZIP索引の認証済み本文と前回行の統合を定義します
 * @version 01.04.01
 * @date 2026/11/29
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
 * Ver.01.00.00 Shunji Ogawa  2026/11/29  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/29  同じ元候補を更新する順序判定を共有
 * Ver.01.02.00 Shunji Ogawa  2026/11/29  専用GZipの署名前の検査入口を定義
 * Ver.01.03.00 Shunji Ogawa  2026/11/29  別配布の合算検査に展開原バイト数を保持
 * Ver.01.04.00 Shunji Ogawa  2026/11/29  署名前の全配布照合へ機種別原行と実展開長を渡す
 * Ver.01.04.01 Shunji Ogawa  2026/11/30  公式パッケージ版の異形式比較の契約を明記
 * </pre>
 * @note 取得済みバイトだけを同期中に読み、通信・保存・導入を行いません
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "platform/signed_index_asus_model_zip_record.h"
#include "platform/signed_index_manifest.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace drivercrate {

/** @brief 親と専用署名に結んだ原GZipから検査した機種別索引本文です */
class AuthenticatedAsusModelZipIndex final {
public:
	/**
	 * @brief 専用署名に結んだ全元候補を借用します
	 * @return この値の寿命内だけ有効な元行です。使用時に個別期限を評価します
	 */
	[[nodiscard]] std::span<const AsusModelZipIndexRecord> records() const noexcept ;

	/**
	 * @brief 同じ本文に結んだ元マニフェストを借用します
	 * @return この値の寿命内だけ有効な認証済みの元署名情報です
	 */
	[[nodiscard]] const AsusModelZipIndexManifestData	  &manifest() const noexcept ;
	/**
	 * @brief 認証済み元GZipの展開実長を返します
	 * @return 外側JSONを含む元UTF-8のバイト数です
	 */
	[[nodiscard]] std::size_t							   expandedSizeBytes() const noexcept ;

private:
	/**
	 * @brief 認証した元マニフェストと有限の本文を所有します
	 * @param[in] manifest 専用署名に結んだ元時刻と元GZipの情報です
	 * @param[in] records 検証済み本文の全元行です
	 * @param[in] expandedSizeBytes 検証済みの展開原UTF-8の実バイト数です
	 */
	AuthenticatedAsusModelZipIndex( AuthenticatedAsusModelZipIndexManifest manifest,
								   std::vector<AsusModelZipIndexRecord>	  records,
								   std::size_t expandedSizeBytes) noexcept ;

	/**
	 * @brief 親と専用署名に結んだGZipを検査します
	 * @param[in] manifest 同じ親の元GZipまで照合済みの専用マニフェストです
	 * @param[in] gzip 固定容量内の圧縮原バイトです
	 * @param[in] nowUtc 確認済みの現在UTCです
	 * @return 検査済み本文、または時刻・原バイト・展開・構造の不一致で空です
	 */
	friend std::optional<AuthenticatedAsusModelZipIndex> authenticateAsusModelZipIndex(
		const AuthenticatedAsusModelZipIndexManifest &manifest, std::span<const std::byte> gzip,
		std::chrono::sys_seconds nowUtc) ;

	/// 元の専用署名に結んだ用途、世代と期限です
	AuthenticatedAsusModelZipIndexManifest manifest_ ;
	/// 正規化を行わず元バイトを保持する全候補行です
	std::vector<AsusModelZipIndexRecord>   records_ ;
	/// 外側JSONを含む展開済み元UTF-8の実バイト数です
	std::size_t							   expandedSizeBytes_{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 親と専用署名に結んだGZipを検査します
 * @param[in] manifest 同じ親の元GZipまで照合済みの専用マニフェストです
 * @param[in] gzip 固定容量内の圧縮原バイトです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @return 検査済み本文、または時刻・原バイト・展開・構造の不一致で空です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<AuthenticatedAsusModelZipIndex> authenticateAsusModelZipIndex(
	const AuthenticatedAsusModelZipIndexManifest &manifest, std::span<const std::byte> gzip,
	std::chrono::sys_seconds nowUtc) ;

//------------------------------------------------------------------------------
/**
 * @brief 新しい機種別索引の原マニフェスト、原GZipと元行を署名前に検査します
 * @param[in] raw 未署名の元マニフェストです
 * @param[in] gzip 同じ原マニフェストが参照する原GZipです
 * @param[in] base 通常の公開用v2検査で実GZipまで照合済みの親です
 * @param[in] nowUtc 署名前の確認済みUTCです
 * @param[out] validatedRows 指定時は全検査成功時だけ未署名の元行を返します
 * @param[out] expandedBytes 指定時は全検査成功時だけ実展開長を返します
 * @return 検査した型付き元データです。不一致で空です
 * @note 認証済みの型や署名は発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<AsusModelZipIndexManifestData> validateUnsignedAsusModelZipIndex(
	std::string_view raw, std::span<const std::byte> gzip, const IndexManifestData &base,
	std::chrono::sys_seconds nowUtc, std::vector<AsusModelZipIndexRecord> *validatedRows = nullptr,
	std::size_t *expandedBytes = nullptr) ;

/** @brief 前回行を保持して作った未署名の候補集合です */
struct AsusModelZipIndexMergeResult {
	/// 候補ID順で元バイトを保持した行です
	std::vector<AsusModelZipIndexRecord> records ;
	/// 改変・重複・期限・再生・容量によって保留した今回の行数です
	std::size_t							 heldRecords{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 同じ候補IDの既存行を今回の元証拠で更新できるかを比較します
 * @param[in] candidate 同じ用途で検証済みの今回行です
 * @param[in] previous 元時刻内の既存行です
 * @return 初回観測と内容検査が新しく、同形式の公式配布版が同じか新版、異形式なら公開日が後の場合trueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isNewerAsusModelZipRecord( const AsusModelZipIndexRecord &candidate,
											 const AsusModelZipIndexRecord &previous) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 期限内の前回行と信用済みの完了記録から読み戻した今回行を統合します
 * @param[in] prior 同じ公開先の確認済み前回本文です。初回時はnullです
 * @param[in] fresh 同じ所有runの完了記録に結んだ候補の原UTF-8です
 * @param[in] nowUtc 統合時の確認済みUTCです
 * @param[in] cutoff 行を新しい本文に含められる期限の下限です
 * @return 元行を保持した未署名候補です。時刻条件の不一致は空です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<AsusModelZipIndexMergeResult> mergeAsusModelZipIndex(
	const AuthenticatedAsusModelZipIndex *prior, std::span<const std::string> fresh,
	std::chrono::sys_seconds nowUtc, std::chrono::sys_seconds cutoff) ;

//------------------------------------------------------------------------------
/**
 * @brief 統合済みの候補列を専用GZipの展開本文へ格納します
 * @param[in] generation 同じ親マニフェストと結ぶ公開世代です
 * @param[in] merged 同じ公開準備で作成した未署名候補集合です
 * @return 完全な有限展開本文、または空集合・不正世代・容量超過で空です
 * @note 元行を正規化せず、署名は発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<std::string> encodeAsusModelZipIndex(
	std::uint64_t generation, const AsusModelZipIndexMergeResult &merged) ;

} // namespace drivercrate
