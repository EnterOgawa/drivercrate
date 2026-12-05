//------------------------------------------------------------------------------
/**
 * @file signed_index_manifest_internal.h
 * @brief 固定信頼公開鍵とnative fixtureだけに限定する内部注入境界を定義します
 * @version 01.05.00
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
 * Ver.01.01.00 Shunji Ogawa  2026/10/11  通常workerの同scan署名索引読取り境界を接続
 * Ver.01.01.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.01.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.00 Shunji Ogawa  2026/11/29  機種別ZIPの固定公開鍵と内部fixture境界を宣言
 * Ver.01.03.00 Shunji Ogawa  2026/11/29  二段リンク規約索引の内部鍵検査と署名前検査を宣言
 * Ver.01.04.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引の内部鍵検査と署名前検査を宣言
 * Ver.01.05.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の内部認証と署名前検査を宣言
 * </pre>
 *
 * @note Envelopeや利用者入力をtrustへ登録しません。鍵生成・秘密鍵・永続化は含みません
 * @see docs/adr/0329-minimal-index-and-install-binding-contract.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "platform/signed_index_manifest.h"
#include <span>

namespace drivercrate::signed_index_detail {

/** @brief Binary固定のpublic keyまたはtest専用RAM materialを借用する内部値です */
struct TrustKey {
	/// 1～64byteの固定ASCII ID。Envelopeから鍵materialを作りません
	std::string_view			  keyId ;
	/// CNG BCRYPT_RSAPUBLIC_BLOB。3072bit／exponent65537だけを認めます
	std::span<const std::uint8_t> rsaPublicBlob ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief Binary固定trustの配備有無だけを読みます
 * @return 固定集合が非空の場合true。鍵materialは返しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool						productTrustAvailable() noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 最大8件の内部固定trustを用い、製品関数と同じ実CNG検証を行います
 * @param[in] envelope 外側原byte。所有権は取得しません
 * @param[in] nowUtc 確認済みUTC。時刻なしでは拒否します
 * @param[in] highWater 保護store由来の最大世代。変更しません
 * @param[in] trustedKeys 呼出し中有効なbinary固定集合またはnative testのRAM public key
 * @return 成功時だけ認証receipt。鍵登録・asset検査・保存・networkの作用はありません
 * @warning Network、設定、利用者入力をtrustedKeysへ投影してはいけません
 */
//------------------------------------------------------------------------------
[[nodiscard]] SignedIndexManifestResult authenticateWithTrustKeys(
	std::string_view envelope, std::optional<std::chrono::sys_seconds> nowUtc,
	const std::optional<IndexManifestHighWater> &highWater,
	std::span<const TrustKey>					 trustedKeys) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 同じCNG経路で機種別索引の独立署名と現在の親v2を検査します
 * @param[in] envelope 借用する専用索引の原外側JSONです
 * @param[in] base 同じ公開世代の認証済みv2原GZipです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @param[in] trustedKeys 製品固定集合または内部fixtureのRAM公開鍵です
 * @return 全検査で成立した機種別索引だけに認証結果を返します
 * @warning 利用者入力や応答の鍵を信頼集合へ渡してはいけません
 */
//------------------------------------------------------------------------------
[[nodiscard]] AsusModelZipIndexManifestResult authenticateAsusModelZipIndexWithTrustKeys(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc, std::span<const TrustKey> trustedKeys) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 同じCNG経路で二段リンク規約索引の独立署名と現在の親v2を検査します
 * @param[in] envelope 借用する専用索引の原外側JSONです
 * @param[in] base 同じ公開世代の認証済みv2原GZipです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @param[in] trustedKeys 製品固定集合または内部fixtureのRAM公開鍵です
 * @return 全検査で成立した二段リンク規約索引だけに認証結果を返します
 * @warning 利用者入力や応答の鍵を信頼集合へ渡してはいけません
 */
//------------------------------------------------------------------------------
[[nodiscard]] LinkedTermsIndexManifestResult authenticateLinkedTermsIndexWithTrustKeys(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc, std::span<const TrustKey> trustedKeys) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 二段リンク規約索引のマニフェストを署名前に共通の閉形式で検査します
 * @param[in] raw 呼出し中に借用する最大64KiBの原UTF-8です
 * @param[in] base 原マニフェストと原GZipの検査を終えた親v2の値です。鍵IDをここに固定します
 * @param[in] nowUtc 親と規約索引の元期限を確認するUTCです
 * @return 親との照合と実SHA-256の計算に成功すると原UTF-8を含む未認証値を、失敗時はnulloptを返します
 * @throws std::bad_alloc 値検査又は原UTF-8の保持に必要なメモリを確保できません
 * @pre 同じ時刻でvalidateUnsignedPublicationCandidateによる親v2の値検査を済ませます
 * @see docs/adr/0617-parent-bound-index-for-linked-download-terms.md
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<LinkedTermsIndexManifestData>
decodeUnsignedLinkedTermsIndexManifestData( std::string_view raw, const IndexManifestData &base,
										   std::chrono::sys_seconds nowUtc) ;

//------------------------------------------------------------------------------
/**
 * @brief 同じCNG経路でCatalog追加配布索引の独立署名と現在の親v2を検査します
 * @param[in] envelope 借用する専用索引の原外側JSONです
 * @param[in] base 同じ公開世代の認証済みv2原GZipです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @param[in] trustedKeys 製品固定集合または内部fixtureのRAM公開鍵です
 * @return 全検査で成立したCatalog追加配布索引だけに認証結果を返します
 * @warning 利用者入力や応答の鍵を信頼集合へ渡してはいけません
 */
//------------------------------------------------------------------------------
[[nodiscard]] CatalogOverflowIndexManifestResult authenticateCatalogOverflowIndexWithTrustKeys(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc, std::span<const TrustKey> trustedKeys) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief Catalog追加配布索引のマニフェストを署名前に共通の閉形式で検査します
 * @param[in] raw 呼出し中に借用する最大64KiBの原UTF-8です
 * @param[in] base 原マニフェストと原GZipの検査を終えた親v2の値です。鍵IDをここに固定します
 * @param[in] nowUtc 親とCatalog追加配布索引の元期限を確認するUTCです
 * @return 親との照合と実SHA-256の計算に成功すると原UTF-8を含む未認証値を、失敗時はnulloptを返します
 * @throws std::bad_alloc 値検査又は原UTF-8の保持に必要なメモリを確保できません
 * @pre 同じ時刻でvalidateUnsignedPublicationCandidateによる親v2の値検査を済ませます
 * @see docs/adr/0619-parent-bound-index-for-catalog-overflow.md
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<CatalogOverflowIndexManifestData>
decodeUnsignedCatalogOverflowIndexManifestData( std::string_view raw, const IndexManifestData &base,
											   std::chrono::sys_seconds nowUtc) ;

//------------------------------------------------------------------------------
/**
 * @brief 配置付きSFXの独立署名と親v2の原バイトを内部信頼集合で照合する
 * @param[in] envelope 専用索引を包む元署名JSON
 * @param[in] base 元GZipまで認証した通常v2
 * @param[in] nowUtc 確認済みのUTC秒。欠損を拒否する
 * @param[in] trustedKeys 製品固定又は内部試験の信頼済み配布鍵集合
 * @return 専用署名と元親を照合した結果
 * @note 応答から得た鍵や利用者入力を信頼集合へ追加しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] CopyInfIndexManifestResult authenticateCopyInfIndexWithTrustKeys(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc, std::span<const TrustKey> trustedKeys) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 署名前に配置付きSFX専用索引の用途・親・原期限を検査する
 * @param[in] raw 新たに署名対象とする元マニフェスト
 * @param[in] base 署名準備で原バイトを確認した同じ親v2
 * @param[in] nowUtc 確認済みのUTC秒
 * @return 原値が成立した場合の未認証の専用マニフェスト
 * @note 本文検査と署名は呼出し側で行う
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<CopyInfIndexManifestData> decodeUnsignedCopyInfIndexManifestData(
	std::string_view raw, const IndexManifestData &base, std::chrono::sys_seconds nowUtc) ;

} // namespace drivercrate::signed_index_detail
