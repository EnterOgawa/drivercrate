//------------------------------------------------------------------------------
/**
 * @file indexed_driver_package_inspection.h
 * @brief 索引hintと固定済みarchiveの通常共通検査を結合する
 * @version 01.09.00
 * @date 2026/10/05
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/05  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/10/12  元署名索引の同意・追加形式の安全境界を接続
 * Ver.01.02.00 Shunji Ogawa  2026/11/03  共通公式packageの手動索引と選択内容検査を接続
 * Ver.01.03.00 Shunji Ogawa  2026/11/03  有界large archiveと共有内容保持・標準serviceを接続
 * Ver.01.04.00 Shunji Ogawa  2026/11/03  署名原範囲の非実行resource内容を接続
 * Ver.01.04.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.04.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.05.00 Shunji Ogawa  2026/11/22  公式範囲の元CABと現在Modelsを端末で独立照合
 * Ver.01.06.00 Shunji Ogawa  2026/11/22  公式範囲の保持閉包を元署名と再照合
 * Ver.01.07.00 Shunji Ogawa  2026/11/29  機種別ZIPの保護入力と元配布行の内容照合を追加
 * Ver.01.08.00 Shunji Ogawa  2026/12/03  公式Catalog v3音声子の元CABと読み取り作用を保持
 * Ver.01.09.00 Shunji Ogawa  2026/12/04  Store関連付けの元閉包検査を宣言
 * </pre>
 *
 * @note Worker内だけで使用する。Hintはmetadata参照であり、索引署名、公式由来、取得許可、
 *       適合性または導入許可を保証しない。通常の内容署名policyを保守検査へ切り替えない
 * @see docs/adr/0262-index-hint-to-acquired-package-inspection.md
 */
//------------------------------------------------------------------------------

#pragma once

#include "platform/common_driver_package.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace drivercrate {
struct AsusModelZipIndexRecord ;
struct IndexDistributionRecord ;
namespace signed_index_detail {
struct CollectorScopedModelsEvidence ;
}

/** @brief 原recordが指定する一INFと一段nestedの非実行selectorです */
struct IndexedDriverInfSelector {
	/// 空はouter直下、非空は同outer内の検証済みmemberです
	std::wstring nestedArchive ;
	/// 同container内のINF相対名です
	std::wstring infIdentity ;
	/**
	 * @brief 原member組を完全一致で比較します
	 * @param[in] other 別recordの元selectorです
	 * @return 二つの原相対名が同じ場合trueです
	 */
	bool		 operator==( const IndexedDriverInfSelector &other) const = default ;
} ;

/** @brief 呼出し側が検査した索引metadataへの参照と期待archive identity */
struct IndexedDriverArchiveHint {
	/// 呼出し側が保持する索引原byteの小文字SHA-256。署名認証を表さない
	std::wstring									   indexSha256 ;
	/// 索引から一意に選択したrecord正規byteの小文字SHA-256
	std::wstring									   recordSha256 ;
	/// 当該recordへ結合した元取得archiveの小文字SHA-256
	std::wstring									   archiveSha256 ;
	/// 元取得archiveの期待byte数。1～2 GiB
	std::uint64_t									   archiveBytes{} ;
	/// 元選択record集合の一意INF。空は従来の全INF検査です。最大128件です
	std::vector<IndexedDriverInfSelector>			   selectedInfs ;
	/// 同元recordへ結んだresource選択。通常archiveでは空
	std::shared_ptr<const OfficialResourceContentPlan> resourceContent ;
} ;

/** @brief 内容合格と独立した索引入力の非導入到達段階 */
enum class IndexedDriverInspectionState {
	/// 入力を受理していない既定状態
	NOT_STARTED,
	/// Hint・session・形式・実file identityを拒否した
	INPUT_REJECTED,
	/// 明示取消しで部分内容結果を破棄した
	CANCELLED,
	/// 入力結合後の全体検査が失敗した
	INSPECTION_FAILED,
	/// 通常検査が完了した。個別INFの全拒否やINFなしを含む
	INSPECTION_COMPLETED,
	/// 全原byteと共通Authenticode/publisherを検査した公式installerです。INF検査/導入ではありません
	INSTALLER_INSPECTION_COMPLETED,
} ;

/** @brief 保護閉包を所有するworker専用結果。由来・適合・導入許可は含めない */
struct IndexedDriverPackageInspection {
	/// 入力結合または通常検査の到達段階
	IndexedDriverInspectionState  state{IndexedDriverInspectionState::NOT_STARTED} ;
	/// 全体失敗の元HRESULT。検査完了時だけ0
	NativeError					  error{} ;
	/// 実fileのsize・hashまでhintへ結合済みの場合true。公式由来を意味しない
	bool						  inputBound{} ;
	/// 全体検査完了時だけ個別成功・拒否と保護閉包を所有する通常結果
	CommonDriverPackageInspection inspection ;
} ;

