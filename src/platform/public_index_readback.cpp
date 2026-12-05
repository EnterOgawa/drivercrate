//------------------------------------------------------------------------------
/**
 * @file public_index_readback.cpp
 * @brief 固定公開索引の原byte匿名照合を既存HTTPとnative codecへ接続します
 * @version 01.09.00
 * @date 2026/10/20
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/20  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/10/27  Daily/candidateの正規二file名を共通検査
 * Ver.01.02.00 Shunji Ogawa  2026/11/05  固定匿名三resourceへ親の取消しを引継ぎ
 * Ver.01.03.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.03.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.03.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.04.00 Shunji Ogawa  2026/11/28  版ごとの固定索引入口を原署名に結合
 * Ver.01.05.00 Shunji Ogawa  2026/11/28  匿名取得で公式Catalog追加欄の元配布と全対象を再検査
 * Ver.01.06.00 Shunji Ogawa  2026/11/29  機種別の三入口と認証済み親v2を同じ匿名照合へ接続
 * Ver.01.07.00 Shunji Ogawa  2026/11/29  二段リンク規約の三入口と認証済み親v2を同じ匿名照合へ接続
 * Ver.01.08.00 Shunji Ogawa  2026/11/29  Catalog追加配布の固定三入口と子の全原行の有効期限を照合
 * Ver.01.09.00 Shunji Ogawa  2026/12/02  配置付きSFXの固定三入口と同じ親に結ぶ元署名を照合
 * </pre>
 * @note 全取得byteと期限付きCDN URLはRAMだけに保持し、永続storeを開きません
 * @see docs/adr/0385-public-anonymous-index-readback.md
 * @see docs/adr/0617-parent-bound-index-for-linked-download-terms.md
 * @see docs/adr/0619-parent-bound-index-for-catalog-overflow.md
 */
//------------------------------------------------------------------------------
#include "core/index_capacity_limits.h"
#include "platform/public_index_readback.h"
#include "platform/index_distribution_trust.h"
#include "platform/official_file_verifier.h"
#include "platform/signed_index_asset_bytes.h"
#include "platform/signed_index_asus_model_zip.h"
#include "platform/signed_index_manifest.h"
#include "platform/signed_index_manifest_internal.h"
#include "platform/signed_index_records.h"
#include "platform/unsigned_index_candidate.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

