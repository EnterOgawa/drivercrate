//------------------------------------------------------------------------------
/**
 * @file collector_inspection_acquisition_tests.cpp
 * @brief 外部台帳の一回収集取得scopeを完全非通信で検証する独立試験
 * @version 01.16.01
 * @date 2026/10/06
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/06  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/10/24  必須解析に合わせ試験の所有・型・失敗制御を明示
 * Ver.01.01.00 Shunji Ogawa  2026/11/04  定義候補の実metadata再確認と単一GUID拘束を追加
 * Ver.01.01.01 Shunji Ogawa  2026/11/09  timeout/取消code期待のNativeError型だけを明示
 * Ver.01.01.02 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.01.03 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.00 Shunji Ogawa  2026/11/17  実acquireDefinitionのServer条件を全fakeで確認するsourceを追加
 * Ver.01.03.00 Shunji Ogawa  2026/11/17  私有試験へ失敗位置と初回数値診断を追加
 * Ver.01.04.00 Shunji Ogawa  2026/11/19  明示された保存原応答の宛先と順序を照合
 * Ver.01.05.00 Shunji Ogawa  2026/11/20  Server 24H2製品欄の取得前照合と配布票への進行を回帰
 * Ver.01.05.01 Shunji Ogawa  2026/11/21  媒体型ヘッダーの列挙位置を試験表へ反映
 * Ver.01.06.00 Shunji Ogawa  2026/11/21  Server 21H2の可視欄と対象OSを選択と取得前で照合
 * Ver.01.07.00 Shunji Ogawa  2026/11/22  Server 21H2の二用途の併記と別製品混在を対照
 * Ver.01.08.00 Shunji Ogawa  2026/11/23  公式EXEの一回転送と拒否時の実要求数を検査
 * Ver.01.09.00 Shunji Ogawa  2026/11/23  収集の元転送にある経過済みと未到来の待機を対照
 * Ver.01.10.00 Shunji Ogawa  2026/11/23  元301の重複ヘッダーと送信直前の失効を対照
 * Ver.01.11.00 Shunji Ogawa  2026/11/23  元Retry-AfterのUTC下限と要確認を回帰
 * Ver.01.12.00 Shunji Ogawa  2026/11/24  WCH固定APIの送信・転送拒否と本文境界を回帰
 * Ver.01.13.00 Shunji Ogawa  2026/11/27  AMD公式製品ページの参照元と転送拒否を検証
 * Ver.01.14.00 Shunji Ogawa  2026/11/29  ASUS機種別の公式JSON取得と応答境界を検証
 * Ver.01.14.01 Shunji Ogawa  2026/12/22  収集HTMLの媒体型と受信待ちをJSON・配布から区別して検証
 * Ver.01.15.00 Shunji Ogawa  2026/12/23  収集HTMLと転送先の短い受信上限を検証
 * Ver.01.16.00 Shunji Ogawa  2026/12/23  探索の全待機上限と配布物の受信上限を個別に検証
 * Ver.01.16.01 Shunji Ogawa  2026/12/25  Catalogの大小文字差と別製品の以降表記を取得前に区別
 * </pre>
 *
 * @note 全HTTP／DNSをfixtureへ置換し、実network・導入・Taskを使用しない
 * @see docs/adr/0280-collector-scoped-inspection-acquisition.md
 */
//------------------------------------------------------------------------------
#include "platform/asus_catalog_parser.h"
#include "platform/collector_inspection_acquisition.h"
#include "platform/collector_definition_request.h"
#include "platform/official_download_workspace.h"
#include "platform/official_http_client.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <optional>
#include <objbase.h>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace {
/** @brief 一hopの架空応答 */
struct Response {
	/// 収集メタデータまたは検査payloadの本文
	std::string					body ;
	/// 受信headerのstatus
	DWORD						status{200U} ;
	/// 本文の媒体型と任意のcharset
	std::wstring				mime{L"text/html; charset=utf-8"} ;
	/// Redirect応答が宣言する元Location
	std::optional<std::wstring> location ;
	/// 原応答に送信待機を宣言する場合のRetry-After
	std::optional<std::wstring> retryAfter ;
	/// 同じ応答に追加する二行目のLocation
	std::optional<std::wstring> additionalLocation ;
	/// 同じ応答に追加する二行目のRetry-After
	std::optional<std::wstring> additionalRetryAfter ;
} ;
/** @brief 同期HTTP表を全部置換する一fixture */
struct Fixture {
	/// 同caseの有限な送信順応答
	std::vector<Response>							   responses ;
	/// 完了した送信回数。未送信0
	std::size_t										   sends{} ;
	/// fake request生成で観測したCatalog検索endpoint回数です
	std::size_t										   catalogSearchRequests{} ;
	/// fake request生成で観測した同update details endpoint回数です
	std::size_t										   catalogDetailsRequests{} ;
	/// fake request生成で観測したDownloadDialog endpoint回数です
	std::size_t										   catalogDialogRequests{} ;
	/// fake request生成で観測した当該架空CAB pathの回数です
	std::size_t										   fixtureCabRequests{} ;
	/// 現本文の読取byte位置
	std::size_t										   offset{} ;
	/// 作成したfake handle数
	std::size_t										   opened{} ;
	/// 全fake handleの解放数
	std::size_t										   closed{} ;
	/// 全resolver呼出し数
	std::size_t										   dns{} ;
	/// trueなら一宛先をprivateにする
	bool											   privateAddress{} ;
	/// trueなら二回目以降のpayload DNSだけprivateにする
	bool											   privatePayload{} ;
	/// trueなら本文途中でReadDataを失敗させる
	bool											   failRead{} ;
	/// 安全なtimeout・cookie・credential条件が維持された場合true
	bool											   safe{true} ;
	/// 各sessionで設定した受信待ちの上限をミリ秒で記録する
	std::vector<int>								   receiveMillis ;
	/// 各GETの固定AcceptでHTMLを優先した場合にtrue
	std::vector<bool>								   prefersHtml ;
	/// 閉model protocolだけがPOSTを使用します
	bool											   model{} ;
	/// 元ページを参照元にするAMDの正規配布だけが保持する期待値
	std::wstring_view								   amdProductReferer{} ;
	/// 同processの偽UTC秒です
	std::uint64_t									   now{1000U} ;
	/// DNS待機中に失効させる解決番号。0なら時計を変更しない
	std::size_t										   expireOnDns{} ;
	/// POST応答後に時計を後退させます
	bool											   rollbackAfterPost{} ;
	/// 非秘密のverb列。秘密queryは保持しません
	std::vector<std::wstring>						   methods ;
	/// 宛先照合を指定した試験で使う、応答順のHTTPS hostとpath
	std::vector<std::pair<std::wstring, std::wstring>> expectedDestinations ;
	/// 指定時だけWinHTTP sessionの共通製品識別子とproxy設定を検査する
	std::wstring_view								   expectedUserAgent ;
	/// 同じ検査で自動転送無効を確認した設定回数
	std::size_t										   redirectPolicyChecks{} ;
	/// 三番目の解決先だけをprivateにする転送試験です
	bool											   privateRedirectDestination{} ;
} ;
thread_local Fixture *fixture{} ;	// 同期試験scopeだけの非所有参照
std::size_t			  checks{} ;	// 独立した有限assertion数

//------------------------------------------------------------------------------
/**
 * @brief 失敗時は私有試験の呼出位置と固定codeだけを診断する
 * @param[in] condition 個別の期待条件
 * @param[in] location 同期待式のfile/lineです。失敗時だけ私有試験出力へ保存します
 * @throws std::runtime_error 元の固定失敗codeです。counter/条件/例外を変更しません
 */
