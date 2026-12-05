//------------------------------------------------------------------------------
/**
 * @file signed_index_manifest.cpp
 * @brief 原UTF-8 manifestをRSA-PSSで認証し、固定schema・期限・世代を検査します
 * @version 01.10.00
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
 * Ver.01.01.00 Shunji Ogawa  2026/10/11  strict文法を意味不変で共用部品へ移動
 * Ver.01.02.00 Shunji Ogawa  2026/10/11  通常workerの同scan署名索引読取り境界を接続
 * Ver.01.03.00 Shunji Ogawa  2026/10/13  明示local受入buildの固定public pinを接続
 * Ver.01.03.01   Shunji Ogawa  2026/10/16 型と関数の契約コメントを宣言と実装へ対応付ける
 * Ver.01.03.02 Shunji Ogawa  2026/10/16  通常固定配布trustをlocal受入と排他的に接続
 * Ver.01.04.00 Shunji Ogawa  2026/10/23  認証型を発行しない共通manifest値codecを公開
 * Ver.01.04.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.04.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.05.00 Shunji Ogawa  2026/11/28  個別期限スキーマと同世代の旧manifest参照を閉集合で検証
 * Ver.01.06.00 Shunji Ogawa  2026/11/29  機種別ZIP専用の署名と認証済み親索引の結合を追加
 * Ver.01.07.00 Shunji Ogawa  2026/11/29  機種別ZIP専用マニフェストの閉形式検査を署名前と共有
 * Ver.01.08.00 Shunji Ogawa  2026/11/29  親v2への結合検査を共用し二段リンク規約の独立署名を認証
 * Ver.01.09.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引の独立署名を同じ親v2へ結合
 * Ver.01.10.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の署名用途を同じ親v2へ結合
 * </pre>
 *
 * @note 内部固定trustだけを使用します。Asset実byte、保護cache、導入許可へ昇格しません
 * @see docs/adr/0329-minimal-index-and-install-binding-contract.md
 */
//------------------------------------------------------------------------------
#include "signed_index_manifest_internal.h"
#include "platform/signed_index_codec_internal.h"
#include "platform/signed_index_asset_bytes.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>
#include <windows.h>
#include <bcrypt.h>

#include "platform/official_file_verifier.h"
#include "platform/signed_index_json_internal.h"
#include "local_index_acceptance.h"
#include "platform/index_distribution_trust.h"
#include <span>

