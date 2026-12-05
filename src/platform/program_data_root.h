//------------------------------------------------------------------------------
/**
 * @file program_data_root.h
 * @brief 共有製品親の保護作成と検査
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
 *
 * @note 専用子の保護および公開用権限の付与は各機能の責務です
 * @see docs/adr/0616-preserve-shared-programdata-parent-publication-access.md
 */
//------------------------------------------------------------------------------

#pragma once

#include "core/update_types.h"

#include <Windows.h>

namespace drivercrate {

//------------------------------------------------------------------------------
/**
 * @brief 同じ実ハンドルで共有製品親の種類・所有者・DACLを検査する
 *
 * @param[in] directory READ_CONTROLと属性照会権限を持つ借用ハンドル
 * @return 正規の二ACEまたは同じプロセス利用者の非継承公開用ACEを持つ三ACEなら0
 * @note 既存フォルダーへのACL書込みや付与は行わない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError validateProgramDataRoot( HANDLE directory) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 共有製品親を作成または読み取り専用で再利用する
 *
 * @param[in] path OS既知フォルダーから組み立てた終端null付き製品親の絶対パス
 * @return 保護された通常ディレクトリを検査できた場合は0、その他は元Windowsエラーを含むHRESULT
 * @note 保護DACLは新規作成時にだけ指定し、既存親の検査失敗時はそのまま返す
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError ensureProgramDataRoot( const wchar_t *path) noexcept ;

} // namespace drivercrate