//------------------------------------------------------------------------------
void check( bool condition, const std::source_location location = std::source_location::current())
{
	++checks ;
	// 元入力やURLを診断へ含めない
	if( !condition) {
		// 同一の失敗条件だけへ私有callsiteを付け、元throwとcounterを維持します
		std::printf( "COLLECTOR_INSPECTION_CHECK_FAILED file=%s line=%u check=%zu\n",
					location.file_name(), static_cast<unsigned>( location.line()), checks) ;
		throw std::runtime_error( "COLLECTOR_INSPECTION_CHECK") ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 全WinHTTP／DNS関数を架空表へ置換する
 * @return Native呼出しへfallbackしない完全表
 */
//------------------------------------------------------------------------------
drivercrate::OfficialHttpTransport transport()
{
	drivercrate::OfficialHttpTransport api ;	// 下の全関数で上書きする所有表
	api.open = []( LPCWSTR userAgent, DWORD access, LPCWSTR proxy, LPCWSTR bypass,
				  DWORD flags) -> HINTERNET {
		// 固定一覧は共通製品識別子とWindows既定proxyを同じsessionで使う
		if( !fixture->expectedUserAgent.empty()) {
			fixture->safe &= userAgent != nullptr && fixture->expectedUserAgent == userAgent &&
							 access == WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY && proxy == nullptr &&
							 bypass == nullptr && flags == 0U ;
		}

		++fixture->opened ;
		return fixture ;
	} ;
	api.connect = []( HINTERNET, LPCWSTR host, INTERNET_PORT port, DWORD) -> HINTERNET {
		// 保存再生では要求順に元のHTTPS宛先を確認する
		if( !fixture->expectedDestinations.empty()) {
			fixture->safe &= fixture->sends < fixture->expectedDestinations.size() &&
							 host != nullptr &&
							 fixture->expectedDestinations[fixture->sends].first == host &&
							 port == INTERNET_DEFAULT_HTTPS_PORT ;
		}

		++fixture->opened ;
		return fixture ;
	} ;
	api.openRequest = []( HINTERNET, LPCWSTR verb, LPCWSTR path, LPCWSTR, LPCWSTR referer, LPCWSTR *,
						 DWORD flags) -> HINTERNET {
		const std::wstring_view requestPath{	// 借用比較だけでqueryを保存しません
											path == nullptr ? L"" : path} ;
		// 保存再生のパスとHTTPSフラグを同じ要求番号で確認する
		if( !fixture->expectedDestinations.empty()) {
			fixture->safe &= fixture->sends < fixture->expectedDestinations.size() &&
							 fixture->expectedDestinations[fixture->sends].second == requestPath &&
							 (flags & WINHTTP_FLAG_SECURE) != 0U ;
		}

		fixture->catalogSearchRequests += requestPath.starts_with( L"/Search.aspx?") ? 1U : 0U ;
		fixture->catalogDetailsRequests +=
			requestPath.starts_with( L"/ScopedViewInline.aspx?") ? 1U : 0U ;
		fixture->catalogDialogRequests +=
			requestPath.starts_with( L"/DownloadDialog.aspx?") ? 1U : 0U ;
		fixture->fixtureCabRequests += requestPath == L"/driver.cab" ? 1U : 0U ;
		fixture->safe &= std::wstring_view( verb) == L"GET" ||
						 (fixture->model && std::wstring_view( verb) == L"POST") ;
		fixture->methods.emplace_back( verb) ;
		const std::wstring_view sentReferer =
			referer ? referer : L"" ;	// 参照元なしを比較用の空文字に揃えます
		const auto expectedReferer = std::wstring_view( verb) == L"POST"
										 ? std::wstring_view{L"https://www.asus.com/"}
									 : requestPath == L"/drivers/fixture-radeon.exe"
										 ? fixture->amdProductReferer
										 : std::wstring_view{} ;	// 同配布だけに参照元を認めます
		fixture->safe &= sentReferer == expectedReferer ;
		++fixture->opened ;
		return fixture ;
	} ;
	api.setTimeouts = []( HINTERNET, int resolve, int connect, int send, int receive) -> BOOL {
		fixture->receiveMillis.push_back( receive) ;
		// 収集ページとAPIで受信前の各段階にも上限を適用する
		if( receive == 5'000) {
			fixture->safe &= resolve == 5'000 && connect == 5'000 && send == 5'000 ;
		}

		fixture->safe &= resolve > 0 && connect > 0 && send > 0 && receive > 0 ;
		return TRUE ;
	} ;
	api.setOption = []( HINTERNET, DWORD option, LPVOID value, DWORD size) -> BOOL {
		// 誤ったoption bufferは試験失敗として記録し、無効なDWORDを参照しない
		if( value == nullptr || size != sizeof( DWORD)) {
			fixture->safe = false ;
			SetLastError( ERROR_INVALID_PARAMETER) ;
			return FALSE ;
		}

		const auto setting = *static_cast<DWORD *>( value) ;	// 架空optionの有限DWORD
		// 既定資格情報を送る設定を試験でも拒否する
		if( option == WINHTTP_OPTION_AUTOLOGON_POLICY) {
			fixture->safe &= setting == WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH ;
		}

		// 固定一覧の応答はWinHTTP自身にも転送させない
		if( !fixture->expectedUserAgent.empty() && option == WINHTTP_OPTION_REDIRECT_POLICY) {
			fixture->safe &= setting == WINHTTP_OPTION_REDIRECT_POLICY_NEVER ;
			++fixture->redirectPolicyChecks ;
		}

		// Cookieの自動処理を両HTTPで無効化する
		if( option == WINHTTP_OPTION_DISABLE_FEATURE) {
			fixture->safe &= (setting & WINHTTP_DISABLE_COOKIES) != 0U ;
		}

		return TRUE ;
	} ;
	api.addHeaders = []( HINTERNET, LPCWSTR text, DWORD size, DWORD) -> BOOL {
		const std::wstring_view value( text, size) ;	// 共通HTTPが設定する非秘密headerだけ
		// 共通の再検証要求と媒体型指定を区別して記録する
		if( value.starts_with( L"Accept: ")) {
			fixture->prefersHtml.push_back( value == L"Accept: text/html, */*;q=0.5\r\n") ;
		}

		fixture->safe &=
			value.starts_with( L"Accept: ") || value == L"Cache-Control: no-cache\r\n" ||
			(fixture->model &&
			 value == L"Content-Type: application/json\r\nOrigin: https://www.asus.com\r\n") ;
		return TRUE ;
	} ;
	api.sendRequest = []( HINTERNET, LPCWSTR headers, DWORD headerLength, LPVOID data,
						 DWORD dataLength, DWORD totalLength, DWORD_PTR context) -> BOOL {
		// 固定一覧のGETへ本文や任意headerを添えない
		if( !fixture->expectedUserAgent.empty()) {
			fixture->safe &= headers == nullptr && headerLength == 0U && data == nullptr &&
							 dataLength == 0U && totalLength == 0U && context == 0U ;
		}

		// 用意した二応答を超える再送を拒否する
		if( fixture->sends >= fixture->responses.size()) {
			SetLastError( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
			return FALSE ;
		}

		++fixture->sends ;
		fixture->offset = 0U ;
		return TRUE ;
	} ;
	api.receiveResponse = []( HINTERNET, LPVOID) -> BOOL {
		// 元発行時刻より前へ戻す故障を同POST応答へ注入します
		if( fixture->rollbackAfterPost && fixture->sends == 2U) {
			fixture->now = 999U ;
		}

		return TRUE ;
	} ;
	api.queryHeaders = []( HINTERNET, DWORD info, LPCWSTR, LPVOID output, LPDWORD size,
						  LPDWORD index) -> BOOL {
		const auto &response = fixture->responses.at( fixture->sends - 1U) ;	// 現hopの不変応答
		// Statusだけは数値として返す
		if( info == (WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER)) {
			*static_cast<DWORD *>( output) = response.status ;
			*size						  = sizeof( DWORD) ;
			return TRUE ;
		}

		std::wstring text ;	// 元fixture以外のheaderを合成しない
		// HTML MIMEの二段照会を再現する
		if( info == WINHTTP_QUERY_CONTENT_TYPE) {
			// 試験表に同名の追加行は含まれない
			if( index != nullptr && *index != 0U) {
				SetLastError( ERROR_WINHTTP_HEADER_NOT_FOUND) ;
				return FALSE ;
			}

			text = response.mime ;
		}
		// 同じ本文の完全な実byte数だけを宣言する
		else if( info == WINHTTP_QUERY_CONTENT_LENGTH) {
			text = std::to_wstring( response.body.size()) ;
		}
		// 明示redirect以外にLocationを付与しない
		else if( info == WINHTTP_QUERY_LOCATION && response.location) {
			// 二行目がある場合は元の順序で各値を返す
			if( index != nullptr && *index >= (response.additionalLocation ? 2U : 1U)) {
				SetLastError( ERROR_WINHTTP_HEADER_NOT_FOUND) ;
				return FALSE ;
			}

			text = index != nullptr && *index == 1U ? *response.additionalLocation
													: *response.location ;
		}
		// 同じ元応答にある待機だけを返す
		else if( info == WINHTTP_QUERY_RETRY_AFTER && response.retryAfter &&
				(index == nullptr || *index < (response.additionalRetryAfter ? 2U : 1U))) {
			text = index != nullptr && *index == 1U ? *response.additionalRetryAfter
													: *response.retryAfter ;
		} else {
			SetLastError( ERROR_WINHTTP_HEADER_NOT_FOUND) ;
			return FALSE ;
		}

		const auto required =
			// 有限header量
			static_cast<DWORD>( (text.size() + 1U) * sizeof( wchar_t)) ;
		// WinHTTPの第一段または容量不足を同じerrorで再現する
		if( output == nullptr || *size < required) {
			*size = required ;
			SetLastError( ERROR_INSUFFICIENT_BUFFER) ;
			return FALSE ;
		}

		std::memcpy( output, text.c_str(), required) ;
		*size = required - sizeof( wchar_t) ;
		// サイズ照会では消費せず、本照会に成功した同名headerの一行だけを進める
		if( index != nullptr &&
		   (info == WINHTTP_QUERY_CONTENT_TYPE || info == WINHTTP_QUERY_LOCATION ||
			info == WINHTTP_QUERY_RETRY_AFTER)) {
			++*index ;
		}

		return TRUE ;
	} ;
	api.queryAvailable = []( HINTERNET, LPDWORD size) -> BOOL {
		*size = static_cast<DWORD>( fixture->responses.at( fixture->sends - 1U).body.size() -
								   fixture->offset) ;
		return TRUE ;
	} ;
	api.readData = []( HINTERNET, LPVOID output, DWORD requested, LPDWORD size) -> BOOL {
		// 途中故障を完全取得へ昇格させない
		if( fixture->failRead) {
			SetLastError( ERROR_WINHTTP_CONNECTION_ERROR) ;
			return FALSE ;
		}

		const auto &body = fixture->responses.at( fixture->sends - 1U).body ;	// 現本文
		const auto	bytes =
			std::min<std::size_t>( requested, body.size() - fixture->offset) ;	// 上限内copy量
		std::memcpy( output, body.data() + fixture->offset, bytes) ;
		fixture->offset += bytes ;
		*size = static_cast<DWORD>( bytes) ;
		return TRUE ;
	} ;
	api.closeHandle = []( HINTERNET) -> BOOL {
		++fixture->closed ;
		return TRUE ;
	} ;
	api.resolveDestination =
		[]( std::wstring_view, std::vector<drivercrate::OfficialResolvedNetworkAddress> &addresses) {
			++fixture->dns ;
			// 指定された解決の待機中だけ元期限を尽かせる
			if( fixture->dns == fixture->expireOnDns) {
				fixture->now = 2000U ;
			}

			drivercrate::OfficialResolvedNetworkAddress address ;	// 架空IPv4一件
			address.bytes[0] =
				(fixture->privateAddress || (fixture->privatePayload && fixture->dns >= 2U) ||
				 (fixture->privateRedirectDestination && fixture->dns == 3U))
					? std::byte{10U}
					: std::byte{8U} ;
			address.bytes[1] = std::byte{8U} ;
			address.bytes[2] = std::byte{8U} ;
			address.bytes[3] = std::byte{8U} ;
			addresses		 = {address} ;
			return drivercrate::NativeError{} ;
		} ;
	api.utcNow = []() { return fixture->now ; } ;
	return api ;
}

/** @brief 実回線APIを使用しない試験cost */
class Cost final : public drivercrate::IOfficialNetworkCostReader {
public:
	/// 今回のfixture区分
	drivercrate::OfficialNetworkCostKind value{drivercrate::OfficialNetworkCostKind::UNRESTRICTED} ;
	/**
	 * @brief 不変区分を返す
	 * @param[out] output 試験区分
	 * @return 成功0
	 */
	drivercrate::NativeError read( drivercrate::OfficialNetworkCostKind &output) noexcept override
	{
		output = value ;
		return 0 ;
	}
} ;

//------------------------------------------------------------------------------
/**
 * @brief 正例と拒否例を有限に実行する
 */
//------------------------------------------------------------------------------
void run()
{
	{
		Fixture state ;	// Backendの誤buffer拒否だけを独立して観測する
		fixture			 = &state ;
		const auto api	 = transport() ;							// 実WinHTTPへ接続しない完全表
		DWORD	   value = WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH ;	// ゼロ長とnullを有効値から分ける
		check( api.setOption( nullptr, WINHTTP_OPTION_AUTOLOGON_POLICY, nullptr, sizeof( value)) ==
				  FALSE &&
			  GetLastError() == ERROR_INVALID_PARAMETER && !state.safe) ;
		state.safe = true ;
		check( api.setOption( nullptr, WINHTTP_OPTION_AUTOLOGON_POLICY, &value, 0U) == FALSE &&
			  GetLastError() == ERROR_INVALID_PARAMETER && !state.safe) ;
		state.safe = true ;
		check( api.setOption( nullptr, WINHTTP_OPTION_AUTOLOGON_POLICY, &value, sizeof( value)) !=
				  FALSE &&
			  state.safe) ;
		fixture = nullptr ;
	}

	const drivercrate::CollectorInspectionSource source{
		L"https://maker.vendor.test/driver.html", L"maker.vendor.test",
		L"https://cdn.vendor.test/driver.zip", L"cdn.vendor.test",
		L"https://cdn.vendor.test/driver.zip"} ;	// 手動台帳の架空scope
	check( drivercrate::validateCollectorInspectionSource( source)) ;
	const std::wstring anchor = L"<a href=\"" + source.href + L"\">driver</a>" ;	// 唯一の配布anchor
	check( drivercrate::verifyCollectorInspectionLink( anchor, source)) ;
	// 非表示・非anchor・曖昧・引用符内のlinkは根拠にしない
	for( const auto &html :
		{L"<!--" + anchor + L"-->", L"<script>" + anchor + L"</script>",
		 L"<style>" + anchor + L"</style>", L"<template>" + anchor + L"</template>",
		 L"<noscript>" + anchor + L"</noscript>", L"<textarea>" + anchor + L"</textarea>",
		 anchor + anchor, L"<div title='" + anchor + L"'>x</div>",
		 L"<a HREF=\"bad\" href=\"" + source.href + L"\">x</a>",
		 L"<script\t>" + anchor + L"</script>", L"<script/>" + anchor + L"</script>",
		 L"<plaintext>" + anchor, L"<a data-x=' href=\"" + source.href + L"\"'>x</a>"}) {
		check( !drivercrate::verifyCollectorInspectionLink( html, source)) ;
	}

	check( drivercrate::verifyCollectorInspectionLink( L"<script>x</script>" + anchor, source)) ;
	// URL、host、解決、同意queryの不正形を非通信で拒否する
	for( std::size_t index = 0U; index < 5U; ++index) {
		auto invalid = source ;	// 正例から一条件だけ変更する
		// 個別入力項目の拒否を独立に確認する
		switch( index) {
			case 0U:	// 異なるhost名を許可しない
				invalid.payloadHost = L"other.vendor.test" ;
				break ;

			case 1U:	// Queryを導線へ取り込まない
				invalid.payloadUrl += L"?key=x" ;
				break ;

			case 2U:	// 相対schemeの補完をしない
				invalid.href = L"//cdn.vendor.test/driver.zip" ;
				break ;

			case 3U:	// Suffix allowlistを許可しない
				invalid.rootHost = L".vendor.test" ;
				break ;

			default:	// 別payloadへ取得を転用しない
				invalid.href = L"/other.zip" ;
				break ;
		}

		check( !drivercrate::validateCollectorInspectionSource( invalid)) ;
	}

	// 実ファイルの共通取得・証拠発行をHTTPだけfakeにして確認する
	for( std::size_t index = 0U; index < 18U; ++index) {
		Fixture state{{Response{"<a href=\"https://cdn.vendor.test/driver.zip\">driver</a>"},
					   Response{"abc"}}} ;	// 二応答
		fixture = &state ;
		Cost cost ;											// 下記拒否case以外はunrestricted
		auto scope = source ;								// 各fixtureの定義。成功値・認証は含めない
		drivercrate::OfficialAcquisitionSession session ;	// 生存issuerの所有
		drivercrate::OfficialDownloadWorkspace	workspace ;	// 試験fileだけを回収する
		check( session.initialize( 6410U, {33554432U, 33554432U, 33554432U, 0U, 1U, 1U}) == 0) ;
		check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, 6410U) == 0) ;
		// 起点不一致・回線・private・MIME・途中故障を個別に注入する
		switch( index) {
			case 1U:	// 起点link欠落を本体不適合へ変換しない
				state.responses[0].body = "<a href=\"other.zip\">other</a>" ;
				break ;

			case 2U:	// 回線同意を合成しない
				cost.value = drivercrate::OfficialNetworkCostKind::RESTRICTED ;
				break ;

			case 3U:	// HTTP前に全private宛先を拒否する
				state.privateAddress = true ;
				break ;

			case 4U:	// HTML以外の起点はparserへ渡さない
				state.responses[0].mime = L"application/octet-stream" ;
				break ;

			case 5U:	// 元HTTP故障を成功へ補完しない
				state.failRead = true ;
				break ;

			case 6U:	// 304を実本文取得として扱わない
				state.responses[0].status = 304U ;
				break ;

			case 7U:	// 同一origin redirect後も絶対hrefは有効
				state.responses.insert(
					state.responses.begin(),
					Response{"", 302U, L"text/html", L"https://maker.vendor.test/renamed.html"}) ;
				break ;

			case 8U:	// Rootの別origin redirectを拒否する
				state.responses[0].status	= 302U ;
				state.responses[0].location = L"https://foreign.vendor.test/page.html" ;
				break ;

			case 9U:	// 不明回線を自動承認しない
				cost.value = drivercrate::OfficialNetworkCostKind::UNKNOWN ;
				break ;

			case 10U:	// 別sessionを起点GET前に拒否する
				break ;

			case 11U:	// 相対hrefをredirect前baseで誤認しない
				scope.payloadUrl		= L"https://maker.vendor.test/driver.zip" ;
				scope.payloadHost		= scope.rootHost ;
				scope.href				= L"driver.zip" ;
				state.responses[0].body = "<a href=\"driver.zip\">driver</a>" ;
				state.responses.insert(
					state.responses.begin(),
					Response{"", 302U, L"text/html", L"https://maker.vendor.test/new/page.html"}) ;
				break ;

			case 12U:	// Root成功後のprivate payload DNSを拒否する
				state.privatePayload = true ;
				break ;

			case 13U:	// Payloadの別origin redirectを追跡しない
				state.responses[1].status	= 302U ;
				state.responses[1].location = L"https://foreign.vendor.test/driver.zip" ;
				break ;

			case 14U:	// 不完全I/O表をnativeで補完しない
				break ;

			case 15U:	// Charset省略のHTMLも同じ厳密UTF-8復号を通す
				state.responses[0].mime = L"text/html" ;
				break ;

			case 16U:	// 省略許可を任意MIMEへ広げない
				state.responses[0].mime = L"text/plain" ;
				break ;

			case 17U:	// Header省略時も非UTF-8 byteを拒否する
				state.responses[0].mime = L"text/html" ;
				state.responses[0].body = std::string( 1U, static_cast<char>( 0xff)) ;
				break ;

			default:	// 同じ二GET・一scopeの正例
				break ;
		}

		auto api = transport() ;	// 全fake表。欠損caseだけ一要素を落とす
		// 欠損constructor表からnativeへfallbackしない
		if( index == 14U) {
			api.open = nullptr ;
		}

		drivercrate::CollectorInspectionAcquisition adapter( std::move( api)) ;	// 全非通信
		drivercrate::OfficialAcquisitionResult		result ;					// 成功／拒否を分離する
		const auto									error =
			// 一回試行
			adapter.acquire( index == 10U ? 6411U : 6410U, scope, session, workspace, cost, {},
							result) ;
		check( (error == 0) == (index == 0U || index == 7U || index == 15U)) ;
		check( adapter.sourceVerified() == (index == 0U || index == 7U || index == 15U)) ;
		check( state.safe && state.closed == state.opened) ;
		drivercrate::OfficialAcquiredFileEvidence evidence ;	// 公開boolからは作らない
		check( (session.bindAcquiredFile( workspace, result.acquisitionId, evidence) == 0) ==
			  (index == 0U || index == 7U || index == 15U)) ;
		const auto sends = state.sends ;	// 同adapter再使用後の不変送信数
		check( adapter.acquire( 6410U, source, session, workspace, cost, {}, result) != 0) ;
		check( state.sends == sends) ;
		check( index != 2U || (sends == 0U && state.dns == 0U)) ;
		check( index != 3U || sends == 0U) ;
	}

	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief AMD公式製品ページを同じ配布の初回GETだけに結ぶことを確認する
 */
//------------------------------------------------------------------------------
void runAmdProductReferer()
{
	using drivercrate::NativeError ;
	const drivercrate::CollectorInspectionSource source{
		L"https://www.amd.com/en/support/downloads/drivers.html/graphics/fixture-radeon.html",
		L"www.amd.com", L"https://drivers.amd.com/drivers/fixture-radeon.exe", L"drivers.amd.com",
		L"https://drivers.amd.com/drivers/fixture-radeon.exe"} ;	// 単一の架空掲載と配布です
	constexpr auto page =
		"<a href=\"https://drivers.amd.com/drivers/fixture-radeon.exe\">driver</a>" ;	// 元掲載の応答
	const std::array expectedErrors{NativeError{0},
									NativeError{HRESULT_FROM_WIN32( ERROR_WINHTTP_REDIRECT_FAILED)},
									NativeError{E_ACCESSDENIED},
									NativeError{HRESULT_FROM_WIN32( ERROR_NOT_FOUND)}} ;	// 元拒否です
	// 成功・配布転送・元ページ転送・掲載なしで、その場までに許せる送信だけを数えます
	for( std::size_t index = 0U; index < expectedErrors.size(); ++index) {
		Fixture state ;	// 同試験だけの完全な通信応答です
		state.responses			= {{page}, {"abc", 200U, L"application/octet-stream"}} ;
		state.amdProductReferer = source.rootUrl ;
		// 最初の配布GETの後、同じCDN内でも別ファイルを要求しません
		if( index == 1U) {
			state.responses[1] = {"", 302U, L"text/html",
								  L"https://drivers.amd.com/drivers/other.exe"} ;
		}
		// Listingが別の製品ページにあった場合、最初のページを参照元にして送信しません
		else if( index == 2U) {
			state.responses[1] = {page} ;
			state.responses[0] = {
				"", 302U, L"text/html",
				L"https://www.amd.com/en/support/downloads/drivers.html/graphics/other.html"} ;
		}
		// 正規の参照元の形だけでは配布権限を発行しません
		else if( index == 3U) {
			state.responses[0].body = "<html>No link</html>" ;
		}

		fixture											  = &state ;
		constexpr drivercrate::ScanSessionId	sessionId = 6412U ;	// 同一回の保護取得範囲
		Cost									cost ;				// 従量制なしを返す架空環境です
		drivercrate::OfficialAcquisitionSession session ;			// 元取得の有限予算と証拠です
		drivercrate::OfficialDownloadWorkspace	workspace ;			// 各回の試験ファイルだけを所有します
		check( session.initialize( sessionId, {1024U, 1024U, 1024U, 0U, 1U, 1U}) == 0) ;
		check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, sessionId) == 0) ;
		drivercrate::CollectorInspectionAcquisition adapter( transport()) ;	// 全HTTPを置換します
		drivercrate::OfficialAcquisitionResult		result ;				// 元配布の実保存と拒否を区別します
		check( adapter.acquire( sessionId, source, session, workspace, cost, {}, result, 1024U) ==
			  expectedErrors[index]) ;
		check( state.safe && state.closed == state.opened && state.sends == (index == 3U ? 1U : 2U)) ;
		// 転送先のページでも同じ設定とし、配布へHTML設定を引き継がない
		check( state.receiveMillis.size() == state.sends && state.prefersHtml.size() == state.sends) ;
		// この試験で実際に送信した全hopの用途を照合する
		for( std::size_t hop = 0U; hop < state.sends; ++hop) {
			const bool pageRequest = hop == 0U || index == 2U ;	// 元ページまたは転送先ページ
			check( state.receiveMillis.at( hop) == (pageRequest ? 5'000 : 60'000) &&
				  state.prefersHtml.at( hop) == pageRequest) ;
		}

		check( adapter.payloadTransfer().attemptedRequests() == (index < 2U ? 1U : 0U)) ;
		fixture = nullptr ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 定義選択を実native I/Oへ再結合し、同processの取得証拠だけを発行します
 */
//------------------------------------------------------------------------------
void runDefinitions()
{
	constexpr std::wstring_view guid = L"12345678-1234-1234-1234-123456789abc" ;	// 架空公開GUIDです
	const std::wstring			dialog =
		L"https://www.catalog.update.microsoft.com/DownloadDialog.aspx?updateIDs="
		L"%5B%7B%22size%22%3A0%2C%22languages%22%3A%22%22%2C%22uidInfo%22%3A%22" +
		std::wstring( guid) + L"%22%2C%22updateID%22%3A%22" + std::wstring( guid) +
		L"%22%7D%5D" ;	// 同一GUID一件の独立期待です
	// 四fixtureはPUBLIC成功/偽anchor拒否/Catalog成功/混合GUID拒否です
	for( std::size_t index = 0U; index < 5U; ++index) {
		Fixture state ;	// このcaseだけが所有する全fake I/Oです
		fixture = &state ;
		drivercrate::CollectorDefinitionRequest definition ;	// 未認証選択に成功値はありません
		definition.maximumBytes = 2ULL * 1024ULL * 1024ULL * 1024ULL ;
		definition.source		= {L"https://maker.vendor.test/drivers", L"maker.vendor.test",
								   L"https://cdn.vendor.test/driver.zip", L"cdn.vendor.test",
								   L"https://cdn.vendor.test/driver.zip"} ;
		state.responses = {Response{"<a href=\"https://cdn.vendor.test/driver.zip\">current</a>"},
						   Response{"abc"}} ;
		// 公開v queryを除去せず原anchorと同じURLへ結びます
		if( index == 4U) {
			definition.source.href += L"?v=ab12CD" ;
			definition.source.payloadUrl = definition.source.href ;
			state.responses[0].body =
				"<a href=\"https://cdn.vendor.test/driver.zip?v=ab12CD\">current</a>" ;
		}

		// 取得metadataが選択と異なれば、その成功bool等を渡す余地はありません
		if( index == 1U) {
			state.responses[0].body = "<a href=\"https://cdn.vendor.test/other.zip\">other</a>" ;
		}

		// Catalogは同検索/details/dialogの三原応答をfakeで渡します
		if( index == 2U || index == 3U) {
			definition.protocol		   = drivercrate::CollectorDefinitionProtocol::CATALOG_SEARCH ;
			definition.source		   = {L"https://www.catalog.update.microsoft.com/",
										  L"www.catalog.update.microsoft.com",
										  L"https://cdn.vendor.test/driver.cab", L"cdn.vendor.test",
										  L"https://cdn.vendor.test/driver.cab"} ;
			definition.catalogUpdateId = guid ;
			definition.catalogSearchUrl =
				L"https://www.catalog.update.microsoft.com/Search.aspx?q=Fixture" ;
			definition.catalogDetailsUrl =
				L"https://www.catalog.update.microsoft.com/ScopedViewInline.aspx?updateid=" +
				std::wstring( guid) ;
			definition.catalogDownloadUrl = dialog ;
			definition.publishedSha256 =
				L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ;
			state.responses = {
				Response{"<tr id=\"12345678-1234-1234-1234-123456789abc_R0\">Fixture 2.0.0.0</tr>"},
				Response{"Architecture: AMD64; Windows 10, Vibranium and later"},
				Response{
					"downloadInformation[0].files[0].url = 'https://cdn.vendor.test/driver.cab';\n"
					"downloadInformation[0].files[0].sha256 = 'ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=';"},
				Response{"abc"}} ;
			// 選択GUIDを含むだけの追加queryはmetadata要求前に拒否します
			if( index == 3U) {
				definition.catalogDownloadUrl += L"&other=00000000-0000-0000-0000-000000000000" ;
			}
		}

		Cost cost ;											// 実cost APIへ接続しないunrestricted fixtureです
		drivercrate::OfficialAcquisitionSession session ;	// このcaseの生存issuerです
		drivercrate::OfficialDownloadWorkspace	workspace ;	// 正常fileだけを回収する所有領域です
		check( session.initialize( 6680U, {definition.maximumBytes, definition.maximumBytes,
										 definition.maximumBytes, 0U, 1U, 1U}) == 0) ;
		check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, 6680U) == 0) ;
		drivercrate::CollectorInspectionAcquisition adapter(
			// 全HTTP/DNSをfakeへ固定します
			transport()) ;
		drivercrate::OfficialAcquisitionResult result ;					// 内容検査成功と混同しない取得結果です
		drivercrate::CollectorDefinitionMetadataObservation observed ;	// 同I/Oだけの実数です
		const auto error = adapter.acquireDefinition( 6680U, definition, session, workspace, cost,
													 {}, result, observed) ;	// 一回試行です
		const bool success =
			// 拒否fixtureはpayload未取得です
			index == 0U || index == 2U || index == 4U ;
		check( (error == 0) == success) ;
		check( adapter.sourceVerified() == success) ;
		check( state.safe && state.opened == state.closed) ;
		check( state.sends == (index == 0U || index == 4U ? 2U
							  : index == 1U				 ? 1U
							  : index == 2U				 ? 4U
														 : 0U)) ;
		check( observed.requests == (index == 0U || index == 1U || index == 4U ? 1U
									: index == 2U							  ? 3U
																			  : 0U)) ;
		drivercrate::OfficialAcquiredFileEvidence evidence ;	// JSONから構築しません
		check( (session.bindAcquiredFile( workspace, result.acquisitionId, evidence) == 0) ==
			  success) ;
		const auto sends = state.sends ;	// 再使用後も不変の要求数です
		check( adapter.acquireDefinition( 6680U, definition, session, workspace, cost, {}, result,
										observed) != 0) ;
		check( state.sends == sends) ;
	}

	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元アンカーから同一EXEパスへ一度だけ転送する収集取得を非通信で確認する
 */
//------------------------------------------------------------------------------
void runDefinitionPayloadRedirect()
{
	constexpr std::wstring_view CDN_DESTINATION =
		L"https://cdn.vendor.test/packages/driver.exe" ;	// 許可する元Location
	const std::vector<std::pair<std::wstring, std::wstring>> expectedDestinations{
		{L"maker.vendor.test", L"/drivers"},
		{L"maker.vendor.test", L"/packages/driver.exe"},
		{L"cdn.vendor.test", L"/packages/driver.exe"}} ;	// 同じ三要求だけを許す
	// 同じ正例から独立した失敗を注入し、到達したhopと元結果を確認する
	for( std::size_t index = 0U; index < 26U; ++index) {
		Fixture state ;	// 当該caseだけの送信と受信の観測です
		fixture					   = &state ;
		state.responses			   = {Response{"<a href=\"/packages/driver.exe\">current</a>"},
									  Response{"intermediate body", HTTP_STATUS_MOVED, L"text/html",
									   std::wstring{CDN_DESTINATION}},
									  Response{"abc", HTTP_STATUS_OK, L"application/octet-stream"}} ;
		state.expectedDestinations = expectedDestinations ;
		drivercrate::CollectorDefinitionRequest definition ;	// 公式アンカーに再照合する未認証定義
		definition.maximumBytes = 1024U ;
		definition.source		= {L"https://maker.vendor.test/drivers", L"maker.vendor.test",
								   L"https://maker.vendor.test/packages/driver.exe", L"maker.vendor.test",
								   L"/packages/driver.exe"} ;
		definition.payloadRedirectHost = L"cdn.vendor.test" ;
		std::size_t expectedSends	   = 2U ;	// 大半の拒否はCDNへの要求前に発生する
		// 別origin、URL差分、原待機等の拒否条件を一件ずつ確認する
		switch( index) {
			case 1U:	// 宣言していない配布先へ送らない
				state.responses[1].location = L"https://other.vendor.test/packages/driver.exe" ;
				break ;

			case 2U:	// 宣言済み配布先であっても別パスを拒否する
				state.responses[1].location = L"https://cdn.vendor.test/packages/other.exe" ;
				break ;

			case 3U:	// Query付きLocationへ認証値等を引き継がない
				state.responses[1].location = std::wstring{CDN_DESTINATION} + L"?v=12" ;
				break ;

			case 4U:	// 元URLが直接200を返す場合は当該転送の証拠にしない
				state.responses[1].status = HTTP_STATUS_OK ;
				break ;

			case 5U:	// 転送先が指した二回目のLocationへ進まない
				state.responses[2] = Response{"", HTTP_STATUS_MOVED, L"text/html",
											  L"https://cdn.vendor.test/other.exe"} ;
				expectedSends	   = 3U ;
				break ;

			case 6U:	// 転送先の全DNSを検査し、privateの宛先には送らない
				state.privateRedirectDestination = true ;
				break ;

			case 7U:	// 元301に待機指定がある間は次の送信を開始しない
				state.responses[1].retryAfter = L"120" ;
				break ;

			case 8U:	// 公式アンカーが消えた場合に原配布へ送らない
				state.responses[0].body = "<a href=\"/packages/other.exe\">other</a>" ;
				expectedSends			= 1U ;
				break ;

			case 9U:	// 自身への転送は起点取得前に定義不正とする
				definition.payloadRedirectHost = definition.source.payloadHost ;
				expectedSends				   = 0U ;
				break ;

			case 10U:	// 転送先の元403は転送や成功へ読み替えない
				state.responses[2].status = HTTP_STATUS_FORBIDDEN ;
				expectedSends			  = 3U ;
				break ;

			case 11U:	// 同じLocationが二行ある曖昧応答を拒否する
				state.responses[1].additionalLocation = std::wstring{CDN_DESTINATION} ;
				break ;

			case 12U:	// 転送先のDNS後に取消し、三件目の送信を止める
				break ;

			case 13U:	// Location不在時に定義の予定先へ直接送らない
				state.responses[1].location.reset() ;
				break ;

			case 14U:	// 同じLocationでも301以外の転送方式へ追随しない
				state.responses[1].status = HTTP_STATUS_REDIRECT ;
				break ;

			case 15U:	// 明示0秒は残待機なしとして転送できます
				state.responses[1].retryAfter = L"0" ;
				expectedSends				  = 3U ;
				break ;

			case 16U:	// 時計1000秒より前の日時はすでに経過しています
				state.responses[1].retryAfter = L"Thu, 01 Jan 1970 00:00:01 GMT" ;
				expectedSends				  = 3U ;
				break ;

			case 17U:	// 時計1000秒より後の日時の転送は保留します
				state.responses[1].retryAfter = L"Thu, 01 Jan 1970 00:20:00 GMT" ;
				break ;

			case 18U:	// 空の元指定を欠損扱いしません
				state.responses[1].retryAfter = L"" ;
				break ;

			case 19U:	// 過大な待機を短縮して送信しません
				state.responses[1].retryAfter = L"604801" ;
				break ;

			case 20U:	// 同じ0秒を二行宣言しても単独指定にまとめない
				state.responses[1].retryAfter			= L"0" ;
				state.responses[1].additionalRetryAfter = L"0" ;
				break ;

			case 21U:	// 不明な非空期限を待機なしへ読み替えない
				state.responses[1].retryAfter = L"not-a-date" ;
				break ;

			case 22U:	// 一行目が正しくても別のLocationを併記した応答を拒否する
				state.responses[1].additionalLocation = L"https://cdn.vendor.test/other.exe" ;
				break ;

			case 23U:	// 同じhostとパスでもHTTPSから降格しない
				state.responses[1].location = L"http://cdn.vendor.test/packages/driver.exe" ;
				break ;

			case 24U:	// 二行を連結すれば過去日時になる場合も単独日時として認めない
				state.responses[1].retryAfter			= L"Wed" ;
				state.responses[1].additionalRetryAfter = L" 21 Oct 2015 07:28:00 GMT" ;
				state.now								= 1'500'000'000U ;
				break ;

			case 25U:	// 起点のDNS後に取消し、配布物の最初の送信を止める
				expectedSends = 1U ;
				break ;

			default:	// 元アンカー、単独301、CDNの200の順で保存する
				expectedSends = 3U ;
				break ;
		}

		Cost									cost ;		// 通信費照会も実OSを使用しない
		drivercrate::OfficialAcquisitionSession session ;	// 当該caseだけの封印issuer
		drivercrate::OfficialDownloadWorkspace	workspace ;	// 結果fileの所有領域
		check( session.initialize( 6686U, {1024U, 1024U, 1024U, 0U, 1U, 1U}) == 0) ;
		check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, 6686U) == 0) ;
		drivercrate::CollectorInspectionAcquisition adapter( transport()) ;	// HTTPとDNSを全置換
		drivercrate::OfficialAcquisitionResult		result ;				// 取得した実fileの元結果
		drivercrate::CollectorDefinitionMetadataObservation observed ;		// 公式pageの実観測
		const auto											stop = [&state, index]() {
			 return (index == 12U && state.dns == 3U) || (index == 25U && state.dns == 2U) ;
		} ; // 指定した配布物の起点又は転送先のDNS後にだけ取消す
		const auto error =
			adapter.acquireDefinition( 6686U, definition, session, workspace, cost, stop, result,
									  observed) ;			// 同じアンカーからの一取得です
		const auto &payload = adapter.payloadTransfer() ;	// 転送も含む実送信と終端
		const bool	success =
			// 残待機のない正例だけ成功
			index == 0U || index == 15U || index == 16U ;
		check( (error == 0) == success && adapter.sourceVerified() == success) ;
		check( state.safe && state.sends == expectedSends && state.opened == state.closed) ;
		check( payload.attemptedRequests() == (expectedSends > 0U ? expectedSends - 1U : 0U)) ;
		check( payload.bodyBytesRead() == (success ? 3U : 0U)) ;
		check( payload.completion() ==
			  (success ? drivercrate::CollectorHttpTransferCompletion::COMPLETE
					   : drivercrate::CollectorHttpTransferCompletion::UNKNOWN)) ;
		check( !success || (result.byteCount == 3U && payload.terminalStatus() == 200U)) ;
		check( index != 10U || (static_cast<std::uint32_t>( error) == 0x80190193U &&
							   payload.terminalStatus() == 403U)) ;
		check( index != 12U ||
			  (error == HRESULT_FROM_WIN32( ERROR_CANCELLED) && payload.terminalStatus() == 301U)) ;
		check( index < 20U || index == 25U ||
			  (state.dns == 2U && payload.terminalStatus() == HTTP_STATUS_MOVED)) ;
		check( index != 25U || (state.dns == 2U && error == HRESULT_FROM_WIN32( ERROR_CANCELLED) &&
							   payload.terminalStatus() == 0U)) ;
	}

	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元Retry-AfterからUTC下限を一回だけ確定して保持する処理を確認します
 * @note 受信済みの人工ヘッダーだけを読み、通信やファイルを使いません
 */
