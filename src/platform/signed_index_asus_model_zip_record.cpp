//------------------------------------------------------------------------------
/**
 * @file signed_index_asus_model_zip_record.cpp
 * @brief ASUS機種別ZIPの索引行の構造と元収集証拠を検査します
 * @version 01.03.00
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
 * Ver.01.01.00 Shunji Ogawa  2026/11/29  同じ元検査から端末照合用の型付き証拠を構成
 * Ver.01.02.00 Shunji Ogawa  2026/11/29  同じ元検査から一覧再照合とZIP内容検査の型付き証拠を構成
 * Ver.01.03.00 Shunji Ogawa  2026/11/30  四要素と暦日形式の公式パッケージ版を読み取る
 * </pre>
 * @note 元行から収集時刻や期限を再発行しません。通信や取得権限の発行は行いません
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------

#include "platform/signed_index_asus_model_zip_record.h"

#include "core/index_capacity_limits.h"
#include "core/pending_reference_version.h"
#include "platform/asus_catalog_parser.h"
#include "platform/asus_model_driver_zip_evidence.h"
#include "platform/collector_json_reader_internal.h"
#include "platform/official_download_workspace.h"
#include "platform/official_driver_package.h"
#include "platform/official_file_verifier.h"
#include "platform/signed_index_json_internal.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <new>
#include <objbase.h>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <windows.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/base.h>

namespace drivercrate {
namespace {

using Array	 = winrt::Windows::Data::Json::JsonArray ;
using Object = winrt::Windows::Data::Json::JsonObject ;
using Value	 = winrt::Windows::Data::Json::JsonValue ;
using signed_index_json::require ;

//------------------------------------------------------------------------------
// 定数定義
//------------------------------------------------------------------------------

constexpr std::wstring_view ROW_SCHEMA =
	L"driver-index-asus-model-driver-zip-record-v1" ;	// 元の行用途
constexpr std::uint64_t MAXIMUM_ARCHIVE_BYTES =
	2ULL * 1024ULL * 1024ULL * 1024ULL ;	// 共通ZIPの一応答上限

//------------------------------------------------------------------------------
// 内部関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 元行の重複キー、深さ、UTF-8と整数の原文法を確認します
 * @param[in] raw 同期中に借用する一行です
 * @throws collector_json::JsonFailure JSON構文、容量、重複キー又は整数の原表記が不正です
 * @note 数値をDOMへ渡す前に小数・指数と32bit超過を拒否します
 */
