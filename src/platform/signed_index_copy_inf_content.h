//------------------------------------------------------------------------------
/**
 * @file signed_index_copy_inf_content.h
 * @brief 専用署名索引のCopyINF配置を同じ元SFXと現OSの基本INFへ照合する
 * @version 01.00.00
 * @date 2026/12/02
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
 * Ver.01.00.00 Shunji Ogawa  2026/12/02  新規作成
 * </pre>
 *
 * @note 所有workerで同期検査し、読取り専用の順位監査へ元保護領域と基本INFを渡す
 * @see docs/adr/0626-hash-bound-copyinf-source-placement.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "core/official_preparation_operation.h"
#include "core/update_types.h"

#include <string_view>

namespace drivercrate {

struct CollectorInfContentInspection ;
struct DriverArchiveInput ;
struct IndexDistributionRecord ;
struct WindowsHostPlatform ;

//------------------------------------------------------------------------------
/**
 * @brief 専用行と同一の元SFX、発行者、配置後の全閉包、基本INFと現OSのModelsを検査する
 * @param[in] original 認証済みCopyINF専用索引の元行。呼出し中だけ借用する
 * @param[in] input 元取得と封印が一致した保護SFX。呼出し側が元所有領域を保持する
 * @param[in] platform 同スキャンの完全なWindowsホスト観測
 * @param[in] hardwareId 元INFのHardware欄で同じ端末に照合した完全ID。端末内検査だけに使う
 * @param[in] cancellation 同操作の非blocking取消し照会。空は取消しなしで、例外を送出しない
 * @param[out] content 全成功時だけ所有する検査用保護領域と一件の基本INF閉包。失敗時は空
 * @return 成功0、原バイト、署名、閉包、現OSのModelsの照合又は取消しの失敗はHRESULT
 * @pre 呼出し側がCOM、元行と元取得の認証・有効性、同端末の許可された完全IDとクラスを確認する
 * @note EXEを実行せず、内容専用の検査として行う。端末のWindows順位と導入作用は返さない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError inspectSignedIndexCopyInfContent(
	const IndexDistributionRecord &original, const DriverArchiveInput &input,
	const WindowsHostPlatform &platform, std::wstring_view hardwareId,
	const PreparationCancellation &cancellation, CollectorInfContentInspection &content) ;

} // namespace drivercrate
