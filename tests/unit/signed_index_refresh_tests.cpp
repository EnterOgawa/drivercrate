//------------------------------------------------------------------------------
/**
 * @file signed_index_refresh_tests.cpp
 * @brief 実HTTP検証/codecと完全fake保存のrefresh回帰です
 * @version 01.08.00
 * @date 2026/10/24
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
 * Ver.01.01.00 Shunji Ogawa  2026/10/17  HTTP経路七境界とDNS・handle解放の実到達を追加
 * Ver.01.02.00 Shunji Ogawa  2026/10/20  監視専用三resourceの固定N01～N28を追加
 * Ver.01.03.00 Shunji Ogawa  2026/10/24  現行nested member identityと原record完全tupleへ整合
 * Ver.01.04.00 Shunji Ogawa  2026/10/27  匿名readbackの正規daily/candidate名pairを検査
 * Ver.01.05.00 Shunji Ogawa  2026/11/08  実隔離storeの同一索引GET省略と元拒否を有限確認
 * Ver.01.06.00 Shunji Ogawa  2026/11/11  人工破損署名のRSA範囲とcache拒否の元数値を固定
 * Ver.01.06.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.06.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.07.00 Shunji Ogawa  2026/11/28  個別期限と同世代の署名移行を隔離ストアで回帰
 * Ver.01.08.00 Shunji Ogawa  2026/11/28  追加欄を要求した匿名検査で本文のみの応答を拒否
 * </pre>
 * @note 暗号/HTTP policy/codecは製品実装、低位I/Oとstore観測はRAM fakeです
 * 再利用と個別期限の試験群では実隔離storeを使います。製品鍵/実HTTP/実deviceは使いません
 */
//------------------------------------------------------------------------------
#include "signed_index_refresh_tests.h"
#include "test_framework.h"
#include "platform/signed_index_record_lookup.h"
#include "platform/signed_index_refresh.h"
#include "platform/signed_index_store_internal.h"
#include "platform/public_index_readback.h"
#include <array>
#include <algorithm>
#include <cstring>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <bcrypt.h>
#include <miniz.h>