//------------------------------------------------------------------------------
void scanRecordJson( const std::string_view raw)
{
	const std::function<bool()> cancel ;										// 短い行の同期検査に取消しは指定しません
	collector_json::Reader reader( raw, index_capacity::RECORD_BYTES, cancel) ;	// 元行を借用します
	// DOMへ渡す前に全値を消費します。数値の位置はこの用途の固定欄に絞ります
	reader.object( 1U, [&reader]( const std::string_view key) {
		// ZIPの実長は元の十進整数だけを認めます
		if( key == "archiveBytes") {
			reader.unsignedInteger() ;
		}
		// 原観測の実長と明示OSの全数値を丸めずに読みます
		else if( key == "productPage" || key == "firstListPage" || key == "listPage" ||
				key == "modelsPlatform") {
			const bool platform = key == "modelsPlatform" ;	// 全欄を整数に限定する場合だけtrueです
			// 同期中だけreaderを借用し、ページの他の値も構文検査します
			reader.object( 2U, [&reader, platform]( const std::string_view member) {
				// 明示OSは全値、ページでは実長だけが整数です
				if( platform || member == "bytes") {
					reader.unsignedInteger() ;
				} else {
					reader.value( 3U) ;
				}
			}) ;
		} else {
			// 配布行・INF・Modelsも全階層のキーと値を検査します
			reader.value( 2U) ;
		}
	}) ;
	reader.finish() ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元の機種別公開条件を既存の収集定義読取りへ渡します
 * @param[in] record 同期中だけ借用する元索引行です
 * @param[in] product 同じ元行の公式機種ページ観測です
 * @param[in] release 同じ元行の公式配布票です
 * @param[in] osName 公式一覧に対応する収集定義のOS名です
 * @return 公式機種・ページ・系列・OSを照合した所有値です
 * @throws winrt::hresult_error 原値の型又は公式条件が不正な場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorAsusModelDriverZipPolicy readRecordPolicy( const Object			&record,
																 const Object			&product,
																 const Object			&release,
																 const std::wstring_view osName)
{
	// 収集定義の固定欄を置き、元行を含む可変欄だけを次で結びます
	const auto target	 = Object::Parse( LR"({
		"discovery":{"kind":"ASUS_MODEL_DRIVER_ZIP_V1","origin":"https://www.asus.com/",
			"query":"","requiredTitleTerms":[],"fileNameSuffix":".zip","systemCode":"asus",
			"architecture":"X64","allowedPayloadOrigins":["https://dlcdnta.asus.com/"],
			"asusModelDriverZip":{}},
		"content":{"format":"ZIP","selectors":[],"resourceContent":null},"retainedRecordIds":[]})") ;
	const auto discovery = target.GetNamedObject( L"discovery") ;			// 元定義と同じ固定探索欄です
	const auto rule = discovery.GetNamedObject( L"asusModelDriverZip") ;	// 元の分類と配布系列です
	const auto selectors =
		// 一つの元INFです
		target.GetNamedObject( L"content").GetNamedArray( L"selectors") ;
	Array systems ;	// 今回の一行に対応する単一OSです
	systems.Append( Value::CreateStringValue( osName)) ;
	discovery.Insert( L"targetOs", systems) ;
	discovery.Insert( L"pageUrl", product.GetNamedValue( L"url")) ;
	discovery.Insert( L"model", release.GetNamedValue( L"model")) ;
	discovery.Insert( L"fileNamePrefix", record.GetNamedValue( L"basenamePrefix")) ;
	rule.Insert( L"category", release.GetNamedValue( L"category")) ;
	rule.Insert( L"titlePrefix", record.GetNamedValue( L"titlePrefix")) ;
	selectors.Append( record.GetNamedObject( L"inf")) ;
	return readCollectorAsusModelDriverZipPolicy( target) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式配布票と三つの元観測を既存の初回選択・再照合契約で読み戻します
 * @param[in] record 同期中に借用する元索引行です
 * @param[in] product 同じ元行の公式機種ページ観測です
 * @param[in] release 同じ元行の公式配布票です
 * @param[in] osName 公式一覧に対応する収集定義のOS名です
 * @param[in] checkedAtUtc 内容検査を終えた原UTC秒です
 * @param[in,out] acquisition 照合成功時に公式機種ページURL、系列、元一覧と元配布行を設定する所有値です
 * @return 元の公式パッケージ版の形式と順位です
 * @throws std::bad_alloc 所有データを確保できない場合です
 * @throws winrt::hresult_error 原値、時刻、原期限又は経路が不正な場合です
 * @throws signed_index_json::Failure<bool> 配布行の再照合又は数値版の確認が成立しない場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] AsusModelDriverZipPackageVersion verifyRelease(
	const Object &record, const Object &product, const Object &release,
	const std::wstring_view osName, const std::chrono::sys_seconds checkedAtUtc,
	AsusModelZipAcquisitionEvidence &acquisition)
{
	auto policy =
		// 同じ公式機種・OS・系列です
		readRecordPolicy( record, product, release, osName) ;
	const auto firstPage = record.GetNamedObject( L"firstListPage") ;	// 同OSの初回一覧です
	const auto page		 = record.GetNamedObject( L"listPage") ;		// 同OSの再照合一覧です
	const auto os		 = release.GetNamedValue( L"osId") ;			// 同じ型付きOSへ照合する元IDです
	const auto hold		 = Value::CreateNumberValue(
		 // 元行の選択は成立済みです
		 static_cast<double>( AsusModelDriverZipHold::NONE)) ;
	Object firstList ;	// 完全な元行が成立した単一OSの初回結果です
	firstList.Insert( L"osId", os) ;
	firstList.Insert( L"page", firstPage) ;
	firstList.Insert( L"hold", hold) ;
	firstList.Insert( L"row", release) ;
	Array firstLists ;	// 共通入口の単一OSの一覧集合です
	firstLists.Append( firstList) ;
	Object selection ;	// 既存の原期限を計算する初回選択の閉集合です
	selection.Insert( L"metadataFormat",
					 Value::CreateStringValue( COLLECTOR_ASUS_MODEL_DRIVER_ZIP_DISCOVERY)) ;
	selection.Insert( L"productPage", product) ;
	selection.Insert( L"lists", firstLists) ;

	Object checkedList ;	// 同じ配布行に結ぶ原観測を変更せず再構成します
	checkedList.Insert( L"osId", os) ;
	checkedList.Insert( L"firstPage", firstPage) ;
	checkedList.Insert( L"page", page) ;
	checkedList.Insert( L"hold", hold) ;
	checkedList.Insert( L"row", release) ;
	Array checkedLists ;	// 同じ単一OSの再照合結果です
	checkedLists.Append( checkedList) ;
	Object revalidation ;	// 初回と同じ公式ページと排他的な原期限です
	revalidation.Insert( L"productPage", product) ;
	revalidation.Insert( L"lists", checkedLists) ;
	revalidation.Insert( L"validUntilUtc", record.GetNamedValue( L"validUntilUtc")) ;
	auto lists = readCollectorAsusModelDriverZipRevalidation(
		policy, selection, revalidation, checkedAtUtc) ;	// 初回選択も同じ契約で照合します
	require( lists.size() == 1U && lists.front().row.has_value(), false) ;
	auto	  &verified = lists.front() ;	// 元の機種ページと両方の一覧へ照合した元再観測です
	const auto version =
		// 元配布版を比較値にします
		parseAsusModelDriverZipPackageVersion( verified.row->version) ;
	require( version.has_value(), false) ;
	acquisition.release		   = std::move( *verified.row) ;
	acquisition.titlePrefix	   = std::move( policy.titlePrefix) ;
	acquisition.basenamePrefix = std::move( policy.basenamePrefix) ;
	acquisition.productPageUrl = std::move( policy.pageUrl) ;
	acquisition.listPage	   = std::move( verified.page) ;
	return *version ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元投影と同じ長さ・制御文字条件で表示文字列を検査します
 * @param[in] value UTF-16の借用値です
 * @param[in] maximum 許可するUTF-16 code unitの上限です
 * @return 一文字以上の有限な元文字列であればtrueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isRecordText( const std::wstring_view value, const std::size_t maximum)
{
	return !value.empty() && value.size() <= maximum &&
		   std::ranges::all_of( value, []( const wchar_t character) {
			   return character >= L' ' && character != L'\x7f' ;
		   }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief INFの元DriverVer日付を暦日として検査します
 * @param[in] value 元の日付文字列です
 * @return 元の月日年又は年月日表記が実在する暦日ならtrueです
 * @throws signed_index_json::Failure<bool> 十進桁を含まない欄がある場合です
 * @note 元の表記と年を正規化せず、公式一覧の公開日とは独立に検査します
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isDriverDate( const std::string_view value)
{
	const auto firstSeparator = value.find_first_of( "/-") ;	// 日付の最初の区切りです
	// 区切りがない値から年月日を推測しません
	if( firstSeparator == value.npos) {
		return false ;
	}

	const auto secondSeparator =
		// 同じ二番目の区切りです
		value.find( value[firstSeparator], firstSeparator + 1U) ;
	// 日付の三欄を同じ区切りで完全に読む必要があります
	if( secondSeparator == value.npos) {
		return false ;
	}

	const auto first = value.substr( 0U, firstSeparator) ;	// 年又は月の元欄です
	const auto second =
		// 月又は日です
		value.substr( firstSeparator + 1U, secondSeparator - firstSeparator - 1U) ;
	const auto third	 = value.substr( secondSeparator + 1U) ;	// 日又は年の元欄です
	const bool yearFirst = first.size() == 4U ;						// 元検査が保持する年月日表記です
	const auto yearText	 = yearFirst ? first : third ;				// 四桁の年欄です
	const auto monthText = yearFirst ? second : first ;				// 一桁又は二桁の月欄です
	const auto dayText	 = yearFirst ? third : second ;				// 一桁又は二桁の日欄です
	// 補正しない年・月・日を得るため、欄を有限桁数に限定します
	if( yearText.size() != 4U || monthText.empty() || monthText.size() > 2U || dayText.empty() ||
	   dayText.size() > 2U) {
		return false ;
	}

	const auto year	 = signed_index_json::decimal( yearText, false) ;	// 0年は拒否します
	const auto month = signed_index_json::decimal( monthText, false) ;	// 暦月です
	const auto day	 = signed_index_json::decimal( dayText, false) ;	// 暦日です
	const std::chrono::year_month_day date{
		std::chrono::year{static_cast<int>( year)}, std::chrono::month{month},
		std::chrono::day{day}} ;	// 月末やうるう年も補正しない日付です
	return year != 0U && date.ok() ;
}

//------------------------------------------------------------------------------
/**
 * @brief 署名済みINFとCATの元位置・ハッシュ・公開欄を照合します
 * @param[in] inf 同期中に借用する元INFとCATの情報です
 * @param[in,out] deviceMatch 照合成功時に元DriverVerの版・日付とClassGUIDを設定する所有値です
 * @param[in,out] acquisition 照合成功時に元位置・SHA-256・Provider・署名者を設定する所有値です
 * @throws std::bad_alloc 所有データを確保できない場合です
 * @throws winrt::hresult_error 元欄の型や必須キーが一致しない場合です
 * @throws signed_index_json::Failure<bool> 元位置、公開欄、ClassGUID又はハッシュが不正な場合です
 */
//------------------------------------------------------------------------------
void verifyInf( const Object &inf, AsusModelZipDeviceMatchEvidence &deviceMatch,
			   AsusModelZipAcquisitionEvidence &acquisition)
{
	require( inf.Size() == 10U, false) ;
	const auto nested  = inf.GetNamedString( L"nestedArchiveIdentity") ;	// 元ZIPに直置きなら空です
	const auto member  = inf.GetNamedString( L"infIdentity") ;				// 同じZIP内の元INFです
	const auto catalog = inf.GetNamedString( L"catalogIdentity") ;			// Windowsが選んだ元CATです
	require( (nested.empty() || isSafeOfficialArchiveMember( nested, L'/')) &&
				isSafeOfficialArchiveMember( member, L'/') && member.size() > 4U &&
				CompareStringOrdinal( member.c_str() + member.size() - 4U, 4, L".inf", 4, TRUE) ==
					CSTR_EQUAL &&
				isSafeOfficialArchiveMember( catalog, L'/') && catalog.size() > 4U &&
				CompareStringOrdinal( catalog.c_str() + catalog.size() - 4U, 4, L".cat", 4, TRUE) ==
					CSTR_EQUAL,
			false) ;
	const auto infSha256	 = inf.GetNamedString( L"infSha256") ;		// 元INFのダイジェストです
	const auto catalogSha256 = inf.GetNamedString( L"catalogSha256") ;	// 元CATのダイジェストです
	// 検査済みINFとCATの元ダイジェストを同じ正規表記で要求します
	static_cast<void>( signed_index_json::decodeHash( winrt::to_string( infSha256), false)) ;
	static_cast<void>( signed_index_json::decodeHash( winrt::to_string( catalogSha256), false)) ;

	const auto classText = inf.GetNamedString( L"classGuid") ;	// 元のClassGUID表記です
	GUID	   classGuid{} ;									// Windowsで検査する元ClassGUIDです
	require( classText.size() == 38U && classText.front() == L'{' && classText.back() == L'}' &&
				CLSIDFromString( classText.c_str(), &classGuid) == S_OK &&
				!IsEqualGUID( classGuid, GUID_NULL),
			false) ;
	const auto version	 = inf.GetNamedString( L"driverVersion") ;		// INFが保持する原版です
	const auto date		 = inf.GetNamedString( L"driverDate") ;			// 同じDriverVerの元暦日です
	const auto provider	 = inf.GetNamedString( L"provider") ;			// 元INFの提供者です
	const auto publisher = inf.GetNamedString( L"verifiedPublisher") ;	// 元CATの検証済み署名者です
	require( isRecordText( version, 512U) && parseFourPartDriverVersion( version).has_value() &&
				isDriverDate( winrt::to_string( date)) && isRecordText( provider, 512U) &&
				isRecordText( publisher, 512U),
			false) ;
	deviceMatch.driverVersion		  = std::wstring{version} ;
	deviceMatch.driverDate			  = std::wstring{date} ;
	deviceMatch.classGuid			  = classGuid ;
	acquisition.nestedArchiveIdentity = std::wstring{nested} ;
	acquisition.infIdentity			  = std::wstring{member} ;
	acquisition.catalogIdentity		  = std::wstring{catalog} ;
	acquisition.infSha256			  = std::wstring{infSha256} ;
	acquisition.catalogSha256		  = std::wstring{catalogSha256} ;
	acquisition.provider			  = std::wstring{provider} ;
	acquisition.verifiedPublisher	  = std::wstring{publisher} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式OSの選択と同じ明示Windowsの観測条件を検査します
 * @param[in] platform 同期中に借用する元観測点です
 * @param[in] os 同じ元配布行と照合した公式OSです
 * @return 照合した明示Windowsの元観測条件です
 * @throws winrt::hresult_error 元欄の型や必須キーが一致しない場合です
 * @throws signed_index_json::Failure<bool> 元観測点が指定したx64 client条件と異なる場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] OfficialInfModelsPlatform verifyModelsPlatform( const Object		 &platform,
															 AsusModelDriverZipOs os)
{
	const OfficialInfModelsPlatform expected{
		.buildNumber = os == AsusModelDriverZipOs::WINDOWS_10_X64 ? 19045U : 26100U,
	} ; // 公式OSに結ぶ元の明示観測条件です
	require( platform.Size() == 6U &&
				platform.GetNamedNumber( L"majorVersion") == expected.majorVersion &&
				platform.GetNamedNumber( L"minorVersion") == expected.minorVersion &&
				platform.GetNamedNumber( L"buildNumber") == expected.buildNumber &&
				platform.GetNamedNumber( L"processorArchitecture") ==
					expected.processorArchitecture &&
				platform.GetNamedNumber( L"productType") == expected.productType &&
				platform.GetNamedNumber( L"suiteMask") == expected.suiteMask,
			false) ;
	return expected ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元Modelsの節と公開ID種別を有限に検査します
 * @param[in] models 同期中に借用する同じ明示OSの元Modelsです
 * @param[out] hardwareIds 空で渡す元Hardware ID列です。成功時は元順の完全な値を保持し、失敗時は破棄が必要です
 * @param[out] sections 空で渡す元Models節です。成功時は両種別の公開IDを保持し、失敗時は破棄が必要です
 * @return HardwareとCompatibleを合わせた元IDの数です
 * @throws std::bad_alloc Modelsの所有値を確保できない場合です
 * @throws winrt::hresult_error 元欄の型や必須キーが一致しない場合です
 * @throws signed_index_json::Failure<bool> 内容、件数、又はHardware IDの存在が成立しない場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::size_t collectPublicIds( const Array				 &models,
										   std::vector<std::wstring> &hardwareIds,
										   std::vector<OfficialInfPublishedModelSection> &sections)
{
	std::size_t count{} ;	// 元型を保った全節のID総数です
	// 元投影が使うOSの全節を、節名と型付きIDの元順で確認します
	for( const auto &item : models) {
		const auto section = item.GetObject() ;							// 一つの元Models節です
		const auto name	   = section.GetNamedString( L"modelSection") ;	// 元節名です
		require( section.Size() == 2U && isRecordText( name, 255U), false) ;
		OfficialInfPublishedModelSection original ;	// 種別別に元順の完全な値を保持する一節です
		original.modelSection = std::wstring{name} ;
		// 片方のID型を省略せず、元の全IDを上限まで照合します
		for( const auto &entry : section.GetNamedArray( L"pnpIds")) {
			const auto id	 = entry.GetObject() ;				// 元節の一つの型付きIDです
			const auto kind	 = id.GetNamedString( L"kind") ;	// 元フィールドの型です
			const auto value = id.GetNamedString( L"value") ;	// 元フィールドの公開IDです
			require( ++count <= index_capacity::RECORD_IDS && id.Size() == 2U &&
						(kind == L"HARDWARE" || kind == L"COMPATIBLE") && !value.empty() &&
						value.size() <= 512U &&
						std::ranges::all_of( std::wstring_view{value},
											[]( const wchar_t character) {
												return character >= L'!' && character <= L'~' ;
											}),
					false) ;
			// 端末照合には元Hardware欄の完全な値だけを使用します
			if( kind == L"HARDWARE") {
				hardwareIds.emplace_back( std::wstring_view{value}) ;
				original.hardwareIds.push_back( hardwareIds.back()) ;
			} else {
				// Compatible欄は取得後に比較する元節へ保持します
				original.compatibleIds.emplace_back( std::wstring_view{value}) ;
			}
		}

		sections.push_back( std::move( original)) ;
	}

	require( !hardwareIds.empty(), false) ;
	return count ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元投影と同じ小文字相対名を系列IDの計算用に作ります
 * @param[in] value 安全なASCIIを検査済みの元相対位置です
 * @return 比較にだけ使う小文字名です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring lowerArchiveIdentity( const std::wstring_view value)
{
	std::wstring lower( value) ;	// 元の相対位置を変更しない所有コピーです
	// 元投影のtowlowerと同じASCII小文字値をロケールへ依存せず作ります
	std::ranges::transform( lower, lower.begin(), []( const wchar_t character) {
		return character >= L'A' && character <= L'Z'
				   ? static_cast<wchar_t>( character - L'A' + L'a')
				   : character ;
	}) ;
	return lower ;
}

//------------------------------------------------------------------------------
/**
 * @brief 系列・OS・同INFの位置を元投影と同じSHA-256へ照合します
 * @param[in] record 同期中に借用する元索引行です
 * @param[in] osId 照合済みの公式一覧の対象OSです
 * @param[in] acquisition 検査済みの元書庫とINFの相対位置を保持する値です
 * @return 照合した元レコードIDです
 * @throws std::bad_alloc 所有値又はハッシュ計算の領域を確保できない場合です
 * @throws winrt::hresult_error 元欄の型の不一致又は文字列の符号化に失敗した場合です
 * @throws signed_index_json::Failure<bool> 系列IDやレコードIDの文法又は照合が成立しない場合です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string verifyRecordId( const Object &record, const std::wstring_view osId,
										 const AsusModelZipAcquisitionEvidence &acquisition)
{
	const auto family	= record.GetNamedString( L"familyId") ;	// 元収集系列のSHA-256です
	const auto recordId = record.GetNamedString( L"recordId") ;	// 元投影が付けたSHA-256です
	static_cast<void>( signed_index_json::decodeHash( winrt::to_string( family), false)) ;
	static_cast<void>( signed_index_json::decodeHash( winrt::to_string( recordId), false)) ;
	const auto nested = lowerArchiveIdentity(
		// 小文字の内側書庫位置です
		acquisition.nestedArchiveIdentity) ;
	const auto member =
		// 小文字の元INF位置です
		lowerArchiveIdentity( acquisition.infIdentity) ;
	const std::array<std::wstring_view, 5U> fields{ROW_SCHEMA, family, osId, nested,
												   member} ;	// 元配列の五つの値です
	std::string identity{"["} ;									// ハッシュ専用の正規配列です。入力の元行は変更しません
	// 配列の値を収集側canonicalと同じ文字列符号化と区切りで連結します
	for( const auto field : fields) {
		// 二つ目以降の値の前に正規区切りを入れます
		if( identity.size() > 1U) {
			identity += ',' ;
		}

		identity += winrt::to_string( Value::CreateStringValue( field).Stringify()) ;
	}

	identity += ']' ;
	std::wstring digest ;											// 共通SHA-256で得た小文字hexです
	const auto	 error = computeBytesSha256( identity, digest) ;	// ハッシュ計算の元診断です
	// 領域確保の失敗を行データの不正に読み替えません
	if( error == static_cast<NativeError>( E_OUTOFMEMORY)) {
		throw std::bad_alloc{} ;
	}

	require( error == 0U && std::wstring_view{digest} == std::wstring_view{recordId}, false) ;
	return winrt::to_string( recordId) ;
}

} // namespace

//------------------------------------------------------------------------------
// 公開関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 元の公表SHA-256まで指定して同じ公式一覧の再照合条件を作ります
 * @return この証拠が生存して変更されない間だけ有効な借用条件です
 */
//------------------------------------------------------------------------------
AsusModelDriverZipSelector AsusModelZipAcquisitionEvidence::selector() const & noexcept
{
	return {.model					 = release.model,
			.os						 = release.os,
			.category				 = release.category,
			.titlePrefix			 = titlePrefix,
			.basenamePrefix			 = basenamePrefix,
			.expectedPublishedSha256 = release.publishedSha256} ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIP索引の元行を収集時の形式と照合します
 * @param[in] raw 同期中に借用する一行の元UTF-8バイトです
 * @return 元バイトと端末内照合・一覧再照合・ZIP内容検査の証拠を所有する行です。形式や元観測の照合に失敗した場合は空です
 * @throws std::bad_alloc 所有データを確保できない場合です
 * @note 元の内容検査時刻における期限を照合します。通信、取得権限の発行、署名検査は行いません
 */
//------------------------------------------------------------------------------
std::optional<AsusModelZipIndexRecord> decodeAsusModelZipIndexRecord( const std::string_view raw)
{
	try {
		scanRecordJson( raw) ;
		const auto record = Object::Parse( winrt::to_hstring( raw)) ;	// 有限構文を検査済みの元行です
		const auto length = record.GetNamedNumber( L"archiveBytes") ;	// 元ZIPの実長を保持します
		require( record.Size() == 15U && record.GetNamedString( L"schema") == ROW_SCHEMA &&
					length >= 1.0 && length <= static_cast<double>( MAXIMUM_ARCHIVE_BYTES),
				false) ;
		const auto release =
			// 同じOSの公式一覧で確認した配布票です
			record.GetNamedObject( L"release") ;
		const auto osId = release.GetNamedString( L"osId") ;	// 公式一覧の固定OS IDです
		const bool windows10 =
			osId ==
			asusModelDriverZipOsId(
				AsusModelDriverZipOs::WINDOWS_10_X64) ;	// 公式OSがWindows 10の場合だけtrueです
		require( windows10 || osId == asusModelDriverZipOsId( AsusModelDriverZipOs::WINDOWS_11_X64),
				false) ;
		const auto osName = windows10 ? L"WINDOWS_10" : L"WINDOWS_11" ;	// 収集定義の正規OS名です
		const auto product =
			// 公式機種ページで得た初回観測です
			record.GetNamedObject( L"productPage") ;
		const auto checkedAt =
			signed_index_json::utc( winrt::to_string( record.GetNamedString( L"checkedAtUtc")),
								   false) ;				// 内容検査の原UTC秒です
		AsusModelZipAcquisitionEvidence acquisition ;	// 元行の全検査が終わるまで外部へ渡しません
		const auto						releaseVersion =
			// 元配布版です
			verifyRelease( record, product, release, osName, checkedAt, acquisition) ;
		acquisition.archiveBytes = static_cast<std::uint64_t>( length) ;
		AsusModelZipDeviceMatchEvidence
			deviceMatch ;	// 検査済みの元行と元INFから構成する照合証拠です
		deviceMatch.model = acquisition.release.model ;
		deviceMatch.os	  = acquisition.release.os ;
		const auto inf	  = record.GetNamedObject( L"inf") ;	// 同じ元ZIPで検査した元INFとCATです
		verifyInf( inf, deviceMatch, acquisition) ;
		acquisition.modelsPlatform =
			verifyModelsPlatform( record.GetNamedObject( L"modelsPlatform"), deviceMatch.os) ;
		deviceMatch.observedBuild = acquisition.modelsPlatform.buildNumber ;
		const auto publicIdCount =
			// 元の全IDを検査し、端末照合用のHardware列とも結びます
			collectPublicIds( record.GetNamedArray( L"models"), deviceMatch.hardwareIds,
							 acquisition.models) ;
		return AsusModelZipIndexRecord{
			.originalBytes		= std::string{raw},
			.recordId			= verifyRecordId( record, osId, acquisition),
			.releaseVersion		= releaseVersion,
			.firstObservedAtUtc = signed_index_json::utc(
				winrt::to_string( product.GetNamedString( L"observedAtUtc")), false),
			.checkedAtUtc  = checkedAt,
			.validUntilUtc = signed_index_json::utc(
				winrt::to_string( record.GetNamedString( L"validUntilUtc")), false),
			.publicIdCount = publicIdCount,
			.deviceMatch   = std::move( deviceMatch),
			.acquisition   = std::move( acquisition),
		} ;
	} catch( const collector_json::JsonFailure &) {
		return std::nullopt ;
	} catch( const signed_index_json::Failure<bool> &) {
		return std::nullopt ;
	} catch( const winrt::hresult_error &failure) {
		// WinRTの領域確保の失敗もC++の確保失敗として伝えます
		if( failure.code() == E_OUTOFMEMORY) {
			throw std::bad_alloc{} ;
		}

		return std::nullopt ;
	}
}

} // namespace drivercrate
