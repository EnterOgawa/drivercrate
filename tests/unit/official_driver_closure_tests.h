//------------------------------------------------------------------------------
/**
 * @file official_driver_closure_tests.h
 * @brief 公式driver package監査単体試験定義
 * @version 01.02.01
 * @date 2026/09/04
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
 * @par 移行前更新履歴（製品版）
 * <pre>
 * VerNo.       author        update      comment
 * Ver.0.1.0    Shunji Ogawa  2026/09/09  ASIX内容・適用性・report fixture追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  Intel Ethernet適用性・report fixture追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  Intel Ethernet監査拒否fixture追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/04  新規作成
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  承認済みコーディング書式へ統一
 * </pre>
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/09/11  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.00.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.01.00 Shunji Ogawa  2026/11/18  限定registry-onlyの実reader/閉包と導入拒否を有限回帰
 * Ver.01.02.00 Shunji Ogawa  2026/11/19  収集元の登録とPE exportの限定回帰を公開
 * Ver.01.02.01 Shunji Ogawa  2026/12/01  SFXの固定試料を本人権限回帰と共有
 * </pre>
 *
 * @note 架空ZIPとINFで固定profile、mixed archive、禁止参照および一段nested抽出をnetworkとdriver installに依存せず検証します
 */
//------------------------------------------------------------------------------

#pragma once

#include <string_view>

namespace drivercrate::test {

class TestContext ;

// 架空PEと7zに、同位置のMSZip、誤名、通常名との衝突とLZXを格納した固定試料
inline constexpr std::string_view MSZIP_SFX_BASE64 =
	"TVoAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAAgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAABQRQAATAEBAAAAAAAAAAAAAAAAAOAAAAALAQAAAAAAAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAgAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAgAAAAAAIAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
	"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAADd6vK8nHAAEcODa"
	"A2YDAAAAAAAAIwAAAAAAAABLzxsc4BHzAmBdAAAAUlAKhPmbsoAhqWnWJ+A+BlpfBI1T1AS6OV"
	"cFCck1/h5XTFzVY/IQaz+zHAEcKRkwVxpHsPKkgaVyJfJ4ACwX0ft0DqvzYOXIb1/8tTW4kVbL"
	"+wNSmuCwq866M+0SLeDtVwNs2YLzr/A+qeXi1GkQx75bLo7hxQ/Ppz86DB7LSh3T2ZrNHJuBHv"
	"3zxTC+hpFjmS8oDQDQX2hMbDoCAlT1aZaWxep8vtcuFq17d0wApeCgkPTRdf/fsarrZoMXsThD"
	"DkEIsMJP5r/cj/3WnaRTj8QNe+ODNap/C1HW9qOPhEGvezl3RV+Akwbr1iPMghc/DLhKSoSZvc"
	"c1StqstZVz/VQGWbZbyWimVT6rHhkhoa8Ui8eWWIi23B9GfU3ZXsFBBWyFSr0NbiI5Az6QWxiA"
	"3F1tGejGBD28Yam57npwfcqA2MHJOjF44+G34eVQGomiyYaNjItLyBcBSElKdzL1XzKNk+bfLX"
	"1U8qOAJwTFzCMJZ+kTkVMIPRmfWBJDsVPvv0RP/CPzF76lJHECs5BsUrOeyq/1ZRG+mp2y1LwN"
	"H1gKfIog6jQZ5V6wHGlx231C3fdrUg3jAiLllZkR9Lg8Wjq8igsDwVk+vHyFza3BnSJkcsgZQ7"
	"eq9OYH8jBqa56tG8FvGMVN7iJPi+5oCnte6/lmLEt2jI378OA3KLbqQwxVkwfUKYSRpsg+isV4"
	"im8R+afHrLMZUXoyS+d/eRA7bPtKVOg84dVFyWpmqM/4Vdq0hRsZOfk0HZi25JkvR7EHUD1dU6"
	"hyVrZDcNT0F9UCbj4fwhKZwbLo4K7qZOIAAAAAgTMHrg/VRSBLFyTT/rNwFrFR7o9jkTjtIe5X"
	"0D7uE13lYA3S7MSBcCPQ0KW5DvABUuai3hLAuFvwPqbmHgoKEn7u0GTRRdiSiuQR2L18lbBCel"
	"buDwt/5Xn+tLjbgGiCbEq+qkanmpAVWTknTEw5qZVX+7GUsppn9saXFuT6vePJOEFFM+YJdPe8"
	"Apy7SnSWiycsjT9NU+t1ZiFEBYqO7v9nZRgGMldBw8Z61yAf7rCdFrZtErKNob5cylGv9o3BWO"
	"e7nKVDS90ZHGwsrze50geeP7u23tNTUoDQpYbogiBxx5y7TGbYKNxHFz+4ZhDiqxAN0v94EZ8e"
	"hJkFFwaCaAEJgP4ABwsBAAEjAwEBBV0AEAAADIRCCgEfqo2xAAA=" ;

//------------------------------------------------------------------------------
/**
 * @brief 公式driver package監査、選択的閉包抽出の安全性と有限上限を検証する。Intel／ASIX固定profile、PnP／report、Mixed archive分離、禁止
 *        参照、directiveおよび一段nested ZIPを順に検証する
 * @param[in,out] context Assertion件数と失敗内容の集計先
 */
//------------------------------------------------------------------------------
void runOfficialDriverClosureTests( TestContext &context) ;

//------------------------------------------------------------------------------
/**
 * @brief 限定registry-onlyの実閉包と拒否だけを通常unit selectorへ返します
 * @param[in,out] context 元C/D期待と到達phaseを保持する集計先です
 * @note 全旧suiteを呼ばず、実driver/HTTP/registry書込を行いません
 */
//------------------------------------------------------------------------------
void runRequiredRegistrySystemContentTests( TestContext &context) ;

//------------------------------------------------------------------------------
/**
 * @brief デバイス別の収集登録、原CAT、非実行DLLの正常・拒否境界を確認します
 * @param[in,out] context 全条件の到達phaseと拒否理由を集計します
 */
//------------------------------------------------------------------------------
void runCollectorPropertyPageTests( TestContext &context) ;

} // namespace drivercrate::test