//------------------------------------------------------------------------------
void runPayloadWaitObservation()
{
	/** @brief 一回の受信待機観測に対する元値と期待です */
	struct WaitCase {
		/// 元応答の先頭Retry-Afterです。nullは欠損です
		const wchar_t *header ;
		/// 同じ応答の二行目の値です。nullは単独です
		const wchar_t *duplicate ;
		/// 観測できたUTC Unix秒です。0は不明です
		std::uint64_t  now ;
		/// 期待する元応答のUTC下限です
		std::uint64_t  notBefore ;
		/// 同じ時計で求める残り秒数です
		std::uint64_t  remaining ;
		/// 同じ応答の観測で時計を一度読む場合trueです
		bool		   readsClock ;
		/// 解釈不能又は過大で要確認の場合trueです
		bool		   needsReview ;
	} ;
	// 欠損と0、秒と日時、既経過と未到来、異常な時計と重複を独立して照合します
	constexpr WaitCase CASES[]{
		{nullptr, nullptr, 1000U, 0U, 0U, false, false},
		{L"0", nullptr, 1000U, 0U, 0U, false, false},
		{L"45", nullptr, 1000U, 1045U, 45U, true, false},
		{L"Thu, 01 Jan 1970 00:20:00 GMT", nullptr, 1000U, 1200U, 200U, true, false},
		{L"Thu, 01 Jan 1970 00:00:01 GMT", nullptr, 1000U, 1U, 0U, true, false},
		{L"Thu, 01 Jan 1970 00:20:00 GMT", nullptr, 0U, 1200U, 0U, true, true},
		{L"45", nullptr, 0U, 0U, 45U, true, true},
		{L"45", nullptr, (std::numeric_limits<std::uint64_t>::max)() - 1U, 0U, 45U, true, true},
		{L"604801", nullptr, 1000U, 605801U, 604801U, true, true},
		{L"bad", nullptr, 1000U, 0U, 0U, false, true},
		{L"Wed", L" 21 Oct 2015 07:28:00 GMT", 1'500'000'000U, 0U, 0U, false, true},
	} ;
	// 元のヘッダーを各ケースで更新し、後続観測に前の結果を使いません
	for( const auto &testCase : CASES) {
		Fixture state ;	// 一つの受信済み応答だけを借ります
		state.now	= testCase.now ;
		state.sends = 1U ;
		Response response ;	// HTTP本文とURLを持たない人工応答です
		// 欠損と明示値は元応答のまま区別します
		if( testCase.header != nullptr) {
			response.retryAfter = testCase.header ;
		}

		// 二行目の連結から日時を作らないことを確認します
		if( testCase.duplicate != nullptr) {
			response.additionalRetryAfter = testCase.duplicate ;
		}

		state.responses.push_back( std::move( response)) ;
		fixture		 = &state ;
		auto	 api = transport() ;	// 明示のヘッダー表と観測時計だけを使用します
		unsigned clockReads{} ;			// 下限への結合に使った実時計照会を記録します
		api.utcNow = [&state, &clockReads]() {
			++clockReads ;
			return state.now ;
		} ; // 同期照合中だけ同じ人工観測を借用します
		const auto result =
			// 元ヘッダーに対する判定
			drivercrate::readCollectorRedirectWait( nullptr, api) ;
		check( result.notBeforeUtcSeconds == testCase.notBefore &&
			  result.seconds == testCase.remaining && result.needsReview == testCase.needsReview) ;
		check( clockReads == (testCase.readsClock ? 1U : 0U) && state.sends == 1U) ;
		fixture = nullptr ;
	}
}

// 同じ人工GUIDを選択と取得前照合に使う
constexpr std::wstring_view SERVER_CATALOG_FIXTURE_GUID = L"12345678-1234-1234-1234-123456789abc" ;

//------------------------------------------------------------------------------
/**
 * @brief 選択と取得前の両方に同じ原HTMLとOS集合を与える一試験
 */
//------------------------------------------------------------------------------
struct ServerProductCatalogCase {
	/// 固定の診断名
	const char				 *name ;
	/// 同じ収集対象で宣言するOSの集合
	std::vector<std::wstring> systems ;
	/// 同一選択GUIDの応答として渡す人工HTML
	std::string				  details ;
	/// 両経路が配布票へ進む場合true
	bool					  accepted ;
	/// 取得前照合で期待する元拒否コード
	drivercrate::NativeError  rejection{HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED)} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief Serverの製品欄と単独対象を両経路で照合する固定試験を用意する
 * @return 元欄と対象宣言を独立に変えた有限の正負入力
 */
//------------------------------------------------------------------------------
std::vector<ServerProductCatalogCase> serverProductCatalogCases()
{
	const std::vector<std::wstring> server2025{L"WINDOWS_SERVER_2025"} ;	// 別名を許可する単独宣言
	const std::string				server =
		"Windows - Server, version 24H2 and later, Upgrade &amp; Servicing Drivers" ;	// 正規Server製品
	const std::string client =
		"Windows 11 Client S, version 24H2 and later, Upgrade &amp; Servicing Drivers" ;	// 同時期の正規Client S製品
	const std::string fields =
		"<span id='ScopedViewHandler_updateID'>12345678-1234-1234-1234-123456789abc</span>"
		"<span id='ScopedViewHandler_version'>2.0.0.0</span>" ;	// 検索行と同じ更新と版
	const std::string products =
		"<div id='productsDiv'><span id='ScopedViewHandler_labelSupportedProducts_Separator'>"
		"Supported products:</span> " ;	// 正規製品欄の開始
	const std::string architecture =
		"<div id='archDiv'><span id='ScopedViewHandler_labelArchitecture_Separator'>"
		"Architecture:</span> " ;											// 正規architecture欄の開始
	const std::string amd64	 = architecture + "AMD64</div>" ;				// 単独AMD64の正例
	const std::string prefix = fields + amd64 ;								// 同GUIDと可視AMD64に結んだ共通前半
	const std::string full	 = prefix + products + server + "</div>" ;		// 単独Server製品の全文
	const std::vector<std::wstring> server2022{L"WINDOWS_SERVER_2022"} ;	// 21H2に対応する単独宣言
	const std::string				servicing21H2 =
		"Windows - Server, version 21H2 and later, Servicing Drivers" ;	// Intelの同梱原本に対応する公式製品欄
	const std::string full21H2 =
		prefix + products + servicing21H2 + "</div>" ;	// 同UIDと単独AMD64の元明細
	const std::string upgrade21H2 =
		"Windows - Server, version 21H2 and later, Upgrade &amp; Servicing Drivers" ;	// 同一製品の更新配布
	return {
		{"server-only", server2025, full, true},
		{"server21h2-only", server2022, full21H2, true},
		{"server21h2-servicing-and-upgrade", server2022,
		 prefix + products + servicing21H2 + " , " + upgrade21H2 + "</div>", true},
		{"server21h2-upgrade-and-servicing", server2022,
		 prefix + products + upgrade21H2 + ", " + servicing21H2 + "</div>", true},
		{"server21h2-upgrade-only", server2022, prefix + products + upgrade21H2 + "</div>", false},
		{"server21h2-duplicate-servicing", server2022,
		 prefix + products + servicing21H2 + ", " + servicing21H2 + "</div>", false},
		{"server21h2-pair-with-client", server2022,
		 prefix + products + servicing21H2 + ", " + upgrade21H2 + ", " + client + "</div>", false},
		{"server21h2-mixed-release-pair", server2022,
		 prefix + products + servicing21H2 + ", " + server + "</div>", false},
		{"server21h2-wrong-target", server2025, full21H2, false},
		{"server21h2-mixed-target",
		 {L"WINDOWS_SERVER_2022", L"WINDOWS_SERVER_2025"},
		 full21H2,
		 false},
		{"server21h2-hidden-field", server2022,
		 prefix + "<div hidden>" + products + servicing21H2 + "</div></div>", false},
		{"server21h2-mixed-architecture", server2022,
		 fields + architecture + "AMD64, ARM64</div>" + products + servicing21H2 + "</div>", false},
		{"client-s-then-server", server2025,
		 prefix + products + client + "\r\n  , \r\n  " + server + "</div>", true},
		{"server-then-client-s", server2025, prefix + products + server + ", " + client + "</div>",
		 true},
		{"literal-year", server2025, prefix + products + "Windows Server 2025</div>", true},
		{"other-target-year", {L"WINDOWS_SERVER_2022"}, full, false},
		{"mixed-server-target",
		 {L"WINDOWS_SERVER_2022", L"WINDOWS_SERVER_2025"},
		 prefix + products + "Windows Server 2022, " + server + "</div>",
		 false},
		{"mixed-client-target",
		 {L"WINDOWS_11", L"WINDOWS_SERVER_2025"},
		 prefix + products + client + ", " + server + "</div>",
		 false},
		{"client-s-only", server2025, prefix + products + client + "</div>", false},
		{"other-server-release", server2025,
		 prefix + products +
			 "Windows - Server, version 23H2 and later, Upgrade &amp; Servicing Drivers</div>",
		 false},
		{"ambiguous-release", server2025,
		 prefix + products + "Windows - Server, version 24H2</div>", false},
		{"different-client-product", server2025,
		 prefix + products + server +
			 ", Windows 11 Client, version 24H2 and later, Upgrade &amp; Servicing Drivers</div>",
		 false},
		{"different-client-release", server2025,
		 prefix + products + server +
			 ", Windows 11 Client S, version 25H2 and later, Upgrade &amp; Servicing Drivers</div>",
		 false},
		{"nonexact-product", server2025, prefix + products + server + " Preview</div>", false},
		{"duplicate-product", server2025, prefix + products + server + ", " + server + "</div>",
		 false},
		{"third-product", server2025,
		 prefix + products + server + ", " + client + ", Other Drivers</div>", false},
		{"hidden-products-field", server2025,
		 prefix + "<div hidden>" + products + server + "</div></div>", false},
		{"duplicate-products-field", server2025, full + products + server + "</div>", false},
		{"hidden-duplicate-products-field", server2025,
		 full + "<div hidden>" + products + server + "</div></div>", false},
		{"title-only", server2025,
		 prefix + products + client + "</div><title>" + server + "</title>", false},
		{"comment-only", server2025, prefix + products + client + "</div><!-- " + server + " -->",
		 false},
		{"link-only", server2025,
		 prefix + products + client + "</div><a href='link'>" + server + "</a>", false},
		{"wrong-uid", server2025,
		 "<span id='ScopedViewHandler_updateID'>12345678-1234-1234-1234-123456789abd</span>"
		 "<span id='ScopedViewHandler_version'>2.0.0.0</span>" +
			 amd64 + products + server + "</div>",
		 false, E_INVALIDARG},
		{"missing-uid", server2025,
		 "<span id='ScopedViewHandler_version'>2.0.0.0</span>" + amd64 + products + server +
			 "</div>",
		 false, E_INVALIDARG},
		{"arm64", server2025, fields + architecture + "ARM64</div>" + products + server + "</div>",
		 false},
		{"amd64-outside-field", server2025,
		 fields + architecture + "ARM64</div><title>AMD64</title>" + products + server + "</div>",
		 false},
		{"ambiguous-architecture", server2025,
		 fields + architecture + "ARM64, AMD64</div>" + products + server + "</div>", false},
		{"nonexact-architecture", server2025,
		 fields + architecture + "x64</div>" + products + server + "</div>", false},
	} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 実acquireDefinitionへ明示OS集合を渡し取得前のmetadata拒否を確認します
 * @param[in] systems 同targetが宣言するexact Server/client集合です
 * @param[in] details 同updateの架空原details本文です。原応答を変更せず渡します
 * @param[in] accepted 同metadataの受理期待です。内容/CAT/導入成功ではありません
 * @param[in] detailVersion 選択が同じ詳細の四要素版を引き継いだ場合の期待です
 * @param[in] guid 同検索行・詳細URL・配布票へ結ぶ選択済みGUIDです
 * @param[in] hardwareIds 記載されている場合に同じ原詳細で照合する完全Hardware IDです
 * @param[in] rejection 取得前が拒否する場合に保持する元エラーです
 * @throws std::runtime_error 元error/要求数/実file結合が期待と異なる場合です
 * @note 既全HTTP/DNS fakeと新所有workspaceだけを使い、実通信/driver検査を行いません
 */
//------------------------------------------------------------------------------
void runDefinitionServerCatalogCase(
	const std::vector<std::wstring> &systems, const std::string &details, const bool accepted,
	const std::wstring_view			 detailVersion = {},
	const std::wstring_view			 guid		   = SERVER_CATALOG_FIXTURE_GUID,
	const std::vector<std::wstring> &hardwareIds   = {},
	const drivercrate::NativeError	 rejection	   = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED))
{
	const std::wstring dialogPath =
		L"/DownloadDialog.aspx?updateIDs="
		L"%5B%7B%22size%22%3A0%2C%22languages%22%3A%22%22%2C%22uidInfo%22%3A%22" +
		std::wstring{guid} + L"%22%2C%22updateID%22%3A%22" + std::wstring{guid} +
		L"%22%7D%5D" ;	// 同GUID一件の元期待です
	const std::wstring detailsPath =
		L"/ScopedViewInline.aspx?updateid=" + std::wstring{guid} ;	// 同じ更新への詳細要求です
	const std::wstring origin =
		L"https://www.catalog.update.microsoft.com" ;	// 検索・詳細・配布票で共有する公式originです
	std::string guidText ;								// 人工検索行へ同じASCII GUIDを入れます
	guidText.reserve( guid.size()) ;
	// 同じ公開GUIDを狭い人工HTMLへ変換し、ASCII外を取り込みません
	for( const wchar_t character : guid) {
		check( character <= L'\x7f') ;
		guidText.push_back( static_cast<char>( character)) ;
	}

	Fixture state ;	// この同期caseだけの全fake I/O表です
	fixture = &state ;
	drivercrate::CollectorDefinitionRequest definition ;	// 不変原metadataへ再照合する未認証計画です
	definition.protocol					 = drivercrate::CollectorDefinitionProtocol::CATALOG_SEARCH ;
	definition.maximumBytes				 = 2ULL * 1024ULL * 1024ULL * 1024ULL ;
	definition.source					 = {L"https://www.catalog.update.microsoft.com/",
											L"www.catalog.update.microsoft.com", L"https://cdn.vendor.test/driver.cab",
											L"cdn.vendor.test", L"https://cdn.vendor.test/driver.cab"} ;
	definition.catalogUpdateId			 = guid ;
	definition.catalogDetailVersion		 = detailVersion ;
	definition.catalogSearchUrl			 = origin + L"/Search.aspx?q=Fixture" ;
	definition.catalogDetailsUrl		 = origin + detailsPath ;
	definition.catalogDownloadUrl		 = origin + dialogPath ;
	definition.catalogRequiredTitleTerms = {L"Fixture"} ;
	definition.catalogTargetOs			 = systems ;
	definition.requiredCatalogHardwareIds = hardwareIds ;
	definition.publishedSha256 =
		L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ;
	state.responses = {
		Response{"<tr id=\"" + guidText + "_R0\">Fixture 2.0.0.0</tr>"}, Response{details},
		Response{
			"downloadInformation[0].files[0].url = 'https://cdn.vendor.test/driver.cab';\n"
			"downloadInformation[0].files[0].sha256 = 'ungWv48Bz+pBQUDeXa4iI7ADYaOWF3qctBD/YfIAFa0=';"},
		Response{"abc"}} ;	// 同原表のdialogとpayloadへ拒否時は到達しません
	state.expectedDestinations = {
		{L"www.catalog.update.microsoft.com", L"/Search.aspx?q=Fixture"},
		{L"www.catalog.update.microsoft.com", detailsPath},
		{L"www.catalog.update.microsoft.com", dialogPath},
		{L"cdn.vendor.test", L"/driver.cab"}} ;			// 同GUIDで順序と正規HTTPS宛先を確かめます
	Cost									cost ;		// 従量制APIを呼ばない既unrestricted fakeです
	drivercrate::OfficialAcquisitionSession session ;	// このcaseの取得証拠issuerだけです
	drivercrate::OfficialDownloadWorkspace	workspace ;	// 同caseだけの新所有file領域です
	check( session.initialize( 6683U, {definition.maximumBytes, definition.maximumBytes,
									 definition.maximumBytes, 0U, 1U, 1U}) == 0) ;
	check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, 6683U) == 0) ;
	drivercrate::CollectorInspectionAcquisition adapter(
		// 低位HTTP/DNSだけを全置換します
		transport()) ;
	drivercrate::OfficialAcquisitionResult result ;					// 検査済みdriver/導入候補にはしません
	drivercrate::CollectorDefinitionMetadataObservation observed ;	// 同fake I/Oの実counterです
	drivercrate::CollectorDefinitionPublicMetadata
			   confirmed ;	// 原詳細を照合したtargetの観測だけを確認します
	const auto error =
		adapter.acquireDefinition( 6683U, definition, session, workspace, cost, {}, result, observed,
								  &confirmed) ;	// 変更した実製品metadata gateへ一回渡します
	check( error == (accepted ? 0 : rejection)) ;
	check( adapter.sourceVerified() == accepted) ;
	check( state.safe && state.opened == state.closed) ;
	check( state.sends == (accepted ? 4U : 2U)) ;
	check( state.catalogSearchRequests == 1U && state.catalogDetailsRequests == 1U) ;
	check( state.catalogDialogRequests == (accepted ? 1U : 0U)) ;
	check( state.fixtureCabRequests == (accepted ? 1U : 0U)) ;
	check( observed.requests == (accepted ? 3U : 2U)) ;
	check( adapter.payloadTransfer().attemptedRequests() == (accepted ? 1U : 0U)) ;
	check( state.methods.size() == state.sends) ;
	// 元詳細が対象付きの場合だけ、受信した同GUIDの詳細観測と完全IDが保持されます
	if( accepted && !hardwareIds.empty()) {
		check( confirmed.catalogHardwareScope.has_value()) ;
		const auto &scope = *confirmed.catalogHardwareScope ;	// 受信した元detailsと対象表の組です
		check( scope.details.finalUrl == definition.catalogDetailsUrl &&
			  scope.details.bodyBytes == details.size() && scope.packageHardwareIds == hardwareIds) ;
	}

	drivercrate::OfficialAcquiredFileEvidence evidence ;	// 実所有fake fileだけを同issuerへ結びます
	check( (session.bindAcquiredFile( workspace, result.acquisitionId, evidence) == 0) == accepted) ;
	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief Clientの継承表記、四Server版とhidden/数値参照/部分宣言のnative取得前境界を固定します
 * @throws std::runtime_error 実fake I/Oの期待が異なる場合です
 * @note mixed成功はServer metadataだけです
 */