namespace drivercrate::test {
namespace {
// OS時計と無関係な架空wireの現在UTCです
const auto NOW = std::chrono::sys_days{std::chrono::year{2026} / 10 / 13} + std::chrono::hours{18} ;

//------------------------------------------------------------------------------
/**
 * @brief RAM fixture生成失敗を製品拒否の合格にしません
 * @param[in] value 必須前提の成立値です
 */
//------------------------------------------------------------------------------
void	   require( const bool value)
{
	// Fixture生成の不成立を検証対象の拒否成功へ変換しません
	if( !value) {
		throw std::runtime_error( "P4 RAM fixture failed") ;
	}
}

/** @brief BCryptの非永続RSA/SHA資源を所有します */
struct RamKey {
	/// RAM algorithmです
	BCRYPT_ALG_HANDLE		  rsa{} ;
	/// RAM SHA256です
	BCRYPT_ALG_HANDLE		  sha{} ;
	/// 名前を持たない秘密handleです
	BCRYPT_KEY_HANDLE		  key{} ;
	/// Public blobだけです
	std::vector<std::uint8_t> publicBlob ;
	/**
	 * @brief 未生成の資源所有者を初期化します
	 */
	RamKey() = default ;
	/**
	 * @brief 部分生成の失敗も所有者で回収する一時鍵を作ります
	 * @throws std::runtime_error RAM暗号資源の生成に失敗した場合です
	 */
	void generate()
	{
		require( BCryptOpenAlgorithmProvider( &rsa, BCRYPT_RSA_ALGORITHM, nullptr, 0) >= 0) ;
		require( BCryptGenerateKeyPair( rsa, &key, 3072, 0) >= 0 &&
				BCryptFinalizeKeyPair( key, 0) >= 0) ;
		require( BCryptOpenAlgorithmProvider( &sha, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0) ;
		ULONG size{} ;	// 公開blobの有限容量です
		require( BCryptExportKey( key, nullptr, BCRYPT_RSAPUBLIC_BLOB, nullptr, 0, &size, 0) >= 0) ;
		publicBlob.resize( size) ;
		require( BCryptExportKey( key, nullptr, BCRYPT_RSAPUBLIC_BLOB, publicBlob.data(), size, &size,
								0) >= 0) ;
	}
	/**
	 * @brief 非永続資源を逆順で回収します
	 */
	~RamKey()
	{
		// 各部分生成のhandleだけを解放します
		if( key) {
			static_cast<void>( BCryptDestroyKey( key)) ;
		}

		// 生成されたSHA providerだけを解放します
		if( sha) {
			static_cast<void>( BCryptCloseAlgorithmProvider( sha, 0)) ;
		}

		// 永続storeへ触れずRSA providerを閉じます
		if( rsa) {
			static_cast<void>( BCryptCloseAlgorithmProvider( rsa, 0)) ;
		}
	}
	/**
	 * @brief 所有handleのcopyを禁止します
	 */
	RamKey( const RamKey &) = delete ;
	/**
	 * @brief 所有handleのcopy代入を禁止します
	 */
	RamKey							 &operator=( const RamKey &) = delete ;
	/**
	 * @brief 原byteをRAM内CNG SHA256へ結合します
	 * @param[in] raw 借用する架空byteです
	 * @return 固定32byteの独立digestです
	 */
	[[nodiscard]] IndexManifestSha256 digest( const std::string_view raw) const
	{
		IndexManifestSha256 hash{} ;							// 独立出力です
		std::vector<UCHAR>	bytes( raw.begin(), raw.end()) ;	// CNG ABIへ渡す所有copyです
		require( BCryptHash( sha, nullptr, 0, bytes.data(), static_cast<ULONG>( bytes.size()),
						   hash.data(), static_cast<ULONG>( hash.size())) >= 0) ;
		return hash ;
	}
	/**
	 * @brief 秘密keyをexportせず原byteへPSS salt32署名します
	 * @param[in] raw 原manifestです
	 * @return RAMだけの実署名byteです
	 */
	[[nodiscard]] std::vector<std::uint8_t> sign( const std::string_view raw) const
	{
		auto					hash = digest( raw) ;					// 原manifestの独立digestです
		BCRYPT_PSS_PADDING_INFO padding{BCRYPT_SHA256_ALGORITHM, 32} ;	// 固定salt32です
		ULONG					size{} ;								// RSA3072の実署名容量です
		require( BCryptSignHash( key, &padding, hash.data(), static_cast<ULONG>( hash.size()), nullptr,
							   0, &size, BCRYPT_PAD_PSS) >= 0) ;
		std::vector<std::uint8_t> value( size) ;	// 秘密鍵と異なる署名byteです
		require( BCryptSignHash( key, &padding, hash.data(), static_cast<ULONG>( hash.size()),
							   value.data(), size, &size, BCRYPT_PAD_PSS) >= 0) ;
		return value ;
	}
} ;
//------------------------------------------------------------------------------
/**
 * @brief 独立digestを小文字hexへ表します
 * @param[in] bytes 固定32byteのdigestです
 * @return 全64桁のASCIIです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string hex( const IndexManifestSha256 &bytes)
{
	std::string				   out ;							// 全byteの所有表現です
	constexpr std::string_view DIGITS = "0123456789abcdef" ;	// 小文字alphabetです
	// 全32byteを欠損なく変換します
	for( const auto byte : bytes) {
		out += DIGITS[byte >> 4U] ;
		out += DIGITS[byte & 15U] ;
	}

	return out ;
}
//------------------------------------------------------------------------------
/**
 * @brief 人工byteを正規base64へ表します
 * @param[in] raw 原byteです
 * @return Paddingを保持するASCIIです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string base64( const std::string_view raw)
{
	std::string				   out ;	// 人工wireの所有出力です
	constexpr std::string_view ALPHABET =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/" ;	// 標準表です
	// 原byteを三byteずつ完全に変換します
	for( std::size_t i = 0; i < raw.size(); i += 3U) {
		const auto a = static_cast<unsigned char>( raw[i]) ;	// 第一byteです
		const auto b =
			i + 1U < raw.size() ? static_cast<unsigned char>( raw[i + 1U]) : 0U ;	// 第二byteです
		const auto c =
			i + 2U < raw.size() ? static_cast<unsigned char>( raw[i + 2U]) : 0U ;	// 第三byteです
		out += ALPHABET[a >> 2U] ;
		out += ALPHABET[((a & 3U) << 4U) | (b >> 4U)] ;
		out += i + 1U < raw.size() ? ALPHABET[((b & 15U) << 2U) | (c >> 6U)] : '=' ;
		out += i + 2U < raw.size() ? ALPHABET[c & 63U] : '=' ;
	}

	return out ;
}
//------------------------------------------------------------------------------
/**
 * @brief 原JSONを一つのGZipへ実圧縮します
 * @param[in] raw 架空indexの原byteです
 * @return 実CRC/ISIZEを持つ一memberです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string gzip( const std::string_view raw)
{
	std::vector<unsigned char> packed( raw.size() + 128U) ;						// 有限zlib容量です
	mz_ulong				   size = static_cast<mz_ulong>( packed.size()) ;	// 実圧縮長です
	const auto				  *input =
		reinterpret_cast<const unsigned char *>( raw.data()) ;	// minizへの読取りbyte借用です
	require( mz_compress2( packed.data(), &size, input, static_cast<mz_ulong>( raw.size()),
						 MZ_BEST_COMPRESSION) == MZ_OK &&
			size >= 6U) ;
	std::string out{"\x1f\x8b\x08\0\0\0\0\0\0\xff", 10U} ;	// GZip固定headerです
	out.append( reinterpret_cast<const char *>( packed.data() + 2U),
			   size - 6U) ;	// zlib framing以外の原Deflateだけです
	const auto crc =
		// 独立CRCです
		static_cast<std::uint32_t>( mz_crc32( MZ_CRC32_INIT, input, raw.size())) ;
	// CRCと元長をlittle endianで完全に付加します
	for( const auto value : {crc, static_cast<std::uint32_t>( raw.size())}) {
		// 一値の四byteだけを表現します
		for( unsigned shift = 0; shift < 32U; shift += 8U) {
			out += static_cast<char>( (value >> shift) & 255U) ;
		}
	}

	return out ;
}
//------------------------------------------------------------------------------
/**
 * @brief 既知取得申告を持つ一件の完全人工v2 recordを返します
 * @param[in] expired 元attestationが基準UTCより前に切れる場合trueです
 * @param[in] recordId 同じ配布物に結ぶ元レコードの識別子です
 * @return 実driver検査を証明しない人工wireです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string record( const bool				expired,
								 const std::string_view recordId = "artificial-acquisition")
{
	const std::string a( 64U, 'a') ;	// 架空公式出典digestです
	const std::string b( 64U, 'b') ;	// 架空packageの申告digestです
	return R"({"schema":"driver-index-record-v2","sourceId":"artificial-source","recordId":")" +
		   std::string{recordId} +
		   R"(","product":"Artificial acquisition purpose","targetOs":{"state":"KNOWN","value":"WINDOWS_11","reason":""},"architecture":{"state":"KNOWN","value":"X64","reason":""},"driverKind":{"state":"KNOWN","value":"NORMAL_DRIVER","reason":""},"version":{"state":"KNOWN","value":"1.2.3.4","reason":""},"publishedDate":{"state":"UNKNOWN","value":"","reason":"artificial date absent"},"acquisition":{"state":"KNOWN","value":"STANDARD_INF_ARCHIVE","reason":""},"packageEvidence":{"publishedHash":{"state":"UNKNOWN","sha256":"","evidenceUrl":"","evidenceSha256":"","reason":"artificial published hash absent"},"calculatedHash":{"state":"KNOWN","sha256":")" +
		   b + R"(","evidenceUrl":"https://vendor.example/package.zip","evidenceSha256":")" + b +
		   R"(","reason":""},"size":{"state":"KNOWN","valueBytes":22,"reason":""}},"lastSuccessfulObservationUtc":{"state":"KNOWN","value":"2026-10-13T12:00:00Z","reason":""},"inspectionStage":"CONTENT_INSPECTED","publishedIdentityEvidence":{"state":"PUBLISHED","kind":"INF","pnpIds":[{"kind":"HARDWARE","value":"PCI\\VEN_1234&DEV_5678"}],"classGuid":"{4D36E972-E325-11CE-BFC1-08002BE10318}","nestedArchiveIdentity":"","infIdentity":"driver/sample.inf","modelSection":"Models.NTamd64","evidenceUrl":"https://vendor.example/package.zip","evidenceSha256":")" +
		   b +
		   R"(","reason":""},"acquisitionDescriptor":{"schema":"driver-index-acquisition-v1","state":"KNOWN","reason":"","payloadUrl":"https://vendor.example/package.zip","fileName":"package.zip","format":"ZIP","expectedContentType":"application/zip","maximumBytes":1024,"route":[{"url":"https://vendor.example/package.zip","kind":"OFFICIAL_PAYLOAD_LINK","evidenceUrl":"https://vendor.example/support","evidenceSha256":")" +
		   a +
		   R"("}],"terms":{"state":"CONFIRMED_NO_CONSENT","reason":"","evidenceUrl":"https://vendor.example/support","evidenceSha256":")" +
		   a +
		   R"(","revisionKind":"NONE","revision":"","textDocument":null},"prerequisites":{"state":"KNOWN","reason":"","items":[]},"publisher":{"state":"KNOWN","value":"Artificial Package Publisher","reason":""},"attestation":{"kind":"COLLECTOR_VERIFIED_OFFICIAL_ROUTE","policyRevision":1,"checkedAtUtc":"2026-10-13T12:00:00Z","validUntilUtc":")" +
		   (expired ? "2026-10-13T17:00:00Z" : "2026-10-14T12:00:00Z") +
		   R"(","authorityMethod":"OFFICIAL_SITE_CONTROL_AND_LINK","authorityEvidenceUrl":"https://vendor.example/support","authorityEvidenceSha256":")" +
		   a + R"("}}})" ;
}
//------------------------------------------------------------------------------
/**
 * @brief 人工recordを原hashへ結ぶv2 indexを構成します
 * @param[in] key RAM hash helperです
 * @param[in] generation Asset世代です
 * @param[in] expired 一件目の元attestationが基準UTCより前に切れる場合trueです
 * @param[in] appendLater 同一配布物で期限が遅い独立レコードも含める場合trueです
 * @return 一取得元と一件または二件の原レコードを持つ索引です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string index( const RamKey &key, const unsigned generation, const bool expired,
								const bool appendLater = false)
{
	// 同期呼出し内でRAM鍵を借用し、一つの原レコードを再整形せずにハッシュへ結びます
	const auto row = [&key]( const std::string_view raw) {
		return R"({"recordBytesBase64":")" + base64( raw) + R"(","recordSha256":")" +
			   hex( key.digest( raw)) + R"("})" ;
	} ;
	auto entries = row( record( expired)) ;	// 元索引の先頭レコードです
	// 同じ配布物に結ぶ元行が一方だけ失効する対照を作ります
	if( appendLater) {
		entries += ',' + row( record( false, "artificial-acquisition-later")) ;
	}

	const std::string a( 64U, 'a') ;	// 架空source出典digestです
	return "{\"schema\":\"driver-index-records-v2\",\"assetGeneration\":" +
		   std::to_string( generation) +
		   R"(,"sources":[{"sourceId":"artificial-source","officialOrigin":"https://vendor.example/","distributionPage":"https://vendor.example/support","officialEvidence":{"state":"PUBLISHED","kind":"OFFICIAL_PAGE","evidenceUrl":"https://vendor.example/support","evidenceSha256":")" +
		   a + R"(","reason":""}}],"records":[)" + entries + "]}" ;
}
/** @brief 一つの完全fake HTTP応答を所有します */
struct Hop {
	/// 原byteです
	std::string	  body ;
	/// 実fixture応答statusです
	DWORD		  status{200U} ;
	/// 同名headerの完全値です
	std::wstring  mime{L"application/json; charset=utf-8"} ;
	/// Redirect専用の未検証値です
	std::wstring  location ;
	/// 未知encodingの負例です
	std::wstring  encoding ;
	/// Chunked相当の長さ欠損です
	bool		  noLength{} ;
	/// 宣言長の誤記だけです
	std::uint64_t extraLength{} ;
} ;
/** @brief 製品I/Oへfallbackしない一caseのRAM状態です */
struct Fixture {
	/// 事前固定した応答列です
	std::vector<Hop>					  hops ;
	/// 現応答indexです
	std::size_t							  hop{} ;
	/// 現本文の読取り位置です
	std::size_t							  offset{} ;
	/// Request生成回数です
	unsigned							  opens{} ;
	/// 実fake send回数です
	unsigned							  sends{} ;
	/// URL検査後に到達したfake DNS照会回数です
	unsigned							  resolves{} ;
	/// Session・connection・requestのfake解放回数です
	unsigned							  closes{} ;
	/// Fake store呼出し回数です
	unsigned							  commits{} ;
	/// Fake cache呼出し回数です
	unsigned							  reloads{} ;
	/// 事前固定barrierの時計呼出し数です
	unsigned							  utcCalls{} ;
	/// Fake headの現世代です
	unsigned							  highWater{} ;
	/// Fake headの原digestです
	IndexManifestSha256					  headHash{} ;
	/// Fakeの旧世代保持観測です
	std::vector<unsigned>				  retained ;
	/// 同一取消しflagです
	bool								  cancelled{} ;
	/// 受信中の停止barrierです
	bool								  cancelRead{} ;
	/// 全codec後UTC照会の停止barrierです
	bool								  cancelBeforeCommit{} ;
	/// 既commit後の停止barrierです
	bool								  cancelAfterCommit{} ;
	/// 応答待機を90秒へ進める負例です
	bool								  timeout{} ;
	/// CDN DNSをprivateへ変える負例です
	bool								  privateCdn{} ;
	/// Public/privateを混在させるresolver負例です
	bool								  mixedDns{} ;
	/// Resolver復帰時点で同取消しを立てます
	bool								  cancelResolve{} ;
	/// 実TLS診断をfake応答待機から返します
	bool								  tlsFailure{} ;
	/// 指定hopだけで共有deadlineへ進めます。999は無効です
	unsigned							  timeoutHop{999U} ;
	/// 共通setOptionの実値を記録します
	std::vector<std::pair<DWORD, DWORD>>  options ;
	/// 追加headerの実引数です
	std::vector<std::wstring>			  headers ;
	/// Sendへheaderまたはbodyが渡った場合trueです
	bool								  sendCredentials{} ;
	/// WinHTTP sessionのproxy modeです
	DWORD								  proxyMode{} ;
	/// 能力を含まないfake cache観測です
	bool								  cacheValid{} ;
	/// Expired cache観測です
	bool								  cacheExpired{} ;
	/// UTC不明の負例です
	bool								  unavailableUtc{} ;
	/// Commit直前の別更新です
	bool								  concurrentAdvance{} ;
	/// 2は不確定、3は既commit/no snapshotです
	unsigned							  commitFault{} ;
	/// Fake単調時計です
	std::chrono::steady_clock::time_point monotonic{} ;
	/// Fake内だけの要求pathです
	std::vector<std::wstring>			  paths ;
	/// 有限正数の実設定値です
	std::vector<int>					  timeouts ;
} ;
// 同期単独unitだけの借用先です。native handleを作りません
thread_local Fixture			   *ACTIVE{} ;

//------------------------------------------------------------------------------
/**
 * @brief 全WinHTTP ABIとresolverを完全fakeへ束ねます
 * @return 欠損時にnativeへ補完されない全I/O表です
 */
//------------------------------------------------------------------------------
[[nodiscard]] OfficialHttpTransport transport()
{
	OfficialHttpTransport api ;	// 全fieldを直後に完全置換します
	api.open = []( LPCWSTR, DWORD mode, LPCWSTR, LPCWSTR, DWORD) -> HINTERNET {
		ACTIVE->proxyMode = mode ;
		return ACTIVE ;
	} ;
	api.connect		= []( HINTERNET, LPCWSTR, INTERNET_PORT, DWORD) -> HINTERNET { return ACTIVE ; } ;
	api.openRequest = []( HINTERNET, LPCWSTR, LPCWSTR path, LPCWSTR, LPCWSTR, LPCWSTR *,
						 DWORD) -> HINTERNET {
		ACTIVE->hop	   = ACTIVE->opens++ ;
		ACTIVE->offset = 0 ;
		ACTIVE->paths.emplace_back( path) ;
		return ACTIVE ;
	} ;
	api.setTimeouts = []( HINTERNET, int a, int b, int c, int d) -> BOOL {
		ACTIVE->timeouts.insert( ACTIVE->timeouts.end(), {a, b, c, d}) ;
		return TRUE ;
	} ;
	api.setOption = []( HINTERNET, DWORD option, LPVOID data, DWORD size) -> BOOL {
		DWORD value{} ;	// DWORD policyの実値だけを観測します
		// 他ABIのoptionをDWORDへ誤解釈しません
		if( data != nullptr && size == sizeof( DWORD)) {
			std::memcpy( &value, data, sizeof( value)) ;
		}

		ACTIVE->options.emplace_back( option, value) ;
		return TRUE ;
	} ;
	api.addHeaders = []( HINTERNET, LPCWSTR header, DWORD size, DWORD) -> BOOL {
		ACTIVE->headers.emplace_back( header, size) ;
		return TRUE ;
	} ;
	api.sendRequest = []( HINTERNET, LPCWSTR headers, DWORD headerLength, LPVOID body,
						 DWORD bodyLength, DWORD total, DWORD_PTR) -> BOOL {
		++ACTIVE->sends ;
		ACTIVE->sendCredentials = headers != nullptr || headerLength != 0U || body != nullptr ||
								  bodyLength != 0U || total != 0U ;
		return TRUE ;
	} ;
	api.receiveResponse = []( HINTERNET, LPVOID) -> BOOL {
		// 証明書拒否を例外許可や別接続で補完しません
		if( ACTIVE->tlsFailure) {
			SetLastError( ERROR_WINHTTP_SECURE_FAILURE) ;
			return FALSE ;
		}

		// 一度の応答待機だけで期限境界へ進め、retryは要求しません
		if( ACTIVE->timeout || ACTIVE->hop == ACTIVE->timeoutHop) {
			ACTIVE->monotonic += std::chrono::seconds{90} ;
			SetLastError( ERROR_WINHTTP_TIMEOUT) ;
			return FALSE ;
		}

		return TRUE ;
	} ;
	api.queryHeaders = []( HINTERNET, DWORD query, LPCWSTR, LPVOID buffer, LPDWORD bytes,
						  LPDWORD headerIndex) -> BOOL {
		// WinHTTPの同名header位置は本照会成功時だけ前進し、二件目は欠損です
		if( headerIndex != nullptr && *headerIndex != 0U) {
			SetLastError( ERROR_WINHTTP_HEADER_NOT_FOUND) ;
			return FALSE ;
		}

		// 予定外のrequestを成功応答で補完しません
		if( ACTIVE->hop >= ACTIVE->hops.size()) {
			SetLastError( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
			return FALSE ;
		}

		const auto &h = ACTIVE->hops[ACTIVE->hop] ;	// 同一応答の固定headerです
		// Status照会だけはWinHTTPの数値ABIを使用します
		if( (query & WINHTTP_QUERY_FLAG_NUMBER) != 0U) {
			*static_cast<DWORD *>( buffer) = h.status ;
			*bytes						  = sizeof( DWORD) ;
			return TRUE ;
		}

		const DWORD	 kind = query & 0xffffU ;	// Header名の共通indexです
		std::wstring value ;					// 一headerだけの有限値です
		// MIMEをそのまま返します
		if( kind == WINHTTP_QUERY_CONTENT_TYPE) {
			value = h.mime ;
		}
		// Locationは3xx fixtureだけにあります
		else if( kind == WINHTTP_QUERY_LOCATION) {
			value = h.location ;
		}
		// 未知encodingの負例以外は欠損です
		else if( kind == WINHTTP_QUERY_CONTENT_ENCODING) {
			value = h.encoding ;
		}
		// 宣言長を実byteと独立に生成します
		else if( kind == WINHTTP_QUERY_CONTENT_LENGTH && !h.noLength) {
			value = std::to_wstring( h.body.size() + h.extraLength) ;
		}

		// 欠損headerを空の成功値へ変換しません
		if( value.empty()) {
			SetLastError( ERROR_WINHTTP_HEADER_NOT_FOUND) ;
			return FALSE ;
		}

		const auto required = static_cast<DWORD>( (value.size() + 1U) *
												 // 終端込みのWinHTTP容量です
												 sizeof( wchar_t)) ;
		// 第一照会と不足bufferは必要容量だけを返します
		if( buffer == nullptr || *bytes < required) {
			*bytes = required ;
			SetLastError( ERROR_INSUFFICIENT_BUFFER) ;
			return FALSE ;
		}

		std::memcpy( buffer, value.c_str(), required) ;
		// Probeではなく本照会だけが次の同名headerへ進みます
		if( headerIndex != nullptr) {
			++*headerIndex ;
		}

		*bytes = static_cast<DWORD>( value.size() * sizeof( wchar_t)) ;
		return TRUE ;
	} ;
	api.queryAvailable = []( HINTERNET, LPDWORD available) -> BOOL {
		*available = static_cast<DWORD>( ACTIVE->hops.at( ACTIVE->hop).body.size() - ACTIVE->offset) ;
		return TRUE ;
	} ;
	api.readData = []( HINTERNET, LPVOID output, DWORD requested, LPDWORD received) -> BOOL {
		const auto &body = ACTIVE->hops.at( ACTIVE->hop).body ;	// 同じ原本文です
		*received =
			static_cast<DWORD>( std::min<std::size_t>( requested, body.size() - ACTIVE->offset)) ;
		std::memcpy( output, body.data() + ACTIVE->offset, *received) ;
		ACTIVE->offset += *received ;
		// 同期待機中の取消しをAPI復帰直後に観測させます
		if( ACTIVE->cancelRead) {
			ACTIVE->cancelled = true ;
		}

		return TRUE ;
	} ;
	api.closeHandle = []( HINTERNET) -> BOOL {
		++ACTIVE->closes ;
		return TRUE ;
	} ;
	api.resolveDestination = []( const std::wstring_view						 host,
								std::vector<OfficialResolvedNetworkAddress> &out) {
		++ACTIVE->resolves ;
		OfficialResolvedNetworkAddress address ;	// 実DNSを使わない全一addressです
		address.bytes[0] = std::byte{8} ;
		address.bytes[1] = std::byte{8} ;
		address.bytes[2] = std::byte{8} ;
		address.bytes[3] = std::byte{8} ;
		// 許可CDNでもprivate addressは共通validatorへ渡して拒否させます
		if( ACTIVE->privateCdn && host == L"release-assets.githubusercontent.com") {
			address.bytes[0] = std::byte{127} ;
		}

		out = {address} ;
		// 一つのprivate addressでも混在全体を共通validatorに拒否させます
		if( ACTIVE->mixedDns) {
			address.bytes[0] = std::byte{127} ;
			out.push_back( address) ;
		}

		// 名前解決後の同制御checkpointで取消しを観測します
		if( ACTIVE->cancelResolve) {
			ACTIVE->cancelled = true ;
		}

		return static_cast<NativeError>( 0) ;
	} ;
	api.utcNow = []() { return 0ULL ; } ;
	return api ;
}

//------------------------------------------------------------------------------
/**
 * @brief 一caseの原manifestを実RAM署名へ結合します
 * @param[in] key 非永続署名ownerです
 * @param[in] packed 原gzipです
 * @param[in] generation Manifest世代です
 * @param[in] assetGeneration 参照asset世代です
 * @param[in] mode 固定caseの番号です
 * @param[in] recordCount 検査済みの原レコード件数です
 * @param[in] legacyManifestHash 版2に署名する旧manifest原byteのハッシュです。空なら版1です
 * @return 再serializationしない署名envelopeです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string envelope(
	const RamKey &key, const std::string &packed, const unsigned generation,
	const unsigned assetGeneration, const unsigned mode, const unsigned recordCount = 1U,
	const std::optional<IndexManifestSha256> legacyManifestHash = std::nullopt)
{
	const std::string keyId =
		// 実製品鍵と分離します
		mode == 6U ? "local-index-acceptance-fixture" : "fixture-refresh" ;
	const auto		  digest = hex( key.digest( packed)) ;	// 原圧縮hashです
	const std::string published =
		// 未来負例です
		mode == 10U ? "2026-10-13T19:00:00Z" : "2026-10-13T12:00:00Z" ;
	const std::string expires =
		// 期限切れ負例です
		mode == 9U ? "2026-10-13T17:00:00Z" : "2026-10-14T12:00:00Z" ;
	const std::string version = legacyManifestHash ? "v2" : "v1" ;	// 原署名と資産名で同じ版です
	// 発行条件と集計を署名へ渡す原JSONです
	std::string		  raw =
		"{\"schema\":\"driver-index-manifest-" + version +
		"\",\"repository\":\"EnterOgawa/drivercrate\",\"channel\":\"driver-index\",\"keyId\":\"" +
		keyId + "\",\"generation\":" + std::to_string( generation) +
		",\"assetGeneration\":" + std::to_string( assetGeneration) + ",\"publishedAtUtc\":\"" +
		published + "\",\"expiresAtUtc\":\"" + expires + "\",\"asset\":{\"tag\":\"index-" +
		version + "-20261013-" + digest +
		"\",\"name\":\"index.json.gz\",\"compression\":\"gzip\",\"sizeBytes\":" +
		std::to_string( packed.size()) + ",\"sha256\":\"" + digest +
		"\"},\"quality\":{\"sourceCount\":1,\"recordCount\":" + std::to_string( recordCount) +
		",\"metadataOnlyCount\":0,\"contentInspectedCount\":" + std::to_string( recordCount) +
		",\"unconfirmedCount\":0}" ;
	// 版2の署名対象へ同世代の旧原manifestを結びます
	if( legacyManifestHash) {
		raw += ",\"legacyManifestSha256\":\"" + hex( *legacyManifestHash) + '"' ;
	}

	raw += '}' ;
	// PSS salt32の実原署名です
	auto signature = key.sign( raw) ;
	// 人工RSA値をmodulus未満に保ち、元と異なる署名を暗号拒否まで到達させます
	if( mode == 5U) {
		signature.front() = 0U ;
		signature.back() ^= 1U ;
	}

	const std::string_view signedBytes{reinterpret_cast<const char *>( signature.data()),
									   // 公開署名byteの非所有viewです
									   signature.size()} ;
	return "{\"schema\":\"driver-index-envelope-v1\",\"keyId\":\"" + keyId +
		   "\",\"manifestBytesBase64\":\"" + base64( raw) + "\",\"signatureBase64\":\"" +
		   base64( signedBytes) + "\"}" ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定N01～N29を既存の完全fake transportと実codecへ到達させます
 * @param[in,out] context 実assertionと原失敗を保持する既存test集計です
 * @param[in] key 同runの非永続RAM fixture鍵です
 * @param[in] trust 同鍵の公開byteだけの借用集合です
 * @note 実HTTP/DNS/credential、保護store、Task、公開署名を実行しません
 */
//------------------------------------------------------------------------------
void runPublicReadbackFixtures( TestContext &context, const RamKey &key,
							   const std::span<const signed_index_detail::TrustKey> trust)
{
	const int firstAssertion = context.assertionCount() ;	// 匿名確認IDの独立開始位置です
	const int firstFailure	 = context.failureCount() ;		// 旧41IDの原失敗を分離します
	// 全固定IDを分母から削らず、一度ずつ実行します
	for( unsigned mode = 1U; mode <= 29U; ++mode) {
		const int before = context.failureCount() ;	// 当IDの原失敗差です
		Fixture	  fixture ;							// 完全fakeの一回だけの状態です
		ACTIVE					   = &fixture ;
		const std::string expanded = mode == 27U
										 ? R"({"schema":"research-v3"})"
										 : index( key, 1U, false) ;	// records拒否の固定負例です
		const std::string packed   = gzip( expanded) ;				// 元二fileの実圧縮byteです
		const std::string wire	   = envelope( key, packed, 1U, 1U,
										  mode == 19U	? 10U
											  : mode == 25U ? 5U
															: 1U) ;	// 同codecを使います
		fixture.hops			   = {{wire}, {wire}, {packed, 200U, L"application/gzip"}} ;
		// 二つのimmutable resourceで各三redirectを通り、合計九sendを実測します
		if( mode == 2U || mode == 4U) {
			fixture.hops = {{wire}} ;
			// Manifestとgzipの固定二用途だけを順番に生成します
			for( unsigned resource = 0U; resource < 2U; ++resource) {
				// 各三redirectだけを許可CDNの別URLへ結びます
				for( unsigned hop = 1U; hop <= 3U; ++hop) {
					fixture.hops.push_back(
						{{},
						 302U,
						 L"application/json",
						 L"https://release-assets.githubusercontent.com/anonymous/" +
							 std::to_wstring( resource) + L"/" + std::to_wstring( hop) +
							 L"?token=fixture-only"}) ;
				}

				fixture.hops.push_back(
					{resource == 0U ? wire : packed, mode == 4U && resource == 0U ? 302U : 200U,
					 resource == 0U ? L"application/json" : L"application/gzip",
					 mode == 4U ? L"https://release-assets.githubusercontent.com/fourth" : L""}) ;
			}
		}

		// Currentは有効Locationでもredirectを追跡しません
		if( mode == 3U) {
			fixture.hops[0] = {{},
							   302U,
							   L"application/json",
							   L"https://release-assets.githubusercontent.com/current"} ;
		}

		// 許可外の各route形を同じmanifest起点から拒否させます
		if( mode == 5U || mode == 6U || mode == 7U || mode == 9U || mode == 10U) {
			const std::wstring location =
				mode == 5U	 ? L"/relative"
				: mode == 6U ? L"https://release-assets.githubusercontent.com.example.invalid/asset"
				: mode == 7U ? L"http://release-assets.githubusercontent.com/asset"
				: mode == 9U
					? L"https://user:secret@release-assets.githubusercontent.com/asset"
					: L"https://release-assets.githubusercontent.com/asset#fragment" ;	// 架空値だけです
			fixture.hops[1] = {{}, 302U, L"application/json", location} ;
		}

		fixture.mixedDns	  = mode == 8U ;
		fixture.cancelResolve = mode == 23U ;
		fixture.tlsFailure	  = mode == 14U ;
		// 認証要求に応答するheaderやhelperは存在しません
		if( mode == 12U || mode == 13U) {
			fixture.hops[0].status = mode == 12U ? 401U : 407U ;
		}

		// Chunked相当の本文で上限+1 probeそのものへ到達します
		if( mode == 15U) {
			fixture.hops[0].body	 = std::string( INDEX_ENVELOPE_MAX_BYTES + 1U, 'x') ;
			fixture.hops[0].noLength = true ;
		}

		// Manifestへgzip専用MIMEを転用させません
		if( mode == 16U) {
			fixture.hops[1].mime = L"application/gzip" ;
		}

		// 宣言長より短い実本文を完全resourceにしません
		if( mode == 17U) {
			fixture.hops[1].extraLength = 1U ;
		}

		// 無条件GETの304をcache成功へ昇格しません
		if( mode == 18U) {
			fixture.hops[2].status = 304U ;
		}

		fixture.timeoutHop = mode == 22U ? 2U : 999U ;
		// 許可CDN内の同URL循環も次の送信前に止めます
		if( mode == 28U) {
			fixture.hops = {
				{wire},
				{{},
				 302U,
				 L"application/json",
				 L"https://release-assets.githubusercontent.com/cycle?token=fixture-only"},
				{{},
				 302U,
				 L"application/json",
				 L"https://release-assets.githubusercontent.com/cycle?token=fixture-only"}} ;
		}

		public_index_readback_detail::Services services ;	// 全依存を明示したRAM fixtureです
		services.transport = transport() ;
		services.trust	   = trust ;
		// 本文だけでは不足する通常公開の用途です
		services.requireCatalog = mode == 29U ;
		services.monotonicNow	= [&fixture]() { return fixture.monotonic ; } ;
		// 読取前の開始から一秒を消費した同deadlineを第三resourceまで保持します
		if( mode == 22U) {
			services.operationStarted	   = fixture.monotonic ;
			services.operationStartedAtUtc = NOW - std::chrono::seconds{1} ;
			fixture.monotonic += std::chrono::seconds{1} ;
		}

		services.utcNow = [&fixture, mode]() -> std::optional<std::chrono::sys_seconds> {
			// 現在UTC不明を公開時刻へ置換しません
			if( mode == 20U) {
				return std::nullopt ;
			}

			// 期限と完全一致する境界を検査します
			if( mode == 21U) {
				return NOW + std::chrono::hours{18} ;
			}

			// 二resource後にUTCだけを後退させます
			if( mode == 24U && fixture.sends >= 2U) {
				return NOW - std::chrono::seconds{1} ;
			}

			return NOW ;
		} ;
		PublicIndexReadbackReport result ;	// 引数拒否では依存すら呼びません
		// URL余剰を含む六argvを読取より先に拒否する入口です
		if( mode == 11U) {
			std::array<std::wstring, 6U> text{
				L"collector", L"--public-index-readback", L"envelope", L"gzip",
				L"90000",	  L"https://example.invalid/"} ;	// 架空argvです
			std::array<wchar_t *, 6U> args{} ;					// 同scopeの借用文字列です
			// 六個の原値をargv ABIへ渡します
			for( std::size_t index = 0U; index < args.size(); ++index) {
				args[index] = text[index].data() ;
			}

			std::uint32_t milliseconds{} ;	// 拒否時に変更されない出力です
			DRIVERCRATE_EXPECT( context,
							   !publicIndexReadbackArguments( 6, args.data(), milliseconds) &&
								   milliseconds == 0U) ;
		} else {
			result = public_index_readback_detail::Access::forTest(
				services, wire, packed, mode == 22U ? 5000U : 90000U,
				[&fixture]() { return fixture.cancelled ; }) ;
		}

		const bool expected = mode == 1U || mode == 2U || mode == 26U ;	// 三つの正常境界です
		DRIVERCRATE_EXPECT( context, result.verified == expected) ;
		DRIVERCRATE_EXPECT( context, (result.nativeError == 0U) == expected) ;
		DRIVERCRATE_EXPECT( context, result.sends == fixture.sends && fixture.sends <= 9U) ;
		DRIVERCRATE_EXPECT( context, result.receivedBytes <= 16973825U) ;
		DRIVERCRATE_EXPECT( context, fixture.commits == 0U && fixture.reloads == 0U &&
										!fixture.sendCredentials) ;
		const auto raw = publicIndexReadbackJson( result) ;	// 製品専用writerの実原stdoutです
		DRIVERCRATE_EXPECT(
			context,
			raw.starts_with( "{\"schema\":\"dc-public-index-readback-result-v1\",\"outcome\":") &&
				raw.size() <= 65536U && raw.find( "token") == std::string::npos &&
				raw.find( "secret") == std::string::npos &&
				raw.find( "https:") == std::string::npos && raw.find( '\n') == std::string::npos) ;
		DRIVERCRATE_EXPECT(
			context, raw.find( "\"nativeError\":" + std::to_string( static_cast<std::uint32_t>(
													   result.nativeError))) != std::string::npos) ;
		// 九send上界と固定三resourceの完成を実際のfake callへ照合します
		if( mode == 2U) {
			DRIVERCRATE_EXPECT( context, fixture.sends == 9U && result.resources[0].sends == 1U &&
											result.resources[1].sends == 4U &&
											result.resources[2].sends == 4U) ;
		}

		// Current redirectの後続未着手と四回目redirectの未送信を確認します
		if( mode == 3U || mode == 4U) {
			DRIVERCRATE_EXPECT( context, fixture.sends == (mode == 3U ? 1U : 5U) &&
											result.resources[2].state ==
												PublicIndexResourceState::NOT_STARTED) ;
		}

		// 認証要求とTLS拒否でもHIGH/cookie禁止と既存proxy policyを維持します
		if( mode == 12U || mode == 13U || mode == 14U) {
			DRIVERCRATE_EXPECT( context, std::find( fixture.options.begin(), fixture.options.end(),
												  std::pair<DWORD, DWORD>{
													  WINHTTP_OPTION_AUTOLOGON_POLICY,
													  WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH}) !=
											fixture.options.end()) ;
			DRIVERCRATE_EXPECT( context, std::none_of( fixture.options.begin(), fixture.options.end(),
													 []( const auto &option) {
														 return option.first ==
																WINHTTP_OPTION_SECURITY_FLAGS ;
													 })) ;
			DRIVERCRATE_EXPECT(
				context,
				std::any_of( fixture.options.begin(), fixture.options.end(), []( const auto &option) {
					return option.first == WINHTTP_OPTION_DISABLE_FEATURE &&
						   (option.second & WINHTTP_DISABLE_COOKIES) != 0U ;
				})) ;
			DRIVERCRATE_EXPECT(
				context, std::all_of( fixture.headers.begin(), fixture.headers.end(),
									 []( const std::wstring &header) {
										 return header.find( L"Authorization") ==
													std::wstring::npos &&
												header.find( L"Cookie") == std::wstring::npos &&
												header.find( L"Referer") == std::wstring::npos ;
									 })) ;
			DRIVERCRATE_EXPECT( context, fixture.proxyMode == WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY &&
											fixture.sends == 1U) ;
		}

		// 元証明書診断を無視設定や汎用errorへ丸めません
		if( mode == 14U) {
			DRIVERCRATE_EXPECT( context, result.nativeError ==
											static_cast<NativeError>(
												HRESULT_FROM_WIN32( ERROR_WINHTTP_SECURE_FAILURE))) ;
		}

		// 拒否probeの実受信量も報告へ残します
		if( mode == 15U) {
			DRIVERCRATE_EXPECT( context, result.receivedBytes == 98305U &&
											result.resources[0].receivedBytes == 98305U) ;
		}

		// 短い本文ではmanifestをFAILED、gzipを未着手のまま保持します
		if( mode == 17U) {
			DRIVERCRATE_EXPECT(
				context, result.resources[1].state == PublicIndexResourceState::FAILED &&
							 result.resources[2].state == PublicIndexResourceState::NOT_STARTED) ;
		}

		// 短い親残時間も同じ単調時計を使い、超過をclampしません
		if( mode == 22U) {
			DRIVERCRATE_EXPECT(
				context,
				result.elapsedMilliseconds == 91000U && fixture.sends == 3U &&
					result.startedAtUtc == NOW - std::chrono::seconds{1} &&
					std::all_of( fixture.timeouts.begin(), fixture.timeouts.end(),
								[]( const int value) { return value > 0 && value <= 4000 ; })) ;
		}

		// Resolver後の取消しと混在DNSは接続・送信より前に停止します
		if( mode == 8U || mode == 23U) {
			DRIVERCRATE_EXPECT( context, fixture.sends == 0U && fixture.opens == 0U &&
											fixture.resolves == 1U) ;
		}

		// 通常既定五sendを保持し、完全fake欠損ではnativeへfallbackしません
		if( mode == 26U) {
			SignedIndexHttpControl normal ;	// 監視friendを通らない通常制御です
			DRIVERCRATE_EXPECT( context, normal.sendLimit() == 5U) ;
			services.transport->receiveResponse = []( HINTERNET, LPVOID) -> BOOL {
				throw std::runtime_error( "fixture transport failure") ;
			} ; // 実send後例外もwireのrole差分へ残します
			fixture.sends		   = 0U ;
			const auto exceptional = public_index_readback_detail::Access::forTest(
				services, wire, packed, 90000U) ;	// 同じ完全fakeの例外です
			DRIVERCRATE_EXPECT(
				context,
				!exceptional.verified && exceptional.sends == 1U && fixture.sends == 1U &&
					exceptional.nativeError != 0U &&
					exceptional.failureStage == PublicIndexFailureStage::CURRENT &&
					exceptional.resources[0].state == PublicIndexResourceState::FAILED &&
					exceptional.resources[0].sends == exceptional.sends &&
					exceptional.resources[0].nativeError == exceptional.nativeError &&
					exceptional.resources[1].state == PublicIndexResourceState::NOT_STARTED) ;
			std::cout << "P5 exception-wire N26 " << publicIndexReadbackJson( exceptional) << '\n' ;
			services.transport->resolveDestination = nullptr ;
			fixture.sends						   = 0U ;
			const auto rejected					   = public_index_readback_detail::Access::forTest(
				   services, wire, packed, 90000U) ;	// 欠損表だけです
			DRIVERCRATE_EXPECT( context,
							   !rejected.verified &&
								   rejected.nativeError == static_cast<NativeError>( E_INVALIDARG) &&
								   fixture.sends == 0U) ;
		}

		// 全原byteが一致しても本文schema又は必須の追加欄が不成立なら拒否します
		if( mode == 27U || mode == 29U) {
			DRIVERCRATE_EXPECT( context,
							   result.failureStage == PublicIndexFailureStage::CONTENT &&
								   std::all_of( result.resources.begin(), result.resources.end(),
											   []( const auto &resource) {
												   return resource.state ==
														  PublicIndexResourceState::COMPLETE ;
											   })) ;
		}

		// 同じCDN URLへ四度目を送信しません
		if( mode == 28U) {
			DRIVERCRATE_EXPECT( context, result.sends == 3U) ;
		}

		std::cout << "P5 case N" << (mode < 10U ? "0" : "") << mode
				  << " reached=1 verified=" << result.verified << " sends=" << result.sends
				  << " receivedBytes=" << result.receivedBytes
				  << " nativeError=" << result.nativeError
				  << " failures=" << context.failureCount() - before << '\n' ;
		std::cout << "P5 wire N" << (mode < 10U ? "0" : "") << mode << ' ' << raw << '\n' ;
		ACTIVE = nullptr ;
	}

	std::cout << "P5 anonymous reached cases: 29, assertions: "
			  << context.assertionCount() - firstAssertion
			  << ", failures: " << context.failureCount() - firstFailure << '\n' ;
}
}

namespace {
//------------------------------------------------------------------------------
/**
 * @brief 実隔離headと完全fake HTTPで同一索引の取得省略と拒否を確認します
 * @param[in,out] context 既存群とは別に追加する原assertionです
 * @param[in] key このrunだけの非永続署名鍵です
 * @param[in] trust 同じ鍵の人工公開trustです
 * @note 製品root・実HTTP・実inventory・driverへ接続しません
 */
//------------------------------------------------------------------------------
void runCacheReuseFixtures( TestContext &context, const RamKey &key,
						   std::span<const signed_index_detail::TrustKey> trust)
{
	using StoreAccess = signed_index_store_detail::Access ;
	static_assert( static_cast<int>( IndexRefreshStatus::INTERNAL_FAILURE) == 10) ;
	static_assert( static_cast<int>( IndexRefreshStatus::UNCHANGED) == 11) ;
	const auto firstAssertion = context.assertionCount() ;				// 新14件だけの開始分母です
	const auto firstFailure	  = context.failureCount() ;				// 元失敗はこの集計へ混ぜません
	const auto packed1		  = gzip( index( key, 1U, false)) ;			// 実codecに通す原gzipです
	const auto packed2		  = gzip( index( key, 2U, false)) ;			// 新世代の人工indexです
	const auto packed3		  = gzip( index( key, 3U, false)) ;			// 失効headを更新する人工indexです
	const auto wire1		  = envelope( key, packed1, 1U, 1U, 0U) ;	// 保存後もこの原byteを使います
	const auto wire2		  = envelope( key, packed2, 2U, 2U, 0U) ;	// 同じ世代の正本です
	auto	   chain = StoreAccess::createIsolated( trust) ;			// 自作の保護rootとgenesisだけです
	require( chain.store != nullptr) ;
	std::unique_ptr<SignedIndexStore> reopened ;	// 同じ永続headを別ownerで再openします
	std::unique_ptr<SignedIndexStore> alternate ;	// 失効・破損・停止だけの別隔離rootです
	auto	  *store = chain.store.get() ;			// 同期fixtureだけが所有者の寿命内で借用します
	// 実署名・codec・原子commitで別隔離headを作り、成功boolを注入しません
	const auto seed = [&]( const std::string &wire, const std::string &packed,
						  const std::chrono::sys_seconds now) {
		auto opened = StoreAccess::createIsolated( trust) ;	// 自作rootの実保護を使います
		require( opened.store != nullptr) ;
		auto manifest = signed_index_detail::authenticateWithTrustKeys(
			wire, now, std::nullopt, trust) ;	// 元envelopeを実認証します
		require( manifest.manifest.has_value()) ;
		auto asset = authenticateIndexAssetBytes(
			*manifest.manifest, std::as_bytes( std::span{packed.data(), packed.size()}),
			now) ;	// 原gzipを全検査します
		require( asset.receipt.has_value()) ;
		auto records = readSignedIndexRecords( *asset.receipt, now) ;	// 現行schemaを省きません
		require( records.receipt.has_value()) ;
		auto committed = opened.store->commit(
			*records.receipt, wire, std::as_bytes( std::span{packed.data(), packed.size()}),
			now) ;	// 本物の保護headです
		require( committed.status == IndexStoreStatus::SNAPSHOT_READY && committed.snapshot) ;
		return std::move( opened.store) ;
	} ;
	constexpr std::array<IndexRefreshStatus, 14U> EXPECTED{
		IndexRefreshStatus::REFRESHED,
		IndexRefreshStatus::UNCHANGED,
		IndexRefreshStatus::UNCHANGED,
		IndexRefreshStatus::REFRESHED,
		IndexRefreshStatus::MANIFEST_REJECTED,
		IndexRefreshStatus::MANIFEST_REJECTED,
		IndexRefreshStatus::MANIFEST_REJECTED,
		IndexRefreshStatus::REFRESHED,
		IndexRefreshStatus::REFRESHED,
		IndexRefreshStatus::STORE_FAILED,
		IndexRefreshStatus::RECORDS_REJECTED,
		IndexRefreshStatus::CANCELLED,
		IndexRefreshStatus::TIMED_OUT,
		IndexRefreshStatus::MANIFEST_REJECTED} ;	// 元入力へ固定します
	constexpr std::array<unsigned, 14U> ASSET_GETS{
		1U, 0U, 0U, 1U, 0U, 0U, 0U, 1U, 1U, 1U, 1U, 0U, 0U, 0U} ;	// Currentの一GETとは別に数えます
	// 固定14入力を順番に実行し、失敗した条件も分母から除きません
	for( unsigned mode{}; mode < EXPECTED.size(); ++mode) {
		const auto before = context.failureCount() ;	// 当caseの原失敗差です
		Fixture	   fixture ;							// 新clientごとにHTTP側の所有状態を初期化します
		ACTIVE				= &fixture ;
		std::string current = mode <= 2U || mode == 5U ? wire1 : wire2 ;	// 通常の原currentです
		std::string packed = mode <= 2U || mode == 5U ? packed1 : packed2 ;	// 署名へ結合した本体です
		std::vector<std::byte> corruptBefore ;								// 不正headを勝手に上書きしない確認用です
		// 別ownerと別HTTP clientで、process内の記憶だけによる省略を除きます
		if( mode == 2U) {
			auto opened = StoreAccess::reopenIsolated( *chain.store) ;	// 同じ原headを実再認証します
			require( opened.store != nullptr) ;
			reopened = std::move( opened.store) ;
			store	 = reopened.get() ;
		}

		// 既世代2に対する、正当な署名を持つ異manifestです
		if( mode == 4U) {
			current = envelope( key, packed1, 2U, 1U, 0U) ;
			packed	= packed1 ;
		}

		// Remote署名拒否を有効cacheや同じ世代で隠しません
		if( mode == 6U) {
			current = envelope( key, packed2, 2U, 2U, 5U) ;
		}

		// 同じ署名対象を再署名した外側byteの差だけでは省略しません
		if( mode == 7U) {
			current = envelope( key, packed2, 2U, 2U, 0U) ;
			require( current != wire2) ;
		}

		// 失効した原headも履歴下限を保持し、通常の新版取得へ進めます
		if( mode == 8U) {
			alternate =
				seed( envelope( key, packed2, 2U, 2U, 9U), packed2, NOW - std::chrono::hours{2}) ;
			store	= alternate.get() ;
			current = envelope( key, packed3, 3U, 3U, 0U) ;
			packed	= packed3 ;
		}

		// 実DPAPI内の原wireを破損させても、新genesisや空成功へ戻しません
		if( mode == 9U) {
			alternate = seed( wire2, packed2, NOW) ;
			store	  = alternate.get() ;
			require( StoreAccess::readPlain( *store, corruptBefore) == 0 && !corruptBefore.empty()) ;
			corruptBefore.back() ^= std::byte{1U} ;
			require( StoreAccess::replacePlain( *store, corruptBefore) == 0) ;
		}

		// Manifest期限内でも既知attestationの使用時失効から再利用しません
		if( mode == 10U) {
			packed	  = gzip( index( key, 1U, true)) ;
			current	  = envelope( key, packed, 1U, 1U, 0U) ;
			alternate = seed( current, packed, NOW - std::chrono::hours{2}) ;
			store	  = alternate.get() ;
		}

		// 最後の三条件は有効な同一headから停止または時刻不明へ進めます
		if( mode == 11U) {
			alternate = seed( wire1, packed1, NOW) ;
			store	  = alternate.get() ;
		}

		// 停止条件の元byteを署名対象が違う入力へ置き換えません
		if( mode >= 11U) {
			current = wire1 ;
			packed	= packed1 ;
		}

		fixture.hops = {{current, 200U, L"application/json"}, {packed, 200U, L"application/gzip"}} ;
		bool								  utcKnown = true ;	// Reload後にだけ時刻を失う条件です
		unsigned							  loads{} ;			// 同一判定用の実reload回数です
		signed_index_refresh_detail::Services services ;		// 製品依存へ補完しない完全表です
		services.transport	  = transport() ;
		services.fixtureTrust = trust ;
		services.utcNow		  = [&]() -> std::optional<std::chrono::sys_seconds> {
			  return utcKnown ? std::optional<std::chrono::sys_seconds>{NOW} : std::nullopt ;
		} ;
		services.monotonicNow = [&]() { return fixture.monotonic ; } ;
		services.loadExisting = [&]( const std::optional<std::chrono::sys_seconds> now) {
			++loads ;
			auto loaded = store->reload( now) ;	// Snapshotは実diskと実署名からだけ得ます
			// Local I/O中の取消しを成功判定より先に反映します
			if( mode == 11U) {
				fixture.cancelled = true ;
			}

			// 同じ90秒期限を越え、再利用のために期限を作り直さない条件です
			if( mode == 12U) {
				fixture.monotonic += std::chrono::seconds{91} ;
			}

			// 原snapshotの発行時刻だけを現在時刻の代用にしません
			if( mode == 13U) {
				utcKnown = false ;
			}

			return loaded ;
		} ;
		// 既storeの非機密結果だけを通常のsummaryへ変換します
		const auto observation = []( const IndexStoreResult &loaded) {
			return IndexRefreshStoreObservation{loaded.status,
												loaded.commit,
												loaded.error,
												loaded.manifestStatus,
												loaded.persistedGeneration,
												loaded.status == IndexStoreStatus::SNAPSHOT_READY &&
													loaded.snapshot.has_value()} ;
		} ;
		services.reload = [&]( const std::optional<std::chrono::sys_seconds> now) {
			++fixture.reloads ;
			return observation( store->reload( now)) ;
		} ;
		services.commit = [&]( const IndexRecordsSchemaReceipt &receipt, const std::string_view raw,
							  const std::span<const std::byte>				bytes,
							  const std::optional<std::chrono::sys_seconds> now) {
			++fixture.commits ;
			return observation( store->commit( receipt, raw, bytes, now)) ;
		} ;
		const auto result = signed_index_refresh_detail::Access::forTest( services, [&]() {
			return fixture.cancelled ;
		}) ; // 呼出しごとに新clientを作る製品glueです
		const auto assetGets =
			std::count_if( fixture.paths.begin(), fixture.paths.end(), []( const auto &path) {
				return path.ends_with( L"/index.json.gz") ;
			}) ; // 実GET pathを数えます
		DRIVERCRATE_EXPECT( context, result.status == EXPECTED[mode]) ;
		DRIVERCRATE_EXPECT( context,
						   assetGets == ASSET_GETS[mode] && result.sends == 1U + ASSET_GETS[mode]) ;
		DRIVERCRATE_EXPECT( context, loads == (mode == 6U ? 0U : 1U) && fixture.reloads == 0U) ;
		DRIVERCRATE_EXPECT(
			context,
			fixture.commits ==
				(mode == 0U || mode == 3U || mode == 7U || mode == 8U || mode == 9U ? 1U : 0U)) ;
		// 同一成功の元HTTP・受信数・保存事実を独立に確認します
		if( mode == 1U || mode == 2U) {
			DRIVERCRATE_EXPECT(
				context,
				result.usedAuthenticatedCache && result.cache && result.cache->usableSnapshot &&
					result.error == 0 && result.httpError == 0 && result.httpStatus == 200U &&
					result.receivedBytes == current.size() && result.attemptedGeneration == 1U &&
					result.store.persistedGeneration == 1U &&
					result.store.commit == IndexStoreCommitDisposition::NO_CHANGE) ;
		}

		// 元の世代拒否・署名拒否を通信省略の成功へ補完しません
		if( mode >= 4U && mode <= 6U) {
			DRIVERCRATE_EXPECT(
				context, !result.usedAuthenticatedCache &&
							 result.manifestStatus ==
								 (mode == 4U   ? SignedIndexManifestStatus::GENERATION_CONFLICT
								  : mode == 5U ? SignedIndexManifestStatus::GENERATION_ROLLBACK
											   : SignedIndexManifestStatus::INVALID_SIGNATURE)) ;
		}

		// 同じ署名対象で外側だけが違う場合は、既storeが保存を省略します
		if( mode == 7U) {
			DRIVERCRATE_EXPECT( context,
							   !result.usedAuthenticatedCache &&
								   result.store.commit == IndexStoreCommitDisposition::NO_CHANGE &&
								   result.store.persistedGeneration == 2U) ;
		}

		// 失効した過去headから新しい原世代へ進めたことを確認します
		if( mode == 8U) {
			DRIVERCRATE_EXPECT( context,
							   result.cache && result.cache->status == IndexStoreStatus::EXPIRED &&
								   result.store.persistedGeneration == 3U &&
								   result.store.commit == IndexStoreCommitDisposition::COMMITTED) ;
		}

		// 破損headは原byteを保持し、同世代再取得で修復/adoptしません
		if( mode == 9U) {
			std::vector<std::byte> after ;	// 同じ実headの原wireです
			DRIVERCRATE_EXPECT(
				context, StoreAccess::readPlain( *store, after) == 0 && after == corruptBefore &&
							 result.cache && !result.cache->usableSnapshot &&
							 result.store.commit == IndexStoreCommitDisposition::NO_CHANGE) ;
		}

		// 元attestationの失効とUTC欠損を別の拒否として保持します
		if( mode == 10U || mode == 13U) {
			DRIVERCRATE_EXPECT(
				context,
				!result.usedAuthenticatedCache && result.cache && !result.cache->usableSnapshot &&
					(mode == 10U
						 ? result.recordsStatus == IndexRecordsStatus::EXPIRED
						 : result.manifestStatus == SignedIndexManifestStatus::TIME_UNAVAILABLE)) ;
		}

		std::cout << "INDEX_CACHE case=C" << mode + 1U << " assetGets=" << assetGets
				  << " sends=" << result.sends << " status=" << static_cast<int>( result.status)
				  << " manifestStatus="
				  << (result.manifestStatus ? static_cast<int>( *result.manifestStatus) : -1)
				  << " nativeError=" << result.error << " commits=" << fixture.commits
				  << " failures=" << context.failureCount() - before << '\n' ;
		ACTIVE = nullptr ;
	}

	std::cout << "INDEX_CACHE_END cases=14 assertions=" << context.assertionCount() - firstAssertion
			  << " failures=" << context.failureCount() - firstFailure << '\n' ;
}

/** @brief 二つの原レコードを同じ架空の機器へ照合します */
class ExpiryFixtureResolver final : public IndexPublicIdResolver {
public:
	/**
	 * @brief 同じ原Hardware IDとクラスを持つ架空機器一台を返します
	 * @param[in] kind 架空レコードの元ID種別です
	 * @param[in] publishedId 署名済みレコードの原公開IDです
	 * @param[in] classGuid 署名済みレコードの原クラスです
	 * @param[in] context 同じ試験スキャンの文脈です
	 * @param[in] present この照合だけで借用する架空機器の集合です
	 * @return 固定の元証拠が一致した場合だけ架空機器へ結ぶ完了結果です
	 */
	[[nodiscard]] IndexPublicIdResolution resolve(
		const IndexPnpIdKind kind, const std::string_view publishedId,
		const std::string_view classGuid, const IndexLookupContext context,
		const std::span<const std::wstring> present) const override
	{
		IndexPublicIdResolution result{context, true, 0, {}} ;	// この照合の架空完了結果です
		// 二行が共有する元公開tupleだけを一台の架空機器へ結びます
		if( kind == IndexPnpIdKind::HARDWARE && publishedId == "PCI\\VEN_1234&DEV_5678" &&
		   classGuid == "{4D36E972-E325-11CE-BFC1-08002BE10318}" && present.size() == 1U) {
			result.devices.push_back( present.front()) ;
		}

		return result ;
	}
} ;

//------------------------------------------------------------------------------
/**
 * @brief 旧版から独立期限版への移行、再読、照合と期限境界を確認します
 * @param[in,out] context 共通のassertion集計です
 * @param[in] key 同じ試験だけの非永続署名鍵です
 * @param[in] trust 同じ鍵を認証する人工公開鍵の借用集合です
 * @note 完全fake HTTPと自作の隔離保護ストアだけを使用します
 */
//------------------------------------------------------------------------------
void runIndependentExpiryFixtures( TestContext &context, const RamKey &key,
								  const std::span<const signed_index_detail::TrustKey> trust)
{
	using StoreAccess		  = signed_index_store_detail::Access ;
	const auto firstAssertion = context.assertionCount() ;					// 個別期限の試験分母です
	const auto firstFailure	  = context.failureCount() ;					// 他の試験群と失敗数を区別します
	const auto recordExpiry	  = NOW - std::chrono::hours{1} ;				// 一件目の元確認期限です
	const auto beforeExpiry	  = recordExpiry - std::chrono::seconds{1} ;	// 境界直前の信頼UTCです
	const auto manifestExpiry = NOW + std::chrono::hours{18} ;				// 署名全体と二件目の期限です
	const auto legacyPacked	  = gzip( index( key, 2U, false)) ;				// 旧版向けの有効な一件です
	const auto legacyWire	  = envelope( key, legacyPacked, 2U, 2U, 0U) ;	// 同世代の旧配信です
	const auto legacy		  = signed_index_detail::authenticateWithTrustKeys(
		legacyWire, beforeExpiry, std::nullopt, trust) ;	// 外側でなく実署名対象のハッシュを得ます
	require( legacy.manifest.has_value()) ;
	const auto legacyHash =
		// 同世代の正規移行を証明する元値です
		legacy.manifest->data().manifestSha256 ;
	const auto mixedPacked =
		// 配布物は同じで期限だけが異なる二件です
		gzip( index( key, 2U, true, true)) ;
	const auto mixedLegacy =
		// 旧期限方式での混在対照です
		envelope( key, mixedPacked, 2U, 2U, 0U, 2U) ;
	const auto pairedWire = envelope( key, mixedPacked, 2U, 2U, 0U, 2U, legacyHash) ;	// 正規の版2です
	const auto wrongPair  = envelope( key, mixedPacked, 2U, 2U, 0U, 2U,
									 // 署名は正当で結合先だけが異なります
									 key.digest( "different legacy projection")) ;
	const auto olderPacked = gzip( index( key, 1U, false)) ;	// 世代巻き戻しの対照です
	const auto olderWire =
		// 正当な旧世代署名です
		envelope( key, olderPacked, 1U, 1U, 0U, 1U, legacyHash) ;
	const auto newerLegacy =
		// 世代が進んでも旧方式へ戻せません
		envelope( key, legacyPacked, 3U, 2U, 0U) ;
	auto chain = StoreAccess::createIsolated( trust) ;	// 世代移行を保存する実隔離ストアです
	auto fresh = StoreAccess::createIsolated( trust) ;	// 個別期限後に初めて受信する別ストアです
	require( chain.store && fresh.store) ;

	// 同期呼出し内だけで試験集計と鍵を借用し、HTTPを隔離ストアの実入出力へつなぎます
	const auto refresh = [&]( SignedIndexStore &store, const std::chrono::sys_seconds now,
							 const std::uint32_t version, const std::string &wire,
							 const std::string &packed, const unsigned sends) {
		Fixture fixture ;	// この呼出しの通信観測を所有します
		fixture.hops = {{wire, 200U, L"application/json"}, {packed, 200U, L"application/gzip"}} ;
		// 実ストアから得た同じ処理の結果だけをrefresh用の観測へ写します
		const auto observe = []( const IndexStoreResult &result) {
			return IndexRefreshStoreObservation{result.status,
												result.commit,
												result.error,
												result.manifestStatus,
												result.persistedGeneration,
												result.snapshot.has_value()} ;
		} ;
		signed_index_refresh_detail::Services services ;	// 製品I/Oへ補完しない完全表です
		services.transport			   = transport() ;
		services.fixtureTrust		   = trust ;
		services.manifestSchemaVersion = version ;
		// 実時刻を使わず、同じ呼出しが所有する固定UTCと単調時計を返します
		services.utcNow		  = [now]() { return std::optional{now} ; } ;
		services.monotonicNow = [&fixture]() { return fixture.monotonic ; } ;
		// 隔離ストアの借用は同期refresh中に限り、実再認証と保存の結果だけを返します
		services.loadExisting = [&store]( const auto time) { return store.reload( time) ; } ;
		services.reload		  = [&]( const auto time) { return observe( store.reload( time)) ; } ;
		services.commit = [&]( const IndexRecordsSchemaReceipt &receipt, const std::string_view raw,
							  const std::span<const std::byte> bytes, const auto time) {
			++fixture.commits ;
			return observe( store.commit( receipt, raw, bytes, time)) ;
		} ;
		ACTIVE = &fixture ;
		const auto result =
			// 実refresh入口です
			signed_index_refresh_detail::Access::forTest( services) ;
		ACTIVE = nullptr ;
		const std::wstring_view current =
			version == 2U
				? L"/EnterOgawa/drivercrate/driver-index/index/current-v2.json"
				: L"/EnterOgawa/drivercrate/driver-index/index/current.json" ;	// 版ごとの固定配信入口です
		DRIVERCRATE_EXPECT( context, result.sends == sends && fixture.paths.size() == sends &&
										fixture.paths.front() == current) ;
		// 本体を要求する対照は認証した版の固定リリースを参照します
		if( sends == 2U && fixture.paths.size() == 2U) {
			const std::wstring_view release =
				version == 2U
					? L"/EnterOgawa/drivercrate/releases/download/index-v2-"
					: L"/EnterOgawa/drivercrate/releases/download/index-v1-" ;	// 署名方式と一致する資産名です
			DRIVERCRATE_EXPECT( context, fixture.paths[1].starts_with( release) &&
											fixture.paths[1].ends_with( L"/index.json.gz")) ;
		}

		DRIVERCRATE_EXPECT( context, fixture.commits ==
										(result.status == IndexRefreshStatus::REFRESHED ? 1U : 0U)) ;
		return result ;
	} ;

	// 再読した元署名と二つの元レコードを、その時点の架空端末との通常照合に渡します
	const auto expectLookup = [&]( SignedIndexStore &store, const std::chrono::sys_seconds now,
								  const bool shortExpired) {
		auto loaded = store.reload( now) ;	// 保護済みの元byteを実再認証します
		DRIVERCRATE_EXPECT( context, loaded.status == IndexStoreStatus::SNAPSHOT_READY &&
										loaded.persistedGeneration == 2U && loaded.snapshot &&
										loaded.snapshot->originalEnvelope() == pairedWire) ;
		// 再認証が成立した場合だけ同じ原snapshotを照合へ移します
		if( !loaded.snapshot) {
			return ;
		}

		const auto snapshot = std::make_shared<const AuthenticatedIndexSnapshot>(
			// 同じ署名と全原レコードを所有します
			std::move( *loaded.snapshot)) ;
		const auto &manifest =
			// 版2の原宣言です
			snapshot->schemaReceipt().assetBytes().manifest().data() ;
		DRIVERCRATE_EXPECT( context, manifest.schemaVersion == 2U &&
										manifest.expiresAtUtc == manifestExpiry &&
										manifest.legacyManifestSha256 == legacyHash) ;
		DRIVERCRATE_EXPECT( context,
						   snapshot->consumerRecords().size() == 2U &&
							   snapshot->consumerRecordRegion( 0U).expiresAtUtc == recordExpiry &&
							   snapshot->consumerRecordRegion( 1U).expiresAtUtc == manifestExpiry) ;
		const ExpiryFixtureResolver		   resolver ;						// 元公開値だけを使う架空端末照合です
		const IndexLookupContext		   scan{1U, 2U, 3U} ;				// 同じ照合を結合する架空scanです
		const std::array<std::wstring, 1U> present{L"artificial-opaque"} ;	// 唯一の架空機器です
		const auto matched = lookupSignedIndexRecords( snapshot, scan, scan, present, {}, now,
													  &resolver) ;	// 期限を含む通常照合です
		DRIVERCRATE_EXPECT( context, matched.status == IndexRecordLookupStatus::LOOKUP_READY &&
										matched.lookup && matched.lookup->relations().size() == 2U) ;
		// 二つの元レコードの関係がそろった場合だけ各結果を確認します
		if( !matched.lookup || matched.lookup->relations().size() != 2U) {
			return ;
		}

		const auto relations = matched.lookup->relations() ;	// 原順序の二件です
		DRIVERCRATE_EXPECT( context,
						   matched.lookup->progress().resolverCalls == (shortExpired ? 1U : 2U)) ;
		DRIVERCRATE_EXPECT(
			context,
			relations[0].recordId == "artificial-acquisition" &&
				(shortExpired
					 ? relations[0].state == IndexRecordMatchState::UNDETERMINED &&
						   relations[0].reason == IndexRecordMatchReason::RECORD_REGION_EXPIRED &&
						   !relations[0].deviceIdentity
					 : relations[0].state == IndexRecordMatchState::MATCHED)) ;
		DRIVERCRATE_EXPECT( context, relations[1].recordId == "artificial-acquisition-later" &&
										relations[1].state == IndexRecordMatchState::MATCHED &&
										relations[1].deviceIdentity == present.front()) ;
	} ;

	// 同世代の旧版を先に保存し、誤った署名対を拒否してから正規の対で移行します
	const auto initial =
		// 旧headです
		refresh( *chain.store, beforeExpiry, 1U, legacyWire, legacyPacked, 2U) ;
	DRIVERCRATE_EXPECT( context, initial.status == IndexRefreshStatus::REFRESHED) ;
	const auto mismatch =
		// 誤った結合です
		refresh( *chain.store, beforeExpiry, 2U, wrongPair, mixedPacked, 1U) ;
	DRIVERCRATE_EXPECT( context, mismatch.status == IndexRefreshStatus::MANIFEST_REJECTED &&
									mismatch.manifestStatus ==
										SignedIndexManifestStatus::GENERATION_CONFLICT) ;
	const auto upgraded =
		// 正規対です
		refresh( *chain.store, beforeExpiry, 2U, pairedWire, mixedPacked, 2U) ;
	DRIVERCRATE_EXPECT( context,
					   upgraded.status == IndexRefreshStatus::REFRESHED &&
						   upgraded.store.commit == IndexStoreCommitDisposition::COMMITTED) ;
	expectLookup( *chain.store, beforeExpiry, false) ;

	// 新しいストア所有者で同じ保護headを開き、境界時刻の同一currentを確認します
	auto reopened = StoreAccess::reopenIsolated( *chain.store) ;	// 同じ永続headの再openです
	require( reopened.store != nullptr) ;
	const auto unchanged =
		// 同原byteです
		refresh( *reopened.store, recordExpiry, 2U, pairedWire, mixedPacked, 1U) ;
	DRIVERCRATE_EXPECT( context, unchanged.status == IndexRefreshStatus::UNCHANGED &&
									unchanged.usedAuthenticatedCache &&
									unchanged.store.usableSnapshot) ;
	expectLookup( *reopened.store, recordExpiry, true) ;

	// 同世代の別内容と巻き戻し、配信入口の誤りを再openした保護headに対して検査します
	const auto collision =
		// 同世代の衝突です
		refresh( *reopened.store, recordExpiry, 2U, wrongPair, mixedPacked, 1U) ;
	DRIVERCRATE_EXPECT( context, collision.status == IndexRefreshStatus::MANIFEST_REJECTED &&
									collision.manifestStatus ==
										SignedIndexManifestStatus::GENERATION_CONFLICT) ;
	const auto rollback =
		// 旧世代です
		refresh( *reopened.store, recordExpiry, 2U, olderWire, olderPacked, 1U) ;
	DRIVERCRATE_EXPECT( context, rollback.status == IndexRefreshStatus::MANIFEST_REJECTED &&
									rollback.manifestStatus ==
										SignedIndexManifestStatus::GENERATION_ROLLBACK) ;
	const auto downgrade =
		// 旧方式です
		refresh( *reopened.store, recordExpiry, 1U, newerLegacy, legacyPacked, 1U) ;
	DRIVERCRATE_EXPECT( context, downgrade.status == IndexRefreshStatus::MANIFEST_REJECTED &&
									downgrade.manifestStatus ==
										SignedIndexManifestStatus::GENERATION_ROLLBACK) ;
	const auto wrongSchema =
		// 入口違いです
		refresh( *reopened.store, recordExpiry, 2U, newerLegacy, legacyPacked, 1U) ;
	DRIVERCRATE_EXPECT( context, wrongSchema.status == IndexRefreshStatus::MANIFEST_REJECTED &&
									wrongSchema.manifestStatus ==
										SignedIndexManifestStatus::INVALID_MANIFEST) ;

	// 同じ二行は期限切れ時に版1で拒否され、版2では初回取得でも有効な行を使えます
	const auto rejected =
		// 旧方式の失効です
		refresh( *fresh.store, recordExpiry, 1U, mixedLegacy, mixedPacked, 2U) ;
	DRIVERCRATE_EXPECT( context, rejected.status == IndexRefreshStatus::RECORDS_REJECTED &&
									rejected.recordsStatus == IndexRecordsStatus::EXPIRED) ;
	const auto newlyLoaded =
		// 版2の初回です
		refresh( *fresh.store, recordExpiry, 2U, pairedWire, mixedPacked, 2U) ;
	DRIVERCRATE_EXPECT( context, newlyLoaded.status == IndexRefreshStatus::REFRESHED) ;
	expectLookup( *fresh.store, recordExpiry, true) ;

	// 全体の期限に達した時刻では元署名から新しい参照を発行しません
	const auto expired =
		// 全体失効です
		refresh( *reopened.store, manifestExpiry, 2U, pairedWire, mixedPacked, 1U) ;
	DRIVERCRATE_EXPECT( context,
					   expired.status == IndexRefreshStatus::MANIFEST_REJECTED &&
						   expired.manifestStatus == SignedIndexManifestStatus::INVALID_TIME &&
						   !expired.usedAuthenticatedCache) ;
	const auto expiredCache =
		// 保護headの全体期限も同値で切れます
		reopened.store->reload( manifestExpiry) ;
	DRIVERCRATE_EXPECT( context, expiredCache.status == IndexStoreStatus::EXPIRED &&
									expiredCache.persistedGeneration == 2U &&
									!expiredCache.snapshot) ;
	std::cout << "INDEX_INDEPENDENT_EXPIRY assertions=" << context.assertionCount() - firstAssertion
			  << " failures=" << context.failureCount() - firstFailure << '\n' ;
}
}

//------------------------------------------------------------------------------
/**
 * @brief 完全fake HTTP/clock/storeとRAM暗号で固定全caseを実行します
 * @param[in,out] context 呼出し側が所有するassertion/failure集計先です
 * @note 製品store、永続鍵、通信、実機、導入を呼びません
 */
//------------------------------------------------------------------------------
void runSignedIndexRefreshTests( TestContext &context)
{
	const int groupFirstAssertion = context.assertionCount() ;	// 旧34件の開始時点です
	const int groupFirstFailure	  = context.failureCount() ;	// 旧34件以前の失敗を区別します
	int		  boundaryAssertion	  = 0 ;							// 七境界へ進む直前の実件数を後で確定します
	int		  boundaryFailure	  = 0 ;							// 七境界へ進む直前の実失敗数を後で確定します
	RamKey	  key ;												// 全caseだけの非永続RSA3072です
	key.generate() ;
	const std::array<signed_index_detail::TrustKey, 1U> trust{
		{{"fixture-refresh", key.publicBlob}}} ;	// RAM正例だけの内部集合です
	constexpr std::array<std::string_view, 41U> IDS{
		"T01", "T02", "T03", "T04", "T05", "T06", "T07", "T08", "T09", "T10", "T11",
		"T12", "T13", "T14", "T15", "T16", "T17", "T18", "V01", "V02", "V03", "V04",
		"V05", "V06", "V07", "V08", "V09", "V10", "V11", "V12", "V13", "V14", "V15",
		"V16", "B01", "B02", "B03", "B04", "B05", "B06", "B07"} ;	// 旧34件と新七件の固定分母です
	constexpr std::array<IndexRefreshStatus, 41U> EXPECTED{
		IndexRefreshStatus::REFRESHED,			 IndexRefreshStatus::REFRESHED,
		IndexRefreshStatus::REFRESHED,			 IndexRefreshStatus::STORE_FAILED,
		IndexRefreshStatus::MANIFEST_REJECTED,	 IndexRefreshStatus::MANIFEST_REJECTED,
		IndexRefreshStatus::ASSET_REJECTED,		 IndexRefreshStatus::RECORDS_REJECTED,
		IndexRefreshStatus::MANIFEST_REJECTED,	 IndexRefreshStatus::MANIFEST_REJECTED,
		IndexRefreshStatus::TIME_UNAVAILABLE,	 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::TIMED_OUT,			 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::HTTP_FAILED,		 IndexRefreshStatus::CANCELLED,
		IndexRefreshStatus::AUTHENTICATED_CACHE, IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::STORE_FAILED,		 IndexRefreshStatus::STORE_FAILED,
		IndexRefreshStatus::STORE_FAILED,		 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::HTTP_FAILED,		 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::CANCELLED,			 IndexRefreshStatus::CANCELLED,
		IndexRefreshStatus::CANCELLED,			 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::REFRESHED,			 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::HTTP_FAILED,		 IndexRefreshStatus::ASSET_REJECTED,
		IndexRefreshStatus::RECORDS_REJECTED,	 IndexRefreshStatus::STORE_FAILED,
		IndexRefreshStatus::HTTP_FAILED,		 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::HTTP_FAILED,		 IndexRefreshStatus::REFRESHED,
		IndexRefreshStatus::HTTP_FAILED,		 IndexRefreshStatus::HTTP_FAILED,
		IndexRefreshStatus::HTTP_FAILED} ;	// 元34件の期待を保持して七境界だけを追加します
	// 失敗を分母から除かず全固定caseを一度ずつ実行します
	for( unsigned mode = 1U; mode <= IDS.size(); ++mode) {
		const auto firstFailure = context.failureCount() ;	// 当caseだけの原失敗差です
		Fixture	   fixture ;								// native I/Oを持たない一caseの所有状態です
		ACTIVE					  = &fixture ;
		const unsigned generation = mode == 3U
										? 3U
										: (mode == 2U || mode == 19U || mode == 27U || mode == 34U
											   ? 2U
											   : 1U) ;	// 原manifest世代です
		const unsigned assetGeneration =
			// 旧immutable参照を保持します
			mode == 3U ? 1U : generation ;
		std::string expanded =
			mode == 8U
				? R"({"schema":"research-v3"})"
				: (mode == 32U ? std::string( 1024U * 1024U, 'a')
							   : index( key, assetGeneration, mode == 33U)) ;	// 各実codec負例です
		const std::string packed = gzip( expanded) ;							// 実Deflate/CRC/ISIZEです
		const std::string current =
			// 原署名入力です
			envelope( key, packed, generation, assetGeneration, mode) ;
		fixture.hops	  = {{current, 200U, L"application/json; charset=utf-8"},
							 {packed, 200U, L"application/gzip"}} ;
		fixture.highWater = mode == 2U ? 1U : (mode == 3U || mode == 4U || mode == 19U ? 2U : 0U) ;
		// 旧headの原digestを固定し、同世代原byte競合を作ります
		if( fixture.highWater != 0U) {
			fixture.headHash.fill( 7U) ;
			fixture.retained.push_back( fixture.highWater) ;
		}

		// 原gzip改変だけをbyte validatorへ渡します
		if( mode == 7U) {
			fixture.hops[1].body[12] ^= 1 ;
		}

		fixture.unavailableUtc	   = mode == 11U ;
		fixture.timeout			   = mode == 13U ;
		fixture.cancelRead		   = mode == 16U ;
		fixture.cacheValid		   = mode == 17U ;
		fixture.cacheExpired	   = mode == 18U ;
		fixture.cancelled		   = mode == 25U ;
		fixture.cancelBeforeCommit = mode == 26U ;
		fixture.cancelAfterCommit  = mode == 27U ;
		fixture.concurrentAdvance  = mode == 34U ;
		fixture.commitFault		   = mode == 20U ? 2U : (mode == 21U ? 3U : 0U) ;
		// Source不在と一時応答を元statusで保持します
		if( mode == 12U || mode == 17U || mode == 18U) {
			fixture.hops[0].status = mode == 12U ? 404U : 503U ;
		}

		// Current上限を宣言長だけで超える負例です
		if( mode == 15U) {
			fixture.hops[0].extraLength = INDEX_ENVELOPE_MAX_BYTES + 1U ;
		}

		// Currentの実bodyだけを上限+1へし、chunked probeも検査します
		if( mode == 23U) {
			fixture.hops[0].body.assign( INDEX_ENVELOPE_MAX_BYTES + 1U, ' ') ;
			fixture.hops[0].noLength = true ;
		}

		// Assetの署名size+1をchunked原byteで検査します
		if( mode == 24U) {
			fixture.hops[1].body += 'x' ;
			fixture.hops[1].noLength = true ;
		}

		// Current redirectは一切追跡しません
		if( mode == 28U) {
			fixture.hops[0].status	 = 302U ;
			fixture.hops[0].location = L"https://outside.example/current.json" ;
		}

		// 許可CDNへの導線だけを、public/unsafe DNSの正負へ分けます
		if( mode == 14U || mode == 29U) {
			fixture.hops[1].status = 302U ;
			fixture.hops[1].location =
				L"https://release-assets.githubusercontent.com/fixed/asset?token=fixture-only" ;
			fixture.hops.push_back( {packed, 200U, L"application/octet-stream"}) ;
			fixture.privateCdn = mode == 14U ;
		}

		// 宣言長と原byteの不一致を成功へしません
		if( mode == 30U) {
			fixture.hops[0].extraLength = 1U ;
		}

		// HTTP自動圧縮を原署名byteとして解釈しません
		if( mode == 31U) {
			fixture.hops[0].encoding = L"gzip" ;
		}

		// 新七境界はcurrent成功後のasset redirectだけを変更します
		if( mode >= 35U) {
			fixture.hops[1].status = 302U ;
			fixture.cacheValid	   = true ;
		}

		// 任意hostを許可CDNとしてDNS照会する前に拒否させます
		if( mode == 35U) {
			fixture.hops[1].location = L"https://outside.example/boundary/1" ;
		}

		// 許可hostでもuserinfoを含む導線は送信前に拒否させます
		if( mode == 36U) {
			fixture.hops[1].location =
				L"https://fixture-user@release-assets.githubusercontent.com/boundary/1" ;
		}

		// 一度CDNへ進んだ後のGitHubへの逆戻りを次のDNSより前に拒否させます
		if( mode == 37U) {
			fixture.hops[1].location = L"https://release-assets.githubusercontent.com/boundary/1" ;
			fixture.hops.push_back(
				{"", 302U, L"application/gzip",
				 L"https://github.com/EnterOgawa/drivercrate/releases/download/return/index.json.gz"}) ;
		}

		// 三redirectの最終成功と四redirectの追加送信拒否を同じ長さの前半導線で分けます
		if( mode == 38U || mode == 39U) {
			fixture.hops[1].location = L"https://release-assets.githubusercontent.com/boundary/1" ;
			fixture.hops.push_back( {"", 302U, L"application/gzip",
									L"https://release-assets.githubusercontent.com/boundary/2"}) ;
			fixture.hops.push_back( {"", 302U, L"application/gzip",
									L"https://release-assets.githubusercontent.com/boundary/3"}) ;
			fixture.hops.push_back( {packed, 200U, L"application/gzip"}) ;
			// 四redirect目の応答では第五asset用の予定bodyを用意しても送信させません
			if( mode == 39U) {
				fixture.hops[4].status = 302U ;
				fixture.hops[4].location =
					L"https://release-assets.githubusercontent.com/boundary/4" ;
				fixture.hops.push_back( {packed, 200U, L"application/gzip"}) ;
			}
		}

		// 同じCDN URLの循環を次のDNS・送信より先に検出させます
		if( mode == 40U) {
			fixture.hops[1].location = L"https://release-assets.githubusercontent.com/boundary/1" ;
			fixture.hops.push_back( {"", 302U, L"application/gzip",
									L"https://release-assets.githubusercontent.com/boundary/1"}) ;
		}

		// HTTPSでも標準443以外のportを送信前に拒否させます
		if( mode == 41U) {
			fixture.hops[1].location =
				L"https://release-assets.githubusercontent.com:444/boundary/1" ;
		}

		signed_index_refresh_detail::Services services ;	// 完全fakeの全依存です
		services.transport = transport() ;
		// 欠損transportはnativeへfallbackしません
		if( mode == 22U) {
			services.transport->readData = nullptr ;
		}

		services.fixtureTrust = mode == 6U ? std::span<const signed_index_detail::TrustKey>{}
										   : std::span<const signed_index_detail::TrustKey>{trust} ;
		services.utcNow		  = [&fixture]() -> std::optional<std::chrono::sys_seconds> {
			  ++fixture.utcCalls ;
			  // 全codecと個別期限照合後、commit直前の固定barrierです
			  if( fixture.cancelBeforeCommit && fixture.utcCalls == 7U) {
				  fixture.cancelled = true ;
			  }

			  return fixture.unavailableUtc ? std::nullopt
												: std::optional<std::chrono::sys_seconds>{NOW} ;
		} ;
		services.monotonicNow = [&fixture]() { return fixture.monotonic ; } ;
		services.loadExisting = []( std::optional<std::chrono::sys_seconds>) {
			return IndexStoreResult{.status = IndexStoreStatus::EMPTY_STORE} ;
		} ;
		services.reload = [&fixture]( std::optional<std::chrono::sys_seconds>) {
			++fixture.reloads ;
			IndexRefreshStoreObservation result ;	// 能力なしのfake観測だけです
			result.status		  = fixture.cacheValid
										? IndexStoreStatus::SNAPSHOT_READY
										: (fixture.cacheExpired ? IndexStoreStatus::EXPIRED
																: IndexStoreStatus::EMPTY_STORE) ;
			result.usableSnapshot = fixture.cacheValid ;
			return result ;
		} ;
		services.commit = [&]( const IndexRecordsSchemaReceipt &receipt, const std::string_view raw,
							  std::span<const std::byte>,
							  const std::optional<std::chrono::sys_seconds> now) {
			++fixture.commits ;
			IndexRefreshStoreObservation result ;	// Atomic diskを持たないfake観測です
			DRIVERCRATE_EXPECT( context, receipt.records().size() == 1U &&
											receipt.records()[0].inspectionStage ==
												IndexInspectionStage::CONTENT_INSPECTED) ;
			// 通信後の別更新をfake排他境界で初めて反映します
			if( fixture.concurrentAdvance) {
				fixture.highWater = 3U ;
				fixture.headHash.fill( 8U) ;
			}

			const auto water =
				fixture.highWater == 0U
					? std::optional<IndexManifestHighWater>{}
					: std::optional<IndexManifestHighWater>{
						  {fixture.highWater, fixture.headHash}} ;	// 最新fake headだけです
			const auto checked = signed_index_detail::authenticateWithTrustKeys(
				raw, now, water, trust) ;	// 高水位判定自体は実暗号/世代validatorです
			result.persistedGeneration = fixture.highWater ;
			// Rollback/conflictを成功statusだけで上書きしません
			if( !checked.manifest) {
				result.status		  = IndexStoreStatus::MANIFEST_REJECTED ;
				result.manifestStatus = checked.status ;
				result.error		  = checked.error ;
				return result ;
			}

			// Commit不確定は保存成功を推測しません
			if( fixture.commitFault == 2U) {
				result.status = IndexStoreStatus::COMMIT_UNCERTAIN ;
				result.commit = IndexStoreCommitDisposition::UNKNOWN ;
				result.error  = HRESULT_FROM_WIN32( ERROR_GEN_FAILURE) ;
				return result ;
			}

			fixture.highWater = static_cast<unsigned>( checked.manifest->data().generation) ;
			fixture.headHash  = checked.manifest->data().manifestSha256 ;
			fixture.retained.push_back( fixture.highWater) ;
			result.persistedGeneration = fixture.highWater ;
			result.commit			   = IndexStoreCommitDisposition::COMMITTED ;
			result.status = fixture.commitFault == 3U ? IndexStoreStatus::COMMITTED_NO_SNAPSHOT
													  : IndexStoreStatus::SNAPSHOT_READY ;
			result.usableSnapshot = fixture.commitFault != 3U ;
			// 既commit後の取消しをNO_CHANGEへ戻しません
			if( fixture.cancelAfterCommit) {
				fixture.cancelled = true ;
			}

			return result ;
		} ;
		const auto result = signed_index_refresh_detail::Access::forTest( services, [&fixture]() {
			return fixture.cancelled ;
		}) ; // 製品HTTP/codec/glueの実入口です
		DRIVERCRATE_EXPECT( context, result.status == EXPECTED[mode - 1U]) ;
		DRIVERCRATE_EXPECT( context, result.sends == fixture.sends && fixture.sends <= 5U) ;
		DRIVERCRATE_EXPECT(
			context, std::all_of( fixture.timeouts.begin(), fixture.timeouts.end(),
								 []( const int value) { return value > 0 && value <= 90000 ; })) ;
		// Cache利用時も元refresh失敗を必須にします
		if( mode == 17U) {
			DRIVERCRATE_EXPECT( context, result.usedAuthenticatedCache &&
											result.httpStatus == 503U && result.httpError != 0U &&
											result.error == result.httpError &&
											fixture.reloads == 1U) ;
		}

		// 期限切れcacheを候補能力へ昇格しません
		if( mode == 18U) {
			DRIVERCRATE_EXPECT( context, !result.usedAuthenticatedCache && result.cache &&
											result.cache->status == IndexStoreStatus::EXPIRED) ;
		}

		// 過去asset参照でもmanifest高水位は上げたままです
		if( mode == 3U) {
			DRIVERCRATE_EXPECT( context, result.attemptedGeneration == 3U &&
											result.store.persistedGeneration == 3U &&
											fixture.retained == std::vector<unsigned>( {2U, 3U})) ;
		}

		// 世代拒否と競合はcache呼出し0のまま保持します
		if( mode == 4U || mode == 19U || mode == 34U) {
			DRIVERCRATE_EXPECT(
				context, result.manifestStatus ==
								 (mode == 19U ? SignedIndexManifestStatus::GENERATION_CONFLICT
											  : SignedIndexManifestStatus::GENERATION_ROLLBACK) &&
							 fixture.reloads == 0U) ;
		}

		// Crypto/key拒否はasset GET/保存/cacheへ進みません
		if( mode == 5U || mode == 6U) {
			DRIVERCRATE_EXPECT( context, fixture.sends == 1U && fixture.commits == 0U &&
											fixture.reloads == 0U) ;
		}

		// Private DNSのhopは未送信のまま拒否します
		if( mode == 14U) {
			DRIVERCRATE_EXPECT( context, fixture.sends == 2U && fixture.commits == 0U) ;
		}

		// 完全fixture欠損、UTC不明、送信前取消しはsend0です
		if( mode == 11U || mode == 22U || mode == 25U) {
			DRIVERCRATE_EXPECT( context, fixture.sends == 0U && fixture.commits == 0U) ;
		}

		// 取消し前後で保存事実を区別します
		if( mode == 16U || mode == 26U) {
			DRIVERCRATE_EXPECT( context,
							   fixture.commits == 0U &&
								   result.store.commit == IndexStoreCommitDisposition::NO_CHANGE &&
								   fixture.reloads == 0U) ;
		}

		// 不確定/既commit/no snapshotと取消し後の事実を別に保持します
		if( mode == 20U || mode == 21U || mode == 27U) {
			DRIVERCRATE_EXPECT( context,
							   result.store.commit ==
									   (mode == 20U ? IndexStoreCommitDisposition::UNKNOWN
													: IndexStoreCommitDisposition::COMMITTED) &&
								   !result.usedAuthenticatedCache) ;
		}

		// 許可されたCDN queryは三sendの範囲だけで取得します
		if( mode == 29U) {
			DRIVERCRATE_EXPECT( context,
							   fixture.sends == 3U &&
								   fixture.paths.back() == L"/fixed/asset?token=fixture-only") ;
		}

		// Current capのprobeは最大+1を超えて受信しません
		if( mode == 23U) {
			DRIVERCRATE_EXPECT( context, result.receivedBytes == INDEX_ENVELOPE_MAX_BYTES + 1U) ;
		}

		// 七境界の送信・DNS・解放・保存と元診断を個別の固定期待へ結びます
		if( mode >= 35U) {
			constexpr std::array<unsigned, 7U> SENDS{2U, 2U, 3U, 5U,
													 5U, 3U, 2U} ;	// Currentを含みます
			const unsigned	  expectedSends = SENDS[mode - 35U] ;	// 新七件だけの固定分母です
			const bool		  accepted		= mode == 38U ;			// 三redirect後の実本文だけが正例です
			const NativeError expectedError =
				accepted
					? 0U
					: (mode == 39U || mode == 40U
						   ? static_cast<NativeError>(
								 HRESULT_FROM_WIN32( ERROR_WINHTTP_REDIRECT_FAILED))
						   : static_cast<NativeError>( E_ACCESSDENIED)) ;	// 任意errorへ広げません
			DRIVERCRATE_EXPECT( context, fixture.sends == expectedSends &&
											fixture.opens == expectedSends &&
											fixture.paths.size() == expectedSends) ;
			DRIVERCRATE_EXPECT( context, fixture.resolves == expectedSends) ;
			DRIVERCRATE_EXPECT( context, fixture.closes == expectedSends * 3U) ;
			DRIVERCRATE_EXPECT( context, result.error == expectedError &&
											result.httpError == expectedError &&
											result.httpStatus == (accepted ? 200U : 302U)) ;
			DRIVERCRATE_EXPECT( context, fixture.commits == (accepted ? 1U : 0U) &&
											fixture.reloads == 0U &&
											!result.usedAuthenticatedCache && result.cache &&
											result.cache->status == IndexStoreStatus::EMPTY_STORE) ;
			DRIVERCRATE_EXPECT( context, result.attemptedGeneration == 1U && !result.assetStatus &&
											!result.recordsStatus) ;
			DRIVERCRATE_EXPECT( context, result.store.commit ==
											(accepted ? IndexStoreCommitDisposition::COMMITTED
													  : IndexStoreCommitDisposition::NO_CHANGE)) ;
			// 上限正負は第四asset hopまでとし、禁止した第五hopのpathを残しません
			if( mode == 38U || mode == 39U) {
				DRIVERCRATE_EXPECT( context, fixture.paths.back() == L"/boundary/3") ;
			}
		}

		std::cout << "P4 case " << IDS[mode - 1U]
				  << " reached=1 status=" << static_cast<int>( result.status)
				  << " error=" << result.error << " httpError=" << result.httpError
				  << " httpStatus=" << result.httpStatus << " manifest="
				  << (result.manifestStatus ? static_cast<int>( *result.manifestStatus) : -1)
				  << " asset=" << (result.assetStatus ? static_cast<int>( *result.assetStatus) : -1)
				  << " records="
				  << (result.recordsStatus ? static_cast<int>( *result.recordsStatus) : -1)
				  << " store=" << static_cast<int>( result.store.status)
				  << " commit=" << static_cast<int>( result.store.commit)
				  << " sends=" << fixture.sends << " commits=" << fixture.commits
				  << " reloads=" << fixture.reloads << " resolves=" << fixture.resolves
				  << " closes=" << fixture.closes << " requests=" << fixture.opens
				  << " fakeStore=1 failures=" << context.failureCount() - firstFailure << '\n' ;
		ACTIVE = nullptr ;
		// 元34件の実分母を新七件と混ぜず、実行済み差だけを原summaryへ残します
		if( mode == 34U) {
			boundaryAssertion = context.assertionCount() ;
			boundaryFailure	  = context.failureCount() ;
			std::cout << "P4 legacy reached cases: 34, assertions: "
					  << boundaryAssertion - groupFirstAssertion
					  << ", failures: " << boundaryFailure - groupFirstFailure << '\n' ;
		}
	}

	std::cout << "P4 boundary reached cases: 7, assertions: "
			  << context.assertionCount() - boundaryAssertion
			  << ", failures: " << context.failureCount() - boundaryFailure << '\n' ;
	std::cout << "P4 reached cases: " << IDS.size() << ", assertions: " << context.assertionCount()
			  << ", failures: " << context.failureCount() << '\n' ;
	runPublicReadbackFixtures( context, key, trust) ;
	/** @brief I/Oなしで正規二familyと拒否名を対応付ける一caseです */
	struct ArtifactPairCase {
		/// 原manifestの人工leaf名です
		std::wstring_view envelope ;
		/// 同じ親にある人工gzip leaf名です
		std::wstring_view gzip ;
		/// 厳密pairを受理する場合だけtrueです
		bool			  accepted ;
	} ;
	const ArtifactPairCase pairs[]{
		{L"20261026.acquisition.manifest.json", L"20261026.acquisition.index.json.gz", true},
		{L"candidate-publication-0000000000000001.manifest.json",
		 L"candidate-publication-0000000000000001.index.json.gz", true},
		{L"candidate-publication-0000000000000009.manifest.json",
		 L"candidate-publication-0000000000000009.index.json.gz", true},
		{L"candidate-publication-9007199254740991.manifest.json",
		 L"candidate-publication-9007199254740991.index.json.gz", true},
		{L"candidate-publication-0000000000000000.manifest.json",
		 L"candidate-publication-0000000000000000.index.json.gz", false},
		{L"candidate-publication-9007199254740992.manifest.json",
		 L"candidate-publication-9007199254740992.index.json.gz", false},
		{L"candidate-publication-9999999999999999.manifest.json",
		 L"candidate-publication-9999999999999999.index.json.gz", false},
		{L"candidate-publication-000000000000009.manifest.json",
		 L"candidate-publication-000000000000009.index.json.gz", false},
		{L"candidate-publication-00000000000000009.manifest.json",
		 L"candidate-publication-00000000000000009.index.json.gz", false},
		{L"candidate-publication-000000000000000９.manifest.json",
		 L"candidate-publication-000000000000000９.index.json.gz", false},
		{L"candidate-publication-+000000000000009.manifest.json",
		 L"candidate-publication-+000000000000009.index.json.gz", false},
		{L"candidate-publication-0000000000000009.manifest.json.bak",
		 L"candidate-publication-0000000000000009.index.json.gz", false},
		{L"candidate-publication-0000000000000009.manifest.json:stream",
		 L"candidate-publication-0000000000000009.index.json.gz", false},
		{L"candidate-publication-0000000000000009.manifest.json",
		 L"candidate-publication-0000000000000009.index.json.gz:stream", false},
		{L"candidate-publication-0000000000000009.manifest.json",
		 L"candidate-publication-0000000000000008.index.json.gz", false},
		{L"candidate-publication-0000000000000009.manifest.json",
		 L"20261026.acquisition.index.json.gz", false},
		{L"20261026.acquisition.manifest.json",
		 L"candidate-publication-0000000000000009.index.json.gz", false},
		{L"20261026.acquisition.manifest.json", L"20261027.acquisition.index.json.gz", false},
		{L"2026102.acquisition.manifest.json", L"2026102.acquisition.index.json.gz", false},
		{L"202610260.acquisition.manifest.json", L"202610260.acquisition.index.json.gz", false},
		{L"2026102６.acquisition.manifest.json", L"2026102６.acquisition.index.json.gz", false},
		{L"20261026.acquisition.manifest.json", L"20261026.acquisition.index.json", false},
		{L"unknown-0000000000000009.manifest.json", L"unknown-0000000000000009.index.json.gz",
		 false},
		{L"Candidate-publication-0000000000000009.manifest.json",
		 L"Candidate-publication-0000000000000009.index.json.gz", false},
		{L"arbitrary.manifest.json", L"arbitrary.index.json.gz",
		 false}} ;														// 元失敗の正規candidateを含む有限25caseだけです
	const auto pairFirst	= context.assertionCount() ;				// 旧HTTP分母と分けた名前検査件数です
	const auto pairFailures = context.failureCount() ;					// このgroupの開始失敗数です
	const std::filesystem::path pairRoot{L"synthetic-protected-job"} ;	// Fileを作らない人工親です
	// 固定25caseを同じ非I/O製品関数へ順番に渡します
	for( const auto &pair : pairs) {
		DRIVERCRATE_EXPECT( context,
						   publicIndexReadbackArtifactPair( pairRoot / pair.envelope,
														   pairRoot / pair.gzip) == pair.accepted) ;
	}

	DRIVERCRATE_EXPECT(
		context, !publicIndexReadbackArtifactPair( pairRoot / pairs[2U].envelope,
												  pairRoot / L"different-parent" / pairs[2U].gzip)) ;
	std::cout << "Public readback canonical pair assertions: "
			  << context.assertionCount() - pairFirst
			  << ", failures: " << context.failureCount() - pairFailures << '\n' ;
	runCacheReuseFixtures( context, key, trust) ;
	runIndependentExpiryFixtures( context, key, trust) ;
}
} // namespace drivercrate::test
