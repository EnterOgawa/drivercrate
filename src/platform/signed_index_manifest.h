//------------------------------------------------------------------------------
/**
 * @file signed_index_manifest.h
 * @brief 署名manifestの認証結果と有限な世代・期限契約を定義します
 * @version 01.08.00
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
 * Ver.01.01.00 Shunji Ogawa  2026/10/13  Local受入の固定公開pinと通常profileの空trustを明示
 * Ver.01.01.01 Shunji Ogawa  2026/10/16  通常配布trustとlocal受入の排他契約を説明
 * Ver.01.02.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.02.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.02.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.03.00 Shunji Ogawa  2026/11/28  独立期限の署名スキーマと旧配信の原manifest hashを追加
 * Ver.01.04.00 Shunji Ogawa  2026/11/29  機種別ZIP索引の署名値と親を照合する認証契約を追加
 * Ver.01.05.00 Shunji Ogawa  2026/11/29  二段リンク規約索引の独立署名と親への結合契約を追加
 * Ver.01.06.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引の独立署名と親への結合契約を追加
 * Ver.01.07.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の独立署名と親への結合契約を追加
 * Ver.01.08.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の現在署名の固定取得先を定義
 * </pre>
 *
 * @note 通信・asset取得・保存・端末照合・導入を行いません。失敗時は認証出力を生成しません
 * @see docs/adr/0329-minimal-index-and-install-binding-contract.md
 */
//------------------------------------------------------------------------------
#pragma once
#include "core/index_capacity_limits.h"

