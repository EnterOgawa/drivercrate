//------------------------------------------------------------------------------
/**
 * @file collector_public_release_index.h
 * @brief 外部定義で宣言した公開リリースの索引と配布表を結合します
 * @version 01.06.00
 * @date 2026/11/19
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
 * @par 更新履歴
 * <pre>
 * VerNo.       author         update      comment
 * Ver.01.00.00 Shunji Ogawa   2026/11/19  新規作成
 * Ver.01.01.00 Shunji Ogawa   2026/11/19  原配布表の必須ファームウェア条件を定義へ追加
 * Ver.01.02.00 Shunji Ogawa   2026/11/19  照合済み機器条件を収集結果へ継承
 * Ver.01.03.00 Shunji Ogawa   2026/11/20  公式配布表の機種別PCI対象集合を追加
 * Ver.01.04.00 Shunji Ogawa   2026/11/20  取得直前に確認した機種別対象を所有観測へ継承
 * Ver.01.05.00 Shunji Ogawa   2026/11/23  確認済み私有配布の元二頁を選択と再照合に接続
 * Ver.01.06.00 Shunji Ogawa   2026/11/24  機種とOSが一致する公式リリース履歴の観測を保持
 * </pre>
 * @note 借用した同期readerで確認した公開観測だけを返し、取得権限を発行しません
 * @see docs/adr/0514-public-release-index-collection.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "platform/official_http_client.h"
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <winrt/Windows.Data.Json.h>

namespace drivercrate {

struct CollectorReviewedDirectoryPolicy ;
struct CollectorReviewedDirectorySelection ;

// 公式履歴から一回の選択で読む索引と、起点と配布表を加えた全頁の上限
inline constexpr std::size_t MAX_PUBLIC_RELEASE_INDEX_PAGES = 18U ;

/** @brief 同じ公式表の一つの機器群と必須ファームウェアの公開条件です */
struct PublicReleaseFirmwareGroup {
	/// PCI SUBSYSのDeviceとVendorを並べた8桁の大文字値です
	std::vector<std::wstring> subsystemIds ;
	/// 公式表で機器に要求されるファームウェア版の原表記です
	std::wstring			  versionLabel ;
	/// 公式表から確認する根拠リンクです。通信には使用しません
	std::wstring			  evidenceUrl ;
	/**
	 * @brief 同一の機器群と必須条件を完全一致で比較します
	 * @param[in] other 同じ表の別観測か外部定義です
	 * @return サブシステム、版、根拠の全値が一致する場合trueです
	 */
	[[nodiscard]] bool		  operator==( const PublicReleaseFirmwareGroup &other) const = default ;
} ;

/** @brief 同一Server配布索引用の閉じた公開定義です */
struct PublicReleaseIndexDefinition {
	/// 明示した安定起点ディレクトリのURLです
	std::wstring							pageUrl ;
	/// 認証情報を持たない同一公式HTTPS originです
	std::wstring							origin ;
	/// 索引の原機種表示です
	std::wstring							model ;
	/// 定義の原配布表ファイル名です
	std::wstring							platformPageName ;
	/// 配布表名から対応する索引の型番区切りへ変換した値です
	std::wstring							machineTypes ;
	/// 正規Server条件に対応する原配布ディレクトリ名です
	std::wstring							serverDirectory ;
	/// 配布表の閉じた原driver名です
	std::wstring							driver ;
	/// 元の候補ZIP名の前方条件です
	std::wstring							fileNamePrefix ;
	/// 同じZIPを配布する全機器群で確認する条件です。元形式は空です
	std::vector<PublicReleaseFirmwareGroup> requiredFirmwareGroups ;
	/// 必須ファームウェア群とは別に、選択ZIPの全該当表を照合するPCI subsystemです
	std::vector<std::wstring>				requiredDeviceSubsystemIds ;
	/// 同じ機種と版の公式表を公開年月順に調べる場合だけtrue。既定は最新バンドル一件
	bool									machineReleaseHistory{} ;
} ;

/** @brief 元配布表の検査を通過した機器群です */
struct PublicReleaseFirmwareSelection {
	/// 元表と索引に完全一致した機種名です
	std::wstring							model ;
	/// 元表に明示された機種の型番だけです
	std::wstring							machineTypes ;
	/// 同じZIPを公開する全tableから検査した元条件です
	std::vector<PublicReleaseFirmwareGroup> groups ;
} ;

/** @brief 取得直前の公式配布表で確認した機種とPCI subsystemの集合です */
struct PublicReleaseDeviceSelection {
	/// 元表と索引で確認した機種名です
	std::wstring			  model ;
	/// 元表で確認したカンマ区切りの型番です
	std::wstring			  machineTypes ;
	/// 同じZIPを示す公式表の全対象を昇順に保持します
	std::vector<std::wstring> subsystemIds ;
} ;

