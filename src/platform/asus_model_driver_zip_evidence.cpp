//------------------------------------------------------------------------------
/**
 * @file asus_model_driver_zip_evidence.cpp
 * @brief 公開ASUS機種別ZIPの証拠と元期限を検査します
 * @version 01.04.00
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
 * Ver.01.00.00  Shunji Ogawa  2026/11/29  新規作成
 * Ver.01.01.00  Shunji Ogawa  2026/11/29  ASUS機種別ZIPの保存選択と原期限の照合を追加
 * Ver.01.02.00 Shunji Ogawa  2026/11/29  機種別ZIPの再観測を初回の原行と期限に照合
 * Ver.01.03.00 Shunji Ogawa  2026/11/29  収集と通常検索の共通証拠検査へ移動
 * Ver.01.04.00 Shunji Ogawa  2026/11/30  元選択の復元で同じ公式パッケージ版を検査
 * </pre>
 *
 * @note 元定義を同期中だけ借用し、検査済みの条件を独立した所有値として返します。通信や取得権限の発行は行いません
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------

#include "platform/asus_model_driver_zip_evidence.h"

#include "platform/asus_system_identity.h"
#include "platform/official_cdn_token.h"
#include "platform/official_collector_public_text.h"
#include "platform/official_http_client.h"
#include "platform/signed_index_json_internal.h"
#include "platform/signed_index_records.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <windows.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/base.h>

namespace drivercrate {
namespace {

using JsonObject	= winrt::Windows::Data::Json::JsonObject ;
using JsonValue		= winrt::Windows::Data::Json::JsonValue ;
using JsonValueType = winrt::Windows::Data::Json::JsonValueType ;

//------------------------------------------------------------------------------
// 定数定義
//------------------------------------------------------------------------------

// 正規の機種別サポートページに対応する唯一のHTTPS起点
constexpr std::wstring_view ASUS_PAGE_ORIGIN = L"https://www.asus.com/" ;
// 同一覧が示す元パスを匿名CDN経路で取得する唯一のHTTPS起点
constexpr std::wstring_view ASUS_PAYLOAD_ORIGIN = L"https://dlcdnta.asus.com/" ;
// 公式一覧の公開文字列選択と共通するUTF-16 code unit上限
constexpr std::size_t		MAXIMUM_TITLE_PREFIX_CHARACTERS = 512U ;
// 収集定義の共通ファイル名条件と同じUTF-16 code unit上限
constexpr std::size_t		MAXIMUM_BASENAME_PREFIX_CHARACTERS = 256U ;
// 公式一覧の公開文字検査と同じUTF-8 byte上限
constexpr std::size_t		MAXIMUM_PUBLIC_TEXT_BYTES = 1'024U ;
// 収集HTTPが一つのmetadata応答に適用する元byte上限
constexpr std::uint64_t		MAXIMUM_METADATA_BYTES = 2ULL * 1024ULL * 1024ULL ;

//------------------------------------------------------------------------------
// 内部関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 保存選択の不一致を固定エラーで停止します
 * @param[in] valid 成立すべき構造又は定義との一致条件です
 * @throws winrt::hresult_error 条件不成立ならE_INVALIDARGです
 */
