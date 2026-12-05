//------------------------------------------------------------------------------
/**
 * @file asus_model_driver_zip_evidence.h
 * @brief 公開ASUS機種別ZIPの元配布票と時刻を確認します
 * @version 01.00.00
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
 * </pre>
 * @note 同期中だけ借用した閉じた元証拠を検査します。通信・永続状態・取得権限を操作しません
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "platform/asus_catalog_parser.h"
#include "platform/official_http_client.h"
#include <chrono>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <winrt/Windows.Data.Json.h>

namespace drivercrate {

// ASUSのOS別公式一覧で通常のドライバーZIPを選択する探索形式
inline constexpr std::wstring_view COLLECTOR_ASUS_MODEL_DRIVER_ZIP_DISCOVERY =
	L"ASUS_MODEL_DRIVER_ZIP_V1" ;
// 探索定義で一覧の区分と元タイトル接頭辞を指定する欄
inline constexpr std::wstring_view COLLECTOR_ASUS_MODEL_DRIVER_ZIP_KEY = L"asusModelDriverZip" ;

/** @brief 私有収集定義に固定したASUS公開機種・対象OS・ZIP配布系列を所有します */
struct CollectorAsusModelDriverZipPolicy {
	/// 固定公開機種から構成した正規の公式サポートページURL
	std::wstring					  pageUrl ;
	/// 公式一覧に送る元表記の公開機種名
	std::wstring					  model ;
	/// 一覧の非boot-criticalドライバー区分の元表記
	std::wstring					  category ;
	/// 一覧のタイトルと大小文字を区別して照合する系列接頭辞
	std::wstring					  titlePrefix ;
	/// 公式ZIPの末尾ファイル名と大小文字を区別して照合する系列接頭辞
	std::wstring					  basenamePrefix ;
	/// 宣言されたWindows x64の区分だけを、Windows 10、Windows 11の順で保持する
	std::vector<AsusModelDriverZipOs> systems ;
} ;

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
[[nodiscard]] CollectorAsusModelDriverZipPolicy readCollectorAsusModelDriverZipPolicy(
	const winrt::Windows::Data::Json::JsonObject &target) ;

/** @brief 同じ対象OSの原観測と元一覧の選択結果を所有します */
struct CollectorAsusModelDriverZipList {
	/// 定義で固定した公式一覧の対象OS
	AsusModelDriverZipOs				 os{AsusModelDriverZipOs::WINDOWS_11_X64} ;
	/// 保存した元一覧のURL・長さ・SHA-256・UTC。実HTTPの終端情報は持ちません
	CollectorInspectionPageObservation	 page ;
	/// 元行を選べなかった理由。元行ありの場合はNONE
	AsusModelDriverZipHold				 hold{AsusModelDriverZipHold::NOT_EVALUATED} ;
	/// 同じOSの一覧で本体転送前に完全照合する元行。保留時は空
	std::optional<AsusModelDriverZipRow> row ;
} ;

/** @brief 未認証の保存値から戻した、同じ公式一覧の再照合条件を所有します */
struct CollectorAsusModelDriverZipSelection {
	/// 保存した元機種ページのURL・長さ・SHA-256・UTC
	CollectorInspectionPageObservation			 productPage ;
	/// 定義の対象OSと同じ個数・順序で保持する元一覧の結果
	std::vector<CollectorAsusModelDriverZipList> lists ;
	/// 最初の原観測に既存の最大有効期間を加えたUTC秒。再照合で延長しません
	std::chrono::sys_seconds					 validUntilUtc{} ;
} ;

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
[[nodiscard]] CollectorAsusModelDriverZipSelection readCollectorAsusModelDriverZipSelection(
	const CollectorAsusModelDriverZipPolicy		 &policy,
	const winrt::Windows::Data::Json::JsonObject &selection, std::chrono::sys_seconds now) ;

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
readCollectorAsusModelDriverZipRevalidation(
	const CollectorAsusModelDriverZipPolicy		 &policy,
	const winrt::Windows::Data::Json::JsonObject &original,
	const winrt::Windows::Data::Json::JsonObject &revalidation,
	const std::chrono::sys_seconds				  checkedAtUtc) ;

} // namespace drivercrate