#include "core/update_types.h"
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace drivercrate {

// Base64外側のJSON実byte上限。decoded manifestの上限は別に検査します
inline constexpr std::size_t   INDEX_ENVELOPE_MAX_BYTES = 96U * 1024U ;
// 署名対象の原UTF-8実byte上限
inline constexpr std::size_t   INDEX_MANIFEST_MAX_BYTES = 64U * 1024U ;
// 次工程へ渡すGZip assetの署名された転送byte上限
inline constexpr std::uint64_t INDEX_ASSET_MAX_BYTES = index_capacity::GZIP_BYTES ;

/** @brief 正規化しない原byteのSHA-256を保持する固定32byte型です */
using IndexManifestSha256 = std::array<std::uint8_t, 32U> ;

/** @brief Manifestが指定する唯一の圧縮方式です。実byte検査は別工程です */
enum class IndexManifestCompression {
	/// GZipによる固定asset
	GZIP
} ;

/** @brief 署名に結合した固定asset identityです。URLや取得許可を持ちません */
struct IndexManifestAsset {
	/// 完全tag名。署名用途ごとの固定形式と末尾digestを検査済みです
	std::string				 tag ;
	/// 署名の用途に対応する固定GZip名
	std::string				 name ;
	/// 唯一の許可圧縮方式
	IndexManifestCompression compression{IndexManifestCompression::GZIP} ;
	/// 圧縮済み転送長。1～32MiB
	std::uint64_t			 sizeBytes{} ;
	/// 圧縮済み転送byteに対する発行側のSHA-256
	IndexManifestSha256		 sha256{} ;
} ;

/** @brief 発行側の集計です。端末の内容検査や適合実績ではありません */
struct IndexManifestQuality {
	/// 発行側が記載した取得元件数
	std::uint64_t sourceCount{} ;
	/// 三つの検査段階の合計record件数
	std::uint64_t recordCount{} ;
	/// Metadataだけのrecord件数
	std::uint64_t metadataOnlyCount{} ;
	/// 発行側で内容検査したrecord件数
	std::uint64_t contentInspectedCount{} ;
	/// 未確認を保持するrecord件数
	std::uint64_t unconfirmedCount{} ;
} ;

/** @brief Manifestの型付き値です。このDTOだけでは認証結果になりません */
struct IndexManifestData {
	/// 署名manifestの版です。1は旧配信、2は個別期限を持つ配信です
	std::uint32_t					   schemaVersion{1U} ;
	/// 固定repository EnterOgawa/drivercrate
	std::string						   repository ;
	/// 固定channel driver-index
	std::string						   channel ;
	/// 内部の信頼公開鍵へ解決した固定key ID
	std::string						   keyId ;
	/// 正のmanifest世代
	std::uint64_t					   generation{} ;
	/// 参照asset世代。正かつmanifest世代以下
	std::uint64_t					   assetGeneration{} ;
	/// 署名された発行UTC
	std::chrono::sys_seconds		   publishedAtUtc{} ;
	/// 署名された期限UTC。発行から正の期間、最大14日
	std::chrono::sys_seconds		   expiresAtUtc{} ;
	/// 版2と同じ公開世代の署名付き旧manifest原byteのSHA-256。版1では空です
	std::optional<IndexManifestSha256> legacyManifestSha256 ;
	/// 固定assetに対する署名された値
	IndexManifestAsset				   asset ;
	/// 発行側の集計。実recordとの照合は後続工程です
	IndexManifestQuality			   quality ;
	/// 再serializationしない、decodeした署名対象の原byte
	std::string						   manifestBytes ;
	/// manifestBytesだけの実CNG SHA-256
	IndexManifestSha256				   manifestSha256{} ;
} ;

namespace signed_index_detail {
struct AuthenticationAccess ;
}

/**
 * @brief 成功した署名・schema・期限・世代検査からだけ構築する不変の認証結果です
 * @note Workerが所有し、後段へ認証receiptとして渡します。Asset合格や保存完了を意味しません
 */
class AuthenticatedIndexManifest final {
public:
	/**
	 * @brief 認証された値を変更できない参照で借用します
	 * @return この認証結果の寿命まで有効な型付き値と原byte
	 */
	[[nodiscard]] const IndexManifestData &data() const noexcept ;

private:
	/**
	 * @brief 共通認証処理だけが全検証後の値を移譲します
	 * @param[in] data 全検査に成功した所有値
	 */
	explicit AuthenticatedIndexManifest( IndexManifestData data) noexcept ;
	friend struct signed_index_detail::AuthenticationAccess ;
	/// 外部から書き換えず所有する認証済み値
	IndexManifestData data_ ;
} ;

/** @brief 保護storeから読み取った最大世代と原byte identityです。ここでは更新しません */
struct IndexManifestHighWater {
	/// 過去にasset・保存まで受理した最大manifest世代。0は不正です
	std::uint64_t		generation{} ;
	/// 同世代再利用に要求するmanifest原byte SHA-256
	IndexManifestSha256 manifestSha256{} ;
	/// 保護済みの原署名スキーマ。版2を一度受理した場合は版1へ戻しません
	std::uint32_t		schemaVersion{1U} ;
} ;

/** @brief 認証成功、入力拒否、CNG障害を区別する結果です */
enum class SignedIndexManifestStatus {
	/// 認証receiptを生成しました。Asset検査・保存・導入許可は別です
	AUTHENTICATED,
	/// 外側JSONの実byteが空または上限を超えました
	ENVELOPE_SIZE_LIMIT,
	/// Decodeした署名対象が空または上限を超えました
	MANIFEST_SIZE_LIMIT,
	/// 外側JSONのUTF-8、構文、型、field集合が不正です
	INVALID_ENVELOPE,
	/// Base64の字句、paddingまたは未使用bitが不正です
	INVALID_BASE64,
	/// 内部信頼集合にkey IDがありません
	UNKNOWN_KEY,
	/// 内部信頼集合またはRSA public blobが不正です
	INVALID_TRUST_KEY,
	/// RSA-PSS署名または384byte長が一致しません
	INVALID_SIGNATURE,
	/// 認証した原byteのmanifest schema、fieldまたは整数が不正です
	INVALID_MANIFEST,
	/// 固定repositoryが一致しません
	REPOSITORY_MISMATCH,
	/// 固定channelが一致しません
	CHANNEL_MISMATCH,
	/// Envelopeとmanifestのkey IDが一致しません
	KEY_MISMATCH,
	/// 検査時刻がありません
	TIME_UNAVAILABLE,
	/// UTC、発行／期限の順序・未来・最大14日・期限が不成立です
	INVALID_TIME,
	/// 固定asset名・tag・size・hashまたは圧縮方式が不正です
	INVALID_ASSET,
	/// 最大受理世代の入力が破損しています
	INVALID_HIGH_WATER,
	/// 最大受理世代より低いmanifestです
	GENERATION_ROLLBACK,
	/// 同世代で原manifest byteが異なります
	GENERATION_CONFLICT,
	/// CNG API障害です。元HRESULTを保持します
	CRYPTO_FAILURE,
	/// 確保に失敗しました。認証出力はありません
	OUT_OF_MEMORY,
	/// 機種別索引の元世代・元署名・元GZipが現在の親索引と一致しません
	ASUS_MODEL_ZIP_BASE_MISMATCH,
	/// 二段リンク規約索引の元世代・元署名・元GZipが現在の親索引と一致しません
	LINKED_TERMS_BASE_MISMATCH,
	/// Catalog追加配布索引の元世代・元署名・元GZipが現在の親索引と一致しません
	CATALOG_OVERFLOW_BASE_MISMATCH,
	/// 配置付きSFXの専用索引と認証済み親の元世代・原ハッシュが一致しません
	COPY_INF_BASE_MISMATCH
} ;

/** @brief 成功時だけ認証receiptを持つ一回の検査結果です */
struct SignedIndexManifestResult {
	/// 成功または拒否理由。初期値は未認証です
	SignedIndexManifestStatus				  status{SignedIndexManifestStatus::INVALID_ENVELOPE} ;
	/// CNG／確保障害の元HRESULT。それ以外は0です
	NativeError								  error{} ;
	/// 全manifest検査成功時だけ存在する、外部構築不可の認証receipt
	std::optional<AuthenticatedIndexManifest> manifest ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 製品binaryの固定鍵集合で署名manifestを認証します
 * @param[in] envelope 最大96KiBの原UTF-8 JSON。呼出し中だけ借用します
 * @param[in] nowUtc 信頼する検査UTC。確認不能の場合はnulloptです
 * @param[in] highWater 保護storeの最大世代。初回はnulloptです。副作用なく照合します
 * @return 全検査成功時だけ認証receiptを持つ結果。失敗時はreceiptなしです
 * @note 通常profileはsource固定の配布公開鍵を使い、明示local受入の固定pinと排他です。実配布鍵の真署名正常例は別受入で、RAM fixture鍵を製品trustへ登録しま
 *       せん。通信・保存・最大世代更新は行いません。独立入力で同時に呼び出せます
 */
//------------------------------------------------------------------------------
[[nodiscard]] SignedIndexManifestResult authenticateSignedIndexManifest(
	std::string_view envelope, std::optional<std::chrono::sys_seconds> nowUtc,
	const std::optional<IndexManifestHighWater> &highWater) noexcept ;

// 既存の固定ポインターと別の、同じ公開branch内の機種別索引ポインター相対名
inline constexpr std::string_view ASUS_MODEL_ZIP_INDEX_POINTER =
	"index/current-asus-model-driver-zip-v1.json" ;
// 専用の不変Releaseで配布する原GZipの固定ファイル名
inline constexpr std::string_view ASUS_MODEL_ZIP_INDEX_ASSET =
	"asus-model-driver-zip-index.json.gz" ;
// 専用の不変Releaseタグの接頭辞。同じ公開世代とGZipのSHA-256が後続する
inline constexpr std::string_view ASUS_MODEL_ZIP_INDEX_TAG_PREFIX =
	"index-asus-model-driver-zip-v1-" ;

/** @brief 署名される機種別ZIP索引の固定値です。この値だけでは認証を示しません */
struct AsusModelZipIndexManifestData {
	/// 署名した親v2と完全一致する配布鍵のID
	std::string				 keyId ;
	/// 同じv2のマニフェスト世代。親GZipの世代とは別です
	std::uint64_t			 generation{} ;
	/// 同じv2が示した発行UTCです
	std::chrono::sys_seconds publishedAtUtc{} ;
	/// 機種別索引の排他的な原期限。親の期限までです
	std::chrono::sys_seconds expiresAtUtc{} ;
	/// v2の署名対象となった原バイトのSHA-256です
	IndexManifestSha256		 baseManifestSha256{} ;
	/// 同じv2と照合済みの親GZip全バイトのSHA-256です
	IndexManifestSha256		 baseAssetSha256{} ;
	/// 署名した機種別GZipの全レコード数。内容の照合は後段です
	std::uint64_t			 recordCount{} ;
	/// 照合済みの固定タグ、名前、元サイズと元ハッシュです
	IndexManifestAsset		 asset ;
	/// 再構成せず保持する署名対象の元UTF-8です
	std::string				 manifestBytes ;
	/// 同じ元UTF-8のSHA-256です
	IndexManifestSha256		 manifestSha256{} ;
} ;

/** @brief 専用署名と認証済み親GZipとの結合からだけ発行する不変値です */
class AuthenticatedAsusModelZipIndexManifest final {
public:
	/**
	 * @brief 機種別索引の認証済み元値を借用します
	 * @return このオブジェクトの寿命まで読取り可能な不変値です
	 */
	[[nodiscard]] const AsusModelZipIndexManifestData &data() const noexcept ;

private:
	/**
	 * @brief 同じ世代と元親バイトを検査した所有値を保持します
	 * @param[in] data 機種別署名と親索引を照合済みの所有値です
	 */
	explicit AuthenticatedAsusModelZipIndexManifest( AsusModelZipIndexManifestData data) noexcept ;
	friend struct signed_index_detail::AuthenticationAccess ;
	/// 認証後も発行時刻や原期限を変更しない所有値です
	AsusModelZipIndexManifestData data_ ;
} ;

/** @brief 機種別署名と元親の照合結果です。既存索引の結果とは独立しています */
struct AsusModelZipIndexManifestResult {
	/// 元署名、形式、時刻、親への結合いずれかの検査結果です
	SignedIndexManifestStatus status{SignedIndexManifestStatus::INVALID_ENVELOPE} ;
	/// CNG又は確保で得られた元HRESULTです
	NativeError				  error{} ;
	/// 同じ親と独立署名の認証に成功した場合だけ保持します
	std::optional<AuthenticatedAsusModelZipIndexManifest> manifest ;
} ;

class AuthenticatedIndexAssetBytes ;

//------------------------------------------------------------------------------
/**
 * @brief 機種別索引の署名を製品固定鍵で検査し、同時点に有効なv2原GZipへ結びます
 * @param[in] envelope 既存の外側文法を使う最大96KiBの原UTF-8です
 * @param[in] base 通常v2の原圧縮バイトまで認証した不変値です
 * @param[in] nowUtc 確認済みの現在UTCです。未確認なら拒否します
 * @return 独立署名、用途、元時刻、同じ親を検査した結果です
 * @note 既存索引の認証結果や世代下限を変更せず、通信、保存、適合判定を行いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] AsusModelZipIndexManifestResult authenticateAsusModelZipIndexManifest(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc) noexcept ;

// 同じ公開branchに置く二段リンク規約索引の固定ポインター相対名
inline constexpr std::string_view LINKED_TERMS_INDEX_POINTER = "index/current-linked-terms-v1.json" ;
// 二段リンク規約索引の不変Releaseで配布する原GZipの固定ファイル名
inline constexpr std::string_view LINKED_TERMS_INDEX_ASSET = "linked-terms-index.json.gz" ;
// 専用の不変Releaseタグの接頭辞。同じ公開世代とGZipのSHA-256が後続する
inline constexpr std::string_view LINKED_TERMS_INDEX_TAG_PREFIX = "index-linked-terms-v1-" ;

/** @brief 二段リンク規約索引の署名対象を読み取った値です。配布の認証は別途行います */
struct LinkedTermsIndexManifestData {
	/// 署名した親v2と完全一致する配布鍵のID
	std::string				 keyId ;
	/// 同じv2のマニフェスト世代。親GZipの世代とは別です
	std::uint64_t			 generation{} ;
	/// 同じv2が示した発行UTCです
	std::chrono::sys_seconds publishedAtUtc{} ;
	/// 規約索引の排他的な原期限。親の期限までです
	std::chrono::sys_seconds expiresAtUtc{} ;
	/// v2の署名対象となった原バイトのSHA-256です
	IndexManifestSha256		 baseManifestSha256{} ;
	/// 同じv2と照合済みの親GZip全バイトのSHA-256です
	IndexManifestSha256		 baseAssetSha256{} ;
	/// 署名した規約GZipの全レコード数。内容の照合は後段です
	std::uint64_t			 recordCount{} ;
	/// 照合済みの固定タグ、名前、元サイズと元ハッシュです
	IndexManifestAsset		 asset ;
	/// 再構成せず保持する署名対象の元UTF-8です
	std::string				 manifestBytes ;
	/// 同じ元UTF-8のSHA-256です
	IndexManifestSha256		 manifestSha256{} ;
} ;

/** @brief 二段リンク規約索引の独立署名と認証済み親GZipの照合からだけ発行する不変値です */
class AuthenticatedLinkedTermsIndexManifest final {
public:
	/**
	 * @brief 二段リンク規約索引の認証済み元値を借用します
	 * @return このオブジェクトの寿命まで読取り可能な不変値です
	 */
	[[nodiscard]] const LinkedTermsIndexManifestData &data() const noexcept ;

private:
	/**
	 * @brief 同じ世代と元親バイトを検査した所有値を保持します
	 * @param[in] data 規約索引の署名と親索引を照合済みの所有値です
	 */
	explicit AuthenticatedLinkedTermsIndexManifest( LinkedTermsIndexManifestData data) noexcept ;
	friend struct signed_index_detail::AuthenticationAccess ;
	/// 認証後も発行時刻や原期限を変更しない所有値です
	LinkedTermsIndexManifestData data_ ;
} ;

/** @brief 二段リンク規約索引の署名と元親の照合結果です */
struct LinkedTermsIndexManifestResult {
	/// 元署名、形式、時刻、親への結合いずれかの検査結果です
	SignedIndexManifestStatus status{SignedIndexManifestStatus::INVALID_ENVELOPE} ;
	/// CNG又は確保で得られた元HRESULTです
	NativeError				  error{} ;
	/// 同じ親と独立署名の認証に成功した場合だけ保持します
	std::optional<AuthenticatedLinkedTermsIndexManifest> manifest ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 二段リンク規約索引の署名を製品固定鍵で検査し、同時点に有効なv2原GZipへ結びます
 * @param[in] envelope 既存の外側文法を使う最大96KiBの原UTF-8です
 * @param[in] base 通常v2の原圧縮バイトまで認証した不変値です
 * @param[in] nowUtc 確認済みの現在UTCです。未確認なら拒否します
 * @return 独立署名、用途、元時刻、同じ親を検査した結果です
 * @note 既存索引の認証結果や世代下限を変更せず、通信、保存、適合判定を行いません
 * @see docs/adr/0617-parent-bound-index-for-linked-download-terms.md
 */
//------------------------------------------------------------------------------
[[nodiscard]] LinkedTermsIndexManifestResult authenticateLinkedTermsIndexManifest(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc) noexcept ;

// 同じ公開branchに置くCatalog追加配布索引の固定ポインター相対名
inline constexpr std::string_view CATALOG_OVERFLOW_INDEX_POINTER =
	"index/current-catalog-overflow-v1.json" ;
// Catalog追加配布索引の不変Releaseで配布する原GZipの固定ファイル名
inline constexpr std::string_view CATALOG_OVERFLOW_INDEX_ASSET = "catalog-overflow-index.json.gz" ;
// 専用の不変Releaseタグの接頭辞。同じ公開世代とGZipのSHA-256が後続します
inline constexpr std::string_view CATALOG_OVERFLOW_INDEX_TAG_PREFIX = "index-catalog-overflow-v1-" ;
// Catalog追加配布索引の署名対象に要求する固定スキーマ名
inline constexpr std::string_view CATALOG_OVERFLOW_INDEX_MANIFEST_SCHEMA =
	"driver-index-catalog-overflow-manifest-v1" ;

/** @brief Catalog追加配布索引の署名対象を読み取った値です。配布の認証は別途行います */
struct CatalogOverflowIndexManifestData {
	/// 署名した親v2と完全一致する配布鍵のID
	std::string				 keyId ;
	/// 同じv2のマニフェスト世代。親GZipの世代とは別です
	std::uint64_t			 generation{} ;
	/// 同じv2が示した発行UTCです
	std::chrono::sys_seconds publishedAtUtc{} ;
	/// Catalog追加配布索引の排他的な原期限。親の期限までです
	std::chrono::sys_seconds expiresAtUtc{} ;
	/// v2の署名対象となった原バイトのSHA-256です
	IndexManifestSha256		 baseManifestSha256{} ;
	/// 同じv2と照合済みの親GZip全バイトのSHA-256です
	IndexManifestSha256		 baseAssetSha256{} ;
	/// 署名した追加GZipの全レコード数。内容の照合は後段です
	std::uint64_t			 recordCount{} ;
	/// 照合済みの固定タグ、名前、元サイズと元ハッシュです
	IndexManifestAsset		 asset ;
	/// 再構成せず保持する署名対象の元UTF-8です
	std::string				 manifestBytes ;
	/// 同じ元UTF-8のSHA-256です
	IndexManifestSha256		 manifestSha256{} ;
} ;

/** @brief Catalog追加配布索引の独立署名と認証済み親GZipの照合からだけ発行する不変値です */
class AuthenticatedCatalogOverflowIndexManifest final {
public:
	/**
	 * @brief Catalog追加配布索引の認証済み元値を借用します
	 * @return このオブジェクトの寿命まで読取り可能な不変値です
	 */
	[[nodiscard]] const CatalogOverflowIndexManifestData &data() const noexcept ;

private:
	/**
	 * @brief 同じ世代と元親バイトを検査した所有値を保持します
	 * @param[in] data Catalog追加配布索引の署名と親索引を照合済みの所有値です
	 */
	explicit AuthenticatedCatalogOverflowIndexManifest(
		CatalogOverflowIndexManifestData data) noexcept ;
	friend struct signed_index_detail::AuthenticationAccess ;
	/// 認証後も発行時刻や原期限を変更しない所有値です
	CatalogOverflowIndexManifestData data_ ;
} ;

/** @brief Catalog追加配布索引の署名と元親の照合結果です */
struct CatalogOverflowIndexManifestResult {
	/// 元署名、形式、時刻、親への結合いずれかの検査結果です
	SignedIndexManifestStatus status{SignedIndexManifestStatus::INVALID_ENVELOPE} ;
	/// CNG又は確保で得られた元HRESULTです
	NativeError				  error{} ;
	/// 同じ親と独立署名の認証に成功した場合だけ保持します
	std::optional<AuthenticatedCatalogOverflowIndexManifest> manifest ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief Catalog追加配布索引の署名を製品固定鍵で検査し、同時点に有効なv2原GZipへ結びます
 * @param[in] envelope 既存の外側文法を使う最大96KiBの原UTF-8です
 * @param[in] base 通常v2の原圧縮バイトまで認証した不変値です
 * @param[in] nowUtc 確認済みの現在UTCです。未確認なら拒否します
 * @return 独立署名、用途、元時刻、同じ親を検査した結果です
 * @note 既存索引の認証結果や世代下限を変更せず、通信、保存、適合判定を行いません
 * @see docs/adr/0619-parent-bound-index-for-catalog-overflow.md
 */
//------------------------------------------------------------------------------
[[nodiscard]] CatalogOverflowIndexManifestResult authenticateCatalogOverflowIndexManifest(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc) noexcept ;

// 配置付きSFX専用索引の署名スキーマ
inline constexpr std::string_view COPY_INF_INDEX_MANIFEST_SCHEMA =
	"driver-index-copyinf-manifest-v1" ;
// 同じ親v2に結ぶ現在の専用署名を指す固定パス
inline constexpr std::string_view COPY_INF_INDEX_POINTER = "index/current-copyinf-v1.json" ;
// 配置付きSFX専用索引の元GZipの固定ファイル名
inline constexpr std::string_view COPY_INF_INDEX_ASSET = "driver-index-copyinf-v1.json.gz" ;
// 配置付きSFX専用索引の世代と原ハッシュの前に付くタグ文字列
inline constexpr std::string_view COPY_INF_INDEX_TAG_PREFIX = "driver-index-copyinf-g" ;

/** @brief 配置付きSFX専用索引の署名対象を読み取った値です */
struct CopyInfIndexManifestData {
	/// 署名した親v2と同じ配布鍵のID
	std::string				 keyId ;
	/// 同じ親v2のマニフェスト世代
	std::uint64_t			 generation{} ;
	/// 親v2と同じ発行UTC秒
	std::chrono::sys_seconds publishedAtUtc{} ;
	/// 親の期限以内の専用索引の排他的期限
	std::chrono::sys_seconds expiresAtUtc{} ;
	/// 親の署名対象元UTF-8のハッシュ
	IndexManifestSha256		 baseManifestSha256{} ;
	/// 認証済み親GZipのハッシュ
	IndexManifestSha256		 baseAssetSha256{} ;
	/// 専用本文の全レコード数
	std::uint64_t			 recordCount{} ;
	/// 専用GZipの固定タグ、名前、原サイズと原ハッシュ
	IndexManifestAsset		 asset ;
	/// 署名対象の元UTF-8
	std::string				 manifestBytes ;
	/// 元UTF-8のSHA-256
	IndexManifestSha256		 manifestSha256{} ;
} ;

/** @brief 専用の署名を認証済み親GZipへ照合した場合に発行する不変値です */
class AuthenticatedCopyInfIndexManifest final {
public:
	/**
	 * @brief 同じ親に照合した専用索引の署名値を借用します
	 * @return このオブジェクトの寿命まで借用できる不変値です
	 */
	[[nodiscard]] const CopyInfIndexManifestData &data() const noexcept ;

private:
	/**
	 * @brief 署名用途と元親を検査した所有値を保持します
	 * @param[in] data 専用の署名と元親を照合済みの所有値です
	 */
	explicit AuthenticatedCopyInfIndexManifest( CopyInfIndexManifestData data) noexcept ;
	friend struct signed_index_detail::AuthenticationAccess ;
	/// 認証した署名対象と元親への結合を保持する所有値
	CopyInfIndexManifestData data_ ;
} ;

/** @brief 専用の署名と元親の認証結果です */
struct CopyInfIndexManifestResult {
	/// 署名、スキーマ、時刻又は親への結合の元診断
	SignedIndexManifestStatus status{SignedIndexManifestStatus::INVALID_ENVELOPE} ;
	/// CNG又は確保の元診断
	NativeError				  error{} ;
	/// 専用署名と元親を認証した場合だけ所有する値
	std::optional<AuthenticatedCopyInfIndexManifest> manifest ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 配置付きSFX専用索引の署名を製品固定鍵で検査し、同時点の親v2へ結ぶ
 * @param[in] envelope 専用索引を包む元署名JSON
 * @param[in] base 元GZipまで認証した通常v2
 * @param[in] nowUtc 確認済みのUTC秒。欠損を拒否する
 * @return 専用の署名用途、原期限と親への結合の検査結果
 * @note 通信、保存、配置の端末適合性、導入許可を行わない
 */
//------------------------------------------------------------------------------
[[nodiscard]] CopyInfIndexManifestResult authenticateCopyInfIndexManifest(
	std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	std::optional<std::chrono::sys_seconds> nowUtc) noexcept ;

} // namespace drivercrate