//------------------------------------------------------------------------------
void runDefinitionServerCatalog()
{
	// 同一の製品表記だけを継承し、他の製品や別欄の宣言では配布票に進まない
	runDefinitionServerCatalogCase(
		{L"WINDOWS_11"}, "AMD64 Windows 10 Creators Update and Later Servicing Drivers", true) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_11"}, "AMD64 Windows 10, Vibranium and later", true) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_11"},
								   "AMD64 Windows 10, Windows Server 2022 and later", false) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_11"}, "AMD64 Windows 10</span><span>and later",
								   false) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_11"},
								   "AMD64 Windows 10 Creators Update and laterally", false) ;
	// 四版を個別に明示し、他のServer版やclientから成功を借りません
	for( const auto *year : {"2016", "2019", "2022", "2025"}) {
		const std::string  narrowYear{year} ;	// 固定ASCII四桁だけです
		const std::wstring wideYear{narrowYear.begin(),
									// 同文字の宣言literalです
									narrowYear.end()} ;
		runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_" + wideYear},
									   "Architecture: AMD64; Windows Server " + narrowYear, true) ;
	}

	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2025"}, "AMD64 Windows&#32;Server&#32;2025",
								   true) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2025"}, "AMD64 Windows&#x20;Server&#x20;2025",
								   true) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2022", L"WINDOWS_SERVER_2025"},
								   "AMD64 Windows Server 2022; Windows Server 2025", true) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2022", L"WINDOWS_SERVER_2025"},
								   "AMD64 Windows Server 2025", false) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2025"}, "AMD64 Windows Server", false) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2025"}, "AMD64 Windows Server 2022 and later",
								   false) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2022"}, "AMD64 Windows Server 2022 and later",
								   true) ;
	// 既mixed規則のServer-only markerはclient Models/適用性の成功ではありません
	runDefinitionServerCatalogCase( {L"WINDOWS_11", L"WINDOWS_SERVER_2025"},
								   "AMD64 Windows Server 2025", true) ;
	runDefinitionServerCatalogCase( {L"WINDOWS_11", L"WINDOWS_SERVER_2025"}, "AMD64 Windows 11",
								   false) ;
	// 未終端のhidden四種類はsearch/details後に止め、dialog/payloadを発行しません
	for( const auto *hidden : {"script", "style", "template", "noscript"}) {
		runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2025"},
									   "AMD64 <" + std::string{hidden} + ">Windows Server 2025",
									   false) ;
	}

	runDefinitionServerCatalogCase( {L"WINDOWS_SERVER_2025"}, "AMD64 <!--Windows Server 2025",
								   false) ;
	const auto cases = serverProductCatalogCases() ;	// 選択と取得前で共有する有限行列です
	// 選択と同じ行列を実取得前も検査し、拒否時の配布票とpayloadの送信0を確認します
	for( const auto &entry : cases) {
		try {
			const std::wstring_view version = std::string_view{entry.name} == "literal-year"
												  ? L""
												  : L"2.0.0.0" ;	// 旧経路は詳細版を要求しません
			runDefinitionServerCatalogCase( entry.systems, entry.details, entry.accepted, version,
										   SERVER_CATALOG_FIXTURE_GUID, {}, entry.rejection) ;
		} catch( const std::runtime_error &) {
			std::printf( "SERVER24H2_CATALOG_ACQUISITION case=%s\n", entry.name) ;
			throw ;
		}
	}

	const auto &alias = cases.front() ;	// 詳細版のない計画と版変更を比較する同じ正規欄です
	runDefinitionServerCatalogCase( alias.systems, alias.details, false) ;
	runDefinitionServerCatalogCase( alias.systems, alias.details, false, L"2.0.0.1",
								   SERVER_CATALOG_FIXTURE_GUID, {},
								   HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Intelの同page解析・両hash算法・候補変更拒否を実保存へ結びます
 */
//------------------------------------------------------------------------------
void runDefinitionIntel()
{
	const std::string prefix =
		"<html><h1>Intel® Network Adapter Driver for Microsoft Windows 11*</h1>"
		"<p>Intel requires an accepted license agreement in order to download this file.</p>"
		"<h2>Available Downloads</h2><button data-href=\"https://downloadmirror.intel.com/900011/"
		"Wired_driver_31.2.2_x64.zip\">Wired_driver_31.2.2_x64.zip</button>"
		"<li>Windows 11 Family*</li><li>Size: 38.6 MB</li><li>" ;	// 原parser fixtureと同じ公開構造です
	const std::string suffix =
		"</li><h2>Detailed Description</h2><p><strong>Driver Package:</strong> "
		"Wired_driver_31.2.2_x64.zip</p><h2>This download is valid for the product(s) listed below.</h2>"
		"<a>Intel® Ethernet Network Adapter E610-XT2</a></html>" ;	// 別product parserを使用しません
	// SHA-256/SHA-512の二正例とURL/hash hint変更の二負例です
	for( std::size_t index = 0U; index < 4U; ++index) {
		Fixture state ;	// 同runの二応答だけです
		fixture			= &state ;
		state.responses = {
			Response{
				prefix +
				(index == 1U
					 ? "SHA512: ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"
					 : "SHA256: BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD") +
				suffix},
			Response{"abc"}} ;
		drivercrate::CollectorDefinitionRequest definition ;	// 同じ公開起点/候補以外を持ちません
		definition.protocol		= drivercrate::CollectorDefinitionProtocol::INTEL_RELEASE ;
		definition.maximumBytes = 2ULL * 1024ULL * 1024ULL * 1024ULL ;
		definition.source		= {
			  L"https://www.intel.com/content/www/us/en/download/727998/intel-network-adapter-driver-for-microsoft-windows-11.html",
			  L"www.intel.com",
			  L"https://downloadmirror.intel.com/900011/Wired_driver_31.2.2_x64.zip",
			  L"downloadmirror.intel.com", L""} ;
		// 別payloadや原本文にない公表hashを実GETで救済しません
		if( index == 2U) {
			definition.source.payloadUrl = L"https://downloadmirror.intel.com/900011/other.zip" ;
		}

		// Hintがある場合も同pageの原hashへ再結合します
		if( index == 3U) {
			definition.publishedSha256 = std::wstring( 64U, L'0') ;
		}

		Cost cost ;											// 追加同意を偽造しないunrestricted fixtureです
		drivercrate::OfficialAcquisitionSession session ;	// このrunの元issuerです
		drivercrate::OfficialDownloadWorkspace	workspace ;	// 所有する試験fileです
		check( session.initialize( 6681U, {definition.maximumBytes, definition.maximumBytes,
										 definition.maximumBytes, 0U, 1U, 1U}) == 0) ;
		check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, 6681U) == 0) ;
		drivercrate::CollectorInspectionAcquisition adapter(
			// WinHTTP/DNSを完全置換します
			transport()) ;
		drivercrate::OfficialAcquisitionResult				result ;	// Hash検証後の取得結果です
		drivercrate::CollectorDefinitionMetadataObservation observed ;	// Metadata I/O実数です
		drivercrate::CollectorDefinitionPublicMetadata confirmed ;		// 公表値と取得証拠を区別します
		const auto									   error =
			adapter.acquireDefinition( 6681U, definition, session, workspace, cost, {}, result,
									  observed, &confirmed) ;	// 一回だけです
		// 失敗診断も本文/URL無しのcase番号と元HRESULTだけを保持します
		if( (error == 0) != (index < 2U)) {
			std::printf( "Intel definition case %zu error 0x%08lx\n", index,
						static_cast<unsigned long>( error)) ;
		}

		check( (error == 0) == (index < 2U)) ;
		check( state.sends == (index < 2U ? 2U : 1U) && observed.requests == 1U) ;
		check( state.safe && state.opened == state.closed) ;
		drivercrate::OfficialAcquiredFileEvidence evidence ;	// 通常の生存sessionへだけ結びます
		check( (session.bindAcquiredFile( workspace, result.acquisitionId, evidence) == 0) ==
			  (index < 2U)) ;
		check( index >= 2U || (confirmed.publishedSha256.empty() == (index == 1U) &&
							  confirmed.publishedSha512.empty() == (index == 0U))) ;
	}

	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公開model再照合→秘密POST→exact GETと元期限の拒否を非通信で検証します
 */