//------------------------------------------------------------------------------
void						requireSelection( const bool valid)
{
	// 不成立の中間値を再照合へ渡しません
	if( !valid) {
		winrt::throw_hresult( E_INVALIDARG) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 保存選択の必須fieldを元型のまま読みます
 * @param[in] object 同期中に借用する元objectです
 * @param[in] name 大小文字を区別する固定field名です
 * @return 欠落していないfieldへの所有参照です
 * @throws winrt::hresult_error fieldがない場合はE_INVALIDARGです
 */
//------------------------------------------------------------------------------
[[nodiscard]] JsonValue selectionField( const JsonObject &object, const std::wstring_view name)
{
	requireSelection( object.HasKey( name)) ;
	return object.GetNamedValue( name) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保存選択から非空で有限のUTF-16文字列を所有します
 * @param[in] value 同期中に借用する保存fieldです
 * @param[in] maximum 所有を許すUTF-16 code unitの上限です
 * @return 元表記を保持する文字列です
 * @throws winrt::hresult_error 文字列型、長さ又は最低限の文字条件が不正ならE_INVALIDARGです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring selectionString( const JsonValue &value, const std::size_t maximum)
{
	requireSelection( value.ValueType() == JsonValueType::String) ;
	const auto				text = value.GetString() ;	// 長さの確認前はWinRTが所有する元文字列
	const std::wstring_view view( text) ;				// 埋込みNULを含めた全code unit
	requireSelection( !view.empty() && view.size() <= maximum && view.find( L'\0') == view.npos) ;
	return std::wstring( view) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保存選択から正の有界整数を丸めず読みます
 * @param[in] value 同期中に借用する保存fieldです
 * @param[in] maximum 2MiB以下の値に限定した独立上限です
 * @return 上限内の正の値です
 * @throws winrt::hresult_error 数値型、範囲又は整数条件が不正ならE_INVALIDARGです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::uint64_t selectionPositive( const JsonValue &value, const std::uint64_t maximum)
{
	requireSelection( value.ValueType() == JsonValueType::Number) ;
	const double number = value.GetNumber() ;	// 整数化前の元JSON数値
	requireSelection( number >= 1.0 && number <= static_cast<double>( maximum)) ;
	const auto integer = static_cast<std::uint64_t>( number) ;	// 範囲確認済みの整数候補
	requireSelection( static_cast<double>( integer) == number) ;
	return integer ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保存した原応答を同じ定義のURLと現在UTCへ照合します
 * @param[in] value 同期中に借用する保存fieldです
 * @param[in] expectedUrl 定義から構成した元の完全URLです
 * @param[in] earliest この応答より先に得た元観測の下限です
 * @param[in] now 許可する元観測の上限UTC秒です
 * @return 保存した四項目を所有する期待値です。HTTP状態と要求数は既定値です
 * @throws winrt::hresult_error 値、URL、順序が不正ならE_INVALIDARGです
 * @throws signed_index_json::Failure<bool> 原hash又はUTCの共通文法が不正な場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorInspectionPageObservation readSelectionPage(
	const JsonValue &value, const std::wstring_view expectedUrl,
	const std::chrono::sys_seconds earliest, const std::chrono::sys_seconds now)
{
	requireSelection( !expectedUrl.empty() && value.ValueType() == JsonValueType::Object) ;
	const auto object = value.GetObject() ;	// 元URL・hash・長さ・UTCだけを許すobject
	requireSelection( object.Size() == 4U) ;
	CollectorInspectionPageObservation page ;	// 保存観測にないHTTP結果は設定しない
	page.finalUrl	= selectionString( selectionField( object, L"url"), expectedUrl.size()) ;
	page.bodySha256 = selectionString( selectionField( object, L"sha256"), 64U) ;
	page.bodyBytes	= selectionPositive( selectionField( object, L"bytes"), MAXIMUM_METADATA_BYTES) ;
	page.observedAtUtc = signed_index_json::utc(
		winrt::to_string( selectionString( selectionField( object, L"observedAtUtc"), 20U)), false) ;
	static_cast<void>( signed_index_json::decodeHash( winrt::to_string( page.bodySha256), false)) ;
	requireSelection( page.finalUrl == expectedUrl &&
					 page.observedAtUtc > std::chrono::sys_seconds{} &&
					 page.observedAtUtc >= earliest && page.observedAtUtc <= now) ;
	return page ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保存した元IDを正規OS値と元パス末尾に照合します
 * @param[in] id UTF-16 lengthと公開文字を検査済みの元IDです
 * @param[in] osId 公式一覧要求の固定OS値です
 * @param[in] basename 元パスから借用したZIP名です
 * @return 六つの十進欄と同じZIP名を持ち、第5欄が対象OSならtrueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool matchesSelectionRowId( std::wstring_view id, const std::wstring_view osId,
										 const std::wstring_view basename)
{
	// 左から六つの数値欄を読み、最後の欄を同じ元ZIP名に限定する
	for( std::size_t field = 0U; field < 6U; ++field) {
		const auto separator = id.find( L'@') ;				// 次の必須区切り
		const auto number	 = id.substr( 0U, separator) ;	// 現在の十進欄
		// 欠落や別OSを持つ保存行を対象の期待値にしない
		if( separator == id.npos || number.empty() ||
		   number.find_first_not_of( L"0123456789") != number.npos ||
		   (field == 4U && number != osId)) {
			return false ;
		}

		id.remove_prefix( separator + 1U) ;
	}

	return id == basename ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式の公開日とタイトルを元の表示文法で検査します
 * @param[in] releaseDate 最大10文字で読み込んだ元日付です
 * @param[in] title 最大512文字で読み込んだ元タイトルです
 * @throws winrt::hresult_error 元表示文法が不正ならE_INVALIDARGです
 */
//------------------------------------------------------------------------------
void validateSelectionRowDisplay( const std::wstring_view releaseDate, const std::wstring &title)
{
	requireSelection(
		releaseDate.size() == 10U && releaseDate[4] == L'/' && releaseDate[7] == L'/' &&
		isOfficialCollectorPublicText( releaseDate, 10U, OfficialCollectorPublicTextKind::DATE)) ;
	const auto dateText = winrt::to_string( releaseDate) ;	// 固定桁の日付を共通の十進文法で読む
	// 四桁の公開年
	const auto year = signed_index_json::decimal( std::string_view( dateText).substr( 0U, 4U), false) ;
	// 二桁の公開月
	const auto month = signed_index_json::decimal( std::string_view( dateText).substr( 5U, 2U), false) ;
	// 二桁の公開日
	const auto day = signed_index_json::decimal( std::string_view( dateText).substr( 8U), false) ;
	const std::chrono::year_month_day date{std::chrono::year{static_cast<int>( year)},
										   std::chrono::month{month},
										   std::chrono::day{day}} ;	// 暦日補正なし
	requireSelection( year != 0U && date.ok()) ;

	std::wstring checkedTitle( title) ;							// 文字検査でのみ既知のOS併記のslashを除く
	const auto	 label = checkedTitle.find( L"Windows 10/11") ;	// 元parserと同じ唯一の例外表記
	// 既知のOS併記部分のslashだけを元parserと同じ空白にして検査する
	if( label != checkedTitle.npos) {
		checkedTitle[label + std::wstring_view( L"Windows 10").size()] = L' ' ;
	}

	requireSelection( isOfficialCollectorPublicText( checkedTitle, MAXIMUM_PUBLIC_TEXT_BYTES)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保存した元行を同じ機種・OS・配布系列の照合条件に戻します
 * @param[in] policy 機種と配布系列を固定する検査済み定義です
 * @param[in] os 同じ一覧で選択したOSです
 * @param[in] object 元の公開値だけを持つ閉じたobjectです
 * @return 同じOSの実一覧で全項目を完全照合するための所有値です
 * @throws winrt::hresult_error 条件、型、公開値の文法が不正ならE_INVALIDARGです
 * @throws signed_index_json::Failure<bool> 共通の十進又はhash文法が不正な場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] AsusModelDriverZipRow readSelectionRow(
	const CollectorAsusModelDriverZipPolicy &policy, const AsusModelDriverZipOs os,
	const JsonObject &object)
{
	requireSelection( object.Size() == 11U) ;
	const auto			  osId = asusModelDriverZipOsId( os) ;	// 同じ一覧の固定OS値
	AsusModelDriverZipRow row{
		.model			 = selectionString( selectionField( object, L"model"), 64U),
		.os				 = os,
		.category		 = selectionString( selectionField( object, L"category"), 512U),
		.id				 = selectionString( selectionField( object, L"id"), 512U),
		.title			 = selectionString( selectionField( object, L"title"), 512U),
		.version		 = selectionString( selectionField( object, L"version"), 23U),
		.releaseDate	 = selectionString( selectionField( object, L"releaseDate"), 10U),
		.globalPath		 = selectionString( selectionField( object, L"globalPath"), 512U),
		.publishedSha256 = selectionString( selectionField( object, L"publishedSha256"), 64U),
		.sha256			 = selectionString( selectionField( object, L"sha256"), 64U),
		.displaySize	 = {},
	} ; // 公式一覧に対して完全照合する元表記
	requireSelection( row.model == policy.model && row.category == policy.category &&
					 selectionString( selectionField( object, L"osId"), 2U) == osId &&
					 row.title.starts_with( policy.titlePrefix) &&
					 isOfficialCollectorPublicText( row.id, MAXIMUM_PUBLIC_TEXT_BYTES) &&
					 parseAsusModelDriverZipPackageVersion( row.version).has_value() &&
					 validAsusAnonymousCdnPlan( {row.model, row.globalPath, L"asus",
												AsusAnonymousCdnPurpose::MODEL_DRIVER_ZIP})) ;
	// 共通CDN経路条件を検査したパス末尾
	const auto basename = std::wstring_view( row.globalPath).substr( row.globalPath.rfind( L'/') + 1U) ;
	requireSelection( basename.starts_with( policy.basenamePrefix) &&
					 matchesSelectionRowId( row.id, osId, basename)) ;
	validateSelectionRowDisplay( row.releaseDate, row.title) ;
	static_cast<void>( signed_index_json::decodeHash( winrt::to_string( row.sha256), false)) ;
	// 正規SHA-256と公表値を大小文字の差だけ許容して照合し、公表表記は保存する
	requireSelection( std::ranges::equal(
		row.publishedSha256, row.sha256, []( const wchar_t published, const wchar_t normalized) {
			return (published >= L'A' && published <= L'F'
						? static_cast<wchar_t>( published - L'A' + L'a')
						: published) == normalized ;
		})) ;

	const auto display = selectionField( object, L"displaySize") ;	// 本体の長さに転用しない表示値
	// 初回一覧が有効な容量表示を持った場合だけ再照合へ渡す
	if( display.ValueType() != JsonValueType::Null) {
		row.displaySize = selectionString( display, 64U) ;
		requireSelection(
			isOfficialCollectorPublicText( *row.displaySize, MAXIMUM_PUBLIC_TEXT_BYTES)) ;
	}

	return row ;
}

} // namespace

//------------------------------------------------------------------------------
// 公開関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIPの私有収集定義を、固定公式ページと対象OS・配布系列へ照合します
 * @param[in] target 同期呼出し中だけ借用する収集定義の元JSONです
 * @return 公開機種・公式ページ・配布系列を元表記で所有し、対象OSを所定順に保持する値です
 * @throws winrt::hresult_error 探索欄、配布先、対象OS又はZIPの内容指定が閉条件に合わない場合です
 * @throws std::bad_alloc 所有値を確保できない場合です
 * @note 通信せず、公式一覧の観測、配布取得又は端末適用性の権限を発行しません
 */
//------------------------------------------------------------------------------
CollectorAsusModelDriverZipPolicy readCollectorAsusModelDriverZipPolicy(
	const winrt::Windows::Data::Json::JsonObject &target)
{
	const auto discovery = target.GetNamedObject( L"discovery") ;	// 固定公式一覧の条件
	const auto rule =
		// 配布系列の追加欄
		discovery.GetNamedObject( COLLECTOR_ASUS_MODEL_DRIVER_ZIP_KEY) ;
	const auto origins = discovery.GetNamedArray( L"allowedPayloadOrigins") ;	// 元配布の起点
	const auto systems = discovery.GetNamedArray( L"targetOs") ;				// 元定義のOS集合
	const auto content = target.GetNamedObject( L"content") ;					// 共通ZIPの内容選択
	const auto selectors =
		// 共通ローダーが相対名を検査する元INF選択
		content.GetNamedArray( L"selectors") ;
	// 一覧の固定通信先を維持し、汎用検索、別配布元、他形式の内容指定や初期レコードと混ぜない
	if( discovery.Size() != 13U || rule.Size() != 2U || content.Size() != 3U ||
	   discovery.GetNamedString( L"kind") != COLLECTOR_ASUS_MODEL_DRIVER_ZIP_DISCOVERY ||
	   discovery.GetNamedString( L"origin") != ASUS_PAGE_ORIGIN ||
	   discovery.GetNamedString( L"systemCode") != L"asus" ||
	   discovery.GetNamedString( L"architecture") != L"X64" ||
	   !discovery.GetNamedString( L"query").empty() ||
	   discovery.GetNamedArray( L"requiredTitleTerms").Size() != 0U ||
	   discovery.GetNamedString( L"fileNameSuffix") != L".zip" || origins.Size() != 1U ||
	   origins.GetStringAt( 0U) != ASUS_PAYLOAD_ORIGIN || systems.Size() == 0U ||
	   systems.Size() > 2U || content.GetNamedString( L"format") != L"ZIP" ||
	   selectors.Size() == 0U || selectors.Size() > 1'024U ||
	   content.GetNamedValue( L"resourceContent").ValueType() !=
		   winrt::Windows::Data::Json::JsonValueType::Null ||
	   target.GetNamedArray( L"retainedRecordIds").Size() != 0U ||
	   target.HasKey( L"scopedModelsSeed")) {
		winrt::throw_hresult( E_INVALIDARG) ;
	}

	CollectorAsusModelDriverZipPolicy policy{
		.pageUrl		= std::wstring( discovery.GetNamedString( L"pageUrl")),
		.model			= std::wstring( discovery.GetNamedString( L"model")),
		.category		= std::wstring( rule.GetNamedString( L"category")),
		.titlePrefix	= std::wstring( rule.GetNamedString( L"titlePrefix")),
		.basenamePrefix = std::wstring( discovery.GetNamedString( L"fileNamePrefix")),
		.systems		= {},
	} ; // 元の大小文字や長さを維持する所有条件
	// 元タイトルは公式一覧と同じ公開文字形状、末尾ファイル名は公式CDNのパス要素に使える文字に限定する
	if( !validAsusModelDriverZipModel( policy.model) ||
	   !isAsusDriverCatalogCategory( policy.category) || policy.titlePrefix.empty() ||
	   policy.titlePrefix.size() > MAXIMUM_TITLE_PREFIX_CHARACTERS ||
	   !isOfficialCollectorPublicText( policy.titlePrefix, MAXIMUM_PUBLIC_TEXT_BYTES) ||
	   policy.basenamePrefix.empty() ||
	   policy.basenamePrefix.size() > MAXIMUM_BASENAME_PREFIX_CHARACTERS ||
	   !isOfficialCollectorPublicText( policy.basenamePrefix, MAXIMUM_PUBLIC_TEXT_BYTES) ||
	   !std::ranges::all_of( policy.basenamePrefix, []( const wchar_t character) {
		   return (character >= L'A' && character <= L'Z') ||
				  (character >= L'a' && character <= L'z') ||
				  (character >= L'0' && character <= L'9') ||
				  std::wstring_view( L"-_.!~*'()").find( character) != std::wstring_view::npos ;
	   })) {
		winrt::throw_hresult( E_INVALIDARG) ;
	}

	// 宣言された最大二件を検査し、別OSを推定で補ったり重複を除いて続行したりしない
	for( const auto &system : systems) {
		const auto name = system.GetString() ;	// 定義が示す正規のクライアントOS名
		// 公式一覧の対象に結べないOSは定義全体を拒否する
		if( name != L"WINDOWS_10" && name != L"WINDOWS_11") {
			winrt::throw_hresult( E_INVALIDARG) ;
		}

		const auto os = name == L"WINDOWS_10"
							? AsusModelDriverZipOs::WINDOWS_10_X64
							: AsusModelDriverZipOs::WINDOWS_11_X64 ;	// 一覧に使う型付き区分
		// 同じ一覧への重複要求を定義段階で拒否する
		if( std::ranges::find( policy.systems, os) != policy.systems.end()) {
			winrt::throw_hresult( E_INVALIDARG) ;
		}

		policy.systems.push_back( os) ;
	}

	std::ranges::sort( policy.systems) ;
	const auto firstOsName = policy.systems.front() == AsusModelDriverZipOs::WINDOWS_10_X64
								 ? L"Windows 10 64-bit"
								 : L"Windows 11 64-bit" ;	// 正規ページ構成に渡す宣言済みOSの表示名
	AsusSupportPageRequest request ;						// 同じ公開機種から構成する正規のページ要求
	// 同じhostにある別機種や別経路も受理せず、登録値を元機種の正規ページへ完全一致させる
	if( !makeAsusPublicModelSupportPageRequest( policy.model, firstOsName, request) ||
	   request.pageUrl != policy.pageUrl) {
		winrt::throw_hresult( E_INVALIDARG) ;
	}

	return policy ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIPの保存済み選択を、元定義と原観測の期限へ照合します
 * @param[in] policy 同期中に借用する、外部定義から検査済みの機種・配布系列・対象OSです
 * @param[in] selection 同期中に借用する未認証の元選択JSONです
 * @param[in] now 元観測の順序と排他的な期限を照合する現在のUTC秒です
 * @return 同じOSの実一覧で元行を完全照合するための独立した所有値です
 * @throws winrt::hresult_error 型、条件、原観測、又は期限が不正ならE_INVALIDARGです
 * @throws std::bad_alloc 所有値を確保できない場合です
 * @note 通信や取得権限を発行せず、本体の長さを保存値から推定しません
 */
//------------------------------------------------------------------------------
CollectorAsusModelDriverZipSelection readCollectorAsusModelDriverZipSelection(
	const CollectorAsusModelDriverZipPolicy &policy, const JsonObject &selection,
	const std::chrono::sys_seconds now)
{
	try {
		requireSelection( selection && selection.Size() == 3U && !policy.systems.empty() &&
						 policy.systems.size() <= 2U &&
						 selectionString( selectionField( selection, L"metadataFormat"),
										 COLLECTOR_ASUS_MODEL_DRIVER_ZIP_DISCOVERY.size()) ==
							 COLLECTOR_ASUS_MODEL_DRIVER_ZIP_DISCOVERY) ;
		const auto listsField = selectionField( selection, L"lists") ;	// OSごとの元観測と結果の配列欄
		requireSelection( listsField.ValueType() == JsonValueType::Array) ;
		const auto lists = listsField.GetArray() ;	// 定義と同じ個数の元一覧
		requireSelection( lists.Size() == policy.systems.size()) ;

		CollectorAsusModelDriverZipSelection selected ;	// 検査後にだけ返す未認証期待値
		selected.productPage =
			readSelectionPage( selectionField( selection, L"productPage"), policy.pageUrl, {}, now) ;
		selected.validUntilUtc =
			selected.productPage.observedAtUtc + INDEX_ACQUISITION_MAX_VALIDITY ;
		requireSelection( now < selected.validUntilUtc) ;
		selected.lists.reserve( policy.systems.size()) ;
		auto previous = selected.productPage.observedAtUtc ;	// 順序を照合した直前の元応答UTC
		bool hasRow{} ;											// 取得対象になり得る元行を一つ以上読み戻した場合だけtrue
		// 定義のOS順に全一覧を検査し、保留したOSの原観測も残す
		for( std::uint32_t index{}; index < lists.Size(); ++index) {
			const auto entry = lists.GetAt( index) ;	// 選択JSON内の一つのOS結果
			requireSelection( entry.ValueType() == JsonValueType::Object) ;
			const auto object = entry.GetObject() ;	// 四つの固定欄を持つ元object
			requireSelection( object.Size() == 4U) ;
			const auto os = policy.systems[index] ;	// 同じ順序で定義に宣言されたOS
			requireSelection( selectionString( selectionField( object, L"osId"), 2U) ==
							 asusModelDriverZipOsId( os)) ;
			CollectorAsusModelDriverZipList list ;	// 所定のOSに対応する所有結果
			list.os = os ;
			list.page =
				readSelectionPage( selectionField( object, L"page"),
								  makeAsusModelDriverZipListUrl( policy.model, os), previous, now) ;
			previous = list.page.observedAtUtc ;

			// 初回の一覧選択で有効な保留理由の元数値
			const auto hold =
				selectionPositive( selectionField( object, L"hold"),
								  static_cast<std::uint64_t>( AsusModelDriverZipHold::INVALID_HASH)) ;
			list.hold	   = static_cast<AsusModelDriverZipHold>( hold) ;
			const auto row = selectionField( object, L"row") ;	// 元行か、保留を示す明示null
			// 選択が成立した場合だけ同じOSの元行を期待値にする
			if( list.hold == AsusModelDriverZipHold::NONE) {
				requireSelection( row.ValueType() == JsonValueType::Object) ;
				list.row = readSelectionRow( policy, os, row.GetObject()) ;
				hasRow	 = true ;
			} else {
				requireSelection( list.hold != AsusModelDriverZipHold::INVALID_SELECTOR &&
								 row.ValueType() == JsonValueType::Null) ;
			}

			selected.lists.push_back( std::move( list)) ;
		}

		requireSelection( hasRow) ;
		return selected ;
	} catch( const signed_index_json::Failure<bool> &) {
		winrt::throw_hresult( E_INVALIDARG) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 再取得したOS別一覧を最初の選択と同じ配布行へ照合する
 * @param[in] policy 元の機種、OSと系列を固定した定義です
 * @param[in] original 初回の正規選択を保持する要求です
 * @param[in] revalidation 同じ取得工程が返した元再観測です
 * @param[in] checkedAtUtc 収集で内容検査を終えたUTC秒です
 * @return 初回に選択されたOSの再観測と、同じ版又は元保留理由です
 * @throws winrt::hresult_error 初回との相違、保留矛盾、または元期限の変更がある場合です
 * @note 元一覧のハッシュ変化は記録し、同じ元行への照合が成立する限り受け入れます
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::vector<CollectorAsusModelDriverZipList>
readCollectorAsusModelDriverZipRevalidation( const CollectorAsusModelDriverZipPolicy &policy,
											const JsonObject						&original,
											const JsonObject						&revalidation,
											const std::chrono::sys_seconds			 checkedAtUtc)
{
	try {
		const auto first = readCollectorAsusModelDriverZipSelection( policy, original,
																	checkedAtUtc) ;	// 初回の正規選択
		requireSelection(
			revalidation.Size() == 3U &&
			signed_index_json::utc( winrt::to_string( revalidation.GetNamedString( L"validUntilUtc")),
								   false) == first.validUntilUtc) ;
		const auto samePage =
			[checkedAtUtc]( const JsonValue							&value,
						   const CollectorInspectionPageObservation &originalPage) {
				// 既存と同じ四項目に絞った比較用の元観測です
				const auto page = readSelectionPage( value, originalPage.finalUrl,
													originalPage.observedAtUtc, checkedAtUtc) ;
				return page.observedAtUtc == originalPage.observedAtUtc &&
					   page.bodyBytes == originalPage.bodyBytes &&
					   page.bodySha256 == originalPage.bodySha256 ;
			} ; // 初回と同じ四つの元値を検証する。キー順には依存しない
		requireSelection( samePage( revalidation.GetNamedValue( L"productPage"), first.productPage)) ;
		const auto lists = revalidation.GetNamedArray( L"lists") ;	// 同じOSの再取得結果
		requireSelection( lists.Size() > 0U && lists.Size() <= first.lists.size()) ;
		std::vector<CollectorAsusModelDriverZipList> result ;	// 初回の選択順を保つ所有観測
		auto previous = first.lists.back().page.observedAtUtc ;	// 再取得時刻は初回一覧全件以降
		// 初回に元行が成立したOSだけ、元の順に一回ずつ再取得する
		for( std::size_t index{}; index < first.lists.size(); ++index) {
			const auto &selected = first.lists[index] ;	// 同じ位置の初回選択
			// 初回の保留OSを新しく追加して取得しない
			if( !selected.row) {
				continue ;
			}

			requireSelection( result.size() < lists.Size()) ;
			// 同じOS位置の再取得行です
			const auto object = lists.GetObjectAt( static_cast<std::uint32_t>( result.size())) ;
			requireSelection( object.Size() == 5U &&
							 object.GetNamedString( L"osId") ==
								 asusModelDriverZipOsId( selected.os) &&
							 samePage( object.GetNamedValue( L"firstPage"), selected.page)) ;
			CollectorAsusModelDriverZipList list ;	// OS別の整合した再観測
			list.os	  = selected.os ;
			list.page = readSelectionPage( object.GetNamedValue( L"page"),
										  makeAsusModelDriverZipListUrl( policy.model, list.os),
										  previous, checkedAtUtc) ;
			previous  = list.page.observedAtUtc ;
			const auto status =
				selectionPositive( object.GetNamedValue( L"hold"),
								  static_cast<std::uint64_t>(
									  AsusModelDriverZipHold::ROW_CHANGED)) ;	// 元解析の保留区分
			list.hold	   = static_cast<AsusModelDriverZipHold>( status) ;
			const auto row = object.GetNamedValue( L"row") ;	// 一致した版、又は明示null
			// 版、配布パス、公表hash、日付、表示表記を初回と同じ元行へ戻す
			if( list.hold == AsusModelDriverZipHold::NONE) {
				list.row = readSelectionRow( policy, list.os, row.GetObject()) ;
				requireSelection( list.row == selected.row) ;
			} else {
				requireSelection( list.hold != AsusModelDriverZipHold::INVALID_SELECTOR &&
								 row.ValueType() == JsonValueType::Null) ;
			}

			result.push_back( std::move( list)) ;
		}

		requireSelection( result.size() == lists.Size()) ;
		return result ;
	} catch( const signed_index_json::Failure<bool> &) {
		winrt::throw_hresult( E_INVALIDARG) ;
	}
}

} // namespace drivercrate
