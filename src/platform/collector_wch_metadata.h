//------------------------------------------------------------------------------
/**
 * @file collector_wch_metadata.h
 * @brief WCHの元メタデータを検査して配布を選ぶ収集側の契約
 * @version 01.02.00
 * @date 2026/11/24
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
 * Ver.01.00.00 Shunji Ogawa  2026/11/24  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/24  私有収集定義と一回の公式照会の契約を追加
 * Ver.01.02.00 Shunji Ogawa  2026/11/24  取得直前に検査する初回の選択条件を追加
 * </pre>
 *
 * @note 私有収集の入力検査に限る。公式起点と元受領時刻の照合は取得側の責務
 * @see docs/adr/0577-public-numeric-download-metadata.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "core/update_types.h"
#include "platform/official_http_client.h"
#include "platform/wch_catalog_parser.h"

#include <functional>
#include <string>
#include <string_view>

namespace drivercrate {
class CollectorInspectionAcquisition ;

inline constexpr std::wstring_view COLLECTOR_WCH_DISCOVERY =
	L"WCH_PUBLIC_DOWNLOAD_V1" ;	// 私有収集の探索形式

/** @brief 公式照会を一配布の元ファイル名へ結合する収集定義 */
struct CollectorWchMetadataPolicy {
	/// 公式APIの完全な一つの照会先
	std::wstring metadataUrl ;
	/// 公式主レコードと完全一致させる元配布名
	std::wstring fileName ;
} ;

/** @brief 同じ元応答から得た配布情報とHTTP観測 */
struct CollectorWchMetadataSelection {
	/// 元主レコードで確定した配布名に対応する番号と表示版
	WchPublicDownload				   download ;
	/// 配布選択に使った公式JSONの実受信観測
	CollectorInspectionPageObservation page ;
} ;

/** @brief 検証済み定義と初回の非権限期待値を同じ取得へ渡す条件 */
struct CollectorDefinitionWch {
	/// 同じ元ファイル名と公式照会の固定条件
	CollectorWchMetadataPolicy	  policy ;
	/// 照会を読み直して照合する最初の選択と元時刻
	CollectorWchMetadataSelection expected ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 取得前の未認証選択を元定義の閉形式へ照合する
 * @param[in] policy 検査済みの同配布の定義
 * @param[in] value 同期中だけ借用する保存選択
 * @return 後で公式JSONを再取得して照合する所有値
 * @throws winrt::hresult_error 型、配布名、経路、時刻、長さ、ハッシュが不正な場合
 * @note 保存した選択だけでは公式取得成功や本体取得許可を発行しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorWchMetadataSelection readCollectorWchSelection(
	const CollectorWchMetadataPolicy &policy, const winrt::Windows::Data::Json::JsonObject &value) ;

//------------------------------------------------------------------------------
/**
 * @brief 同定義の未認証選択が照会先と固定数値配布を指すことを検査する
 * @param[in] policy 元定義の照会先とファイル名
 * @param[in] selection 未認証の配布情報と元観測
 * @return 経路と元観測の字句条件が成立する場合true
 * @note 有効期間の照合、通信、再取得した元byteとの同一性は呼出し元が確認する
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isCollectorWchSelection( const CollectorWchMetadataPolicy	   &policy,
										   const CollectorWchMetadataSelection &selection) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief WCH向けの私有収集定義から固定照会先と元配布名を検査する
 * @param[in] target 同期呼出し中だけ借用する収集定義
 * @return 一配布の取得前の照会条件を所有する
 * @throws winrt::hresult_error 宣言した形式、取得元、名前、内容条件が不正な場合
 * @throws std::bad_alloc 所有値を確保できない場合
 * @note 通信、OS適用性の判定、取得権限の発行は行わない
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorWchMetadataPolicy readCollectorWchMetadataPolicy(
	const winrt::Windows::Data::Json::JsonObject &target) ;

//------------------------------------------------------------------------------
/**
 * @brief 固定公式APIを一回照会し、元応答の配布情報と受信観測を返す
 * @param[in,out] http 同期の収集HTTP入口
 * @param[in] policy 検査済みの収集定義の照会条件
 * @param[out] selection 同じ元応答の配布情報と時刻・ハッシュ。失敗時は空
 * @param[out] transfer 成否を問わず同じ通信で得た実観測
 * @param[in] cancellation 同workerの期限と協調停止
 * @return 成功0、選択や通信の失敗はHRESULT
 * @note 転送を追わず、配布物の取得は行わない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError readCollectorWchMetadata( CollectorInspectionAcquisition	&http,
												   const CollectorWchMetadataPolicy &policy,
												   CollectorWchMetadataSelection	&selection,
												   CollectorHttpTransferObservation &transfer,
												   const HttpCancellationCallback	&cancellation) ;

//------------------------------------------------------------------------------
/**
 * @brief 公式JSONの全構文とキーの一意性を確認し、主レコードから配布を選ぶ
 * @param[in] json 最大2 MiBの元UTF-8。呼出し中だけ借用する
 * @param[in] expectedName 定義で指定した元の配布ファイル名。downloadの所有値は参照しない
 * @param[out] download 成功時の選択情報。失敗や取消しでは初期値
 * @param[in] cancel 任意の同期取消し確認。trueで中断する
 * @return 成功0。形式・意味・量の拒否、取消し、内部失敗は該当するHRESULT
 * @pre 呼出し側で公式の照会先と応答の由来を検査済み。呼出しthreadでWinRTを利用できること
 * @note 先頭のUTF-8 BOMを拒否する。配布物の移送・検査・導入は行わない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError selectCollectorWchPublicDownload( std::string_view	  json,
														   std::wstring_view  expectedName,
														   WchPublicDownload &download,
														   const std::function<bool()> &cancel) ;
} // namespace drivercrate