//------------------------------------------------------------------------------
void runDefinitionModel()
{
	const std::string path =
		"/pub/ASUS/GamingNB/Image/Software/Firmware/17609/DriverV1.exe" ;	// 架空payloadです
	const std::string hash =
		"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ;	// abcのSHA256です
	// 正例、model/hash/期限/field/DNS中失効/後退/取消しを一条件ずつ変えます
	for( std::size_t index = 0U; index < 10U; ++index) {
		Fixture state ;	// 全三要求の私有fakeです
		state.model	   = true ;
		fixture		   = &state ;
		const auto api = "{\"Status\":\"SUCCESS\",\"Result\":{\"Model\":\"" +
						 std::string( index == 1U ? "OTHER" : "G614FR") +
						 "\",\"Obj\":[{\"Files\":[{\"DownloadUrl\":{\"Global\":\"" + path +
						 "\"},\"sha256\":\"" + hash + "\"}]}]}}" ;	// 実API構造だけです
		const auto token = "{\"status\":200,\"result\":{\"signature\":\"Abc_-~\",\"expires\":\"" +
						   std::string( index == 2U ? "1029" : "1600") +
						   "\",\"keyPairId\":\"K123\"}}" ;	// 秘密値は合成です
		state.responses	  = {Response{api, 200U, L"application/json; charset=utf-8"},
							 Response{index == 3U ? "{\"status\":200,\"result\":{}}" : token, 200U,
									  L"application/json"},
							 Response{"abc"}} ;
		state.expireOnDns = index == 4U ? 3U : 0U ;
		// HTTP失敗の元statusも不適合や未送信へ置換しません
		if( index == 9U) {
			state.responses[0].status = 503U ;
		}

		state.rollbackAfterPost = index == 5U ;
		drivercrate::CollectorDefinitionRequest definition ;	// 宣言だけに権限はありません
		definition.protocol		   = drivercrate::CollectorDefinitionProtocol::MODEL_CDN ;
		definition.maximumBytes	   = 1024U ;
		definition.anonymousCdn	   = {L"G614FR", std::wstring( path.begin(), path.end()), L"asus"} ;
		definition.publishedSha256 = std::wstring( hash.begin(), hash.end()) ;
		definition.source		   = {L"https://www.asus.com/supportonly/g614fr/helpdesk_download/",
									  L"www.asus.com",
									  drivercrate::asusAnonymousCdnCanonicalUrl( definition.anonymousCdn),
									  L"dlcdnta.asus.com", L""} ;
		// 元APIの同file hashと違うhintではPOSTへ進みません
		if( index == 8U) {
			definition.publishedSha256 = std::wstring( 64U, L'0') ;
		}

		// 元canonical queryを変更した場合はmetadata前に拒否します
		if( index == 7U) {
			definition.source.payloadUrl += L"&extra=1" ;
		}

		Cost									cost ;		// 実回線照会は行いません
		drivercrate::OfficialAcquisitionSession session ;	// 同一callerの生存issuerです
		drivercrate::OfficialDownloadWorkspace	workspace ;	// 当該caseの所有fileだけです
		check( session.initialize( 6682U, {1024U, 1024U, 1024U, 0U, 1U, 1U}) == 0) ;
		check( workspace.initialize( drivercrate::COLLECTOR_INSPECTION_PROVIDER_ID, 6682U) == 0) ;
		drivercrate::CollectorInspectionAcquisition adapter(
			// 実networkへfallbackしません
			transport()) ;
		drivercrate::OfficialAcquisitionResult				result ;	// 取得と内容を分けた結果です
		drivercrate::CollectorDefinitionMetadataObservation observed ;	// 秘密URLを含まない実数です
		drivercrate::CollectorDefinitionPublicMetadata confirmed ;		// 元canonical URLだけを返します
		const drivercrate::HttpCancellationCallback	   cancellation = [&]() {
			   return index == 6U && state.sends >= 2U ;
		} ; // POST応答中の停止です
		const auto error =
			adapter.acquireDefinition( 6682U, definition, session, workspace, cost, cancellation,
									  result, observed, &confirmed) ;	// 一回試行です
		check( (error == 0) == (index == 0U)) ;
		check( state.safe && state.opened == state.closed) ;
		const auto expected = index == 0U									? 3U
							  : (index == 1U || index == 8U || index == 9U) ? 1U
							  : index == 7U									? 0U
											: 2U ;	// 拒否はGET送信前です
		check( state.sends == expected) ;
		check( observed.requests == (index == 0U ? 2U : expected)) ;
		check( index != 0U || state.methods == std::vector<std::wstring>{L"GET", L"POST", L"GET"}) ;
		check( index != 0U || confirmed.source.payloadUrl == definition.source.payloadUrl) ;
		drivercrate::OfficialAcquiredFileEvidence evidence ;	// 通常のissuerへ実fileだけを結合します
		check( (session.bindAcquiredFile( workspace, result.acquisitionId, evidence) == 0) ==
			  (index == 0U)) ;
		check( index != 4U ||
			  (error == static_cast<drivercrate::NativeError>( HRESULT_FROM_WIN32( ERROR_TIMEOUT)) &&
			   adapter.payloadTransfer().attemptedRequests() == 0U)) ;
		check( index != 5U || error == E_INVALIDARG) ;
		check( index != 6U ||
			  error == static_cast<drivercrate::NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))) ;
		check( index != 9U || observed.httpStatus == 503U) ;
	}

	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief WCH固定公開APIを収集HTTPへ結び、用途違いと転送先への送信を拒否することを検証します
 */
