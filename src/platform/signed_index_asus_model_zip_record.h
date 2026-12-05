//------------------------------------------------------------------------------
/**
 * @file signed_index_asus_model_zip_record.h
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
 * Ver.01.01.00 Shunji Ogawa  2026/11/29  検査済み行から端末照合に使う元証拠を公開
 * Ver.01.02.00 Shunji Ogawa  2026/11/29  公式一覧の再照合とZIP内容検査に使う元証拠を公開
 * Ver.01.03.00 Shunji Ogawa  2026/11/30  公式パッケージ版の形式と順位を元行に保持
 * </pre>
 * @note 検査結果は元行のバイトを所有します。署名・発行時点の利用可否は呼出し側が照合します
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "platform/asus_catalog_parser.h"
#include "platform/official_driver_package.h"
#include "platform/official_http_client.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <guiddef.h>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace drivercrate {

//------------------------------------------------------------------------------
// レコード型定義
//------------------------------------------------------------------------------

/**
 * @brief 同じ元索引行で検査した端末内の照合用証拠です
 * @note 観測した条件と原値を保持します。端末の適用性や導入許可は判定しません
 */
struct AsusModelZipDeviceMatchEvidence {
	/// 公式機種ページと同じ配布票へ結ぶ公開機種名の元表記です
	std::wstring			  model ;
	/// 配布票と公式一覧を照合したWindowsクライアントx64区分です
	AsusModelDriverZipOs	  os{AsusModelDriverZipOs::WINDOWS_11_X64} ;
	/// 同じINFのModelsを検査した元ビルド番号です。適用可能な範囲を示しません
	std::uint32_t			  observedBuild{} ;
	/// INFのDriverVerが持つ四分割版の元表記です
	std::wstring			  driverVersion ;
	/// INFのDriverVerが持つ暦日の元表記です
	std::wstring			  driverDate ;
	/// 元INFのClassGUIDを確認したWindowsのGUID値です
	GUID					  classGuid{} ;
	/// 元Modelsの全Hardware IDです。節順・元値を保ち、照合では値全体を使います
	std::vector<std::wstring> hardwareIds ;
} ;

/**
 * @brief 同じ元索引行で検査した公式一覧の再照合とZIP内容検査の証拠です
 * @note 元値を所有し、取得権限・規約同意・導入許可は発行しません
 */
struct AsusModelZipAcquisitionEvidence {
	/// 初回の公式一覧と再照合一覧で内容が一致した元配布行です
	AsusModelDriverZipRow						  release ;
	/// 公式一覧で同じ配布系列を選ぶ元タイトル接頭辞です
	std::wstring								  titlePrefix ;
	/// 同じ系列を確認するZIP basenameの元接頭辞です
	std::wstring								  basenamePrefix ;
	/// 初回観測の検証済み公式機種ページURLです
	std::wstring								  productPageUrl ;
	/// 元再照合一覧のURL・原本文長・SHA-256・UTC秒です。HTTP状態と要求数は既定値です
	CollectorInspectionPageObservation			  listPage ;
	/// 元収集で封印した同じZIPの実バイト数です
	std::uint64_t								  archiveBytes{} ;
	/// 元ZIPに内包された書庫の相対位置です。直接のINFなら空です
	std::wstring								  nestedArchiveIdentity ;
	/// 元ZIPまたは内包書庫に対する元INFの相対位置です
	std::wstring								  infIdentity ;
	/// 同じ書庫に対する元CATの相対位置です
	std::wstring								  catalogIdentity ;
	/// 元INFの小文字SHA-256です
	std::wstring								  infSha256 ;
	/// 元CATの小文字SHA-256です
	std::wstring								  catalogSha256 ;
	/// 同じ元INFが記載するProviderの原表記です
	std::wstring								  provider ;
	/// 同じ元CATで検証された署名者の原表記です
	std::wstring								  verifiedPublisher ;
	/// 元Modelsを読んだ明示Windows条件です
	OfficialInfModelsPlatform					  modelsPlatform ;
	/// 元Modelsの全節です。Hardware IDとCompatible IDを種別内の元順で保持します
	std::vector<OfficialInfPublishedModelSection> models ;

	/**
	 * @brief 元の公表SHA-256まで指定して同じ公式一覧の再照合条件を作ります
	 * @return この証拠が生存して変更されない間だけ有効な借用条件です
	 */
	[[nodiscard]] AsusModelDriverZipSelector	  selector() const		&noexcept ;

	/**
	 * @brief 一時値から借用条件を構成する操作を禁止します
	 */
	AsusModelDriverZipSelector					  selector() const && = delete ;
} ;

/**
 * @brief 元バイトと比較用の情報を保持する一OS・一INFの索引行です
 */
struct AsusModelZipIndexRecord {
	/// 検査に使用した元の全バイトです
	std::string						 originalBytes ;
	/// 元配布系列・OS・INF相対位置に固定した小文字SHA-256です
	std::string						 recordId ;
	/// 同系列を比較する公式パッケージ版の形式と数値順位です
	AsusModelDriverZipPackageVersion releaseVersion ;
	/// 公式機種ページを最初に観測したUTC秒です
	std::chrono::sys_seconds		 firstObservedAtUtc{} ;
	/// 同じ行を再観測して元ZIPの内容検査を終えたUTC秒です
	std::chrono::sys_seconds		 checkedAtUtc{} ;
	/// 最初の機種ページ観測から決まった排他的な原期限です
	std::chrono::sys_seconds		 validUntilUtc{} ;
	/// 全節の元Hardware IDとCompatible IDを合算した件数です
	std::size_t						 publicIdCount{} ;
	/// 同じ元行の検査中に得た端末内照合用の所有値です
	AsusModelZipDeviceMatchEvidence	 deviceMatch ;
	/// 同じ元行の検査中に得た公式一覧の再照合とZIP内容検査用の所有値です
	AsusModelZipAcquisitionEvidence	 acquisition ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIP索引の元行を収集時の形式と照合します
 * @param[in] raw 同期中に借用する一行の元UTF-8バイトです
 * @return 元バイトと端末内照合・一覧再照合・ZIP内容検査の証拠を所有する行です。形式や元観測の照合に失敗した場合は空です
 * @throws std::bad_alloc 所有データを確保できない場合です
 * @note 元の内容検査時刻における期限を照合します。通信、取得権限の発行、署名検査は行いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<AsusModelZipIndexRecord> decodeAsusModelZipIndexRecord(
	std::string_view raw) ;

} // namespace drivercrate
