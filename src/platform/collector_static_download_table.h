//------------------------------------------------------------------------------
/**
 * @file collector_static_download_table.h
 * @brief 公式HTML内の静的配布表を選択する外部定義と解析を宣言する
 * @version 01.00.00
 * @date 2026/11/23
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
 * Ver.01.00.00 Shunji Ogawa   2026/11/23  新規作成
 * </pre>
 *
 * @note 元HTMLと外部定義の照合を行います。公式起点と配布先の認証は呼出し元が行います
 * @see docs/adr/0575-static-download-table-links.md
 */
//------------------------------------------------------------------------------
#pragma once

#include <string>
#include <string_view>

#include "platform/collector_public_version_rows.h"

namespace drivercrate {

/** @brief 元スクリプト内で一つの製品・配布区分・OSと原リンクを特定する外部定義です */
struct CollectorStaticDownloadTablePolicy {
	/// 製品配列の原変数名です
	std::wstring productTable ;
	/// 製品オブジェクトの原表示名です
	std::wstring productName ;
	/// 表示名と配布行を組み合わせる関数名です
	std::wstring categoryFunction ;
	/// 製品内に一つだけ指定する配布区分の原表示です
	std::wstring categoryLabel ;
	/// 選択した配布区分のOS別行を返す無引数関数名です
	std::wstring rowsFunction ;
	/// 配布区分内に一つだけ指定するOSの原表示です
	std::wstring osLabel ;
	/// ベースURLと固定相対パスの連結を保持する原変数名です
	std::wstring urlTable ;
	/// 対象OSの行が指すリンク表内の原フィールド名です
	std::wstring urlKey ;
	/// ベースURLを保持する原変数名です
	std::wstring baseVariable ;
	/// 一致を要求する末尾slash付きの原HTTPSベースURLです
	std::wstring baseUrl ;
	/// 配布名の前に続く末尾slash付きの固定相対ディレクトリです
	std::wstring relativeDirectory ;
	/// 正規四要素版の前に続く配布basenameの固定接頭辞です
	std::wstring fileNamePrefix ;
	/// 配布basenameに指定する小文字のZIP拡張子です
	std::wstring fileNameSuffix ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 静的配布表を特定する外部定義の字句と固定配布パスを検査します
 * @param[in] policy 呼出し中だけ借用する所有定義です
 * @return 各値が有限で許可する識別子・表示・原URLの字句を満たす場合trueです
 * @note 同期・非通信で動的メモリを確保しません。URLの公式性は呼出し元が別に検査します
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validCollectorStaticDownloadTablePolicy(
	const CollectorStaticDownloadTablePolicy &policy) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 一意な製品・配布区分・OSと同じスクリプト内の原リンクおよび版を読み取ります
 * @param[in] html 呼出し中だけ借用する最大2Mi文字の復号済み元HTMLです
 * @param[in] policy 呼出し中だけ借用する静的表と原URLの条件です
 * @param[out] out 成功時の所有HTTPS URLと正規四要素版です。失敗時は空です
 * @return 上限内で表の原リテラルから明示対象の原配布が一意に決まる場合trueです
 * @throws std::bad_alloc 解析と結果の所有領域を確保できない場合です
 * @pre htmlとpolicyの文字列領域はoutが所有する領域に重ならないこと
 * @note 同期・非通信です。スクリプトの評価や取得許可の発行を行いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool selectCollectorStaticDownload( std::wstring_view						   html,
												 const CollectorStaticDownloadTablePolicy &policy,
												 CollectorPublicVersionRow				  &out) ;

} // namespace drivercrate