//------------------------------------------------------------------------------
void runWchPublicMetadataHttp()
{
	using drivercrate::CollectorHttpTransferCompletion ;
	using drivercrate::NativeError ;
	constexpr std::wstring_view API_HOST = L"api1.wch.cn" ;	// 公開APIの固定HTTPS hostです
	constexpr std::wstring_view API_PATH =
		L"/api/official/website/common/relationFiles?fileName=Fixture_Driver.html" ;	// 架空の配布頁です
	const std::wstring apiUrl	   = L"https://api1.wch.cn" + std::wstring( API_PATH) ;	// 正規URLです
	constexpr char	   JSON_BODY[] = R"({"code":0,"data":{}})" ;						// 取得されたUTF-8原本文です
	Fixture			   state ;															// 正常応答と拒否応答を送信順に再生します
	state.responses = {
		{JSON_BODY, 200U, L"application/json; charset=utf-8"},
		{"", 302U, L"application/json",
		 L"https://api1.wch.cn/api/official/website/common/relationFiles?fileName=other.html"},
		{JSON_BODY, 200U, L"text/html"},
		{JSON_BODY, 200U, L"application/json; charset=iso-8859-1"},
		{"\xff", 200U, L"application/json"},
		{std::string( 2U * 1024U * 1024U + 1U, ' '), 200U, L"application/json"}} ;
	state.expectedDestinations.assign( state.responses.size(),
									  {std::wstring( API_HOST), std::wstring( API_PATH)}) ;
	fixture = &state ;
	drivercrate::CollectorInspectionAcquisition adapter( transport()) ;	// 完全fakeの通常収集入口です
	std::vector<std::byte>						raw ;					// 同一応答の原byteだけです
	std::wstring								text ;					// 厳密UTF-8から復号する本文です
	drivercrate::CollectorInspectionPageObservation observation ;		// 成功応答の原時刻とhashです
	drivercrate::CollectorHttpTransferObservation	transfer ;			// 成否を問わず実要求数です
	const std::array<NativeError, 6U>				expectedErrors{
		  0, HRESULT_FROM_WIN32( ERROR_WINHTTP_REDIRECT_FAILED),
		  HRESULT_FROM_WIN32( ERROR_INVALID_DATA), HRESULT_FROM_WIN32( ERROR_INVALID_DATA),
		  HRESULT_FROM_WIN32( ERROR_NO_UNICODE_TRANSLATION),
		  // 上記応答と同順の公開境界の結果です
		  HRESULT_FROM_WIN32( ERROR_FILE_TOO_LARGE)} ;
	// 正規APIは一回のGETで原本文を返し、各拒否で前回の成功出力を残さないことを確認する
	for( const NativeError expected : expectedErrors) {
		const std::size_t before = state.sends ;	// 開始時の実送信数です
		const NativeError error =
			adapter.readDefinitionMetadata( apiUrl, API_HOST, true, raw, text, observation, transfer,
										   {}, true) ;	// 追随指定も与えます
		check( error == expected && state.sends == before + 1U && state.dns == state.sends &&
			  state.safe && state.opened == state.closed && transfer.attemptedRequests() == 1U &&
			  transfer.terminalStatus() == state.responses[before].status) ;
		check( state.receiveMillis.at( before) == 5'000 && !state.prefersHtml.at( before)) ;
		// 原byte・復号・観測の出力は取得完了に結合する
		if( expected == 0) {
			check( text == LR"({"code":0,"data":{}})" && raw.size() == sizeof( JSON_BODY) - 1U &&
				  std::memcmp( raw.data(), JSON_BODY, raw.size()) == 0 &&
				  observation.finalUrl == apiUrl && observation.httpStatus == 200U &&
				  observation.bodyBytes == raw.size() && observation.bodySha256.size() == 64U &&
				  observation.requestCount == 1U &&
				  transfer.completion() == CollectorHttpTransferCompletion::COMPLETE) ;
		} else {
			check( raw.empty() && text.empty() && observation.finalUrl.empty() &&
				  observation.bodySha256.empty() &&
				  transfer.completion() == CollectorHttpTransferCompletion::UNKNOWN) ;
			check( transfer.bodyBytesRead() ==
				  (expected == HRESULT_FROM_WIN32( ERROR_NO_UNICODE_TRANSLATION) ? 1U : 0U)) ;
		}
	}

	Fixture rejected ;	// URL・用途拒否に応答は不要です
	fixture = &rejected ;
	check( adapter.readDefinitionMetadata( apiUrl, API_HOST, false, raw, text, observation, transfer,
										 {}) == E_ACCESSDENIED &&
		  transfer.attemptedRequests() == 0U) ;
	// 不正経路と汎用allowlistの別表記は、DNS前に一件ずつ拒否する
	for( const auto &[url, host] : std::array<std::pair<std::wstring_view, std::wstring_view>, 7U>{
			{{L"https://api1.wch.cn/other?fileName=Fixture.html", API_HOST},
			 {L"https://api1.wch.cn/api/official/website/common/relationFiles?fileName=a%2fb.html",
			  API_HOST},
			 {L"https://api1.wch.cn/api/official/website/common/relationFiles?fileName=a.html&other=1",
			  API_HOST},
			 {L"https://api1.wch.cn:443/api/official/website/common/relationFiles?fileName=a.html",
			  API_HOST},
			 {L"https://www.wch.cn/api/official/website/common/relationFiles?fileName=a.html",
			  API_HOST},
			 {apiUrl, L"API1.WCH.CN"},
			 {apiUrl, L".wch.cn"}}}) {
		check( adapter.readDefinitionMetadata( url, host, true, raw, text, observation, transfer,
											 {}) == E_ACCESSDENIED &&
			  transfer.attemptedRequests() == 0U) ;
	}

	check( rejected.sends == 0U && rejected.dns == 0U && rejected.opened == 0U) ;

	rejected.privateAddress = true ;
	check( adapter.readDefinitionMetadata( apiUrl, API_HOST, true, raw, text, observation, transfer,
										 {}) != 0 &&
		  transfer.attemptedRequests() == 0U && rejected.dns == 1U && rejected.sends == 0U &&
		  rejected.opened == 0U) ;
	fixture = nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別一覧の固定経路と原応答の受入・拒否条件を完全非通信で検証する
 */
//------------------------------------------------------------------------------
void runAsusModelDriverZipListHttp()
{
	using drivercrate::AsusModelDriverZipOs ;
	using drivercrate::CollectorHttpTransferCompletion ;
	using drivercrate::NativeError ;
	constexpr std::wstring_view HOST  = L"www.asus.com" ;		// 専用の固定HTTPS host
	constexpr std::wstring_view MODEL = L"Fixture Board X-1" ;	// 元空白を含む架空機種
	constexpr std::wstring_view WIN10_PATH =
		L"/support/webapi/ProductV2/GetPDDrivers?website=global&model=Fixture+Board+X-1&osid=45"
		L"&siteID=www&sitelang=en" ;	// Windows 10 x64の正規要求先
	constexpr std::wstring_view WIN11_PATH =
		L"/support/webapi/ProductV2/GetPDDrivers?website=global&model=Fixture+Board+X-1&osid=52"
		L"&siteID=www&sitelang=en" ;										// Windows 11 x64の正規要求先
	const std::wstring origin	  = L"https://" + std::wstring( HOST) ;		// 観測照合用の正規起点
	const std::wstring win10Url	  = origin + std::wstring( WIN10_PATH) ;	// 同一origin転送先にも使う
	const std::wstring win11Url	  = origin + std::wstring( WIN11_PATH) ;	// 汎用取得の拒否対照にも使う
	constexpr char	   BOM_JSON[] = "\xef\xbb\xbf{}" ;						// 復号前のBOMを含む元byte
	constexpr std::size_t		LIMIT = 2U * 1024U * 1024U ;				// HTTP本文の許可上限
	constexpr std::wstring_view BOM_JSON_SHA256 =
		L"aa25e978046d680ef8740d837e6de5bc1e2a2dc6089dbda1012544b538d53f65" ;	// BOM込みの既知hash
	constexpr std::wstring_view LIMIT_JSON_SHA256 =
		L"f1ef9903655db36d28442bf8ad2059a00b6c736a86009c31c5271c553ca96fc7" ;	// 上限ちょうどの既知hash
	constexpr NativeError CANCELLED = HRESULT_FROM_WIN32( ERROR_CANCELLED) ;	// 同期取消しの診断値
	Fixture				  state ;												// 各要求の固定応答を順に再生する
	state.expectedUserAgent = L"Mozilla/5.0 (compatible; DriverCrate/0.1.0; "
							  L"+https://github.com/EnterOgawa/drivercrate)" ;
	state.responses = {{BOM_JSON, 200U, L"application/json; charset=utf-8"},
					   {"{}" + std::string( LIMIT - 2U, ' '), 200U, L"application/json"},
					   {"", 302U, L"application/json", win10Url},
					   {"", 307U, L"application/json", L"https://example.com/drivers.json"},
					   {BOM_JSON, 200U, L"text/html; charset=utf-8"},
					   {BOM_JSON, 200U, L"application/json; charset=iso-8859-1"},
					   {"\xff", 200U, L"application/json"},
					   {std::string( LIMIT + 1U, ' '), 200U, L"application/json"},
					   {BOM_JSON, 200U, L"application/json"}} ;
	state.expectedDestinations.assign( state.responses.size(),
									  {std::wstring( HOST), std::wstring( WIN11_PATH)}) ;
	state.expectedDestinations.front().second = WIN10_PATH ;
	fixture									  = &state ;
	drivercrate::CollectorInspectionAcquisition		adapter( transport()) ;	// 全低位I/Oを差し替える
	std::vector<std::byte>							raw ;					// 元responseのbyte
	std::wstring									text ;					// BOM除去後のUTF-16本文
	drivercrate::CollectorInspectionPageObservation observation ;			// 同原byteの成功観測
	drivercrate::CollectorHttpTransferObservation	transfer ;				// 成否を問わず同要求の観測
	// 各同期試験で借用出力に以前の成功が残らないことを検査する
	const auto										cleared = [&]() {
		 return raw.empty() && text.empty() && observation.httpStatus == 0U &&
				observation.bodyBytes == 0U && observation.bodySha256.empty() &&
				observation.finalUrl.empty() && observation.requestCount == 0U &&
				transfer.completion() == CollectorHttpTransferCompletion::UNKNOWN ;
	} ;
	// 元応答と同じ順のHRESULT
	const std::array<NativeError, 9U> expectedErrors{
		0,
		0,
		HRESULT_FROM_WIN32( ERROR_WINHTTP_REDIRECT_FAILED),
		HRESULT_FROM_WIN32( ERROR_WINHTTP_REDIRECT_FAILED),
		HRESULT_FROM_WIN32( ERROR_INVALID_DATA),
		HRESULT_FROM_WIN32( ERROR_INVALID_DATA),
		HRESULT_FROM_WIN32( ERROR_NO_UNICODE_TRANSLATION),
		HRESULT_FROM_WIN32( ERROR_FILE_TOO_LARGE),
		CANCELLED} ;

	// 二つの対象OSと各拒否応答を順に処理し、一呼出し一送信の境界を確認する
	for( const NativeError expected : expectedErrors) {
		const std::size_t before   = state.sends ;	// 同応答を選ぶ開始時の実送信数
		const auto		  os	   = before == 0U ? AsusModelDriverZipOs::WINDOWS_10_X64
												  : AsusModelDriverZipOs::WINDOWS_11_X64 ;	// 同要求の型付きOS
		const auto		 &response = state.responses[before] ;								// 同要求の不変の元応答
		// 試験中の状態を借用し、指定応答で元byteを読んだ後だけ取り消す
		const drivercrate::HttpCancellationCallback cancellation = [&state, before, expected]() {
			return expected == CANCELLED && state.sends > before && state.offset != 0U ;
		} ;
		const auto error = adapter.readAsusModelDriverZipList( MODEL, os, raw, text, observation,
															  transfer, cancellation) ;	// 元HTTP診断
		check( error == expected && state.sends == before + 1U && state.dns == state.sends &&
			  state.safe && state.opened == state.closed &&
			  state.redirectPolicyChecks == state.sends && state.methods.back() == L"GET" &&
			  transfer.attemptedRequests() == 1U && transfer.terminalStatus() == response.status) ;
		// 成功時はBOMも含む元byteと既知hashを、復号出力と別々に照合する
		if( expected == 0) {
			check(
				(before == 0U ? text == L"{}" : text.size() == LIMIT && text.starts_with( L"{}")) &&
				raw.size() == response.body.size() &&
				std::memcmp( raw.data(), response.body.data(), raw.size()) == 0 &&
				observation.finalUrl == (before == 0U ? win10Url : win11Url) &&
				observation.httpStatus == 200U && observation.bodyBytes == raw.size() &&
				observation.requestCount == 1U &&
				observation.bodySha256 == (before == 0U ? BOM_JSON_SHA256 : LIMIT_JSON_SHA256) &&
				transfer.bodyBytesRead() == raw.size() &&
				transfer.completion() == CollectorHttpTransferCompletion::COMPLETE) ;
		} else {
			check( cleared()) ;
			// 本文読取後の拒否には観測した受信量を残す
			const bool read = expected == HRESULT_FROM_WIN32( ERROR_NO_UNICODE_TRANSLATION) ||
							  expected == CANCELLED ;
			check( transfer.bodyBytesRead() == (read ? response.body.size() : 0U)) ;
		}
	}

	Fixture rejected ;	// 不正引数や取消しが送信しないことを独立して照合する
	fixture = &rejected ;
	// URLへ紛れ込む文字、空機種、未知のOSは接続先を解決する前に拒否する
	for( const auto &[model, os] :
		std::array<std::pair<std::wstring_view, AsusModelDriverZipOs>, 3U>{
			{{L"Fixture Board&osid=45", AsusModelDriverZipOs::WINDOWS_11_X64},
			 {L"", AsusModelDriverZipOs::WINDOWS_11_X64},
			 {MODEL, static_cast<AsusModelDriverZipOs>( 77)}}}) {
		check( adapter.readAsusModelDriverZipList( model, os, raw, text, observation, transfer, {}) ==
				  E_INVALIDARG &&
			  cleared() && transfer.attemptedRequests() == 0U) ;
	}

	check( adapter.readDefinitionMetadata( win11Url, HOST, true, raw, text, observation, transfer,
										 {}) == E_ACCESSDENIED &&
		  cleared() && transfer.attemptedRequests() == 0U) ;
	check( adapter.readDefinitionMetadata( win11Url, HOST, false, raw, text, observation, transfer,
										 {}) == E_ACCESSDENIED &&
		  cleared() && transfer.attemptedRequests() == 0U) ;
	check( adapter.readAsusModelDriverZipList( MODEL, AsusModelDriverZipOs::WINDOWS_10_X64, raw, text,
											 observation, transfer,
											 [] { return true ; }) == CANCELLED &&
		  cleared() && transfer.attemptedRequests() == 0U) ;
	check( rejected.sends == 0U && rejected.dns == 0U && rejected.opened == 0U) ;
	rejected.privateAddress = true ;
	check( adapter.readAsusModelDriverZipList( MODEL, AsusModelDriverZipOs::WINDOWS_11_X64, raw, text,
											 observation, transfer, {}) != 0 &&
		  cleared() && transfer.attemptedRequests() == 0U && rejected.sends == 0U &&
		  rejected.dns == 1U && rejected.opened == 0U) ;
	fixture = nullptr ;
}
} // namespace

//------------------------------------------------------------------------------
/**
 * @brief CLIから入力を受けず全非通信試験を行う
 * @return 全合格0、拒否fixture不一致1
 */
//------------------------------------------------------------------------------
int main()
{
	const auto initialized =
		// 実collectorと同じCOM-only MTAです
		CoInitializeEx( nullptr, COINIT_MULTITHREADED) ;
	// WinRTを追加初期化したfixtureだけの成功にしません
	if( FAILED( initialized)) {
		return 2 ;
	}

	try {
		run() ;
		runAmdProductReferer() ;
		runDefinitions() ;
		runDefinitionPayloadRedirect() ;
		runPayloadWaitObservation() ;
		runDefinitionServerCatalog() ;
		runDefinitionIntel() ;
		runDefinitionModel() ;
		runWchPublicMetadataHttp() ;
		runAsusModelDriverZipListHttp() ;
		std::printf( "Collector inspection checks: %zu\n", checks) ;
		CoUninitialize() ;
		return 0 ;
	} catch( ...) {
		CoUninitialize() ;
		std::printf( "Collector inspection failed at check: %zu\n", checks) ;
		return 1 ;
	}
}