/** @brief 未認証の元応答と、同じ公式索引・配布表の選択です */
struct PublicReleaseIndexSelection {
	/// 機種とOSに対応する表が見つかった公式リリースの正規年月です
	std::wstring									month ;
	/// 索引行にあった元の配布表hrefです
	std::wstring									platformHref ;
	/// 配布表の元driver版欄です。INF版へ転用しません
	std::wstring									rowVersion ;
	/// 配布表の同じ行にあったZIPの原hrefです
	std::wstring									href ;
	/// 閉じた配布領域へ解決した正規ZIP URLです
	std::wstring									payloadUrl ;
	/// 起点、確認した全索引、選択配布表の順に保持する元HTTP観測。再読時はURLとhashを照合する
	std::vector<CollectorInspectionPageObservation> pages ;
	/// 同runの最初の原観測です。取得前再読で時刻を延長しません
	std::chrono::sys_seconds						earliestObservation{} ;
	/// 公式索引と表の確認後にだけ所有する機器条件です。未認証JSONには書きません
	std::optional<PublicReleaseFirmwareSelection>	firmware ;
	/// 元表の取得前比較で発行する機種別条件です。選択JSONには書きません
	std::optional<PublicReleaseDeviceSelection>		platformDevice ;
} ;

/** @brief 公式起点と索引、配布表の再確認に必要な外部定義と未認証の候補です */
struct CollectorDefinitionReleaseIndex {
	/// loaderと同じ閉定義です
	PublicReleaseIndexDefinition definition ;
	/// 実HTTPを再確認する未認証選択です
	PublicReleaseIndexSelection	 expected ;
} ;

// 同呼出中だけURLを借用し、原HTTPの復号本文と観測を返すreaderです
using PublicReleaseIndexReader = std::function<NativeError( std::wstring_view, std::wstring &,
														   CollectorInspectionPageObservation &)> ;

//------------------------------------------------------------------------------
/**
 * @brief 通常loaderと取得前で共通の外部定義条件を読みます
 * @param[in] target 検査する未認証外部定義です
 * @return exact Server・ZIP形式の公開選択条件です
 * @throws winrt::hresult_error 未対応の定義、URL、OS又はファイル条件です
 */
//------------------------------------------------------------------------------
[[nodiscard]] PublicReleaseIndexDefinition readPublicReleaseIndexDefinition(
	const winrt::Windows::Data::Json::JsonObject &target) ;

//------------------------------------------------------------------------------
/**
 * @brief 公式索引の正規年月を字句検査します
 * @param[in] value 原年月の候補です
 * @return 有効な正規YYYY_MMの場合trueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		  isPublicReleaseIndexMonth( std::wstring_view value) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 公式起点、必要な索引、配布表から同一ServerのZIPを選択又は照合します
 * @param[in] definition 検証済みの閉定義です
 * @param[in] minimumMonth 既観測の年月下限です。初回は空です
 * @param[in] read 実応答を読む同期関数です。各段で一度だけ呼びます
 * @param[out] selection 全条件成功時だけ現在の選択です。失敗時は空です
 * @param[in] expected 取得直前に再確認する未認証選択です。初回はnullです
 * @return 成功0、拒否又は原readerのHRESULTです
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError selectPublicReleaseIndex(
	const PublicReleaseIndexDefinition &definition, std::wstring_view minimumMonth,
	const PublicReleaseIndexReader &read, PublicReleaseIndexSelection &selection,
	const PublicReleaseIndexSelection *expected = nullptr) ;

//------------------------------------------------------------------------------
/**
 * @brief 同一製品の公式二頁で確認済み版のEXEと公開サイズを選択又は再照合する
 * @param[in] policy 同製品、一つのServerと確認済み版を持つ検証済み私有定義
 * @param[in] read 同じ観測・期限のHTTPで指定URLを各一回読む同期関数
 * @param[out] selection 二頁の観測と元配布の値。失敗時は空
 * @param[in] expected 再取得前に照合する初回選択。初回はnull。selectionと異なる所有値
 * @return 成功0、未確認版だけならERROR_NOT_FOUNDのHRESULT、それ以外は拒否又は元HTTPエラー
 * @throws std::bad_alloc 同期処理の所有領域を確保できない場合
 * @note 元HTMLの選択だけを行い、本体取得・公開・導入の権限を発行しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError selectCollectorReviewedDirectoryRoute(
	const CollectorReviewedDirectoryPolicy &policy, const PublicReleaseIndexReader &read,
	CollectorReviewedDirectorySelection		  &selection,
	const CollectorReviewedDirectorySelection *expected = nullptr) ;

} // namespace drivercrate