namespace drivercrate {
namespace {

//------------------------------------------------------------------------------
// 定数と内部型
//------------------------------------------------------------------------------

// RSA-PSS 3072bitの署名・modulus長（byte）
constexpr std::size_t									 RSA_BYTES = 384U ;
// SHA-256に一致させる固定PSS salt長（byte）
constexpr ULONG											 PSS_SALT_BYTES = 32U ;
// 通常配布と明示localの集合を合併せず、固定profile一つだけを選択します
constexpr std::span<const signed_index_detail::TrustKey> PRODUCT_TRUST_KEYS =
	local_index_profile::ENABLED
		? std::span<const signed_index_detail::TrustKey>{local_index_profile::TRUST_KEYS}
		: std::span<const signed_index_detail::TrustKey>{index_distribution_trust::TRUST_KEYS} ;
// CNGが署名不一致として返す元NTSTATUS
constexpr NTSTATUS INVALID_SIGNATURE_STATUS = static_cast<NTSTATUS>( 0xc000a000UL) ;

/**
 * @brief 共通JSON readerの失敗を当該索引層のstatusで保持し、元診断を上位へ伝える
 */
using Failure = signed_index_json::Failure<SignedIndexManifestStatus> ;
/**
 * @brief 原byteを正規化しない共通JSON readerを当該索引層のstatusへ結合する
 */
using Reader = signed_index_json::Reader<SignedIndexManifestStatus> ;
using signed_index_json::require ;
using signed_index_json::decodeHash ;
using signed_index_json::decimal ;

/** @brief 取得済みCNG RSA resourceを逆順に解放する単独ownerです */
class RsaHandles final {
public:
	/**
	 * @brief 未取得のhandleを持つownerを作ります
	 */
	RsaHandles() = default ;
	/**
	 * @brief 取得済みkeyとalgorithmを全終了経路で解放します
	 */
	~RsaHandles() noexcept
	{
		// Keyをalgorithmより先に解放するため、取得できたkeyだけを回収する
		if( key != nullptr) {
			static_cast<void>( BCryptDestroyKey( key)) ;
		}

		// Import失敗でも取得済みalgorithmを残さない
		if( algorithm != nullptr) {
			static_cast<void>( BCryptCloseAlgorithmProvider( algorithm, 0U)) ;
		}
	}
	/**
	 * @brief Handleの二重解放を防ぐためコピー構築を禁止します
	 */
	RsaHandles( const RsaHandles &) = delete ;
	/**
	 * @brief Handleの二重解放を防ぐためコピー代入を禁止します
	 */
	RsaHandles		 &operator=( const RsaHandles &) = delete ;
	/// BCryptCloseAlgorithmProviderで回収するalgorithm
	BCRYPT_ALG_HANDLE algorithm{} ;
	/// BCryptDestroyKeyで回収するpublic key
	BCRYPT_KEY_HANDLE key{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief CNGの失敗値をHRESULTとして失わず中断します
 * @param[in] status 元NTSTATUS
 */
//------------------------------------------------------------------------------
void requireCrypto( const NTSTATUS status)
{
	// API失敗と署名不一致の入力拒否を区別する
	if( status < 0) {
		throw Failure{SignedIndexManifestStatus::CRYPTO_FAILURE,
					  static_cast<NativeError>( HRESULT_FROM_NT( status))} ;
	}
}

//------------------------------------------------------------------------------
// Base64とhash・暦日の検査
//------------------------------------------------------------------------------
/**
 * @brief 共通base64文法へmanifest固有の拒否区分を渡します
 * @param[in] text 原base64
 * @param[in] limit Decode後の独立上限
 * @param[in] sizeFailure 上限拒否区分
 * @return 原byte順序のdecode結果
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::vector<std::uint8_t> decodeBase64( const std::string_view			 text,
													 const std::size_t				 limit,
													 const SignedIndexManifestStatus sizeFailure)
{
	return signed_index_json::decodeBase64( text, limit, sizeFailure,
										   SignedIndexManifestStatus::INVALID_BASE64) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 既存共通hash APIで原byteをSHA-256へ結合します
 * @param[in] bytes 署名対象原byte
 * @return 実CNGの32byte hash
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexManifestSha256 hashManifest( const std::string_view bytes)
{
	std::wstring	  hex ;										// 共通APIが返す小文字64桁hash
	const NativeError error = computeBytesSha256( bytes, hex) ;	// 再serializationしない原byte hash
	// Hash APIの失敗を署名不一致と混同しない
	if( error != 0) {
		throw Failure{SignedIndexManifestStatus::CRYPTO_FAILURE, error} ;
	}

	std::string narrow ;	// 共通APIのASCII hexだけを明示的に変換する
	narrow.reserve( hex.size()) ;
	// 共通hashの各桁をASCII範囲へ限定してからcharへ変換する
	for( const wchar_t character : hex) {
		require( character >= L'0' && character <= L'f', SignedIndexManifestStatus::CRYPTO_FAILURE) ;
		narrow.push_back( static_cast<char>( character)) ;
	}

	return decodeHash( narrow, SignedIndexManifestStatus::CRYPTO_FAILURE) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 共通UTC文法へ既存manifestの拒否区分を渡します
 * @param[in] text 原UTC
 * @return 1970～9999年のUTC秒
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::chrono::sys_seconds utc( const std::string_view text)
{
	return signed_index_json::utc( text, SignedIndexManifestStatus::INVALID_TIME) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 内部trustとmanifestが使うkey IDの有限文法です
 * @param[in] keyId 原ID
 * @return 非空で64byte以内、ASCII英数字または._-だけの場合true
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validKeyId( const std::string_view keyId) noexcept
{
	return !keyId.empty() && keyId.size() <= 64U &&
		   std::ranges::all_of( keyId, []( const char character) {
			   // 固定key IDをASCIIだけに限定する値検査。外部captureを持たない
			   return (character >= 'A' && character <= 'Z') ||
					  (character >= 'a' && character <= 'z') ||
					  (character >= '0' && character <= '9') || character == '.' ||
					  character == '_' || character == '-' ;
		   }) ;
}

//------------------------------------------------------------------------------
// 型付きmanifestとCNG認証
//------------------------------------------------------------------------------
/**
 * @brief 共通の固定GZip情報を型、名前、容量、hashへ照合します
 * @param[in,out] reader 元manifestの借用reader
 * @param[in] expectedName 呼出し側の署名用途で固定したasset名です
 * @return 署名されたGZip情報と、tagの確認に使う正規hexです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::pair<IndexManifestAsset, std::string> readAssetFields(
	Reader &reader, const std::string_view expectedName)
{
	constexpr std::array<std::string_view, 5U> FIELDS{"tag", "name", "compression", "sizeBytes",
													  "sha256"} ;	// 固定field集合
	IndexManifestAsset						   asset ;				// 全field検査後に返す値
	std::string								   compression ;		// 唯一の方式との照合に使う元値
	std::string								   hash ;				// Tag末尾とも照合する元hex
	// Readerとこの関数の所有値だけを同期的に借用する型付きhandler
	reader.object( FIELDS, [&]( const std::size_t field) {
		// 固定field番号に応じ、型を暗黙に変換せず読み取る
		switch( field) {
			// 完全tag名
			case 0U:
				asset.tag = reader.text( 128U) ;
				break ;

			// 固定asset名
			case 1U:
				asset.name = reader.text( 64U) ;
				break ;

			// 固定GZip方式
			case 2U:
				compression = reader.text( 16U) ;
				break ;

			// 署名された圧縮済み転送長
			case 3U:
				asset.sizeBytes = reader.number() ;
				break ;

			// 署名された圧縮済みhash
			case 4U:
				hash = reader.text( 64U) ;
				break ;

			// Schema外の番号は受理しない
			default:
				throw Failure{SignedIndexManifestStatus::INVALID_ASSET} ;
		}
	}) ;
	constexpr auto FAILURE = SignedIndexManifestStatus::INVALID_ASSET ;	// 意味層拒否分類
	require( asset.name == expectedName && compression == "gzip" && asset.sizeBytes > 0U &&
				asset.sizeBytes <= INDEX_ASSET_MAX_BYTES,
			FAILURE) ;
	asset.sha256 = decodeHash( hash, FAILURE) ;
	return {std::move( asset), std::move( hash)} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 旧版と現行版の共通GZipを既存の固定タグへ結びます
 * @param[in,out] reader 元manifestの借用reader
 * @return 実byte検査前の署名された固定asset値です
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexManifestAsset readAsset( Reader &reader)
{
	auto [asset, hash]	   = readAssetFields( reader, "index.json.gz") ;	// 同じ原タグへ結ぶGZip情報
	constexpr auto FAILURE = SignedIndexManifestStatus::INVALID_ASSET ;		// 既存タグの元診断
	require( asset.tag.size() == 82U &&
				(asset.tag.starts_with( "index-v1-") || asset.tag.starts_with( "index-v2-")) &&
				asset.tag[17] == '-' && asset.tag.substr( 18U) == hash,
			FAILURE) ;
	const unsigned year =
		// 固定tagの暦年
		decimal( std::string_view{asset.tag}.substr( 9U, 4U), FAILURE) ;
	const unsigned month =
		// 固定tagの暦月
		decimal( std::string_view{asset.tag}.substr( 13U, 2U), FAILURE) ;
	const unsigned day =
		// 固定tagの暦日
		decimal( std::string_view{asset.tag}.substr( 15U, 2U), FAILURE) ;
	const std::chrono::year_month_day date{std::chrono::year{static_cast<int>( year)},
										   std::chrono::month{month},
										   std::chrono::day{day}} ;	// 発行時刻へ置換しないasset暦日
	require( year >= 1970U && date.ok(), FAILURE) ;
	return asset ;
}

//------------------------------------------------------------------------------
/**
 * @brief 発行側の非負集計とoverflowしない三段階合計を検査します
 * @param[in,out] reader 元manifest reader
 * @return 署名された集計。実recordとの照合は別工程です
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexManifestQuality readQuality( Reader &reader)
{
	constexpr std::array<std::string_view, 5U> FIELDS{"sourceCount", "recordCount",
													  "metadataOnlyCount", "contentInspectedCount",
													  "unconfirmedCount"} ;	// 固定field集合
	IndexManifestQuality					   quality ;					// 発行側の型付き集計
	const std::array<std::uint64_t *, 5U>	   targets{
		 &quality.sourceCount, &quality.recordCount, &quality.metadataOnlyCount,
		 &quality.contentInspectedCount,
		 &quality.unconfirmedCount} ;	// 関数寿命内だけの非owning出力先
	// Readerと有限出力配列だけを同期的に借用するhandler
	reader.object( FIELDS, [&]( const std::size_t field) { *targets[field] = reader.number() ; }) ;
	require( quality.metadataOnlyCount <= quality.recordCount &&
				quality.contentInspectedCount <= quality.recordCount - quality.metadataOnlyCount &&
				quality.unconfirmedCount ==
					quality.recordCount - quality.metadataOnlyCount - quality.contentInspectedCount,
			SignedIndexManifestStatus::INVALID_MANIFEST) ;
	return quality ;
}

//------------------------------------------------------------------------------
/**
 * @brief 認証済み原byteの全必須fieldを型付きで読みます
 * @param[in] bytes Decodeした原UTF-8
 * @param[in] envelopeKeyId Trustへ解決済みの外側key ID
 * @param[in] nowUtc 検査時刻
 * @return 全manifest意味検査を通過した値
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexManifestData readManifest( const std::string_view bytes,
											 const std::string_view envelopeKeyId,
											 const std::optional<std::chrono::sys_seconds> nowUtc)
{
	Reader reader( bytes, SignedIndexManifestStatus::INVALID_MANIFEST) ;	// 原byteの有限reader
	constexpr std::array<std::string_view, 11U> FIELDS{
		"schema",		  "repository",			 "channel",
		"keyId",		  "generation",			 "assetGeneration",
		"publishedAtUtc", "expiresAtUtc",		 "asset",
		"quality",		  "legacyManifestSha256"} ;	// 版を確定してから必須集合を照合します
	IndexManifestData data ;						// 全検査成功前には認証wrapperを生成しない値
	// Readerと所有出力だけを呼出し期間内で借用する型付きhandler
	const auto		  seen = reader.objectWithPresence( FIELDS, [&]( const std::size_t field) {
		   // Field番号は固定集合に由来し、各値をその型だけで読む
		   switch( field) {
			   // 旧配信と独立期限の署名スキーマだけを認めます
			   case 0U: {
				   const auto schema = reader.text( 64U) ;	// 原署名に含まれる版名です
				   require( schema == "driver-index-manifest-v1" ||
								   schema == "driver-index-manifest-v2",
							   SignedIndexManifestStatus::INVALID_MANIFEST) ;
				   data.schemaVersion = schema == "driver-index-manifest-v2" ? 2U : 1U ;
				   break ;
			   }

			   // 固定repository
			   case 1U:
				   data.repository = reader.text( 64U) ;
				   break ;

			   // 固定channel
			   case 2U:
				   data.channel = reader.text( 64U) ;
				   break ;

			   // 外側と同じ固定key ID
			   case 3U:
				   data.keyId = reader.text( 64U) ;
				   break ;

			   // 正のmanifest世代
			   case 4U:
				   data.generation = reader.number() ;
				   break ;

			   // 復帰用に独立したasset世代
			   case 5U:
				   data.assetGeneration = reader.number() ;
				   break ;

			   // 補正しない発行UTC
			   case 6U:
				   data.publishedAtUtc = utc( reader.text( 20U)) ;
				   break ;

			   // 補正しない期限UTC
			   case 7U:
				   data.expiresAtUtc = utc( reader.text( 20U)) ;
				   break ;

			   // 固定assetの型付き値
			   case 8U:
				   data.asset = readAsset( reader) ;
				   break ;

			   // 発行側の検査段階集計
			   case 9U:
				   data.quality = readQuality( reader) ;
				   break ;

			   // 同じ公開世代の旧署名対象へ結ぶ原hashです
			   case 10U:
				   data.legacyManifestSha256 =
					   decodeHash( reader.text( 64U), SignedIndexManifestStatus::INVALID_MANIFEST) ;
				   break ;

			   // Schema外番号を受理しない
			   default:
				   throw Failure{SignedIndexManifestStatus::INVALID_MANIFEST} ;
		   }
	   }) ;
	reader.finish() ;
	const bool perRecordExpiry = data.schemaVersion == 2U ;						// 署名本文が指定する期限の意味です
	constexpr std::uint32_t LEGACY_FIELDS = (1U << 10U) - 1U ;					// 旧版は旧manifest hashを持ちません
	constexpr std::uint32_t INDEPENDENT_FIELDS = (1U << FIELDS.size()) - 1U ;	// 版2の全必須集合
	require( seen == (perRecordExpiry ? INDEPENDENT_FIELDS : LEGACY_FIELDS),
			SignedIndexManifestStatus::INVALID_MANIFEST) ;
	require( data.asset.tag.starts_with( perRecordExpiry ? "index-v2-" : "index-v1-"),
			SignedIndexManifestStatus::INVALID_ASSET) ;
	require( data.repository == "EnterOgawa/drivercrate",
			SignedIndexManifestStatus::REPOSITORY_MISMATCH) ;
	require( data.channel == "driver-index", SignedIndexManifestStatus::CHANNEL_MISMATCH) ;
	require( data.keyId == envelopeKeyId, SignedIndexManifestStatus::KEY_MISMATCH) ;
	require( data.generation > 0U && data.assetGeneration > 0U &&
				data.assetGeneration <= data.generation,
			SignedIndexManifestStatus::INVALID_MANIFEST) ;
	require( nowUtc.has_value(), SignedIndexManifestStatus::TIME_UNAVAILABLE) ;
	require( data.expiresAtUtc > data.publishedAtUtc &&
				data.expiresAtUtc - data.publishedAtUtc <= std::chrono::days{14} &&
				data.publishedAtUtc <= *nowUtc && *nowUtc < data.expiresAtUtc,
			SignedIndexManifestStatus::INVALID_TIME) ;
	return data ;
}

//------------------------------------------------------------------------------
/**
 * @brief 余剰・private成分・不正指数を含む公開blobをimport前に拒否します
 * @param[in] blob 内部trustの借用public blob
 */
//------------------------------------------------------------------------------
void validatePublicBlob( const std::span<const std::uint8_t> blob)
{
	constexpr auto FAILURE = SignedIndexManifestStatus::INVALID_TRUST_KEY ;	// 内部trust拒否分類
	require( blob.size() == sizeof( BCRYPT_RSAKEY_BLOB) + 3U + RSA_BYTES, FAILURE) ;
	BCRYPT_RSAKEY_BLOB header{} ;	// Alignmentに依存せずcopyして読むSDK header
	std::memcpy( &header, blob.data(), sizeof( header)) ;
	require( header.Magic == BCRYPT_RSAPUBLIC_MAGIC && header.BitLength == 3072U &&
				header.cbPublicExp == 3U && header.cbModulus == RSA_BYTES &&
				header.cbPrime1 == 0U && header.cbPrime2 == 0U,
			FAILURE) ;
	const std::size_t exponent = sizeof( header) ;	// SDK header直後のbig-endian指数
	require( blob[exponent] == 1U && blob[exponent + 1U] == 0U && blob[exponent + 2U] == 1U &&
				(blob[exponent + 3U] & 0x80U) != 0U && (blob.back() & 1U) != 0U,
			FAILURE) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 内部固定集合から一意の既知public keyへ解決します
 * @param[in] keyId 外側key ID。Materialの取得元には使用しません
 * @param[in] keys Binary固定またはtest専用の最大8件
 * @return 呼出し中だけ借用する既知public blob
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::span<const std::uint8_t> resolveKey(
	const std::string_view keyId, const std::span<const signed_index_detail::TrustKey> keys)
{
	require( keys.size() <= 8U, SignedIndexManifestStatus::INVALID_TRUST_KEY) ;
	std::span<const std::uint8_t> selected ;	// 未知鍵は空のまま拒否する
	// 内部集合全体を検査し、重複IDや不正materialを黙って無視しない
	for( std::size_t index = 0U; index < keys.size(); ++index) {
		require( validKeyId( keys[index].keyId), SignedIndexManifestStatus::INVALID_TRUST_KEY) ;
		validatePublicBlob( keys[index].rsaPublicBlob) ;
		// 前に見た有限IDと完全一致で重複を拒否する
		for( std::size_t previous = 0U; previous < index; ++previous) {
			require( keys[index].keyId != keys[previous].keyId,
					SignedIndexManifestStatus::INVALID_TRUST_KEY) ;
		}

		// 一意な既知IDだけへ解決し、外側の自己提示鍵を扱わない
		if( keys[index].keyId == keyId) {
			selected = keys[index].rsaPublicBlob ;
		}
	}

	require( !selected.empty(), SignedIndexManifestStatus::UNKNOWN_KEY) ;
	return selected ;
}

//------------------------------------------------------------------------------
/**
 * @brief 原manifest SHA-256を実CNG RSA-PSS 3072bit／salt32で検証します
 * @param[in] blob 検査済み内部public blob
 * @param[in] digest 原manifestのSHA-256
 * @param[in,out] signature 呼出し内所有の384byte署名。CNGへ渡します
 */
//------------------------------------------------------------------------------
void verifySignature( const std::span<const std::uint8_t> blob, const IndexManifestSha256 &digest,
					 std::vector<std::uint8_t> &signature)
{
	require( signature.size() == RSA_BYTES, SignedIndexManifestStatus::INVALID_SIGNATURE) ;
	RsaHandles handles ;	// Import失敗を含む全経路で回収するowner
	requireCrypto(
		BCryptOpenAlgorithmProvider( &handles.algorithm, BCRYPT_RSA_ALGORITHM, nullptr, 0U)) ;
	std::vector<std::uint8_t> material( blob.begin(),
									   // Const借用をCNGの可変pointerへ直接渡さない
									   blob.end()) ;
	requireCrypto( BCryptImportKeyPair( handles.algorithm, nullptr, BCRYPT_RSAPUBLIC_BLOB,
									  &handles.key, material.data(),
									  static_cast<ULONG>( material.size()), 0U)) ;
	ULONG keyBits{} ;	// CNGがimportした実key長
	ULONG returned{} ;	// Property実byte長
	// SDKのULONG property境界だけでbyte pointerへ変換し、固定容量を渡す
	requireCrypto( BCryptGetProperty( handles.key, BCRYPT_KEY_LENGTH,
									reinterpret_cast<PUCHAR>( &keyBits), sizeof( keyBits), &returned,
									0U)) ;
	require( returned == sizeof( keyBits) && keyBits == 3072U,
			SignedIndexManifestStatus::INVALID_TRUST_KEY) ;
	IndexManifestSha256		hash = digest ;	// CNG境界の非const pointer用に限定したcopy
	BCRYPT_PSS_PADDING_INFO padding{BCRYPT_SHA256_ALGORITHM,
									PSS_SALT_BYTES} ;	// 方式とsaltを固定する
	const NTSTATUS			status = BCryptVerifySignature(
		 handles.key, &padding, hash.data(), static_cast<ULONG>( hash.size()), signature.data(),
		 // 実RSA-PSS検証
		 static_cast<ULONG>( signature.size()), BCRYPT_PAD_PSS) ;
	// 署名不一致には元HRESULTを保持し、API障害と別分類にする
	if( status == INVALID_SIGNATURE_STATUS) {
		throw Failure{SignedIndexManifestStatus::INVALID_SIGNATURE,
					  static_cast<NativeError>( HRESULT_FROM_NT( status))} ;
	}

	requireCrypto( status) ;
}

/** @brief 固定鍵で検証した署名対象の元byteとdigestです。用途や世代は未検査です */
struct VerifiedManifestEnvelope {
	/// 署名対象を再構成せず所有します
	std::string			bytes ;
	/// 同じCNG検証に使った内部固定鍵のIDです
	std::string			keyId ;
	/// 署名対象の元バイトの実SHA-256です
	IndexManifestSha256 sha256 ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 既存の外側JSONとRSA-PSSの署名だけを固定鍵集合で検査します
 * @param[in] envelope 最大96KiBの元JSONです
 * @param[in] trustedKeys 呼出し中に借用する内部固定集合です
 * @return 署名に一致した元byteとdigestです。用途別の認証型は発行しません
 * @throws std::exception 署名、外側文法、鍵またはCNG・確保の失敗です
 */
//------------------------------------------------------------------------------
[[nodiscard]] VerifiedManifestEnvelope verifyManifestEnvelope(
	const std::string_view								 envelope,
	const std::span<const signed_index_detail::TrustKey> trustedKeys)
{
	require( !envelope.empty() && envelope.size() <= INDEX_ENVELOPE_MAX_BYTES,
			SignedIndexManifestStatus::ENVELOPE_SIZE_LIMIT) ;
	Reader reader( envelope, SignedIndexManifestStatus::INVALID_ENVELOPE) ;	// 有限外側JSON
	constexpr std::array<std::string_view, 4U> FIELDS{"schema", "keyId", "manifestBytesBase64",
													  "signatureBase64"} ;	// 外側必須field
	std::string								   keyId ;						// Materialへ昇格しない外側ID
	std::string								   manifestBase64 ;				// 原manifestだけのbase64
	std::string								   signatureBase64 ;			// 原byteに対する署名
	// Readerとこの呼出しの所有値だけを同期的に借用するhandler
	reader.object( FIELDS, [&]( const std::size_t field) {
		// 固定fieldごとに要求型と独立容量を検査する
		switch( field) {
			// 外側v1だけを許可する
			case 0U:
				require( reader.text( 64U) == "driver-index-envelope-v1",
						SignedIndexManifestStatus::INVALID_ENVELOPE) ;
				break ;

			// 一意な固定key ID
			case 1U:
				keyId = reader.text( 64U) ;
				break ;

			// Decode後にmanifestの64KiBを独立検査する
			case 2U:
				manifestBase64 = reader.text( INDEX_ENVELOPE_MAX_BYTES) ;
				break ;

			// Decode後に署名の384byteを独立検査する
			case 3U:
				signatureBase64 = reader.text( 1024U) ;
				break ;

			// Schema外番号は認証しない
			default:
				throw Failure{SignedIndexManifestStatus::INVALID_ENVELOPE} ;
		}
	}) ;
	reader.finish() ;
	require( validKeyId( keyId), SignedIndexManifestStatus::INVALID_ENVELOPE) ;
	const auto publicKey = resolveKey( keyId, trustedKeys) ;	// 外部提示materialは一切使わない
	const auto bytes =
		decodeBase64( manifestBase64, INDEX_MANIFEST_MAX_BYTES,
					 SignedIndexManifestStatus::MANIFEST_SIZE_LIMIT) ;	// 元順序のmanifest
	std::string				  raw( bytes.begin(), bytes.end()) ;		// 原UTF-8の所有byte
	auto					  signature = decodeBase64( signatureBase64, RSA_BYTES,
													   SignedIndexManifestStatus::INVALID_SIGNATURE) ;	// 実署名byte
	// 署名対象はrawだけ
	const IndexManifestSha256 hash = hashManifest( raw) ;
	verifySignature( publicKey, hash, signature) ;
	return {std::move( raw), std::move( keyId), hash} ;
}

/** @brief 親v2へ結ぶ索引の用途ごとに固定する署名形式と拒否区分です */
struct ParentBoundManifestFormat {
	/// 署名対象に要求する固定スキーマ名
	std::string_view		  schema ;
	/// 署名対象に要求する原GZipの固定ファイル名
	std::string_view		  assetName ;
	/// 完全タグのうち署名世代とGZipのSHA-256より前の固定部分
	std::string_view		  tagPrefix ;
	/// 親v2との結合が成立しなかったときに保持する用途別の診断
	SignedIndexManifestStatus baseMismatch ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 親v2へ結ぶ索引の値の型に対応する固定形式を選びます
 * @tparam ManifestData 親付き専用索引の値の型です
 * @return スキーマ、原GZip名、完全タグの固定部分、親不一致の診断です
 */
//------------------------------------------------------------------------------
template <typename ManifestData>
[[nodiscard]] constexpr ParentBoundManifestFormat parentBoundManifestFormat() noexcept
{
	// 機種別ZIPには公開済みの固定形式と診断を適用する
	if constexpr( std::is_same_v<ManifestData, AsusModelZipIndexManifestData>) {
		return {"driver-index-asus-model-driver-zip-manifest-v1", ASUS_MODEL_ZIP_INDEX_ASSET,
				ASUS_MODEL_ZIP_INDEX_TAG_PREFIX,
				SignedIndexManifestStatus::ASUS_MODEL_ZIP_BASE_MISMATCH} ;
	}
	// 二段リンク規約は公開済みの専用スキーマと配布物名へ結ぶ
	else if constexpr( std::is_same_v<ManifestData, LinkedTermsIndexManifestData>) {
		return {"driver-index-linked-terms-manifest-v1", LINKED_TERMS_INDEX_ASSET,
				LINKED_TERMS_INDEX_TAG_PREFIX,
				SignedIndexManifestStatus::LINKED_TERMS_BASE_MISMATCH} ;
	}

	// 配置付きSFXは専用の原GZip名・タグと親への結合を使う
	else if constexpr( std::is_same_v<ManifestData, CopyInfIndexManifestData>) {
		return {COPY_INF_INDEX_MANIFEST_SCHEMA, COPY_INF_INDEX_ASSET, COPY_INF_INDEX_TAG_PREFIX,
				SignedIndexManifestStatus::COPY_INF_BASE_MISMATCH} ;
	} else {
		// Catalog追加配布索引を別の用途に置き換えない
		static_assert( std::is_same_v<ManifestData, CatalogOverflowIndexManifestData>) ;
		return {CATALOG_OVERFLOW_INDEX_MANIFEST_SCHEMA, CATALOG_OVERFLOW_INDEX_ASSET,
				CATALOG_OVERFLOW_INDEX_TAG_PREFIX,
				SignedIndexManifestStatus::CATALOG_OVERFLOW_BASE_MISMATCH} ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 指定用途の原マニフェストを閉形式で読み、親v2との結合を検査します
 * @tparam ManifestData 機種別ZIP、二段リンク規約またはCatalog追加配布索引の値の型です
 * @param[in] raw 呼出し中に借用する最大64KiBの原UTF-8です
 * @param[in] expectedKeyId 署名検証に使用した鍵、又は署名前に親v2へ固定した鍵のIDです
 * @param[in] baseData 原マニフェストと原GZipを検査済みの親v2の値です
 * @param[in] nowUtc 確認済みの現在UTCです。欠損を拒否し、親の期限も確認します
 * @return 親と元期限に結び付いた所有値です。原UTF-8と実SHA-256は呼出側で設定します
 * @throws Failure 用途、世代、元ハッシュ、期限又は配布先が成立しません
 * @throws std::bad_alloc 読取りに必要なメモリを確保できません
 */
//------------------------------------------------------------------------------
template <typename ManifestData>
[[nodiscard]] ManifestData readParentBoundManifest(
	const std::string_view raw, const std::string_view expectedKeyId,
	const IndexManifestData &baseData, const std::optional<std::chrono::sys_seconds> nowUtc)
{
	require( !raw.empty() && raw.size() <= INDEX_MANIFEST_MAX_BYTES,
			SignedIndexManifestStatus::MANIFEST_SIZE_LIMIT) ;
	Reader reader( raw, SignedIndexManifestStatus::INVALID_MANIFEST) ;	// 再構成しない原UTF-8
	constexpr std::array<std::string_view, 11U> FIELDS{
		"schema",		   "repository",	 "channel",		 "keyId",
		"generation",	   "publishedAtUtc", "expiresAtUtc", "baseManifestSha256",
		"baseAssetSha256", "recordCount",	 "asset"} ;					// 用途専用の閉形式
	constexpr auto FORMAT = parentBoundManifestFormat<ManifestData>() ;	// 型ごとに固定した署名形式
	ManifestData   data ;												// 共通検査で読み出す所有値
	std::string	   assetHash ;											// 専用タグの末尾と照合するGZipの正規hexです
	// Readerと元UTF-8に結び付く値だけを同期借用する
	reader.object( FIELDS, [&]( const std::size_t field) {
		// 固定名ごとの型と範囲を検査する
		switch( field) {
			// 他の配布形式を誤って受け入れないように署名用途を固定する
			case 0U:
				require( reader.text( 64U) == FORMAT.schema,
						SignedIndexManifestStatus::INVALID_MANIFEST) ;
				break ;

			// 既存の公開repositoryだけに限定する
			case 1U:
				require( reader.text( 64U) == "EnterOgawa/drivercrate",
						SignedIndexManifestStatus::REPOSITORY_MISMATCH) ;
				break ;

			// 既存と同じ固定branchへ結ぶ
			case 2U:
				require( reader.text( 64U) == "driver-index",
						SignedIndexManifestStatus::CHANNEL_MISMATCH) ;
				break ;

			// 呼出側で固定した鍵と同じIDを要求する
			case 3U:
				data.keyId = reader.text( 64U) ;
				require( data.keyId == expectedKeyId, SignedIndexManifestStatus::KEY_MISMATCH) ;
				break ;

			// 親のasset世代と区別した公開世代
			case 4U:
				data.generation = reader.number() ;
				break ;

			// 同じ公開時刻
			case 5U:
				data.publishedAtUtc = utc( reader.text( 20U)) ;
				break ;

			// 親を延命しない専用索引の排他的な期限
			case 6U:
				data.expiresAtUtc = utc( reader.text( 20U)) ;
				break ;

			// 親の署名対象原バイト
			case 7U:
				data.baseManifestSha256 =
					decodeHash( reader.text( 64U), SignedIndexManifestStatus::INVALID_MANIFEST) ;
				break ;

			// 親の検査済み元GZip
			case 8U:
				data.baseAssetSha256 =
					decodeHash( reader.text( 64U), SignedIndexManifestStatus::INVALID_MANIFEST) ;
				break ;

			// 専用GZipに収める全レコード件数
			case 9U:
				data.recordCount = reader.number() ;
				break ;

			// 専用不変Releaseの配布物を既存asset名と分けて固定する
			case 10U: {
				// 専用GZipの元値とタグ照合に使う正規hex
				auto [asset, hash] = readAssetFields( reader, FORMAT.assetName) ;
				data.asset		   = std::move( asset) ;
				assetHash		   = std::move( hash) ;
				break ;
			}

			// 未知の欄を既存の型へ置き換えない
			default:
				throw Failure{SignedIndexManifestStatus::INVALID_MANIFEST} ;
		}
	}) ;
	reader.finish() ;
	require( data.generation > 0U && data.recordCount > 0U &&
				data.recordCount <= index_capacity::RECORDS,
			SignedIndexManifestStatus::INVALID_MANIFEST) ;
	// 同世代の元GZipから固定されるタグ
	const auto tag =
		std::string{FORMAT.tagPrefix} + std::to_string( data.generation) + "-" + assetHash ;
	require( data.asset.tag == tag, SignedIndexManifestStatus::INVALID_ASSET) ;
	require( baseData.schemaVersion == 2U && data.keyId == baseData.keyId &&
				data.generation == baseData.generation &&
				data.publishedAtUtc == baseData.publishedAtUtc &&
				data.baseManifestSha256 == baseData.manifestSha256 &&
				data.baseAssetSha256 == baseData.asset.sha256,
			FORMAT.baseMismatch) ;
	require( nowUtc.has_value(), SignedIndexManifestStatus::TIME_UNAVAILABLE) ;
	require( data.publishedAtUtc <= *nowUtc && *nowUtc < data.expiresAtUtc &&
				data.expiresAtUtc <= baseData.expiresAtUtc,
			SignedIndexManifestStatus::INVALID_TIME) ;
	return data ;
}

//------------------------------------------------------------------------------
/**
 * @brief 指定用途の原マニフェストを署名前に検査し、元UTF-8と実SHA-256を保持します
 * @tparam ManifestData 機種別ZIP、二段リンク規約またはCatalog追加配布索引の値の型です
 * @param[in] raw 呼出し中に借用する最大64KiBの原UTF-8です
 * @param[in] base 検査済みの親v2の値です。鍵IDをここに固定します
 * @param[in] nowUtc 親と専用索引の元期限を確認するUTCです
 * @return 親との照合と実SHA-256の計算に成功すると原UTF-8を含む未認証値を、失敗時はnulloptを返します
 * @throws std::bad_alloc 値検査又は原UTF-8の保持に必要なメモリを確保できません
 * @pre 同じ時刻でvalidateUnsignedPublicationCandidateによる親v2の値検査を済ませます
 */
//------------------------------------------------------------------------------
template <typename ManifestData>
[[nodiscard]] std::optional<ManifestData> decodeUnsignedParentBoundManifest(
	const std::string_view raw, const IndexManifestData &base,
	const std::chrono::sys_seconds nowUtc)
{
	try {
		// 元マニフェストと固定鍵IDを保持する親の値だけで検査する
		require( !base.manifestBytes.empty() && validKeyId( base.keyId),
				parentBoundManifestFormat<ManifestData>().baseMismatch) ;
		auto data			= readParentBoundManifest<ManifestData>( raw, base.keyId, base,
																	nowUtc) ;	// 親に固定した鍵で検査した値
		data.manifestSha256 = hashManifest( raw) ;
		data.manifestBytes	= raw ;
		return data ;
	} catch( const Failure &) {
		return std::nullopt ;
	}
}

} // namespace

namespace signed_index_detail {

//------------------------------------------------------------------------------
/**
 * @brief 既存manifest意味codecを認証型の作成なしで実行します
 * @param[in] bytes 最大64KiBの原UTF-8です
 * @param[in] expectedKeyId 署名側または候補channelで固定したkey IDです
 * @param[in] nowUtc 確認済みUTCです。欠損は拒否します
 * @return 同じschema/期限/asset検査の値結果です。署名検証は行いません
 */
//------------------------------------------------------------------------------
DecodedIndexManifest decodeIndexManifestData(
	const std::string_view bytes, const std::string_view expectedKeyId,
	const std::optional<std::chrono::sys_seconds> nowUtc) noexcept
{
	try {
		// 原byte枠と固定key IDの文法を意味解析前に確認します
		require( !bytes.empty() && bytes.size() <= INDEX_MANIFEST_MAX_BYTES,
				SignedIndexManifestStatus::MANIFEST_SIZE_LIMIT) ;
		require( validKeyId( expectedKeyId), SignedIndexManifestStatus::INVALID_MANIFEST) ;
		auto data			= readManifest( bytes, expectedKeyId, nowUtc) ;	// 共通の全意味検査です
		data.manifestBytes	= bytes ;
		data.manifestSha256 = hashManifest( bytes) ;
		return {std::nullopt, 0, std::move( data)} ;
	} catch( const Failure &failure) {
		return {failure.status, failure.error, std::nullopt} ;
	} catch( const std::bad_alloc &) {
		return {SignedIndexManifestStatus::OUT_OF_MEMORY, E_OUTOFMEMORY, std::nullopt} ;
	} catch( ...) {
		return {SignedIndexManifestStatus::CRYPTO_FAILURE, E_UNEXPECTED, std::nullopt} ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 機種別ZIP専用マニフェストを署名前に共通の閉形式で検査します
 * @param[in] raw 呼出し中に借用する最大64KiBの原UTF-8です
 * @param[in] base 原マニフェストと原GZipの検査を終えた親v2の値です。鍵IDをここに固定します
 * @param[in] nowUtc 親と機種別索引の元期限を確認するUTCです
 * @return 親との照合と実SHA-256の計算に成功すると原UTF-8を含む未認証値を、失敗時はnulloptを返します
 * @throws std::bad_alloc 値検査又は原UTF-8の保持に必要なメモリを確保できません
 * @pre 同じ時刻でvalidateUnsignedPublicationCandidateによる親v2の値検査を済ませます
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------
std::optional<AsusModelZipIndexManifestData> decodeUnsignedAsusModelZipIndexManifestData(
	const std::string_view raw, const IndexManifestData &base,
	const std::chrono::sys_seconds nowUtc)
{
	return decodeUnsignedParentBoundManifest<AsusModelZipIndexManifestData>( raw, base, nowUtc) ;
}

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
std::optional<LinkedTermsIndexManifestData> decodeUnsignedLinkedTermsIndexManifestData(
	const std::string_view raw, const IndexManifestData &base,
	const std::chrono::sys_seconds nowUtc)
{
	return decodeUnsignedParentBoundManifest<LinkedTermsIndexManifestData>( raw, base, nowUtc) ;
}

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
std::optional<CatalogOverflowIndexManifestData> decodeUnsignedCatalogOverflowIndexManifestData(
	const std::string_view raw, const IndexManifestData &base,
	const std::chrono::sys_seconds nowUtc)
{
	return decodeUnsignedParentBoundManifest<CatalogOverflowIndexManifestData>( raw, base, nowUtc) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 配置付きSFXの元マニフェストの署名用途と原親を共通の閉形式で検査する
 * @param[in] raw 署名前の元マニフェスト
 * @param[in] base 署名準備で元バイトを確認した親v2
 * @param[in] nowUtc 確認済みのUTC秒
 * @return 原値が成立した場合の未認証の専用マニフェスト
 * @note 本文、署名、公開の判定は呼出し側で行う
 */
//------------------------------------------------------------------------------
std::optional<CopyInfIndexManifestData> decodeUnsignedCopyInfIndexManifestData(
	const std::string_view raw, const IndexManifestData &base,
	const std::chrono::sys_seconds nowUtc)
{
	return decodeUnsignedParentBoundManifest<CopyInfIndexManifestData>( raw, base, nowUtc) ;
}

/** @brief 共通認証処理だけがprivate constructorを呼ぶ内部境界です */
struct AuthenticationAccess {
	/**
	 * @brief 全検査後の値を認証wrapperへ移します
	 * @param[in] data 署名・schema・期限・世代を検査済みの所有値
	 * @return 外部DTOからは構築できない認証結果
	 */
	[[nodiscard]] static AuthenticatedIndexManifest make( IndexManifestData data) noexcept
	{
		return AuthenticatedIndexManifest{std::move( data)} ;
	}

	/**
	 * @brief 機種別の元署名と親索引を照合済みの値だけを移します
	 * @param[in] data 元GZipまで親に結び付けた所有値です
	 * @return 専用署名からだけ発行できる不変値です
	 */
	[[nodiscard]] static AuthenticatedAsusModelZipIndexManifest make(
		AsusModelZipIndexManifestData data) noexcept
	{
		return AuthenticatedAsusModelZipIndexManifest{std::move( data)} ;
	}

	/**
	 * @brief 二段リンク規約索引の元署名と親を照合済みの値だけを移します
	 * @param[in] data 元GZipまで親に結び付けた所有値です
	 * @return 規約索引の専用署名から発行する不変値です
	 */
	[[nodiscard]] static AuthenticatedLinkedTermsIndexManifest make(
		LinkedTermsIndexManifestData data) noexcept
	{
		return AuthenticatedLinkedTermsIndexManifest{std::move( data)} ;
	}

	/**
	 * @brief Catalog追加配布索引の元署名と親を照合済みの値だけを移します
	 * @param[in] data 元GZipまで親に結び付けた所有値です
	 * @return Catalog追加配布索引の専用署名から発行する不変値です
	 */
	[[nodiscard]] static AuthenticatedCatalogOverflowIndexManifest make(
		CatalogOverflowIndexManifestData data) noexcept
	{
		return AuthenticatedCatalogOverflowIndexManifest{std::move( data)} ;
	}
	/**
	 * @brief 配置付きSFXの独立署名と元親を検査した所有値を移します
	 * @param[in] data 元署名と同じ親v2を照合済みの専用値です
	 * @return 専用署名から発行する不変値です
	 */
	[[nodiscard]] static AuthenticatedCopyInfIndexManifest make(
		CopyInfIndexManifestData data) noexcept
	{
		return AuthenticatedCopyInfIndexManifest{std::move( data)} ;
	}
} ;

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
SignedIndexManifestResult authenticateWithTrustKeys(
	const std::string_view envelope, const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::optional<IndexManifestHighWater> &highWater,
	const std::span<const TrustKey>				 trustedKeys) noexcept
{
	try {
		auto verified = verifyManifestEnvelope( envelope, trustedKeys) ;	// 同じ元外側JSONと元署名
		const auto		 &hash = verified.sha256 ;							// 既存の世代下限と照合する署名対象digest
		IndexManifestData data =
			// 実署名検証後の型付き意味層
			readManifest( verified.bytes, verified.keyId, nowUtc) ;
		// 保護storeの不正stateを初回扱いへ暗黙に変更しない
		if( highWater.has_value()) {
			require( highWater->generation > 0U &&
						(highWater->schemaVersion == 1U || highWater->schemaVersion == 2U) &&
						std::ranges::any_of( highWater->manifestSha256,
											[]( const std::uint8_t byte) {
												// 固定hashが空sentinelでないことだけを検査する
												return byte != 0U ;
											}),
					SignedIndexManifestStatus::INVALID_HIGH_WATER) ;
			require( data.generation >= highWater->generation &&
						data.schemaVersion >= highWater->schemaVersion,
					SignedIndexManifestStatus::GENERATION_ROLLBACK) ;
			const bool sameGenerationUpgrade =
				highWater->schemaVersion == 1U && data.schemaVersion == 2U &&
				data.legacyManifestSha256 ==
					highWater->manifestSha256 ;	// 同世代に署名した一対だけを移行します
			require( data.generation != highWater->generation || hash == highWater->manifestSha256 ||
						sameGenerationUpgrade,
					SignedIndexManifestStatus::GENERATION_CONFLICT) ;
		}

		data.manifestBytes	= std::move( verified.bytes) ;
		data.manifestSha256 = hash ;
		SignedIndexManifestResult result ;	// 全成功時に限りreceiptを一度だけ作る
		result.manifest = AuthenticationAccess::make( std::move( data)) ;
		result.status	= SignedIndexManifestStatus::AUTHENTICATED ;
		return result ;
	} catch( const Failure &failure) {
		return {failure.status, failure.error, std::nullopt} ;
	} catch( const std::bad_alloc &) {
		return {SignedIndexManifestStatus::OUT_OF_MEMORY, static_cast<NativeError>( E_OUTOFMEMORY),
				std::nullopt} ;
	} catch( ...) {
		// Noexceptの境界で型不明障害を成功へ読み替えず、receiptを生成しない
		return {SignedIndexManifestStatus::CRYPTO_FAILURE, static_cast<NativeError>( E_UNEXPECTED),
				std::nullopt} ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 用途別の独立署名と現在の親v2を同じCNG経路で検査します
 * @tparam ManifestData 機種別ZIP、二段リンク規約またはCatalog追加配布索引の値の型です
 * @tparam ManifestResult 同じ用途の認証済み値を格納する結果の型です
 * @param[in] envelope 借用する専用索引の原外側JSONです
 * @param[in] base 同じ公開世代の認証済みv2原GZipです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @param[in] trustedKeys 製品固定集合または内部fixtureのRAM公開鍵です
 * @return 全検査で成立した指定用途の索引だけに認証結果を返します
 * @warning 利用者入力や応答の鍵を信頼集合へ渡してはいけません
 */
//------------------------------------------------------------------------------
template <typename ManifestData, typename ManifestResult>
[[nodiscard]] static ManifestResult authenticateParentBoundManifest(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::span<const TrustKey>				  trustedKeys) noexcept
{
	try {
		auto		verified = verifyManifestEnvelope( envelope, trustedKeys) ;	// 同じ元署名とCNG結果
		const auto &baseData = base.manifest().data() ;							// 元圧縮byteを認証した索引の署名値
		require( !baseData.manifestBytes.empty() && !base.expandedBytes().empty(),
				parentBoundManifestFormat<ManifestData>().baseMismatch) ;
		auto data = readParentBoundManifest<ManifestData>( verified.bytes, verified.keyId, baseData,
														  nowUtc) ;	// 元署名の検証鍵で同じv2へ結合
		data.manifestSha256 = verified.sha256 ;
		data.manifestBytes	= std::move( verified.bytes) ;
		return {SignedIndexManifestStatus::AUTHENTICATED, 0,
				AuthenticationAccess::make( std::move( data))} ;
	} catch( const Failure &failure) {
		return {failure.status, failure.error, std::nullopt} ;
	} catch( const std::bad_alloc &) {
		return {SignedIndexManifestStatus::OUT_OF_MEMORY, static_cast<NativeError>( E_OUTOFMEMORY),
				std::nullopt} ;
	} catch( ...) {
		// 不明な基盤障害から用途専用の認証を発行しない
		return {SignedIndexManifestStatus::CRYPTO_FAILURE, static_cast<NativeError>( E_UNEXPECTED),
				std::nullopt} ;
	}
}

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
AsusModelZipIndexManifestResult authenticateAsusModelZipIndexWithTrustKeys(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::span<const TrustKey>				  trustedKeys) noexcept
{
	return authenticateParentBoundManifest<AsusModelZipIndexManifestData,
										   AsusModelZipIndexManifestResult>( envelope, base, nowUtc,
																			trustedKeys) ;
}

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
LinkedTermsIndexManifestResult authenticateLinkedTermsIndexWithTrustKeys(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::span<const TrustKey>				  trustedKeys) noexcept
{
	return authenticateParentBoundManifest<LinkedTermsIndexManifestData,
										   LinkedTermsIndexManifestResult>( envelope, base, nowUtc,
																		   trustedKeys) ;
}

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
CatalogOverflowIndexManifestResult authenticateCatalogOverflowIndexWithTrustKeys(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::span<const TrustKey>				  trustedKeys) noexcept
{
	return authenticateParentBoundManifest<CatalogOverflowIndexManifestData,
										   CatalogOverflowIndexManifestResult>( envelope, base,
																			   nowUtc, trustedKeys) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 配置付きSFX専用索引を内部の信頼済み鍵と認証済み親v2へ照合する
 * @param[in] envelope 専用索引を包む元署名JSON
 * @param[in] base 元GZipまで認証した通常v2
 * @param[in] nowUtc 確認済みのUTC秒。欠損を拒否する
 * @param[in] trustedKeys 製品固定又は内部試験の信頼済み配布鍵集合
 * @return 独立署名、原期限及び元親の照合結果
 * @note 応答や利用者入力の鍵を信頼集合へ加えない
 */
//------------------------------------------------------------------------------
CopyInfIndexManifestResult authenticateCopyInfIndexWithTrustKeys(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::span<const TrustKey>				  trustedKeys) noexcept
{
	return authenticateParentBoundManifest<CopyInfIndexManifestData, CopyInfIndexManifestResult>(
		envelope, base, nowUtc, trustedKeys) ;
}

} // namespace signed_index_detail

//------------------------------------------------------------------------------
/**
 * @brief 共通認証処理だけが全検証後の値を移譲します
 * @param[in] data 全検査に成功した所有値
 */
//------------------------------------------------------------------------------
AuthenticatedIndexManifest::AuthenticatedIndexManifest( IndexManifestData data) noexcept
	: data_( std::move( data))
{
}

//------------------------------------------------------------------------------
/**
 * @brief 認証された値を変更できない参照で借用します
 * @return この認証結果の寿命まで有効な型付き値と原byte
 */
//------------------------------------------------------------------------------
const IndexManifestData &AuthenticatedIndexManifest::data() const noexcept
{
	return data_ ;
}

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
SignedIndexManifestResult authenticateSignedIndexManifest(
	const std::string_view envelope, const std::optional<std::chrono::sys_seconds> nowUtc,
	const std::optional<IndexManifestHighWater> &highWater) noexcept
{
	return signed_index_detail::authenticateWithTrustKeys( envelope, nowUtc, highWater,
														  PRODUCT_TRUST_KEYS) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ世代と元親バイトを検査した所有値を保持します
 * @param[in] data 機種別署名と親索引を照合済みの所有値です
 */
//------------------------------------------------------------------------------
AuthenticatedAsusModelZipIndexManifest::AuthenticatedAsusModelZipIndexManifest(
	AsusModelZipIndexManifestData data) noexcept
	: data_( std::move( data))
{
}

//------------------------------------------------------------------------------
/**
 * @brief 機種別索引の認証済み元値を借用します
 * @return このオブジェクトの寿命まで読取り可能な不変値です
 */
//------------------------------------------------------------------------------
const AsusModelZipIndexManifestData &AuthenticatedAsusModelZipIndexManifest::data() const noexcept
{
	return data_ ;
}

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
AsusModelZipIndexManifestResult authenticateAsusModelZipIndexManifest(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc) noexcept
{
	return signed_index_detail::authenticateAsusModelZipIndexWithTrustKeys( envelope, base, nowUtc,
																		   PRODUCT_TRUST_KEYS) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ世代と元親バイトを検査した所有値を保持します
 * @param[in] data 規約索引の署名と親索引を照合済みの所有値です
 */
//------------------------------------------------------------------------------
AuthenticatedLinkedTermsIndexManifest::AuthenticatedLinkedTermsIndexManifest(
	LinkedTermsIndexManifestData data) noexcept
	: data_( std::move( data))
{
}

//------------------------------------------------------------------------------
/**
 * @brief 二段リンク規約索引の認証済み元値を借用します
 * @return このオブジェクトの寿命まで読取り可能な不変値です
 */
//------------------------------------------------------------------------------
const LinkedTermsIndexManifestData &AuthenticatedLinkedTermsIndexManifest::data() const noexcept
{
	return data_ ;
}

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
LinkedTermsIndexManifestResult authenticateLinkedTermsIndexManifest(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc) noexcept
{
	return signed_index_detail::authenticateLinkedTermsIndexWithTrustKeys( envelope, base, nowUtc,
																		  PRODUCT_TRUST_KEYS) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ世代と元親バイトを検査した所有値を保持します
 * @param[in] data Catalog追加配布索引の署名と親索引を照合済みの所有値です
 */
//------------------------------------------------------------------------------
AuthenticatedCatalogOverflowIndexManifest::AuthenticatedCatalogOverflowIndexManifest(
	CatalogOverflowIndexManifestData data) noexcept
	: data_( std::move( data))
{
}

//------------------------------------------------------------------------------
/**
 * @brief Catalog追加配布索引の認証済み元値を借用します
 * @return このオブジェクトの寿命まで読取り可能な不変値です
 */
//------------------------------------------------------------------------------
const CatalogOverflowIndexManifestData &AuthenticatedCatalogOverflowIndexManifest::data()
	const noexcept
{
	return data_ ;
}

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
CatalogOverflowIndexManifestResult authenticateCatalogOverflowIndexManifest(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc) noexcept
{
	return signed_index_detail::authenticateCatalogOverflowIndexWithTrustKeys(
		envelope, base, nowUtc, PRODUCT_TRUST_KEYS) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ親v2と検査済みの専用署名値を保持します
 * @param[in] data 署名用途と元親を照合した所有値です
 */
//------------------------------------------------------------------------------
AuthenticatedCopyInfIndexManifest::AuthenticatedCopyInfIndexManifest(
	CopyInfIndexManifestData data) noexcept
	: data_( std::move( data))
{
}

//------------------------------------------------------------------------------
/**
 * @brief 元親に結合した専用署名値を借用します
 * @return このオブジェクトの寿命まで有効な不変値です
 */
//------------------------------------------------------------------------------
const CopyInfIndexManifestData &AuthenticatedCopyInfIndexManifest::data() const noexcept
{
	return data_ ;
}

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
CopyInfIndexManifestResult authenticateCopyInfIndexManifest(
	const std::string_view envelope, const AuthenticatedIndexAssetBytes &base,
	const std::optional<std::chrono::sys_seconds> nowUtc) noexcept
{
	return signed_index_detail::authenticateCopyInfIndexWithTrustKeys( envelope, base, nowUtc,
																	  PRODUCT_TRUST_KEYS) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Binary固定trustの配備有無だけを読みます
 * @return 固定集合が非空の場合true。鍵materialは返しません
 */
//------------------------------------------------------------------------------
bool signed_index_detail::productTrustAvailable() noexcept
{
	return !PRODUCT_TRUST_KEYS.empty() ;
}

} // namespace drivercrate