namespace drivercrate {
namespace {
// 親の現取得経路に一致する圧縮原byteの狭い上限です
constexpr std::size_t	  MAXIMUM_GZIP_BYTES = index_capacity::GZIP_BYTES ;
//------------------------------------------------------------------------------
/**
 * @brief 元診断がない純粋拒否へ固定の非0 HRESULTを割当てます
 * @param[in] error 元codecまたはHTTP診断です
 * @return 元値またはERROR_INVALID_DATAです
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError nonzero( const NativeError error) noexcept
{
	return error != 0U ? error : static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_INVALID_DATA)) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 原byteを文字変換せず共通hash/codecへ借用します
 * @param[in] raw HTTPが所有する有限原byteです
 * @return 呼出し元vectorの寿命までのviewです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string_view bytesView( const std::vector<std::byte> &raw) noexcept
{
	return {reinterpret_cast<const char *>( raw.data()),
			// 原byteの非所有codec境界です
			raw.size()} ;
}
//------------------------------------------------------------------------------
/**
 * @brief unsigned数値を最短十進で追加します
 * @param[in,out] out 固定fieldだけの所有writerです
 * @param[in] value 狭めない元値です
 */
//------------------------------------------------------------------------------
void number( std::string &out, const std::uint64_t value)
{
	std::array<char, 20U> buffer{} ;	// uint64最大値の十進容量です
	const auto			  converted =
		// locale非依存です
		std::to_chars( buffer.data(), buffer.data() + buffer.size(), value) ;
	// 容量障害を部分数値へ読み替えません
	if( converted.ec != std::errc{}) {
		throw std::runtime_error( "readback number rejected") ;
	}

	out.append( buffer.data(), converted.ptr) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 現在UTCだけを閉20byte文字列またはnullへ表します
 * @param[in] value 同実行が観測したUTCです
 * @return 引用符を含む固定ASCIIまたはnullです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string timestamp( const std::optional<std::chrono::sys_seconds> value)
{
	// 時計不明を現在や公開時刻で補完しません
	if( !value) {
		return "null" ;
	}

	const auto day = std::chrono::floor<std::chrono::days>( *value) ;	// UTC暦日です
	const std::chrono::year_month_day date{day} ;						// 実在日をchronoから得ます
	const std::chrono::hh_mm_ss		  time{*value - day} ;				// 秒精度の当日内時刻です
	// 閉wireに入らない年を外部文字列へ変換しません
	if( !date.ok() || int( date.year()) < 1970 || int( date.year()) > 9999) {
		throw std::runtime_error( "readback time rejected") ;
	}

	std::array<char, 23U> buffer{} ;	// 引用符二つ、UTC20byte、NULです
	const int			  written = std::snprintf(
		buffer.data(), buffer.size(), "\"%04d-%02u-%02uT%02lld:%02lld:%02lldZ\"", int( date.year()),
		unsigned( date.month()), unsigned( date.day()), static_cast<long long>( time.hours().count()),
		static_cast<long long>( time.minutes().count()),
		// 外部textを含みません
		static_cast<long long>( time.seconds().count())) ;
	// 切断や予期しない桁数ではreportを発行しません
	if( written != 22) {
		throw std::runtime_error( "readback time rejected") ;
	}

	return {buffer.data(), 22U} ;
}
}

//------------------------------------------------------------------------------
/**
 * @brief 閉modeの個数とASCII十進残時間をfile読取前に検査します
 * @param[in] count 実行file名込みで正確に5です
 * @param[in] args count個の借用wide文字列です
 * @param[out] milliseconds 成功時だけ1..90000の残時間です
 * @return 固定mode、個数、非空path、残時間が成立した場合trueです
 */
//------------------------------------------------------------------------------
bool publicIndexReadbackArguments( const int count, wchar_t *const args[],
								  std::uint32_t &milliseconds) noexcept
{
	// 余剰URL、別mode、欠損はfile読取より先に拒否します
	if( count != 5 || args == nullptr || args[1] == nullptr || args[2] == nullptr ||
	   args[3] == nullptr || args[4] == nullptr ||
	   std::wstring_view( args[1]) != L"--public-index-readback" ||
	   std::wstring_view( args[2]).empty() || std::wstring_view( args[3]).empty()) {
		return false ;
	}

	const std::wstring_view text{args[4]} ;	// 十進だけの非所有入力です
	std::uint32_t			parsed{} ;		// 全文字成功までcallerを更新しません
	// 空、符号、長すぎる表現を数値へ補正しません
	if( text.empty() || text.size() > 5U) {
		return false ;
	}

	// ASCII数字だけを有限五文字まで走査します
	for( const auto character : text) {
		// 空白と全角数字を許可しません
		if( character < L'0' || character > L'9') {
			return false ;
		}

		parsed = parsed * 10U + static_cast<std::uint32_t>( character - L'0') ;
	}

	// 無限相当0と通常90秒を超す指定を拒否します
	if( parsed == 0U || parsed > 90000U) {
		return false ;
	}

	milliseconds = parsed ;
	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief 既存daily/candidate callerの同parent・同stem二file名だけを許可します
 * @param[in] envelopePath 原manifestへのpathです。呼出し中だけ借用します
 * @param[in] gzipPath 同じfamilyとstemの圧縮indexへのpathです
 * @return DailyのASCII8桁、またはcandidateのASCII16桁・世代1..9007199254740991の場合trueです
 * @note 非I/Oの名前検査だけです。固定root/絶対正規path/ACL/同handle/reparse等は既存readerで別途必須です
 */
//------------------------------------------------------------------------------
bool publicIndexReadbackArtifactPair( const std::filesystem::path &envelopePath,
									 const std::filesystem::path &gzipPath) noexcept
{
	try {
		// 別parentの入力を同じ保護jobのpairへ結び付けません
		if( envelopePath.parent_path() != gzipPath.parent_path()) {
			return false ;
		}

		const auto name		= envelopePath.filename().native() ;	// 有限の原leaf名を所有します
		const auto gzipName = gzipPath.filename().native() ;		// Directoryを補正せず比較します
		constexpr std::wstring_view DAILY_SUFFIX =
			L".acquisition.manifest.json" ;	// 既存日次callerです
		// 旧来の8桁dayと完全suffixだけを同じstemのgzipへ結びます
		if( name.size() == 8U + DAILY_SUFFIX.size() && name.ends_with( DAILY_SUFFIX) &&
		   std::all_of( name.begin(), name.begin() + 8U,
					   []( const wchar_t c) { return c >= L'0' && c <= L'9' ; })) {
			return gzipName == name.substr( 0U, 8U) + L".acquisition.index.json.gz" ;
		}

		constexpr std::wstring_view PREFIX =
			L"candidate-publication-" ;										// 既存formatterの固定prefixです
		constexpr std::wstring_view SUFFIX = L".manifest.json" ;			// Candidateだけの固定suffixです
		constexpr std::uint64_t MAXIMUM_GENERATION = 9007199254740991ULL ;	// Publisherの既存上限です
		// 未知prefix・桁違い・余剰文字を任意filenameへ緩和しません
		if( name.size() != PREFIX.size() + 16U + SUFFIX.size() || !name.starts_with( PREFIX) ||
		   !name.ends_with( SUFFIX)) {
			return false ;
		}

		std::uint64_t generation{} ;	// 全16文字と上限の確認前には使用しません
		// 既存formatterのASCII十進16桁だけを上限内で復元します
		for( const auto digit : std::wstring_view{name}.substr( PREFIX.size(), 16U)) {
			// 非ASCII数字と上限超過は部分値やoverflowへ変換せず拒否します
			if( digit < L'0' || digit > L'9' ||
			   generation > (MAXIMUM_GENERATION - static_cast<std::uint64_t>( digit - L'0')) / 10U) {
				return false ;
			}

			generation = generation * 10U + static_cast<std::uint64_t>( digit - L'0') ;
		}

		return generation > 0U &&
			   gzipName == name.substr( 0U, PREFIX.size() + 16U) + L".index.json.gz" ;
	} catch( ...) {
		// Path処理の確保等に失敗しても保護読取と通信を開始しません
		return false ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 固定clientと検査済み依存を三resourceへ一度だけ適用します
 * @param[in,out] client 非cacheの固定clientです
 * @param[in] services 製品固定または完全fakeの依存です
 * @param[in] envelope 期待原envelopeです
 * @param[in] gzip 期待原gzipです
 * @param[in] milliseconds 共有期限です
 * @param[in] cancellation 同operationの取消しです
 * @return 部分取得を保持する非機密観測です
 */
//------------------------------------------------------------------------------
PublicIndexReadbackReport public_index_readback_detail::Access::execute(
	OfficialHttpClient &client, const Services &services, const std::string_view envelope,
	const std::string_view gzip, const std::uint32_t milliseconds,
	const HttpCancellationCallback &cancellation) noexcept
{
	PublicIndexReadbackReport result ;								// 部分取得を保持する唯一のreportです
	SignedIndexHttpControl	  control ;								// 三resource全体で一回だけ固定します
	std::optional<std::chrono::steady_clock::time_point> started ;	// 不明を0へ補完しません
	std::optional<std::chrono::sys_seconds>				 lastUtc ;	// UTC後退を拒否する高水位です
	std::optional<std::chrono::sys_seconds> expires ;				// 全codec後の終了UTCにも同期限を適用します
	std::optional<std::size_t>				activeResource ;		// 例外でも部分取得の実差分を保持します
	std::uint32_t resourceSendsBefore{} ;							// 同resource開始直前の実送信数です
	std::uint64_t resourceBytesBefore{} ;							// 同resource開始直前のprobe込み受信量です
	try {
		// 排他的な公開用途を指定した数です。従来本文は0です
		const auto purposes = static_cast<unsigned>( services.requireCatalog) +
							  static_cast<unsigned>( services.asusParent != nullptr) +
							  static_cast<unsigned>( services.linkedTermsParent != nullptr) +
							  static_cast<unsigned>( services.catalogOverflowParent != nullptr) +
							  static_cast<unsigned>( services.copyInfParent != nullptr) ;
		// 公開用途が一つに定まり、時計と固定依存がそろうまで通信しません
		if( !services.utcNow || !services.monotonicNow || services.trust.empty() ||
		   milliseconds == 0U || milliseconds > 90000U || envelope.empty() ||
		   envelope.size() > INDEX_ENVELOPE_MAX_BYTES || gzip.empty() ||
		   gzip.size() > MAXIMUM_GZIP_BYTES || purposes > 1U ||
		   services.operationStarted.has_value() != services.operationStartedAtUtc.has_value()) {
			return result ;
		}

		result.nativeError	= 0U ;
		result.failureStage = PublicIndexFailureStage::TIME ;
		started =
			services.operationStarted
				? services.operationStarted
				: std::optional<std::chrono::steady_clock::time_point>{services.monotonicNow()} ;
		control.monotonicNow = services.monotonicNow ;
		control.cancellation = cancellation ;
		control.deadline	 = *started + std::chrono::milliseconds{milliseconds} ;
		control.sendLimit_	 = 9U ;
		const auto now		 = [&]() {
			  const auto observed = services.utcNow() ;	// 各境界で取得する現在UTCです
			  // 不明や後退を署名時刻へ差替えません
			  if( !observed || (lastUtc && *observed < *lastUtc)) {
				  result.failureStage = PublicIndexFailureStage::TIME ;
				  result.nativeError  = HRESULT_FROM_WIN32( ERROR_INVALID_TIME) ;
				  return std::optional<std::chrono::sys_seconds>{} ;
			  }

			  lastUtc = observed ;
			  return observed ;
		} ; // 同実行内のUTCだけを確認します
		const auto finish = [&]() {
			result.sends		  = control.sends ;
			result.receivedBytes  = control.receivedBytes ;
			result.completedAtUtc = services.utcNow() ;
			const auto ended	  = services.monotonicNow() ;	// 開始と同じ時計です
			// 単調時計後退は成功にもelapsed0にも補完しません
			if( ended >= *started) {
				result.elapsedMilliseconds = static_cast<std::uint64_t>(
					std::chrono::duration_cast<std::chrono::milliseconds>( ended - *started)
						.count()) ;
			}

			// 最後の時刻と同じ固定deadlineでも成功を再確認します
			if( !result.completedAtUtc || (lastUtc && *result.completedAtUtc < *lastUtc) ||
			   (expires && *result.completedAtUtc >= *expires) || !result.elapsedMilliseconds ||
			   control.checkpoint() != 0U) {
				result.verified = false ;
				result.nativeError =
					nonzero( control.stopped != 0U
								? control.stopped
								: static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_INVALID_TIME))) ;
				result.failureStage =
					control.stopped == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))
						? PublicIndexFailureStage::CANCELLED
						: PublicIndexFailureStage::TIME ;
			}

			return result ;
		} ; // 各return直前の共有停止と時計確認です
		result.startedAtUtc =
			services.operationStartedAtUtc ? services.operationStartedAtUtc : now() ;
		lastUtc = result.startedAtUtc ;
		// UTC欠損と送信前停止ではresourceを開始しません
		if( !result.startedAtUtc || control.checkpoint() != 0U) {
			return finish() ;
		}

		result.failureStage = PublicIndexFailureStage::TRUST ;
		SignedIndexManifestResult		   expected ;		// 通常版と個別期限版の原署名です
		AsusModelZipIndexManifestResult	   expectedAsus ;	// 同じ親v2へ結ぶ機種別の原署名です
		// 同じ親v2へ結ぶ二段リンク規約の原署名です
		LinkedTermsIndexManifestResult	   expectedLinkedTerms ;
		// 同じ親v2へ結ぶCatalog追加配布の原署名です
		CatalogOverflowIndexManifestResult expectedCatalogOverflow ;
		CopyInfIndexManifestResult		   expectedCopyInf ;	// 同じ親v2に結ぶ配置付きSFXの原署名
		NativeError						   signatureError{} ;	// 最初の署名検査の元診断です
		const auto						   useExpected = [&]( const auto &authenticated) {
			signatureError = authenticated.error ;
			// 署名と元圧縮長が成立した場合だけ、後続の期限照合へ進めます
			if( authenticated.manifest &&
			   authenticated.manifest->data().asset.sizeBytes == gzip.size()) {
				expires = authenticated.manifest->data().expiresAtUtc ;
			}
		} ; // 同期中だけ各認証結果の参照と検査出力を借用します
		// 親が明示された場合は、同じ鍵と親の実GZipに結ぶ専用形式だけを受けます
		if( services.asusParent) {
			expectedAsus = signed_index_detail::authenticateAsusModelZipIndexWithTrustKeys(
				envelope, *services.asusParent, now(), services.trust) ;
			useExpected( expectedAsus) ;
		}
		// 二段リンク規約は用途固有の署名と同じ親v2の原GZipに結びます
		else if( services.linkedTermsParent) {
			expectedLinkedTerms = signed_index_detail::authenticateLinkedTermsIndexWithTrustKeys(
				envelope, *services.linkedTermsParent, now(), services.trust) ;
			useExpected( expectedLinkedTerms) ;
		}
		// Catalog追加配布は用途固有の署名と同じ親v2の原GZipに結びます
		else if( services.catalogOverflowParent) {
			expectedCatalogOverflow =
				signed_index_detail::authenticateCatalogOverflowIndexWithTrustKeys(
					envelope, *services.catalogOverflowParent, now(), services.trust) ;
			useExpected( expectedCatalogOverflow) ;
		}
		// 配置付きSFXの専用署名も同じ公開世代の親v2へ結合する
		else if( services.copyInfParent) {
			expectedCopyInf = signed_index_detail::authenticateCopyInfIndexWithTrustKeys(
				envelope, *services.copyInfParent, now(), services.trust) ;
			useExpected( expectedCopyInf) ;
		} else {
			expected = signed_index_detail::authenticateWithTrustKeys( envelope, now(), std::nullopt,
																	  services.trust) ;
			useExpected( expected) ;
		}

		// 未認証tagと32MiBを超すassetではURLを導出しません
		if( !expires) {
			result.nativeError = nonzero( signatureError) ;
			return finish() ;
		}

		std::vector<std::byte> raw ;	// 各resource終了時にだけ再利用するRAMです
		// 三roleを固定順に取得し、最初の失敗で後続を未着手のまま残します
		for( std::size_t index = 0U; index < result.resources.size(); ++index) {
			activeResource		   = index ;
			resourceSendsBefore	   = control.sends ;
			resourceBytesBefore	   = control.receivedBytes ;
			auto	  &resource	   = result.resources[index] ;	// 同じreport内の一観測です
			const auto sendsBefore = control.sends ;			// resource差分の開始値です
			const auto bytesBefore = control.receivedBytes ;	// probe込みの差分起点です
			result.failureStage	   = index == 0U
										 ? PublicIndexFailureStage::CURRENT
										 : (index == 1U ? PublicIndexFailureStage::MANIFEST_ASSET
														: PublicIndexFailureStage::GZIP_ASSET) ;
			// 署名済み用途で固定HTTP入口を一つだけ選びます
			const auto error = [&] {
				// 機種別では親v2から構築した認証型でReleaseを指定します
				if( expectedAsus.manifest) {
					return index == 0U ? client.getAsusModelZipIndexCurrent( control, raw,
																			resource.httpStatus)
						   : index == 1U
							   ? client.getAsusModelZipIndexManifestAsset(
									 *expectedAsus.manifest, control, raw, resource.httpStatus)
							   : client.getAsusModelZipIndexAsset( *expectedAsus.manifest, control,
																  raw, resource.httpStatus) ;
				}

				// 二段リンク規約では親v2に結び付けた専用の固定三入口を使います
				if( expectedLinkedTerms.manifest) {
					return index == 0U ? client.getLinkedTermsIndexCurrent( control, raw,
																		   resource.httpStatus)
						   : index == 1U
							   ? client.getLinkedTermsIndexManifestAsset(
									 *expectedLinkedTerms.manifest, control, raw,
									 resource.httpStatus)
							   : client.getLinkedTermsIndexAsset( *expectedLinkedTerms.manifest,
																 control, raw, resource.httpStatus) ;
				}

				// Catalog追加配布では認証済み親に結んだ専用の固定三入口を使います
				if( expectedCatalogOverflow.manifest) {
					return index == 0U	 ? client.getCatalogOverflowIndexCurrent( control, raw,
																				 resource.httpStatus)
						   : index == 1U ? client.getCatalogOverflowIndexManifestAsset(
											   *expectedCatalogOverflow.manifest, control, raw,
											   resource.httpStatus)
										 : client.getCatalogOverflowIndexAsset(
											   *expectedCatalogOverflow.manifest, control, raw,
											   resource.httpStatus) ;
				}

				// 同じ認証済みの専用タグから固定三入口だけを読み戻す
				if( expectedCopyInf.manifest) {
					return index == 0U
							   ? client.getCopyInfIndexCurrent( control, raw, resource.httpStatus)
						   : index == 1U
							   ? client.getCopyInfIndexManifestAsset(
									 *expectedCopyInf.manifest, control, raw, resource.httpStatus)
							   : client.getCopyInfIndexAsset( *expectedCopyInf.manifest, control,
															 raw, resource.httpStatus) ;
				}

				return index == 0U
						   ? client.getSignedIndexCurrent( control, raw, resource.httpStatus,
														  expected.manifest->data().schemaVersion)
						   : (index == 1U
								  ? client.getSignedIndexManifestAsset( *expected.manifest, control,
																	   raw, resource.httpStatus)
								  : client.getSignedIndexAsset( *expected.manifest, control, raw,
															   resource.httpStatus)) ;
			}() ;
			resource.sends		   = control.sends - sendsBefore ;
			resource.receivedBytes = control.receivedBytes - bytesBefore ;
			const auto wanted	   = index == 2U ? gzip : envelope ;	// 原二fileのbyteだけです
			// HTTP成功だけや等価JSONでは原byte一致へ昇格しません
			if( error != 0U || bytesView( raw) != wanted) {
				resource.state		 = PublicIndexResourceState::FAILED ;
				resource.nativeError = nonzero( error) ;
				result.nativeError	 = resource.nativeError ;
				return finish() ;
			}

			std::wstring digest ;	// 共通CNGが出力するASCII hexです
			const auto	 hashError =
				// hash実装を複製しません
				computeDriverContainerSha256( bytesView( raw), digest) ;
			// Hash障害を一致済み成功として発行しません
			if( hashError != 0U) {
				resource.state		 = PublicIndexResourceState::FAILED ;
				resource.nativeError = nonzero( hashError) ;
				result.nativeError	 = resource.nativeError ;
				return finish() ;
			}

			std::string asciiDigest ;	// 共通hashの保証する小文字ASCIIだけを明示変換します
			asciiDigest.reserve( digest.size()) ;
			// 全digest文字を狭める前に、共通契約のASCII範囲を確認します
			for( const auto character : digest) {
				// 不正なhash表現をreportへ流しません
				if( character > 0x7f) {
					result.nativeError	 = E_UNEXPECTED ;
					resource.state		 = PublicIndexResourceState::FAILED ;
					resource.nativeError = result.nativeError ;
					return finish() ;
				}

				asciiDigest.push_back( static_cast<char>( character)) ;
			}

			resource.sha256		  = std::move( asciiDigest) ;
			resource.state		  = PublicIndexResourceState::COMPLETE ;
			const auto currentUtc = now() ;	// HTTP待機後の現在時刻です
			// 処理中期限、UTC後退、取消しを次resourceより先に拒否します
			if( !currentUtc || *currentUtc >= *expires || control.checkpoint() != 0U) {
				result.nativeError	= nonzero( control.stopped) ;
				result.failureStage = PublicIndexFailureStage::TIME ;
				return finish() ;
			}

			// Currentと固定manifestを同じ署名codecへ通します
			if( index != 2U) {
				// 認証型の成否を、元診断のまま共通のresource処理へ戻します
				const auto readbackSignatureError = [&]() -> NativeError {
					// 同じ親に結ぶ署名を両方の元envelopeで確認します
					if( services.asusParent) {
						// 読み戻した機種別の原文を、引き継いだ親と再照合します
						const auto authenticated =
							signed_index_detail::authenticateAsusModelZipIndexWithTrustKeys(
								bytesView( raw), *services.asusParent, currentUtc, services.trust) ;
						return authenticated.manifest ? 0U : nonzero( authenticated.error) ;
					}

					// 二段リンク規約の原文を、引き継いだ親と再照合します
					if( services.linkedTermsParent) {
						// 専用署名の元認証結果です
						const auto authenticated =
							signed_index_detail::authenticateLinkedTermsIndexWithTrustKeys(
								bytesView( raw), *services.linkedTermsParent, currentUtc,
								services.trust) ;
						return authenticated.manifest ? 0U : nonzero( authenticated.error) ;
					}

					// Catalog追加配布の原文を、引き継いだ親と再照合します
					if( services.catalogOverflowParent) {
						const auto authenticated =
							signed_index_detail::authenticateCatalogOverflowIndexWithTrustKeys(
								bytesView( raw), *services.catalogOverflowParent, currentUtc,
								services.trust) ;	// 専用署名の元認証結果です
						return authenticated.manifest ? 0U : nonzero( authenticated.error) ;
					}

					// 配置付きSFXは固定入口とReleaseの双方の原署名を同じ親へ結合する
					if( services.copyInfParent) {
						const auto authenticated =
							signed_index_detail::authenticateCopyInfIndexWithTrustKeys(
								bytesView( raw), *services.copyInfParent, currentUtc,
								services.trust) ;	// 専用署名の原認証結果
						return authenticated.manifest ? 0U : nonzero( authenticated.error) ;
					}

					const auto authenticated = signed_index_detail::authenticateWithTrustKeys(
						bytesView( raw), currentUtc, std::nullopt,
						services.trust) ;	// 通常版の原署名です
					return authenticated.manifest ? 0U : nonzero( authenticated.error) ;
				}() ;
				// Byte一致後でも暗号検査を省略しません
				if( readbackSignatureError != 0U) {
					result.nativeError	= readbackSignatureError ;
					result.failureStage = PublicIndexFailureStage::TRUST ;
					return finish() ;
				}
			}
		}

		result.failureStage = PublicIndexFailureStage::CONTENT ;
		// 機種別GZipの全行と元親を検査し、通常本文のcodecへ渡しません
		if( expectedAsus.manifest) {
			const auto contentUtc = now() ;	// 全GZipを検査する実時刻です
			// 時刻が失われた場合も同じ元証拠を利用できません
			if( !contentUtc) {
				return finish() ;
			}

			// 元ハッシュや全行の拒否をHTTP成功で上書きしません
			if( !authenticateAsusModelZipIndex( *expectedAsus.manifest, raw, *contentUtc)) {
				result.nativeError = nonzero( 0U) ;
				return finish() ;
			}
		}
		// レコードの別配布を、同じ親の通常本文と公式Catalog欄に結んで検査します
		else if( expectedLinkedTerms.manifest || expectedCatalogOverflow.manifest ||
				expectedCopyInf.manifest) {
			const auto contentUtc = now() ;	// 親と専用GZipの両方に適用する実時刻です
			// 不明な時計で専用索引の内容を確認しません
			if( !contentUtc) {
				return finish() ;
			}

			const auto *expectedParent = services.copyInfParent ? services.copyInfParent
										 : services.catalogOverflowParent
											 ? services.catalogOverflowParent
											 : services.linkedTermsParent ;	// 認証済み親v2です
			const auto	parent		   = readSignedIndexRecords( *expectedParent,
																contentUtc) ;	// 親GZipの通常本文です
			// 親の認証済みGZipから通常本文の検査が成立して初めて専用本文へ進みます
			if( !parent.receipt) {
				result.nativeError = nonzero( parent.error) ;
				return finish() ;
			}

			const auto supplement =
				// 認証済みの用途に対応する実GZipと全原行の検査です
				expectedCopyInf.manifest ? readSignedCopyInfIndex( *expectedCopyInf.manifest, raw,
																  *parent.receipt, *contentUtc)
				: expectedCatalogOverflow.manifest
					? readSignedCatalogOverflowIndex( *expectedCatalogOverflow.manifest, raw,
													 *parent.receipt, *contentUtc)
					: readSignedLinkedTermsIndex( *expectedLinkedTerms.manifest, raw,
												 *parent.receipt, *contentUtc) ;
			// 認証済みの元GZipと全原行がそろわない場合は取得一致だけで成功にしません
			if( supplement.contents.status != IndexRecordsStatus::SCHEMA_VALIDATED) {
				result.nativeError = nonzero( supplement.contents.error) ;
				return finish() ;
			}

			// 新規公開の読戻しを、本文を受理した親と子の全原行の期限までに完了する
			if( expectedCatalogOverflow.manifest || expectedCopyInf.manifest) {
				// 公開用途の検査を通った全行の元期限を最終確認の上限へ反映します
				for( const auto &row : supplement.contents.records) {
					*expires =
						std::min( *expires, row.acquisitionDescriptor->attestation->validUntilUtc) ;
				}
			}
		} else {
			const auto asset = authenticateIndexAssetBytes( *expected.manifest, raw,
														   // 原gzip/hash/展開検査です
														   now()) ;
			// 元codecの拒否をHTTP200で上書きしません
			if( !asset.receipt) {
				result.nativeError = nonzero( asset.error) ;
				return finish() ;
			}

			const auto records =
				// 原recordsの同codecです
				readSignedIndexRecords( *asset.receipt, now()) ;
			// 未評価recordや壊れたschemaを確認成功へ変換しません
			if( !records.receipt) {
				result.nativeError = nonzero( records.error) ;
				return finish() ;
			}

			// 通常公開で公式Catalogを予定した場合は、匿名の同原GZipで追加欄も照合します
			if( services.requireCatalog) {
				const auto &manifest =
					// 匿名取得と一致した原署名の発行時刻です
					expected.manifest->data() ;
				// 公式Catalogの全対象を元発行時の条件で確認します
				const auto publication = validateUnsignedPublicationCandidate(
					manifest.manifestBytes, raw, manifest.publishedAtUtc, manifest.schemaVersion) ;
				// 一部失効後でも原構造を検査し、旧本文だけを追加欄の読戻し成功にしません
				if( !asset.receipt->hasSupplementFrame() || !publication.receipt) {
					result.nativeError = nonzero( publication.error) ;
					return finish() ;
				}
			}
		}

		const auto finalUtc = now() ;	// 全codec後に同じ期限を再確認します
		// 最終期限ちょうどでも成功させません
		if( !finalUtc || *finalUtc >= *expires) {
			result.nativeError	= HRESULT_FROM_WIN32( ERROR_INVALID_TIME) ;
			result.failureStage = PublicIndexFailureStage::TIME ;
			return finish() ;
		}

		result.verified		= true ;
		result.nativeError	= 0U ;
		result.failureStage = PublicIndexFailureStage::NONE ;
		return finish() ;
	} catch( ...) {
		result.verified		 = false ;
		result.nativeError	 = nonzero( result.nativeError) ;
		result.sends		 = control.sends ;
		result.receivedBytes = control.receivedBytes ;
		// 実送信後の例外でも未着手や合計0へ差し替えません
		if( activeResource &&
		   result.resources[*activeResource].state != PublicIndexResourceState::COMPLETE) {
			auto &resource		   = result.resources[*activeResource] ;	// 例外を受けた一roleです
			resource.state		   = PublicIndexResourceState::FAILED ;
			resource.sends		   = control.sends - resourceSendsBefore ;
			resource.receivedBytes = control.receivedBytes - resourceBytesBefore ;
			resource.nativeError   = result.nativeError ;
			resource.sha256.reset() ;
		}

		// 最終時計例外で成功用NONEを残しません
		if( result.failureStage == PublicIndexFailureStage::NONE) {
			result.failureStage = PublicIndexFailureStage::TIME ;
		}

		try {
			result.completedAtUtc = services.utcNow() ;
			const auto ended	  = services.monotonicNow() ;	// 例外前と同じ時計で観測します
			// 不明な開始と後退をelapsed0へ補完しません
			if( started && ended >= *started) {
				result.elapsedMilliseconds = static_cast<std::uint64_t>(
					std::chrono::duration_cast<std::chrono::milliseconds>( ended - *started)
						.count()) ;
			}
		} catch( ...) {
			// 時計自体の例外は未知値を保持し、元の取得診断を失いません
			result.completedAtUtc.reset() ;
			result.elapsedMilliseconds.reset() ;
		}

		return result ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 全fake I/Oと既存の実native codecで同じ実装を検査します
 * @param[in] services 欠損を許さない全fake依存です
 * @param[in] envelope 期待原envelopeです
 * @param[in] gzip 期待原gzipです
 * @param[in] milliseconds 1..90000の共有期限です
 * @param[in] cancellation 同fixtureだけの取消しです
 * @return URLや本文を持たない実観測です
 */
//------------------------------------------------------------------------------
PublicIndexReadbackReport public_index_readback_detail::Access::forTest(
	const Services &services, const std::string_view envelope, const std::string_view gzip,
	const std::uint32_t milliseconds, const HttpCancellationCallback &cancellation) noexcept
{
	// 完全fake tableまたはRAM trust欠損を実通信で補完しません
	if( !services.transport || services.trust.empty()) {
		return {} ;
	}

	OfficialHttpClient client( *services.transport) ;	// 同じ完全fakeだけの非cache clientです
	return execute( client, services, envelope, gzip, milliseconds, cancellation) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 固定公開trustで元二byteと匿名三resourceを現在UTC検証します
 * @param[in] envelope 保護readerから得た96KiB以下の原envelopeです
 * @param[in] gzip 保護readerから得た32MiB以下の原gzipです
 * @param[in] milliseconds 親が渡した元の正の残時間です。最大90000です
 * @param[in] operationStarted 保護reader開始前に一度だけ採取した単調開始です
 * @param[in] operationStartedAtUtc 同じ入口で採取した元UTCです
 * @param[in] cancellation 同じ親workerの協調取消しです。省略時は既存CLI動作です
 * @param[in] requireCatalog 公式Catalog追加欄の公開用途を原発行時点で検査する場合trueです
 * @param[in] asusParent 機種別の場合だけ、同じ公開世代の認証済み親v2実GZipを借用します
 * @param[in] linkedTermsParent 二段リンク規約専用の場合だけ、同じ公開世代の認証済み親v2実GZipを借用します
 * @param[in] catalogOverflowParent Catalog追加配布専用の場合だけ、同じ公開世代の認証済み親v2実GZipを借用します
 * @param[in] copyInfParent 配置付きSFX専用の場合だけ、同じ公開世代の認証済み親v2実GZipを借用する
 * @return 元診断、部分resource、同時計の実観測だけです
 * @pre 親がある場合は、固定配布鍵の署名と元GZipを呼出元で認証済みです
 * @note 同期worker専用です。保存、cache、credential、任意URL入力はありません
 * requireCatalogと各親指定の合計は一つまでです
 * Catalog追加配布と配置付きSFXは終了時点で子の全原行の有効期限内であることを要求します
 */
//------------------------------------------------------------------------------
PublicIndexReadbackReport readbackFixedPublicIndex(
	const std::string_view envelope, const std::string_view gzip, const std::uint32_t milliseconds,
	const std::chrono::steady_clock::time_point operationStarted,
	const std::chrono::sys_seconds				operationStartedAtUtc,
	const HttpCancellationCallback &cancellation, const bool requireCatalog,
	const AuthenticatedIndexAssetBytes *asusParent,
	const AuthenticatedIndexAssetBytes *linkedTermsParent,
	const AuthenticatedIndexAssetBytes *catalogOverflowParent,
	const AuthenticatedIndexAssetBytes *copyInfParent) noexcept
{
	try {
		public_index_readback_detail::Services services ;	// 製品の固定依存だけです
		services.trust				   = index_distribution_trust::TRUST_KEYS ;
		services.operationStarted	   = operationStarted ;
		services.operationStartedAtUtc = operationStartedAtUtc ;
		services.requireCatalog		   = requireCatalog ;
		services.asusParent			   = asusParent ;
		services.linkedTermsParent	   = linkedTermsParent ;
		services.catalogOverflowParent = catalogOverflowParent ;
		services.copyInfParent		   = copyInfParent ;
		services.utcNow				   = []() {
			   return std::optional<std::chrono::sys_seconds>{
				   std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now())} ;
		} ;
		services.monotonicNow = []() { return std::chrono::steady_clock::now() ; } ;
		OfficialHttpClient client( false) ;	// 永続cacheとProvider ledgerを使いません
		return public_index_readback_detail::Access::execute( client, services, envelope, gzip,
															 milliseconds, cancellation) ;
	} catch( ...) {
		PublicIndexReadbackReport result ;	// 依存確保失敗でも例外をprocess境界へ漏らしません
		result.nativeError = E_UNEXPECTED ;
		return result ;
	}
}
//------------------------------------------------------------------------------
/**
 * @brief 閉enumと原数値から順序固定10fieldのASCII JSONを生成します
 * @param[in] report 同じnative実行が所有する非機密観測です
 * @return 改行を持たない64KiB以下のcanonical JSONです
 * @throws std::runtime_error 時刻またはdigestが閉wireに一致しない場合です
 */
//------------------------------------------------------------------------------
std::string publicIndexReadbackJson( const PublicIndexReadbackReport &report)
{
	constexpr std::array<std::string_view, 3U>	ROLES{"CURRENT_ENVELOPE", "IMMUTABLE_ENVELOPE",
													  "IMMUTABLE_GZIP"} ;	// 固定順です
	constexpr std::array<std::string_view, 3U>	STATES{"NOT_STARTED", "COMPLETE",
													   "FAILED"} ;	// 閉enumです
	constexpr std::array<std::string_view, 10U> STAGES{
		"NONE",			  "ARGUMENTS",	"INPUT",   "TRUST",	   "TIME", "CURRENT",
		"MANIFEST_ASSET", "GZIP_ASSET", "CONTENT", "CANCELLED"} ;	// 不正値はatで拒否します
	std::string out =
		"{\"schema\":\"dc-public-index-readback-result-v1\",\"outcome\":\"" ;	// 順序固定writerです
	out += report.verified ? "VERIFIED" : "UNKNOWN" ;
	out += "\",\"startedAtUtc\":" + timestamp( report.startedAtUtc) +
		   ",\"completedAtUtc\":" + timestamp( report.completedAtUtc) + ",\"elapsedMilliseconds\":" ;
	// 不明な単調時計を0へ合成しません
	if( report.elapsedMilliseconds) {
		number( out, *report.elapsedMilliseconds) ;
	} else {
		out += "null" ;
	}

	out += ",\"resources\":[" ;
	// 三resourceを欠損・並替えなしで閉field順へ生成します
	for( std::size_t index = 0U; index < report.resources.size(); ++index) {
		const auto &resource = report.resources[index] ;	// 同実行の観測だけです
		// 二件目以降だけ固定区切りを出します
		if( index != 0U) {
			out += ',' ;
		}

		out += "{\"role\":\"" ;
		out += ROLES[index] ;
		out += "\",\"state\":\"" ;
		out += STATES.at( static_cast<std::size_t>( resource.state)) ;
		out += "\",\"httpStatus\":" ;
		number( out, resource.httpStatus) ;
		out += ",\"sends\":" ;
		number( out, resource.sends) ;
		out += ",\"receivedBytes\":" ;
		number( out, resource.receivedBytes) ;
		out += ",\"sha256\":" ;
		// 共通hashの閉ASCII以外はwriterへ流しません
		if( resource.sha256) {
			// 欠損桁や任意textの注入を拒否します
			if( resource.sha256->size() != 64U ||
			   !std::all_of( resource.sha256->begin(), resource.sha256->end(), []( const char c) {
				   return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ;
			   })) {
				throw std::runtime_error( "readback hash rejected") ;
			}

			out += '"' + *resource.sha256 + '"' ;
		} else {
			out += "null" ;
		}

		out += ",\"nativeError\":" ;
		number( out, static_cast<std::uint32_t>( resource.nativeError)) ;
		out += '}' ;
	}

	out += "],\"sends\":" ;
	number( out, report.sends) ;
	out += ",\"receivedBytes\":" ;
	number( out, report.receivedBytes) ;
	out += ",\"nativeError\":" ;
	number( out, static_cast<std::uint32_t>( report.nativeError)) ;
	out += ",\"failureStage\":\"" ;
	out += STAGES.at( static_cast<std::size_t>( report.failureStage)) ;
	out += "\"}" ;
	return out ;
}
} // namespace drivercrate
