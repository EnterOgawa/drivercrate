//------------------------------------------------------------------------------
/**
 * @file collector_googet_index.h
 * @brief 公式GooGet索引と梱包内のパッケージ識別を検査する
 * @version 01.01.00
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
 * Ver.01.01.00 Shunji Ogawa   2026/11/23  取得前の未認証配布を元配布と同じ規則で照合
 * </pre>
 *
 * @note 有限な原JSONを同期で借用します。取得許可と原配布物のhash検証は呼出し元の責務です
 * @see docs/adr/0574-googet-driver-archive-collection.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "core/update_types.h"

#include <functional>
#include <string>
#include <string_view>

namespace drivercrate {

// リポジトリと配布poolを配置する固定HTTPS originです
inline constexpr std::wstring_view COLLECTOR_GOOGET_ORIGIN = L"https://packages.cloud.google.com/" ;

/**
 * @brief 公式索引で一意に対応した元配布情報を所有します
 */
struct CollectorGooGetPackage {
	/// GooGetの包材版です。INFのWindowsドライバー版は別に扱います
	std::wstring	   version ;
	/// 索引で公開された元相対Sourceです
	std::wstring	   source ;
	/// 同じ公式originの正規配布pool URLです
	std::wstring	   payloadUrl ;
	/// 索引の小文字16進SHA-256です
	std::wstring	   sha256 ;
	/**
	 * @brief 索引で選んだ全配布値を比較します
	 * @param[in] other 同期呼出し中に借用する別観測の配布です
	 * @return 版、元Source、URL、SHA-256が全て一致する場合trueです
	 */
	[[nodiscard]] bool operator==( const CollectorGooGetPackage &other) const = default ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 外部定義の固定リポジトリ起点と配布識別子を字句検査します
 * @param[in] repositoryUrl 末尾slashを持たない公式HTTPSリポジトリURL
 * @param[in] packageName 対象の一つのパッケージ名
 * @param[in] poolName 元配布poolの一つの識別子
 * @return 三つの値が正規形で有限ならtrueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		  isCollectorGooGetRepository( std::wstring_view repositoryUrl,
													  std::wstring_view packageName,
													  std::wstring_view poolName) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 取得前の未認証配布を索引と同じ版・SHA-256・経路の規則で検査します
 * @param[in] package 同期呼出し中に借用する選択値です
 * @param[in] packageName 固定の対象パッケージ名です
 * @param[in] poolName 固定の配布pool名です
 * @return 各項目が完全に対応した正規の組の場合trueです
 * @throws std::bad_alloc 経路比較用文字列を確保できない場合です
 * @note 字句検査のみで、索引がこの配布を掲載した事実は示しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		  isCollectorGooGetPackage( const CollectorGooGetPackage &package,
												   std::wstring_view			 packageName,
												   std::wstring_view			 poolName) ;

//------------------------------------------------------------------------------
/**
 * @brief 元索引の全行を検査し、対象名のx86_64パッケージ一件を同じ公式poolへ結びます
 * @param[in] json 呼出し中に借用する最大2 MiBの元UTF-8索引です
 * @param[in] repositoryUrl 検査対象の公式リポジトリURLです
 * @param[in] packageName 対象名の完全一致を要求する一識別子です
 * @param[in] poolName 元配布poolの完全一致を要求する一識別子です
 * @param[out] package 成功時の配布情報です。失敗時は空です
 * @param[in] cancel 任意の同期取消し確認です。trueで解析を打ち切り、例外時はE_UNEXPECTEDを返します
 * @return 成功0。対象のx86_64行なしはERROR_NOT_FOUND、形式不正や重複はERROR_INVALID_DATAのHRESULTです
 * @pre 入力viewはpackageが所有する文字列を参照しません
 * @note 元索引の取得、配布物の転送と実hashの照合は呼出し元が行います
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError selectCollectorGooGetPackage( std::string_view				json,
													   std::wstring_view			repositoryUrl,
													   std::wstring_view			packageName,
													   std::wstring_view			poolName,
													   CollectorGooGetPackage	   &package,
													   const std::function<bool()> &cancel = {}) ;

//------------------------------------------------------------------------------
/**
 * @brief 梱包内の元pkgspecを読み、索引で選んだ名前、版、x86_64との一致を確認します
 * @param[in] json 呼出し中に借用する最大256 KiBの元UTF-8 pkgspecです
 * @param[in] packageName 元索引が示した対象名です
 * @param[in] version 元索引が示したGooGet包材版です
 * @param[in] cancel 任意の同期取消し確認です。trueで解析を打ち切り、例外時はE_UNEXPECTEDを返します
 * @return 成功0。形式不正や元識別との不一致はERROR_INVALID_DATAのHRESULTです
 * @note 追加メタデータは有限なJSON値として検査し、収集や導入の指示には使いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError matchCollectorGooGetPackageSpec( std::string_view			   json,
														  std::wstring_view			   packageName,
														  std::wstring_view			   version,
														  const std::function<bool()> &cancel = {}) ;

} // namespace drivercrate