/** @brief 公式Catalog v3の元CABと音声子の同じ元選択から検査した非実行内容です */
struct IndexedAudioComponentInspection {
	/// 元署名行のハッシュです。別の行への再利用には新規検査を要求します
	std::wstring				  recordSha256 ;
	/// 元取得を結合した署名索引のハッシュです
	std::wstring				  indexSha256 ;
	/// 抽出しなかったファイルを含む元CABの全通常ファイルです
	std::vector<OfficialZipEntry> archiveEntries ;
	/// 元の主Hardware IDと同じModelsから読んだ基本導入節です
	std::wstring				  basicSection ;
	/// 現在Windowsの装飾済み導入節、配置、COMとサービスの検査結果です
	SelectedComponentInfEffects	  effects ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 公式Catalog v3のSoftwareComponent CABで専用読取りを試せるか確認します
 * @param[in] record 認証済み索引をcodecで読んだ元レコードです
 * @return 同形式と元用途・クラスに限ってtrueです。媒体と作用は照合していません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool mayInspectIndexedAudioComponent( const IndexDistributionRecord &record) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 元公式レコードがStore関連付けの更新条件と利用者通知を持つか確認します
 * @param[in] record 同じ認証済み索引の元レコードです
 * @return Windows 11 25H2以降の完全対象と元INFに結ぶ通知がそろった場合trueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool mayInspectIndexedStoreComponent( const IndexDistributionRecord &record) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 元公式CABからStore関連付けを持つ元INFとCATだけを検査して保持します
 * @param[in] session 同じ取得を所有するスキャンです
 * @param[in] hint 元署名と取得に結ぶ元CABと唯一の選択INFです
 * @param[in] input 元取得を保持した管理者保護領域です
 * @param[in] record 同じ認証済みの公式レコードです
 * @param[out] content 全照合に成功した元閉包です。失敗時は空です
 * @param[in] cancellation 協調取消しを照会します
 * @return 元閉包を保持した場合0、それ以外はHRESULTです
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError inspectIndexedStoreComponent( ScanSessionId				   session,
													   const IndexedDriverArchiveHint &hint,
													   const DriverArchiveInput		  &input,
													   const IndexDistributionRecord  &record,
													   CollectorDriverPackageContent  &content,
													   const std::function<bool()> &cancellation) ;

//------------------------------------------------------------------------------
/**
 * @brief 元公式レコードと保持したStore関連付けのINF・CATを再照合します
 * @param[in] session 同じ取得を所有するスキャンです
 * @param[in] hint 同じ取得、元CABと唯一の選択INFの期待値です
 * @param[in] record 同じ認証済みの公式レコードです
 * @param[in] content 非実行内容検査で保持した元閉包です
 * @return 全照合に成功した場合0、それ以外はHRESULTです
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError reverifyIndexedStoreComponent(
	ScanSessionId session, const IndexedDriverArchiveHint &hint,
	const IndexDistributionRecord &record, const CollectorDriverPackageContent &content) ;

//------------------------------------------------------------------------------
/**
 * @brief 同じ署名行とCABから選択した音声子機器の内容を検査します
 * @param[in] session 同取得を所有するスキャンです
 * @param[in] hint 元行と同一の取得物・選択INFの証拠です
 * @param[in] input 同じCABを固定した管理者保護領域の取得結果です
 * @param[in] record 同一の認証済みv3元レコードです
 * @param[in] content 通常検査で同じ元CABから保持した一件の署名閉包です
 * @param[out] result 元一覧と作用を所有する結果です。失敗時は空です
 * @param[in] cancellation 同workerの協調取消しです
 * @return 元内容と作用が一致して0、その他は元HRESULTです
 * @pre 呼出し側が署名索引・取得許可・実取得seal・期限を検証します
 * @note 読取り専用です。端末の実選択、適合、導入許可は発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError inspectIndexedAudioComponent(
	ScanSessionId session, const IndexedDriverArchiveHint &hint, const DriverArchiveInput &input,
	const IndexDistributionRecord &record, const CommonDriverPackageInspection &content,
	IndexedAudioComponentInspection &result, const std::function<bool()> &cancellation = {}) ;

//------------------------------------------------------------------------------
/**
 * @brief 保持した音声子の元行、CABと同じ作用を読み直します
 * @param[in] session 同取得を所有するスキャンです
 * @param[in] hint 元行と同じ取得物の期待値です
 * @param[in] input 元の保護CABです
 * @param[in] record 認証済みの同じ元レコードです
 * @param[in] content 通常検査で保持した同じ元CABの署名閉包です
 * @param[in] result 同じ選択から得た保持中の元検査結果です
 * @return 元byte、全閉包、署名と作用が一致する場合0、その他は元HRESULTです
 * @pre 呼出し側が元取得の所有・許可・期限を検証します
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError reverifyIndexedAudioComponent(
	ScanSessionId session, const IndexedDriverArchiveHint &hint, const DriverArchiveInput &input,
	const IndexDistributionRecord &record, const CommonDriverPackageInspection &content,
	const IndexedAudioComponentInspection &result) ;

//------------------------------------------------------------------------------
/**
 * @brief 索引hintと固定済み入力の有限identityだけを非I/Oで照合する
 * @param[in] activeScanSessionId 現在の0ではないworker scan session
 * @param[in] hint 呼出し側が選択した期待値。全hashは小文字64桁
 * @param[in] input 既存保護copyまたは共通取得層が固定したarchive
 * @param[in] format ZIP、CABINETまたは非実行SEVEN_ZIP_SFX。実行形式の推測は行わない
 * @return Session・hash・size・local path構文・形式が一致する場合true
 * @note 実byte、索引本文・署名、公式取得根拠や許可の検査を代替しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		  matchesIndexedDriverArchiveHint( ScanSessionId activeScanSessionId,
														  const IndexedDriverArchiveHint &hint,
														  const DriverArchiveInput		 &input,
														  OfficialDriverArchiveFormat	  format) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 索引の期待値と実fileを再照合し、通常の共通内容・署名検査へ接続する
 * @param[in] activeScanSessionId 現在のworker scan session
 * @param[in] hint 呼出し側が選択した元取得archiveの期待identity
 * @param[in] input 呼出し中に変更しない、既存の保護archive入力
 * @param[in] format ZIP、CABINETまたは非実行SEVEN_ZIP_SFX。未対応形式は拒否する
 * @param[out] result 全体完了時だけ通常検査結果を保持する。失敗時は段階・診断だけ
 * @param[in] cancellation 空またはworker内の非blocking取消し照会
 * @return 通常検査完了時0。それ以外は元HRESULT。0件内容合格も完了に含む
 * @pre Inputの保護workspaceは全呼出し中有効であり、入力はresultとaliasしない
 * @note Blockingする。通常policyを維持し、保守根拠・grant・Windows適合・導入へ昇格しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError inspectIndexedDriverPackage(
	ScanSessionId activeScanSessionId, const IndexedDriverArchiveHint &hint,
	const DriverArchiveInput &input, OfficialDriverArchiveFormat format,
	IndexedDriverPackageInspection &result, const std::function<bool()> &cancellation = {}) ;

//------------------------------------------------------------------------------
/**
 * @brief 保護済みZIPを機種別索引の元行と通常の署名・内容検査へ照合します
 * @param[in] activeScanSessionId 元行を選んだ0ではないスキャンです
 * @param[in] manifestSha256 認証済みの機種別マニフェストの小文字SHA-256です
 * @param[in] row 同じ元マニフェストに結び、呼出し側が原期限を確認した一行です
 * @param[in] input 同じスキャンが全呼出し中保持する保護ZIPです。出力とaliasさせません
 * @param[out] content 同じINFとCAT・署名者・元Modelsを確認した保護閉包です。失敗では空です
 * @param[in] cancellation 空または同worker内で同期使用する非blocking停止確認です
 * @return 内容一致時0、それ以外は入力・検査・停止のHRESULTです
 * @note 端末適合性、配布規約への同意、導入権限は発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError inspectIndexedAsusModelZip(
	ScanSessionId activeScanSessionId, std::wstring_view manifestSha256,
	const AsusModelZipIndexRecord &row, const DriverArchiveInput &input,
	CommonInfInspection &content, const std::function<bool()> &cancellation = {}) ;

//------------------------------------------------------------------------------
/**
 * @brief 同じ元CABから公式範囲と現在Windowsの全Modelsを再照合する
 * @param[in] activeScanSessionId 現在の0ではないworker scan sessionです
 * @param[in] hint 元取得物と一つの選択INFへの期待値です
 * @param[in] input 管理者領域に固定した元CABです
 * @param[in] proof 元索引に結び付ける受領済み範囲証拠です
 * @param[out] content 全照合成功時だけ元の署名付き非実行検査結果を保持します
 * @param[in] cancellation 共通取得中の非blocking取消しです
 * @return 内容一致時0、取消しまたは検査拒否の元HRESULTです
 * @note 索引認証、端末適合性、Windowsの選択行および導入許可は別に確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError inspectIndexedScopedDriverPackage(
	ScanSessionId activeScanSessionId, const IndexedDriverArchiveHint &hint,
	const DriverArchiveInput								 &input,
	const signed_index_detail::CollectorScopedModelsEvidence &proof,
	CollectorDriverPackageContent &content, const std::function<bool()> &cancellation = {}) ;

//------------------------------------------------------------------------------
/**
 * @brief 保持した公式範囲の基本INFと必須INFの閉包を元署名で再検査します
 * @param[in] activeScanSessionId 同じ取得を保持するworker scanです
 * @param[in] hint 元配布物と一つの選択INFを固定する取得時の値です
 * @param[in] proof 同じ署名レコードの元INF・CATと公式対象の証拠です
 * @param[in] content 同じ取得が管理者領域に保持した内容検査結果です
 * @return 閉包の全ファイル・全CATが元内容と一致した場合0、それ以外はHRESULTです
 * @pre 呼出し側は署名レコードの有効性と同じ元CABの取得許可・実バイトを確認します
 * @note 端末の選択行、導入作用と権限は別に確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError reverifyIndexedScopedDriverPackage(
	ScanSessionId activeScanSessionId, const IndexedDriverArchiveHint &hint,
	const signed_index_detail::CollectorScopedModelsEvidence &proof,
	const CollectorDriverPackageContent						 &content) ;

} // namespace drivercrate
