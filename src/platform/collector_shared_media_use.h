//------------------------------------------------------------------------------
/**
 * @file collector_shared_media_use.h
 * @brief 一系列が共有本体へ到達したときの取得状態
 * @version 01.01.00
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
 * VerNo.       author         update      comment
 * Ver.01.00.00 Shunji Ogawa   2026/12/02  新規作成
 * Ver.01.01.00 Shunji Ogawa   2026/12/02  通常収集とネイティブ取得で対象の識別を共有
 * </pre>
 *
 * @note 各workerの同期取得中だけ所有し、外部JSONと保存履歴から構築しない
 * @see docs/adr/0627-share-verified-nvidia-media-within-collection.md
 */
//------------------------------------------------------------------------------
#pragma once
#include "platform/collector_shared_media.h"
#include "platform/official_http_client.h"
#include <optional>
#include <string>

namespace winrt::Windows::Data::Json {
struct JsonObject ;
}

namespace drivercrate {
//------------------------------------------------------------------------------
/**
 * @brief 通常NVIDIA音声または同じ収集の配置付き表示を共有対象として識別する
 * @param[in] target 同じ処理中だけ借用する収集定義
 * @return 対象外は値なし、音声はfalse、配置付き表示はtrue
 * @note 取得許可や内容検査の成功を表しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<bool> sharedNvidiaMediaRole(
	const winrt::Windows::Data::Json::JsonObject &target) ;

/** @brief 一系列の規約・配布照合と、同じrunでの実転送又は再利用の結果を結ぶ */
struct CollectorSharedMediaUse {
	/// 実行の終端まで生存する共有状態を同期中だけ借用します
	CollectorSharedMedia					  &sharing ;
	/// 今回の元要求で確認した収集系列です
	std::wstring							   familyId ;
	/// 配置付きCopyINFを検査する系列であればtrueです
	bool									   copyInf{} ;
	/// 同じ実行で元hostの待機を確認します
	HttpCancellationCallback				   blocked ;
	/// 元配布と規約の再確認後にだけ得た同一性です
	std::optional<CollectorSharedMedia::Key>   key ;
	/// 共通取得の費用と停止を確認してから選んだ取得状態です
	std::optional<CollectorSharedMedia::Claim> claim ;
} ;
} // namespace drivercrate
