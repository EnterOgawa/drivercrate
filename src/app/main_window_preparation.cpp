//------------------------------------------------------------------------------
/**
 * @file main_window_preparation.cpp
 * @brief 公式配布物の取得確認と結果表示
 * @version 01.21.01
 * @date 2026/09/06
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
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  候補一覧の原子的反映を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  候補発行状態と0件理由の表示を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  EULAの取得前提確認を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/06  監査合格候補の一覧反映を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/06  取得後監査の表示境界を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/06  EULA本文と取得再確認の境界を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/06  取得確認・取消し・結果表示を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  準備後もscan時点の計測snapshotを保持
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  承認済みコーディング書式へ統一
 * </pre>
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/09/11  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/09/15  同一EULA groupの一回表示を追加
 * Ver.01.02.00 Shunji Ogawa  2026/09/15  取得後監査で未取得時の候補詳細を失効
 * Ver.01.03.00 Shunji Ogawa  2026/10/12  同operation索引の取得・内容・未接続結果を表示
 * Ver.01.03.01 Shunji Ogawa  2026/10/12  索引summaryの元結果照合と有限内容状態の拒否を補強
 * Ver.01.04.00 Shunji Ogawa  2026/10/12  元署名索引の同意・追加形式の安全境界を接続
 * Ver.01.05.00 Shunji Ogawa  2026/10/28  元検索に結合した確認継続と取消し・規約拒否の理由を追加
 * Ver.01.06.00 Shunji Ogawa  2026/10/28  取得の技術reportを自動表示せず通常詳細から閲覧する
 * Ver.01.07.00 Shunji Ogawa  2026/10/28  元選択に結合した取得・検査と導入の二段階操作へ接続
 * Ver.01.08.00 Shunji Ogawa  2026/11/02  公式規約の画面内案内と明示Install・任意全文閲覧を接続
 * Ver.01.09.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.10.00 Shunji Ogawa  2026/11/08  匿名導入診断と保存状態・元数値の有限確認を追加
 * Ver.01.11.00 Shunji Ogawa  2026/11/08  準備不成立後の元表示保持と段階別匿名診断を追加
 * Ver.01.12.00 Shunji Ogawa  2026/11/08  元checkbox意図の表示保持とbinding拒否の固定診断を接続
 * Ver.01.12.01 Shunji Ogawa  2026/11/09  Install意図の準備監査で元ツリー行を保持
 * Ver.01.13.00 Shunji Ogawa  2026/11/10  対象限定の完了更新と未処理所有・本体再検証を接続
 * Ver.01.13.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.13.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.13.03 Shunji Ogawa  2026/11/12  外側tupleの取得予約と開始拒否の原理由を接続
 * Ver.01.14.00 Shunji Ogawa  2026/11/23  一候補の検査専用承認と同じ行への結果表示を接続
 * Ver.01.14.01 Shunji Ogawa  2026/11/23  元配布の検査完了、失敗と取消しを区別
 * Ver.01.15.00 Shunji Ogawa  2026/11/23  同じ検査用取得と候補へ表示用規約を結ぶ
 * Ver.01.16.00 Shunji Ogawa  2026/11/23  元規約を同じ選択と取得後の導入確認へ引き継ぐ
 * Ver.01.17.00 Shunji Ogawa  2026/11/27  選択した配布物のHTTP失敗に応じた案内を追加
 * Ver.01.18.00 Shunji Ogawa  2026/11/29  元候補に結ぶASUS公式ZIPの選択と内容検査結果を接続
 * Ver.01.19.00 Shunji Ogawa  2026/11/29  元選択にWindows順位の結果を対応付けて表示
 * Ver.01.20.00 Shunji Ogawa  2026/12/02  配置付きSFXの順位確認と導入保留を表示
 * Ver.01.20.01 Shunji Ogawa  2026/12/02  通常取得した配置付きSFXの保留を元候補の詳細に反映
 * Ver.01.20.02 Shunji Ogawa  2026/12/02  集約前の索引診断件数を取得と検査の詳細へ反映
 * Ver.01.21.00 Shunji Ogawa  2026/12/24  準備未成立の対象と理由を一覧表示し明示操作で成立分だけ選び直す
 * Ver.01.21.01 Shunji Ogawa  2026/12/25  準備失敗一覧を選択した音声子の所有と設定保持の観測へ結合
 * </pre>
 *
 * @note UI thread専用です。Payload URL・端末識別子は非表示で、EULA内のURLは文字列に限ります
 */
//------------------------------------------------------------------------------

#include "core/index_capacity_limits.h"
#include "app/main_window.h"

#include "app/resource.h"
#include "core/candidate_source_group.h"
#include "core/local_coverage.h"
#include "core/official_preparation.h"
#include "core/provider_registry.h"
#include "platform/windows_error.h"
#include "platform/system_inf_effects_internal.h"
#include <format>
#include "platform/local_scan_diagnostics.h"
#include "platform/signed_index_scan.h"

#include <CommCtrl.h>
#include <Windows.h>
#include <winhttp.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace drivercrate {
namespace {
//------------------------------------------------------------------------------
/**
 * @brief 利用者が選んだASUS機種別の検査対象を共通計画の他の項目と区別します
 * @param[in] decision 元計画の対象と利用者の選択です
 * @return 署名索引のASUS機種別検査を選択した場合trueです
 */
//------------------------------------------------------------------------------
bool isAsusLocalArchiveSelection( const OfficialPreparationDecision &decision) noexcept
{
	return decision.acquire && decision.target.providerId == SIGNED_INDEX_PROVIDER_ID &&
		   decision.target.resourceId == ASUS_MODEL_ZIP_INSPECTION_RESOURCE ;
}

//------------------------------------------------------------------------------
/**
 * @brief 利用者が選んだZIPの検査結果の表示を選びます
 * @param[in] state 同じ操作について状態機械が受理した終端です
 * @param[in] rank 検査と同じ対象のWindows順位です。未確認の場合はnullptrです
 * @return 内容・適合の確認、取消し、失敗を区別するresource IDです
 */
//------------------------------------------------------------------------------
UINT asusZipInspectionResultResource( const OfficialPreparationItemState state,
									 const AsusModelZipRankSummary	   *rank) noexcept
{
	// 署名行に結ぶローカル検査の完了と、それ以外の終端を区別します
	switch( state) {
		// 元タスクのローカル検査が成功しました
		case OfficialPreparationItemState::LOCAL_INSPECTION_COMPLETED:
			break ;

		// 利用者の取消しを独立して表示します
		case OfficialPreparationItemState::CANCELLED:
			return IDS_PREPARATION_CANCELLED ;
		// 失敗、拒否又は想定外の終端では検査完了を表示しません
		default:
			return IDS_DETAIL_INSPECTION_FAILED ;
	}

	// WindowsのAPI失敗や順位の不足を、非適用の確定として表示しません
	if( !rank || rank->error != 0U) {
		return IDS_ASUS_ZIP_RANK_UNDETERMINED ;
	}

	// 同じ端末で成立した判定だけから適合と非適合を表示します
	switch( rank->decision) {
		// 互換一覧と現用ドライバーとの順位比較に合格しました
		case OfficialDriverRankDecision::APPLICABLE:
			return IDS_ASUS_ZIP_RANK_APPLICABLE ;
		// クラス又はPnPの照合が一致しません
		case OfficialDriverRankDecision::CLASS_MISMATCH:
		// 候補INFが元端末のIDに一致しません
		case OfficialDriverRankDecision::CANDIDATE_NOT_MATCHED:
			return IDS_ASUS_ZIP_RANK_MISMATCH ;
		// 端末への一致の具体性又はWindows順位が現用より低い結果です
		case OfficialDriverRankDecision::IDENTIFIER_POSITION_REGRESSION:
		// Windowsが返した識別子順位が現用より低い結果です
		case OfficialDriverRankDecision::IDENTIFIER_SCORE_REGRESSION:
		// 署名等を含めた順位が現用より低い結果です
		case OfficialDriverRankDecision::OVERALL_RANK_REGRESSION:
			return IDS_ASUS_ZIP_RANK_REGRESSION ;
		// 両方の順位を比較できない結果は未確認のまま示します
		default:
			return IDS_ASUS_ZIP_RANK_UNDETERMINED ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief Windows順位の通知を同じ一件の受理済みローカル検査へ照合します
 * @param[in] rank 元端末のWindows順位の通知です
 * @param[in] approval 同じ操作を開始した時点の元承認です
 * @param[in] result 同じ操作について状態機械が受理した結果です
 * @return 形式と元選択と同じ検査証拠が一致したときだけtrueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validAsusZipRankSummary( const AsusModelZipRankSummary			&rank,
										   const OfficialPreparationApproval		&approval,
										   const OfficialPreparationOperationResult &result)
{
	const auto selected =
		std::ranges::find_if( approval.decisions,
							 isAsusLocalArchiveSelection) ;	// 元承認の一件だけを借ります
	const auto item =
		std::ranges::find( result.items, rank.targetIdentity,
						  &OfficialPreparationItem::identity) ;	// 同じ検査対象の終端です
	// 取消し・別対象・破損通知には適合性の判定を適用しません
	if( rank.targetIdentity.empty() || selected == approval.decisions.end() ||
	   std::ranges::count( approval.decisions, true, &OfficialPreparationDecision::acquire) != 1 ||
	   selected->target.identity != rank.targetIdentity || item == result.items.end() ||
	   result.approvalError != OfficialPreparationError::NONE || result.controlError != 0U ||
	   item->result.state != OfficialPreparationItemState::LOCAL_INSPECTION_COMPLETED ||
	   item->result.error != 0U || item->result.byteCount != 0U || !item->result.localInspection ||
	   rank.error > 0 || rank.decision < OfficialDriverRankDecision::NOT_EVALUATED ||
	   rank.decision > OfficialDriverRankDecision::OVERALL_RANK_REGRESSION ||
	   (rank.error != 0U && rank.decision != OfficialDriverRankDecision::NOT_EVALUATED)) {
		return false ;
	}

	return item->result.localInspection->matches( {approval.operationId, approval.scanSessionId,
												  approval.planId, selected->target,
												  selected->restrictedNetworkApproved}) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 取得の元診断に応じて利用者が取れる操作を選ぶ
 * @param[in] error 対象の取得経路が返したNativeError
 * @return 案内の文字列resource ID。対象外の診断は0
 */
//------------------------------------------------------------------------------
UINT preparationTransferHintResource( const NativeError error) noexcept
{
	const auto result = static_cast<HRESULT>( error) ;	// Facilityと元codeを照合するHRESULT
	// WinHTTPの応答待ちを操作全体の期限や回線同意の失敗と区別する
	if( result == HRESULT_FROM_WIN32( ERROR_WINHTTP_TIMEOUT)) {
		return IDS_PREPARATION_TRANSFER_TIMEOUT ;
	}

	// 同じ数値の他facilityをHTTP応答の証拠として使用しない
	if( !FAILED( result) || HRESULT_FACILITY( result) != FACILITY_HTTP) {
		return 0U ;
	}

	// 同じ元HTTP応答の理由に応じた案内だけを出す
	switch( HRESULT_CODE( result)) {
		// 配布元が認証または許可を要求した
		case HTTP_STATUS_DENIED:
		// 配布元が当該要求を拒否した
		case HTTP_STATUS_FORBIDDEN:
			return IDS_PREPARATION_TRANSFER_ACCESS ;
		// 配布元が元リンクを見つけられなかった
		case HTTP_STATUS_NOT_FOUND:
		// 配布元が元リンクの消滅を示した
		case HTTP_STATUS_GONE:
			return IDS_PREPARATION_TRANSFER_MISSING ;
		// 配布元が要求回数を制限している
		case 429U:
		// 配布元のサービスが一時的に利用できない
		case HTTP_STATUS_SERVICE_UNAVAIL:
			return IDS_PREPARATION_TRANSFER_WAIT ;
		// ほかの応答は既存診断を表示する
		default:
			return 0U ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 未知状態を成功へ変換せず、取得失敗として表示する
 *
 * @param[in] state 検証済みの対象別終端状態
 * @return 限定された取得状態を表すresource ID
 */
//------------------------------------------------------------------------------
UINT preparationStateResource( const OfficialPreparationItemState state) noexcept
{
	// 未選択・取得済み・同意待ち・取消・拒否・失敗を個別のresourceへ変換する
	switch( state) {
		// 未選択項目を取得失敗と区別して表示する
		case OfficialPreparationItemState::NOT_SELECTED:
			return IDS_PREPARATION_NOT_SELECTED ;
		// 取得完了は内容監査待ちの表示とし、導入済みと扱わない
		case OfficialPreparationItemState::ACQUIRED_FOR_INSPECTION:
			return IDS_PREPARATION_ACQUIRED ;
		// 取得成功を再発行せず、owned本体の実再検査だけを表示します
		case OfficialPreparationItemState::LOCAL_INSPECTION_COMPLETED:
			return IDS_PREPARATION_LOCAL_INSPECTED ;
		// 通信条件の同意待ちを取得中や失敗と区別する
		case OfficialPreparationItemState::AWAITING_NETWORK_CONSENT:
			return IDS_PREPARATION_AWAITING_NETWORK ;
		// 協調取消しされた項目を専用状態で表示する
		case OfficialPreparationItemState::CANCELLED:
			return IDS_PREPARATION_CANCELLED ;
		// 取得前提等の拒否を実行失敗と区別する
		case OfficialPreparationItemState::REJECTED:
			return IDS_PREPARATION_REJECTED ;
		// その他と未知の状態は取得失敗として表示する
		default:
			return IDS_PREPARATION_ITEM_FAILED ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 一つの取得対象で確認できた停止段階と元の診断コードを返す
 * @param[in] result 元選択と同じ操作の確定結果
 * @param[in] target 準備前に記録した配布物の識別子。空の場合は未確認とする
 * @param[in] identity 準備前に選択した候補の識別子
 * @return 表示する文字列の識別子と元エラー。複数機器の判定を区別できない場合は原因を断定しない
 */
//------------------------------------------------------------------------------
std::pair<UINT, NativeError> preparationIssue( const OfficialPreparationOperationResult &result,
											  const std::wstring					   &target,
											  const std::wstring					   &identity)
{
	const auto item =
		// 対応する取得
		std::ranges::find( result.items, target, &OfficialPreparationItem::identity) ;
	// 対応不明の配布物に別件の取得結果を表示しない
	if( target.empty() || item == result.items.end()) {
		return {IDS_PREP_ISSUE_UNKNOWN, 0} ;
	}

	const auto &transfer = item->result ;	// 転送段階の結果
	// 取得失敗を適合性の不成立と混同しない
	if( transfer.state != OfficialPreparationItemState::ACQUIRED_FOR_INSPECTION &&
	   transfer.state != OfficialPreparationItemState::LOCAL_INSPECTION_COMPLETED) {
		return {preparationTransferHintResource( transfer.error) == IDS_PREPARATION_TRANSFER_MISSING
					? IDS_PREP_ISSUE_MISSING
					: preparationStateResource( transfer.state),
				transfer.error} ;
	}

	const auto audit =
		std::ranges::find( result.auditReports, target,
						  &OfficialPreparationAuditReport::targetIdentity) ;	// 元配布物の監査
	// 監査結果の欠落時は未確認を保つ
	if( audit == result.auditReports.end()) {
		return {IDS_PREP_ISSUE_UNKNOWN, 0} ;
	}

	// 共有配布物でも選択した音声子自身に結び付いた観測だけを表示する
	const auto selected =
		std::ranges::find( audit->candidates, identity,
						  &OfficialPreparationCandidateAudit::identity) ;	// 元の候補に限定した監査行
	// 音声サービスの所有と設定保持の保留を一般の適合失敗と区別する
	if( selected != audit->candidates.end()) {
		const auto &audio = selected->audit.audioComponent ;	// 選択した一台の観測
		// 旧登録の移行不一致を一般の所有確認失敗から分ける
		if( audio.stage == AudioComponentAuditStage::OWNERSHIP) {
			return {audio.diagnostic ==
							static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH))
						? IDS_DETAIL_AUDIO_CHANGED
						: IDS_DETAIL_AUDIO_OWNERSHIP,
					audio.diagnostic} ;
		}

		// 読取り成功だけでは導入できないため保持を確認できない現在設定を示す
		if( audio.stage == AudioComponentAuditStage::OBSERVED) {
			return {audio.hasDependencies && audio.hasRecovery ? IDS_DETAIL_AUDIO_PENDING_BOTH
					: audio.hasDependencies ? IDS_DETAIL_AUDIO_PENDING_DEPENDENCIES
					: audio.hasRecovery		? IDS_DETAIL_AUDIO_PENDING_RECOVERY
											: IDS_DETAIL_AUDIO_OBSERVED,
					0} ;
		}
	}

	// 内容検査が成立しない場合は機器別の照合へ進んだと表現しない
	if( audit->content != CandidateAuditGateState::PASSED) {
		return {IDS_PREP_ISSUE_CONTENT,
				audit->contentError ? audit->contentError : audit->firstContentRejection} ;
	}

	// 共有配布物の別機器や別INFの先頭エラーを今回の機器へ流用しない
	if( audit->examinedPairCount != 1U) {
		return {IDS_PREP_ISSUE_UNKNOWN, 0} ;
	}

	// 順位確認と一般の適用性未確定を区別する
	if( !audit->applicablePairCount) {
		const auto &failure = audit->firstPairDiagnostic ;	// 元の機器照合の判定段階
		const bool	rank	= audit->firstPairError && failure.error == audit->firstPairError &&
						  failure.path == InfDiagnosticPath::FULL_RANK_AUDIT &&
						  failure.stage == InfDiagnosticStage::RANK_EVIDENCE ;
		return {rank ? IDS_PREP_ISSUE_RANK : IDS_PREP_ISSUE_APPLY,
				audit->firstPairError ? audit->firstPairError : audit->applicabilityError} ;
	}

	const auto &plan = audit->publication ;	// 適合確認後の導入構成
	// 適合を確認できても構成を確定できない場合だけ元診断を示す
	if( plan.excludedPairCount == 1U && plan.publishedCount == 0U) {
		return {plan.bindingStage ==
						static_cast<std::uint32_t>( SystemInfDiagnosticStage::COM_METADATA)
					? IDS_PREP_ISSUE_COM
					: IDS_PREP_ISSUE_PLAN,
				plan.firstError} ;
	}

	return {IDS_PREP_ISSUE_UNKNOWN, 0} ;
}

/** @brief 同期ダイアログを閉じるまで所有する表示専用の要約と一覧 */
struct PreparationIssues {
	/// デバイス、理由、コードの見出し
	std::array<std::wstring, 3>				 headers ;
	/// 今回の選択で未成立だった行だけを元順で保持
	std::vector<std::array<std::wstring, 3>> rows ;
	/// 一覧の件数と未実行の案内
	std::wstring							 summary ;
	/// 残る件数を示す選択変更ボタン
	std::wstring							 action ;
	/// 準備済みの項目が残る場合だけ真
	bool									 canRemove{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 未成立の一覧を表示し、除外または閉じる操作だけを受け付ける
 * @param[in] dialog 同期表示中のダイアログ
 * @param[in] message Windowsからの通知
 * @param[in] command 操作したボタンの識別子を含む値
 * @param[in] parameter 初期化時だけ借用する一覧へのポインター
 * @return 処理済みなら真。初期化失敗は除外を行わず終了する
 */
//------------------------------------------------------------------------------
INT_PTR CALLBACK preparationIssuesProc( HWND dialog, UINT message, WPARAM command,
									   LPARAM parameter) noexcept
{
	// 閉じる操作や描画失敗で導入対象を変更しない
	if( message == WM_CLOSE || (message == WM_COMMAND && LOWORD( command) == IDCANCEL)) {
		EndDialog( dialog, IDCANCEL) ;
		return TRUE ;
	}

	// 明示された除外だけを元画面へ返す
	if( message == WM_COMMAND && LOWORD( command) == IDRETRY &&
	   IsWindowEnabled( GetDlgItem( dialog, IDRETRY))) {
		EndDialog( dialog, IDRETRY) ;
		return TRUE ;
	}

	// 初期表示以外の通知は標準処理へ戻す
	if( message != WM_INITDIALOG) {
		return FALSE ;
	}

	// DialogBoxParamの呼出中だけ有効な所有データを元の型へ戻す
	auto	  &data = *reinterpret_cast<PreparationIssues *>( parameter) ;
	const HWND list = GetDlgItem( dialog, IDC_PREP_ISSUES) ;	// 標準の報告形式リスト
	RECT	   bounds{} ;										// 利用できる横幅
	// 不完全な表示で除外を許さない
	if( !GetClientRect( list, &bounds) ||
	   !SetDlgItemTextW( dialog, IDC_PREP_SUMMARY, data.summary.c_str()) ||
	   !SetDlgItemTextW( dialog, IDRETRY, data.action.c_str())) {
		EndDialog( dialog, -1) ;
		return TRUE ;
	}

	ListView_SetExtendedListViewStyle( list,
									  LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP) ;
	const int width = bounds.right - GetSystemMetrics( SM_CXVSCROLL) ;	// スクロールバーの余白
	// 表示倍率に応じて理由欄へ半分の幅を割り当てる
	for( int col = 0; col < 3; ++col) {
		LVCOLUMNW column{} ;	// 標準コントロールへ同期コピーする列
		column.mask	   = LVCF_TEXT | LVCF_WIDTH ;
		column.pszText = data.headers[col].data() ;
		column.cx	   = col == 0 ? width / 3 : col == 1 ? width / 2 : width / 6 ;
		// 列の欠落で理由やコードがずれないようにする
		if( ListView_InsertColumn( list, col, &column) < 0) {
			EndDialog( dialog, -1) ;
			return TRUE ;
		}
	}

	// 全ての未成立行について元の機器名と同じ行に理由とコードを表示する
	for( auto &row : data.rows) {
		LVITEMW entry{} ;	// 同じ行へ順番に設定する文字列
		entry.mask	  = LVIF_TEXT ;
		entry.iItem	  = ListView_GetItemCount( list) ;
		entry.pszText = row[0].data() ;
		// 一件でも欠落したら選択変更を認めない
		if( ListView_InsertItem( list, &entry) < 0) {
			EndDialog( dialog, -1) ;
			return TRUE ;
		}

		// 理由とコードも表示成否を確認する
		for( int col = 1; col < 3; ++col) {
			entry.iSubItem = col ;
			entry.pszText  = row[col].data() ;
			// 同期メッセージに限り借用中の行情報をLPARAMで渡す
			if( !SendMessageW( list, LVM_SETITEMTEXTW, entry.iItem,
							 reinterpret_cast<LPARAM>( &entry))) {
				EndDialog( dialog, -1) ;
				return TRUE ;
			}
		}
	}

	EnableWindow( GetDlgItem( dialog, IDRETRY), data.canRemove) ;
	return TRUE ;
}

//------------------------------------------------------------------------------
/**
 * @brief 未知状態を候補ありまたは候補なし成功へ変換せず、発行失敗として表示する
 *
 * @param[in] state 検証済みの候補発行到達状態
 * @return 候補あり、未着手、対象なし、失敗を区別するresource ID
 */
//------------------------------------------------------------------------------
UINT preparationPublicationResource(
	const OfficialPreparationCandidatePublicationState state) noexcept
{
	// 候補発行未実施・発行済み・適格候補なし・失敗を区別して表示する
	switch( state) {
		// 候補公開を開始していない状態を専用表示にする
		case OfficialPreparationCandidatePublicationState::NOT_STARTED:
			return IDS_PREPARATION_PUBLICATION_NOT_STARTED ;
		// 監査を経て候補を公開できた場合は準備完了を表示する
		case OfficialPreparationCandidatePublicationState::CANDIDATES_PUBLISHED:
			return IDS_PREPARATION_AUDIT_READY ;
		// 公開できる組合せがない状態を実行失敗と区別する
		case OfficialPreparationCandidatePublicationState::NO_ELIGIBLE_CANDIDATES:
			return IDS_PREPARATION_PUBLICATION_NONE ;
		// 未知の公開状態を候補あり・なしの成功へ変換しない
		default:
			return IDS_PREPARATION_PUBLICATION_FAILED ;
	}
}

/**
 * @brief 一つの共有EULA tokenへ結合した今回だけのUI判断を保持する
 */
struct ReviewedPreparationEula {
	/// Worker計画が発行した同一scan内だけのopaque group token
	std::uint64_t token{} ;
	/// Group全対象で完全一致させるProvider stable ID
	std::wstring  providerId ;
	/// Group全対象で完全一致させる元規約出典主体です
	std::wstring  sourceSubject ;
	/// Group全対象で完全一致させるEULA revision
	std::wstring  revision ;
	/// Group全対象で完全一致させるEULA本文
	std::wstring  text ;
	/// 全文dialogで今回明示同意した場合だけtrue
	bool		  accepted{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 索引workerが実際に返す取得stateの変換だけを元transferへ対応させます
 * @param[in] state 独立summaryが申告した取得終端
 * @param[in] inspectionOnly 回線の同意不足を独立して返す検査専用の元対象です
 * @return 現workerと同じ元transfer状態。未開始・定義外は値なしです
 */
//------------------------------------------------------------------------------
std::optional<OfficialPreparationItemState> indexTransferState( const OfficialAcquisitionState state,
															   const bool inspectionOnly)
{
	// 取得成功・取消し・拒否を同名終端へ、その他の実失敗をFAILUREへ対応させます
	switch( state) {
		// 実取得成功だけを取得済みへ結びます
		case OfficialAcquisitionState::ACQUIRED_FOR_INSPECTION:
			return OfficialPreparationItemState::ACQUIRED_FOR_INSPECTION ;
		// 元取消しを一般失敗へ改変しません
		case OfficialAcquisitionState::CANCELLED:
			return OfficialPreparationItemState::CANCELLED ;
		// 元拒否を実行失敗へ改変しません
		case OfficialAcquisitionState::REJECTED:
			return OfficialPreparationItemState::REJECTED ;
		// 検査専用取得だけは回線同意不足を独立した終端として返します
		case OfficialAcquisitionState::AWAITING_NETWORK_CONSENT:
			return inspectionOnly ? OfficialPreparationItemState::AWAITING_NETWORK_CONSENT
								  : OfficialPreparationItemState::FAILURE ;
		// 実取得失敗も同じ共通executor終端へ対応させます
		case OfficialAcquisitionState::FAILURE:
			return OfficialPreparationItemState::FAILURE ;
		// 未開始または定義外の申告から終端を補完しません
		default:
			return std::nullopt ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 通常検査の有限件数と独立した内容段階の整合を確認します
 * @param[in] item 同じ原承認とtransferへ別途照合する一結果
 * @return 通常file／INF上限、状態、errorと入力結合が整合する場合trueです
 * @note 構造解析・署名合格を実証せず、画面への結果受理だけを判定します
 */
//------------------------------------------------------------------------------
bool validIndexContentSummary( const IndexPreparationItemSummary &item)
{
	// 計算前に包含と上限を確認し、合計overflowと存在しないINF件数を拒否します
	if( item.inventoryFileCount > 4096U || item.infCount > 128U ||
	   item.infCount > item.inventoryFileCount || item.parsedInfCount > item.infCount ||
	   item.acceptedInfCount > item.parsedInfCount ||
	   item.signatureRejectedInfCount > item.parsedInfCount ||
	   item.acceptedInfCount != item.parsedInfCount - item.signatureRejectedInfCount ||
	   item.contentError > 0 || item.firstInfRejection > 0) {
		return false ;
	}

	const bool countsEmpty = item.inventoryFileCount == 0U && item.infCount == 0U &&
							 item.parsedInfCount == 0U && item.acceptedInfCount == 0U &&
							 item.signatureRejectedInfCount == 0U &&
							 // 全体未完了で保持しない個別結果
							 item.firstInfRejection == 0 ;
	// 未取得の内容段階から件数、入力結合または診断を合成しません
	if( item.acquisition != OfficialAcquisitionState::ACQUIRED_FOR_INSPECTION &&
	   !item.reusedOwnedBody) {
		return item.content == IndexedDriverInspectionState::NOT_STARTED &&
			   item.contentError == 0 && !item.inputBound && countsEmpty ;
	}

	// 取得成功後の入力拒否、取消し、全体失敗、完了を元内容契約のまま分けます
	switch( item.content) {
		// 入力拒否は元byte結合なしの独立errorです
		case IndexedDriverInspectionState::INPUT_REJECTED:
			return item.contentError < 0 && !item.inputBound && countsEmpty ;
		// 取消しと全体失敗では入力結合の観測を保ち、部分INFは表示所有しません
		case IndexedDriverInspectionState::CANCELLED:
		// 全体失敗も同じ部分INF破棄契約を使用します
		case IndexedDriverInspectionState::INSPECTION_FAILED:
			return item.contentError < 0 && countsEmpty ;
		// 検査完了は入力結合とerror0だけへ結び、個別署名拒否を許可します
		case IndexedDriverInspectionState::INSPECTION_COMPLETED:
			return item.inputBound && item.contentError == 0 ;
		// Installer検査は標準INF件数へ水増しせず、独立した内容到達だけを受理します
		case IndexedDriverInspectionState::INSTALLER_INSPECTION_COMPLETED:
			return item.inputBound && item.contentError == 0 && countsEmpty ;
		// 未開始または定義外を内容完了の代わりに受理しません
		default:
			return false ;
	}
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 同scanの未取得参照を含めて明示選択できるかを判定します
 * @param[in] candidate 現在表示中の元候補です
 * @return 実導入可能または有効な元取得targetへ結合した選択意図ならtrueです
 * @note 未取得参照のinstallableは変更しません
 */
//------------------------------------------------------------------------------
bool MainWindow::isSelectableCandidate( const UpdateCandidate &candidate) const noexcept
{
	return isInstallPreparationCandidateSelectable( candidate, controller_.preparationPlan(),
												   controller_.scanSessionId()) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同scanの元選択から、未承認の取得snapshotを組み立てます
 * @param[in] indexes 現在表示中に明示選択された候補位置です
 * @return 完全な元snapshot。不明条件・共有規約不整合・旧scanはnulloptです
 */
//------------------------------------------------------------------------------
std::optional<OfficialPreparationApproval> MainWindow::makeInstallPreparationApproval(
	const std::span<const std::size_t> indexes) const
{
	return drivercrate::makeInstallPreparationApproval(
		controller_.preparationPlan(), controller_.scanSessionId(), candidates_, indexes) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 主画面で案内した選択集合と全文snapshotが現在も一致するか照合します
 * @param[in] approval 現在の元planと選択から再構築した未承認値です
 * @return 案内済みの全対象・選択・上限・session/planが一致する場合trueです
 */
//------------------------------------------------------------------------------
bool MainWindow::matchesPresentedInstallTerms(
	const OfficialPreparationApproval &approval) const noexcept
{
	// 未提示・選択変更・旧session・計画差替えのいずれも旧案内へ結合しません
	if( !presentedInstallTerms_ || presentedInstallTerms_->scanSessionId != approval.scanSessionId ||
	   presentedInstallTerms_->planId != approval.planId ||
	   presentedInstallTerms_->limits != approval.limits ||
	   presentedInstallTerms_->installIntentIdentities != approval.installIntentIdentities) {
		return false ;
	}

	return std::ranges::equal( presentedInstallTerms_->decisions, approval.decisions,
							  []( const auto &presented, const auto &current) {
								  return presented.target == current.target &&
										 presented.acquire == current.acquire &&
										 !presented.eulaAccepted &&
										 !presented.prerequisitesConfirmed &&
										 !presented.restrictedNetworkApproved ;
							  }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ選択から検査済みWiX候補と閲覧できる元規約を取得します
 * @param[in] indexes 現在表示の候補位置です
 * @return WiX候補と同じ元規約。規約の不足・失効、不正な位置ではnulloptです
 * @note UIスレッド専用です。文書の閲覧と同じ時計で可否を確認し、同意は発行しません
 */
//------------------------------------------------------------------------------
std::optional<std::vector<WixInstallConsent>> MainWindow::selectedWixTerms(
	const std::span<const std::size_t> indexes) const
{
	const auto now = std::chrono::floor<std::chrono::seconds>(
		// 規約表示の有効時間を毎回確認します
		std::chrono::system_clock::now()) ;
	std::vector<WixInstallConsent> selected ;	// 通常候補には追加の規約表示がありません
	// 選択した全WiX候補を、元機器と同じ規約全文に戻します
	for( const auto index : indexes) {
		// 通常の候補集合と一致しない位置から表示を作りません
		if( index >= candidates_.size()) {
			return std::nullopt ;
		}

		const auto &candidate = candidates_[index] ;	// 明示選択の元候補です
		// 通常の候補と検査専用行には導入同意を結びません
		if( candidate.wixInspectionSourceIdentity.empty()) {
			continue ;
		}

		const auto shown =
			// 元表示です
			wixTermsByCandidate_.find( candidate.wixInspectionSourceIdentity) ;
		// 期限内の同じ機器の元表示に限り最終確認へ渡します
		if( selected.size() >= MAXIMUM_WIX_INSTALL_CONSENTS || !candidate.installable ||
		   shown == wixTermsByCandidate_.end() ||
		   shown->second.deviceIdentity != candidate.deviceIdentity || !shown->second.terms ||
		   shown->second.terms->documents.empty() || now < shown->second.terms->confirmedAtUtc ||
		   now >= shown->second.terms->expiresAtUtc) {
			return std::nullopt ;
		}

		selected.push_back( {candidate.identity, shown->second.terms}) ;
	}

	return selected ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現選択の規約案内と任意閲覧入口を更新します。同意は発行しません
 * @return 必要な案内を表示できた場合trueです。失敗時はsnapshotを破棄します
 * @note UI thread専用です。例外を外へ漏らさずInstallを無効にします
 */
//------------------------------------------------------------------------------
bool MainWindow::updateInstallTermsPresentation() noexcept
{
	const bool wasVisible = (GetWindowLongPtrW( installTermsNote_, GWL_STYLE) & WS_VISIBLE) !=
							0 ;	// 親の可視性と独立した案内状態です
	presentedInstallTerms_.reset() ;
	bool visible{} ;			// 選択した未取得配布物またはWiX規約があれば案内を表示します
	bool accepted{} ;			// 案内の表示可否であり規約の受諾ではありません
	bool showTermsButton{} ;	// 未取得対象を案内する既存ボタンの表示です
	bool allowTermsButton{} ;	// 専用の詳細を持たない従来の規約だけをこのボタンで開きます
	try {
		const auto indexes = checkedCandidateIndexes() ;	// 現在表示中の実check集合です
		const bool ready =
			// 選択が有効な画面です
			controller_.state() == ApplicationState::SCAN_READY ;
		showTermsButton = ready && std::ranges::any_of( indexes, [&]( const auto index) {
							  return !candidates_[index].installable ;
						  }) ;
		const auto wix =
			ready
				? selectedWixTerms( indexes)
				: std::optional<std::vector<WixInstallConsent>>{std::in_place} ;	// 現在の元規約です
		const bool showWix = !wix || !wix->empty() ;								// 期限切れのときにも次に取る操作を表示します
		visible			   = showTermsButton || showWix ;
		// 未取得対象を選んでいない場合に過去の規約案内を残しません
		if( !showTermsButton) {
			accepted =
				SetWindowTextW( installButton_, loadString( IDS_INSTALL_BUTTON).c_str()) != FALSE ;
			// 元規約の閲覧場所を確認前に示し、期限切れは実行を無効にします
			if( showWix) {
				const auto text =
					loadString( wix ? IDS_WIX_INSTALL_TERMS_NOTICE
								   : IDS_WIX_INSTALL_TERMS_EXPIRED) ;	// 対象の状態に合わせた案内です
				accepted = SetWindowTextW( installTermsNote_, text.c_str()) != FALSE && accepted &&
						   wix.has_value() ;
			}
		} else {
			auto snapshot =
				// 同意flagを持たない提示値です
				makeInstallPreparationApproval( indexes) ;
			const bool needsTerms =
				snapshot && std::ranges::any_of( snapshot->decisions, []( const auto &decision) {
					return decision.acquire &&
						   decision.target.terms == OfficialPreparationTerms::ACCEPTANCE_REQUIRED ;
				}) ; // 既存計画だけから文言を決めます
			auto note =
				snapshot
					? formatResource( needsTerms ? IDS_INSTALL_TERMS_NOTICE
												: IDS_INSTALL_SELECTION_NOTICE,
									 std::to_wstring( indexes.size()))
					: loadString( IDS_INSTALL_TERMS_UNAVAILABLE) ;	// 欠落条件は同意不要へ変換しません
			// 通常取得の案内と同時に、ストレージ側の元規約を読む場所を示します
			if( showWix) {
				note += L"\r\n" + loadString( wix ? IDS_WIX_INSTALL_TERMS_NOTICE
												 : IDS_WIX_INSTALL_TERMS_EXPIRED) ;
			}

			const auto caption = loadString( needsTerms ? IDS_INSTALL_TERMS_BUTTON
													   : IDS_INSTALL_BUTTON) ;	// 明示操作の意味です
			accepted		   = SetWindowTextW( installTermsNote_, note.c_str()) != FALSE &&
					   GetWindowTextLengthW( installTermsNote_) == static_cast<int>( note.size()) &&
					   SetWindowTextW( installButton_, caption.c_str()) != FALSE &&
					   snapshot.has_value() && wix.has_value() ;
			allowTermsButton = needsTerms ;
			// 案内controlへ表示できた同じ値だけをInstall時の比較へ保持します
			if( accepted) {
				presentedInstallTerms_ = std::move( snapshot) ;
			}
		}
	} catch( ...) {
		// 表示用copyやresource取得の失敗を同意として扱わずInstallを無効にします
		presentedInstallTerms_.reset() ;
		accepted = false ;
	}

	ShowWindow( installTermsNote_, visible ? SW_SHOW : SW_HIDE) ;
	EnableWindow( installTermsButton_, accepted && allowTermsButton) ;
	ShowWindow( installTermsButton_, showTermsButton ? SW_SHOW : SW_HIDE) ;
	// 案内の出現・消失時だけ一覧とfooterの高さを再配分します
	if( wasVisible != visible) {
		layoutControls() ;
	}

	return accepted ;
}

//------------------------------------------------------------------------------
/**
 * @brief 原本文だけをread-only表示し、閉じる操作だけを受理します
 * @param[in] dialog 同期閲覧dialogです
 * @param[in] message Windowsが通知するmessageです
 * @param[in] wordParameter command等の標準parameterです
 * @param[in] longParameter 初期化中だけ借用する全文文字列pointerです
 * @return 処理したmessageはTRUE、既定処理へ渡す場合FALSEです
 */
//------------------------------------------------------------------------------
INT_PTR CALLBACK MainWindow::installTermsDialogProc( const HWND dialog, const UINT message,
													const WPARAM wordParameter,
													const LPARAM longParameter) noexcept
{
	// 同期閲覧中だけ借用するplain textを原形のまま標準editへcopyします
	if( message == WM_INITDIALOG) {
		const auto *text =
			reinterpret_cast<const std::wstring *>( longParameter) ;	// 呼出しscopeの所有文字列です
		const auto body =
			// Read-only本文controlです
			GetDlgItem( dialog, IDC_METADATA_DETAIL_TEXT) ;
		SendMessageW( body, EM_SETLIMITTEXT, 0, 0) ;
		// 全文を表示できない場合は空・部分本文で正常終了しません
		if( text == nullptr || SetWindowTextW( body, text->c_str()) == FALSE ||
		   GetWindowTextLengthW( body) != static_cast<int>( text->size())) {
			EndDialog( dialog, -1) ;
		}

		return TRUE ;
	}

	// 閉じる操作だけを受け付け、IDYES等を同意や取得へ変換しません
	if( (message == WM_COMMAND &&
		(LOWORD( wordParameter) == IDOK || LOWORD( wordParameter) == IDCANCEL)) ||
	   message == WM_CLOSE) {
		EndDialog( dialog, IDOK) ;
		return TRUE ;
	}

	return FALSE ;
}

//------------------------------------------------------------------------------
/**
 * @brief 案内済みの原規約全文を任意閲覧します。取得・同意・導入は行いません
 */
//------------------------------------------------------------------------------
void MainWindow::showInstallTerms()
{
	// 処理中・別dialog中・旧案内から本文閲覧を開始しません
	if( closing_ || preparationReviewOpen_ || metadataReviewOpen_ ||
	   controller_.state() != ApplicationState::SCAN_READY) {
		return ;
	}

	const auto approval =
		// 現選択の比較値です
		makeInstallPreparationApproval( checkedCandidateIndexes()) ;
	// 画面内案内と異なる本文を古い選択の閲覧として開きません
	if( !approval || !matchesPresentedInstallTerms( *approval)) {
		setStatus( loadString( IDS_INSTALL_TERMS_UNAVAILABLE), false) ;
		return ;
	}

	std::wstring text =
		// 永続保存しない原本文です
		loadString( IDS_INSTALL_TERMS_VIEW_ONLY) + L"\r\n\r\n" ;
	std::vector<std::uint64_t> shown ;	// 同じ完全一致tokenだけを一度表示します
	// 選択した規約だけを元順で表示し、他配布物の許諾を混ぜません
	for( const auto &decision : approval->decisions) {
		const auto &target = decision.target ;	// 同案内へ完全一致した元規約です
		// 同意不要・未選択・表示済み共有規約は全文へ追加しません
		if( !decision.acquire || target.terms != OfficialPreparationTerms::ACCEPTANCE_REQUIRED ||
		   (target.sharedEulaToken != 0U &&
			std::ranges::find( shown, target.sharedEulaToken) != shown.end())) {
			continue ;
		}

		shown.push_back( target.sharedEulaToken) ;
		text += target.eulaSourceSubject + L"\r\n" + target.eulaRevision + L"\r\n\r\n" +
				target.eulaText + L"\r\n\r\n" ;
	}

	preparationReviewOpen_ = true ;
	const auto result	   = DialogBoxParamW(
		 instance_, MAKEINTRESOURCEW( IDD_INSTALL_TERMS), window_, installTermsDialogProc,
		 reinterpret_cast<LPARAM>( &text)) ;	// 閉じる以外の承認を持たない閲覧です
	preparationReviewOpen_ = false ;
	// 表示失敗後も取得・同意へ進まず、再検索可能な理由を示します
	if( result == -1) {
		setStatus( loadString( IDS_INSTALL_TERMS_UNAVAILABLE), false) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief Install操作を案内済みの同一規約・元選択へ結合し、既存取得へ接続します
 * @param[in] indexes 現在表示中で明示checkした有限index集合です
 */
//------------------------------------------------------------------------------
void MainWindow::beginInstallPreparation( const std::span<const std::size_t> indexes)
{
	auto current = makeInstallPreparationApproval( indexes) ;	// 明示Install時の元選択です
	// 未提示、選択変更、規約差替え、旧sessionを黙って承認しません
	if( !current || !matchesPresentedInstallTerms( *current)) {
		presentedInstallTerms_.reset() ;
		EnableWindow( installButton_, FALSE) ;
		setStatus( loadString( IDS_INSTALL_TERMS_UNAVAILABLE), false) ;
		return ;
	}

	OfficialPreparationApproval approval = std::move( *current) ;	// 今回だけ承認する元snapshotです
	presentedInstallTerms_.reset() ;
	preparationReviewOpen_ = true ;
	try {
		// 案内済みの同一選択へのInstall操作を規約同意へ結合し、具体的前提は別に確認します
		for( auto &decision : approval.decisions) {
			// 未選択配布物の規約表示や通信許可を要求しません
			if( !decision.acquire) {
				continue ;
			}

			// 直前の主画面案内と完全一致した規約だけに今回のInstall意思を結合します
			if( decision.target.terms == OfficialPreparationTerms::ACCEPTANCE_REQUIRED) {
				decision.eulaAccepted = true ;
			}
			// 未確認の利用条件を同意不要と解釈しません
			else if( decision.target.terms != OfficialPreparationTerms::CONFIRMED_NO_CONSENT) {
				preparationReviewOpen_ = false ;
				setStatus( loadString( IDS_INSTALL_PREPARATION_NOT_READY), false) ;
				return ;
			}

			// 具体的な契約・用途等だけは元targetへ限定して新たな判断を求めます
			if( decision.target.requiresPrerequisiteConfirmation) {
				decision.prerequisitesConfirmed =
					MessageBoxW( window_,
								(loadString( IDS_INDEX_PREREQUISITE_CONFIRM) + L"\r\n\r\n" +
								 decision.target.prerequisiteText)
									.c_str(),
								loadString( IDS_CONFIRM_TITLE).c_str(),
								MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES ;
				// 未同意の条件をInstall clickだけで補完しません
				if( !decision.prerequisitesConfirmed) {
					preparationReviewOpen_ = false ;
					setStatus( loadString( IDS_INSTALL_PREPARATION_NOT_READY), false) ;
					updateCommandState() ;
					return ;
				}
			}
		}

		startPreparation( std::move( approval), true) ;
	} catch( ...) {
		preparationReviewOpen_			 = false ;
		continueInstallAfterPreparation_ = false ;
		throw ;
	}

	preparationReviewOpen_ = false ;
}

//------------------------------------------------------------------------------
/**
 * @brief 準備から導入へ進めない理由と全deviceを表示します
 * @param[in] result 受理済みの元準備終端です
 * @param[in] reason native codeを創作しない固定理由です
 */
//------------------------------------------------------------------------------
void MainWindow::failPreparedInstall( const OfficialPreparationOperationResult &result,
									 const PreparationContinuationReason	   reason)
{
	recordPreparationContinuationDiagnostics(
		result.operationId, reason, preparationApproval_.installIntentIdentities.size(),
		static_cast<std::size_t>( std::ranges::count( result.installResolutions,
													PreparedInstallResolutionState::READY,
													&PreparedInstallResolution::state))) ;
	// 未処理の原選択を保持し、今回の失敗対象だけをreadonly表示へ戻します
	for( std::size_t index{}; index < candidates_.size() && index < candidateSelected_.size();
		++index) {
		// 元対象のscopeを満たした場合だけ次の処理へ進みます
		if( std::ranges::find( preparationApproval_.installIntentIdentities,
							 candidates_[index].identity) !=
		   preparationApproval_.installIntentIdentities.end()) {
			candidateSelected_[index] = false ;
		}
	}

	// 終了処理中に再描画や新しいdialogを挟みません
	if( closing_ || closeAfterPreparation_) {
		return ;
	}

	UINT message = IDS_INSTALL_PREPARATION_BINDING_REJECTED ;	// 元結合拒否を取得失敗へ変えません
	// Workerの原区分を優先し、後続の候補欠測で上書きしません
	switch( reason) {
		// 一件以上の未成立がある状態で、全件取得失敗とは断定しません
		case PreparationContinuationReason::NOT_READY:
			message = IDS_INSTALL_PREPARATION_NOT_READY ;
			break ;

		// 曖昧さを版や表示順で補完しません
		case PreparationContinuationReason::AMBIGUOUS:
			message = IDS_INSTALL_PREPARATION_AMBIGUOUS ;
			break ;

		// 新しい旧版切替には元の明示選択を要求します
		case PreparationContinuationReason::DOWNGRADE:
			message = IDS_INSTALL_PREPARATION_DOWNGRADE ;
			break ;

		// 取消しを実install失敗へ変えません
		case PreparationContinuationReason::CANCELLED:
			message = IDS_INSTALL_PREPARATION_CANCELLED ;
			break ;

		// その他は原選択と結果の結合不成立です
		default:
			break ;
	}

	preparationResultText_ += L"\r\n" + loadString( message) ;
	applyCandidateSelectionToTree() ;
	setStatus( loadString( message), false) ;
	updateCommandState() ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同operationのworker解決結果を元選択へ再照合して導入を継続します
 * @param[in] result 受理済みの元取得終端です
 * @note 新たな曖昧候補・旧版や失敗を無断で選択しません
 */
//------------------------------------------------------------------------------
void MainWindow::continuePreparedInstall( const OfficialPreparationOperationResult &result)
{
	const auto originalWixTerms =
		// 元規約を一度だけ継続します
		std::exchange( wixTermsBeforePreparation_, {}) ;
	const auto &intent = preparationApproval_.installIntentIdentities ;	// 元選択だけです
	std::vector<std::size_t>	  resolved ;							// 全件照合後だけ実行checkへ反映します
	// 全件照合前は件数不一致を既定の停止理由とします
	PreparationContinuationReason reason = PreparationContinuationReason::COUNT_MISMATCH ;
	PreparationIssues			  issues ;	// 今回の操作で準備できない機器だけを集める
	// 空集合や欠測を全件成立へ補完しません
	bool complete = !intent.empty() && result.installResolutions.size() == intent.size() ;
	// 元順序・件数・deviceを全照合し、一つ目の原拒否理由を保持します
	for( std::size_t index{}; complete && index < intent.size(); ++index) {
		const auto &resolution = result.installResolutions[index] ;	// 同操作のworker解決です
		// 未成立でも元の選択順と照合し、別機器の結果を表示しない
		if( resolution.originalIdentity != intent[index]) {
			reason	 = PreparationContinuationReason::ORIGINAL_MISMATCH ;
			complete = false ;
			break ;
		}

		// 準備が整わなかった対象を全て集め、成立分の検証を続ける
		if( resolution.state != PreparedInstallResolutionState::READY) {
			// 既存の診断には最初の未成立区分を残す
			if( issues.rows.empty()) {
				reason = resolution.state == PreparedInstallResolutionState::AMBIGUOUS
							 ? PreparationContinuationReason::AMBIGUOUS
						 : resolution.state ==
								 PreparedInstallResolutionState::DOWNGRADE_REQUIRES_SELECTION
							 ? PreparationContinuationReason::DOWNGRADE
							 : PreparationContinuationReason::NOT_READY ;
			}

			const auto binding = std::ranges::find(
				preparationDisplayBindings_, intent[index],
				&PreparationDisplayBinding::candidateIdentity) ;	// 準備前の表示用情報
			// 保存した選択が見つからない場合は全選択を保持して中止する
			if( binding == preparationDisplayBindings_.end() || !binding->checked ||
			   binding->deviceIdentity.empty()) {
				complete = false ;
				reason	 = PreparationContinuationReason::SOURCE_MISSING ;
				break ;
			}

			// 表示中の機器名だけを取り出し、不透明な識別子は出力しない
			const auto row = std::ranges::find_if( treeRows_, [&]( const TreeRow &entry) {
				return entry.kind == TreeRowKind::DEVICE &&
					   entry.deviceIndex < candidates_.size() &&
					   candidates_[entry.deviceIndex].deviceIdentity == binding->deviceIdentity ;
			}) ;
			auto [label, error] =
				// 確認できた停止理由
				preparationIssue( result, binding->targetIdentity, binding->candidateIdentity) ;
			// 適合する候補の選び直しは取得エラーと区別する
			if( resolution.state != PreparedInstallResolutionState::NOT_READY) {
				label = resolution.state == PreparedInstallResolutionState::AMBIGUOUS
							? IDS_PREP_ISSUE_MULTIPLE
							: IDS_PREP_ISSUE_OLDER ;
				error = 0 ;
			}

			issues.rows.push_back(
				{row == treeRows_.end() ? loadString( IDS_DEVICE_NAME_UNKNOWN) : row->primaryText,
				 loadString( label),
				 error ? std::format( L"0x{:08X}", static_cast<std::uint32_t>( error)) : L""}) ;
			continue ;
		}

		// 元checkを付けた候補だけを照合します
		const auto original =
			std::ranges::find( candidates_, intent[index], &UpdateCandidate::identity) ;
		const auto candidate =
			std::ranges::find( candidates_, resolution.candidateIdentity,
							  &UpdateCandidate::identity) ;	// 元候補集合だけを照合します
		// 元表示を失った選択を別候補へ補完しません
		if( original == candidates_.end()) {
			reason	 = PreparationContinuationReason::SOURCE_MISSING ;
			complete = false ;
		}
		// 解決候補を表示集合の先頭から補完しません
		else if( candidate == candidates_.end()) {
			reason	 = PreparationContinuationReason::CANDIDATE_MISSING ;
			complete = false ;
		}
		// 現在観測や未検査参照を実行可能へ変えません
		else if( !candidate->installable || candidate->current) {
			reason	 = PreparationContinuationReason::CANDIDATE_NOT_INSTALLABLE ;
			complete = false ;
		}
		// 同名の別deviceへ元意図を移しません
		else if( original->deviceIdentity != candidate->deviceIdentity) {
			reason	 = PreparationContinuationReason::DEVICE_MISMATCH ;
			complete = false ;
		}
		// 同deviceへ複数の候補をまとめて導入しません
		else if( std::ranges::any_of( resolved, [&]( const auto previous) {
					return candidates_[previous].deviceIdentity == candidate->deviceIdentity ;
				})) {
			reason	 = PreparationContinuationReason::DUPLICATE_DEVICE ;
			complete = false ;
		}

		// 全件成立まではUI選択やProvider実行を変更しません
		if( complete) {
			resolved.push_back( static_cast<std::size_t>( candidate - candidates_.begin())) ;
		}
	}

	candidateSelected_.assign( candidates_.size(), false) ;
	// 一件でも未成立なら実行を止め、全deviceと元の閲覧内容を保持します
	if( !complete) {
		failPreparedInstall( result, reason) ;
		return ;
	}

	// 一部だけの自動導入は行わず、主画面へ戻す選択を確認する
	if( !issues.rows.empty()) {
		failPreparedInstall( result, reason) ;
		// 終了中は新しいモーダル画面を開かない
		if( closing_ || closeAfterPreparation_) {
			return ;
		}

		const auto count =
			// 取得対象数ではなく元選択の未成立件数
			std::to_wstring( issues.rows.size()) ;
		issues.headers	 = {loadString( IDS_PREP_ISSUE_DEVICE), loadString( IDS_PREP_ISSUE_WHY),
							loadString( IDS_PREP_ISSUE_CODE)} ;
		issues.summary	 = formatResource( IDS_PREP_ISSUE_TITLE, count) ;
		issues.action	 = formatResource( IDS_PREP_ISSUE_ACTION, std::to_wstring( resolved.size())) ;
		issues.canRemove = !resolved.empty() ;
		setStatus( formatResource( IDS_PREP_ISSUE_STOP, count), false) ;
#if defined( DRIVERCRATE_INTERNAL_UI_TESTS)
		// 非対話試験では結果を保持するだけで選択変更を承認しない
		if( testSuppressPreparationResultDialog_) {
			return ;
		}
#endif
		preparationReviewOpen_ = true ;
		// 同期モーダルの初期化だけでローカル所有の一覧を借用する
		const auto choice =
			DialogBoxParamW( instance_, MAKEINTRESOURCEW( IDD_PREP_ISSUES), window_,
							preparationIssuesProc, reinterpret_cast<LPARAM>( &issues)) ;
		preparationReviewOpen_ = false ;
		// 表示失敗後も元の詳細を読めるようにする
		if( choice == -1) {
			setStatus( loadString( IDS_INSTALL_PREPARATION_NOT_READY), false) ;
			return ;
		}

		// 閉じる、空集合、別操作への移行では一件も選び直さない
		if( choice != IDRETRY || !issues.canRemove || closing_ || closeAfterPreparation_ ||
		   controller_.state() != ApplicationState::SCAN_READY ||
		   controller_.activeOperationId() != result.operationId ||
		   controller_.scanSessionId() != result.scanSessionId) {
			return ;
		}
	}

	// 一意に解決した元選択だけを通常のdevice選択guardへ戻します
	for( const auto index : resolved) {
		// 部分的な選択成立を実行へ流さず全件解除します
		if( !selectDeviceCandidate( index, true)) {
			candidateSelected_.assign( candidates_.size(), false) ;
			failPreparedInstall( result, PreparationContinuationReason::SELECTION_REJECTED) ;
			return ;
		}
	}

	// 除外後は実行せず、残す候補を通常の明示選択として利用者へ返す
	if( !issues.rows.empty()) {
		// 全件の選択成功後に限り、手動指定した非推奨候補も実行選択へ戻す
		for( const auto index : resolved) {
			treeRows_[candidateRowIndexes_[index]].explicitCandidateChoice = true ;
			std::erase_if( preparationDisplayBindings_, [&]( const auto &binding) {
				return binding.deviceIdentity == candidates_[index].deviceIdentity ;
			}) ;
		}

		// 元の表示用チェックだけを消費し、除外した対象の再実行権限は作らない
		for( auto &binding : preparationDisplayBindings_) {
			// 今回の選択だけを更新し、別操作の読み取り専用表示を保つ
			if( std::ranges::find( intent, binding.candidateIdentity) != intent.end()) {
				binding.checked = false ;
			}
		}

		applyCandidateSelectionToTree() ;
		updateCommandState() ;
		setStatus( formatResource( IDS_PREP_ISSUE_READY, std::to_wstring( resolved.size())), false) ;
		return ;
	}

	recordPreparationContinuationDiagnostics(
		result.operationId, PreparationContinuationReason::READY, intent.size(), resolved.size()) ;
	// 全件選択成立後だけ、元参照の表示を同deviceの解決候補へ対応付けます
	for( std::size_t ordinal{}; ordinal < intent.size(); ++ordinal) {
		auto binding =
			std::ranges::find( preparationDisplayBindings_, intent[ordinal],
							  &PreparationDisplayBinding::candidateIdentity) ;	// 元意図だけです
		// 未処理の別deviceを今回の実行集合へ追加しません
		if( binding != preparationDisplayBindings_.end()) {
			const auto &candidate = candidates_[resolved[ordinal]] ;	// 全件guardを通過した一候補です
			binding->candidateIdentity = candidate.identity ;
			binding->version		   = candidate.version ;
			binding->sourceName		   = candidate.sourceName ;
			binding->reference		   = false ;
		}
	}

	beginInstall( std::span<const WixInstallConsent>{originalWixTerms}) ;
}

//------------------------------------------------------------------------------
/**
 * @brief EULA全文の標準dialog messageを処理する。例外を境界外へ漏らさない。初期化時に全文とrevisionをcopyし、HTMLや外部linkを実行しない。本文の切詰めを
 *        許さない。取得前提の確認が必要な対象では未確認の同意を拒否する
 * @param[in] dialog 本callback中の非所有dialog handle。 Windowsが所有する同期dialog handle
 * @param[in] message Windows message ID
 * @param[in] wordParameter Button ID等のmessage値
 * @param[in] longParameter 初期化時だけ有効な非所有対象pointer。 初期化時だけの非所有対象pointer
 * @return Messageを処理した場合TRUE。初期focus指定時はFALSE。 処理済みの場合TRUE。初期focusを指定した場合FALSE
 */
//------------------------------------------------------------------------------
INT_PTR CALLBACK MainWindow::preparationEulaDialogProc( const HWND dialog, const UINT message,
													   const WPARAM wordParameter,
													   const LPARAM longParameter) noexcept
{
	// dialog初期化時にだけ対象snapshotから同意本文と確認条件を設定する
	if( message == WM_INITDIALOG) {
		// DialogBoxParamWが同期dialog中だけ保持する自object内snapshotへの非所有pointer
		const auto *target = reinterpret_cast<const OfficialPreparationTarget *>( longParameter) ;
		// 対象またはEULA本文・revisionが不正な場合は同意dialogを取消で閉じる
		if( target == nullptr || target->terms != OfficialPreparationTerms::ACCEPTANCE_REQUIRED ||
		   !validPreparationEulaText( target->eulaText) || target->eulaRevision.empty()) {
			EndDialog( dialog, IDCANCEL) ;
			return TRUE ;
		}

		const HWND body = GetDlgItem( dialog, IDC_PREPARATION_EULA_TEXT) ;	// Read-only全文control
		SendMessageW( body, EM_SETLIMITTEXT, MAXIMUM_PREPARATION_EULA_CHARACTERS, 0) ;
		// EULA全文とrevisionを表示できなければ同意を受理しない
		const auto revisionLabel =
			target->eulaSourceSubject.empty()
				? target->eulaRevision
				: target->eulaSourceSubject + L"\r\n" +
					  target->eulaRevision ;	// 元出典と改訂を本文と同時に表示します
		// 原全文・出典・改訂を表示できない場合は同意を拒否します
		if( SetDlgItemTextW( dialog, IDC_PREPARATION_EULA_REVISION, revisionLabel.c_str()) == FALSE ||
		   SetWindowTextW( body, target->eulaText.c_str()) == FALSE ||
		   GetWindowTextLengthW( body) != static_cast<int>( target->eulaText.size())) {
			// 本文を表示できなければ同意buttonを使わせない
			EndDialog( dialog, IDCANCEL) ;
			return TRUE ;
		}

		// 同期dialog内には要否だけを保持し、対象pointerや許諾を永続保存しない
		SetLastError( ERROR_SUCCESS) ;
		const bool combinedPrerequisite =
			target->requiresPrerequisiteConfirmation &&
			target->providerId !=
				SIGNED_INDEX_PROVIDER_ID ;	// 既存Providerの複合確認だけを維持します
		// 前提条件の確認要否を保存できなければ同意を受理しない
		if( SetWindowLongPtrW( dialog, DWLP_USER, combinedPrerequisite ? 1 : 0) == 0 &&
		   GetLastError() != ERROR_SUCCESS) {
			// 確認要否を保持できない場合は同意を受理しない
			EndDialog( dialog, IDCANCEL) ;
			return TRUE ;
		}

		ShowWindow( GetDlgItem( dialog, IDC_PREPARATION_PREREQUISITE_NOTE),
				   combinedPrerequisite ? SW_SHOW : SW_HIDE) ;
		ShowWindow( GetDlgItem( dialog, IDC_PREPARATION_PREREQUISITES),
				   combinedPrerequisite ? SW_SHOW : SW_HIDE) ;
		CheckDlgButton( dialog, IDC_PREPARATION_PREREQUISITES, BST_UNCHECKED) ;
		EnableWindow( GetDlgItem( dialog, IDYES), !combinedPrerequisite) ;
		// Enterを取得許諾の自動同意にしない
		SetFocus( GetDlgItem( dialog, IDCANCEL)) ;
		return FALSE ;
	}

	// 前提条件checkboxの操作に合わせて同意buttonの利用可否を更新する
	if( message == WM_COMMAND && LOWORD( wordParameter) == IDC_PREPARATION_PREREQUISITES &&
	   HIWORD( wordParameter) == BN_CLICKED) {
		EnableWindow( GetDlgItem( dialog, IDYES),
					 GetWindowLongPtrW( dialog, DWLP_USER) == 0 ||
						 IsDlgButtonChecked( dialog, IDC_PREPARATION_PREREQUISITES) == BST_CHECKED) ;
		return TRUE ;
	}

	// 同意または取消commandを受けたときに前提条件を再検証して終了する
	if( message == WM_COMMAND &&
	   (LOWORD( wordParameter) == IDYES || LOWORD( wordParameter) == IDCANCEL)) {
		// Buttonの無効表示だけでなく、未確認の同意commandも拒否する
		if( LOWORD( wordParameter) == IDYES && GetWindowLongPtrW( dialog, DWLP_USER) != 0 &&
		   IsDlgButtonChecked( dialog, IDC_PREPARATION_PREREQUISITES) != BST_CHECKED) {
			return TRUE ;
		}

		EndDialog( dialog, LOWORD( wordParameter)) ;
		return TRUE ;
	}

	// windowを閉じる操作をEULAへの同意として扱わない
	if( message == WM_CLOSE) {
		EndDialog( dialog, IDCANCEL) ;
		return TRUE ;
	}

	return FALSE ;
}

//------------------------------------------------------------------------------
/**
 * @brief 対象のEULA全文とrevisionを表示して今回だけの同意を確認する。同期dialogの寿命中だけsnapshotを参照する。拒否は他対象への拒否へ拡大しない
 * @param[in] target 本文とrevisionを固定した当該対象。 今回同意を求める対象の固定本文とrevision
 * @return 明示同意した場合true。拒否・取消し・表示失敗はfalse。 全文表示後に同意を明示した場合true
 */
//------------------------------------------------------------------------------
bool MainWindow::confirmPreparationEula( const OfficialPreparationTarget &target) const
{
	// 本文・改訂識別子の欠落を同意不要と解釈しない
	if( target.terms != OfficialPreparationTerms::ACCEPTANCE_REQUIRED ||
	   !validPreparationEulaText( target.eulaText) || target.eulaRevision.empty()) {
		return false ;
	}

	// Win32のuser parameterへ渡すpointerは本同期dialogが閉じるまで有効である
	const INT_PTR response =
		DialogBoxParamW( instance_, MAKEINTRESOURCEW( IDD_PREPARATION_EULA), window_,
						preparationEulaDialogProc, reinterpret_cast<LPARAM>( &target)) ;
	// dialog自体を作成できない場合は同意未取得のまま診断値を表示する
	if( response == -1) {
		const DWORD error = GetLastError() ;	// Resource／dialog作成失敗の診断値を直ちに保持する
		MessageBoxW( window_,
					formatNativeError( static_cast<NativeError>( error == ERROR_SUCCESS
																   ? E_UNEXPECTED
																   : HRESULT_FROM_WIN32( error)))
						.c_str(),
					loadString( IDS_PREPARATION_TITLE).c_str(), MB_OK | MB_ICONERROR) ;
	}

	return response == IDYES ;
}

//------------------------------------------------------------------------------
/**
 * @brief URLを含まない取得対象の表示を構築する。Provider名称は既存registryを正本とし、device数を適用性合格数として表示しない
 * @param[in] target 表示する固定対象snapshot
 * @param[in] index 0始まりの対象番号。 計画内の0始まり対象番号
 * @return Provider、配布参照、上限、条件を含む表示。 URLを含まない対象明細
 */
//------------------------------------------------------------------------------
std::wstring MainWindow::formatPreparationTarget( const OfficialPreparationTarget &target,
												 const std::size_t				  index) const
{
	std::wstring provider = target.providerId ;	// 未知の名称を推測しない取得元表示
	// 登録済みProviderの表示名だけを使用し、別のメーカー一覧を保持しない
	for( const ProviderDescriptor &descriptor : builtInProviderDescriptors()) {
		// 対象Providerと一致するregistryの正式表示名を採用する
		if( descriptor.id == target.providerId) {
			provider = descriptor.displayName ;
			break ;
		}
	}

	// 取得許可の理由、または未確定／本文未提示の拒否理由を示すresource
	const UINT terms =
		target.terms == OfficialPreparationTerms::CONFIRMED_NO_CONSENT	? IDS_PREPARATION_ELIGIBLE
		: target.terms == OfficialPreparationTerms::ACCEPTANCE_REQUIRED ? IDS_PREPARATION_EULA_READY
		: target.terms == OfficialPreparationTerms::INSPECTION_ONLY
			? IDS_DETAIL_INSPECTION_AVAILABLE
			: IDS_PREPARATION_UNRESOLVED ;
	// 条件説明は取得許可の根拠ではなく、拒否理由を含む表示である
	return formatResource( IDS_PREPARATION_TARGET, std::to_wstring( index + 1U)) + L": " + provider +
		   L"\r\n" + formatResource( IDS_PREPARATION_REFERENCE, target.releaseIdentity) + L"\r\n" +
		   formatResource( IDS_PREPARATION_DEVICES, std::to_wstring( target.deviceCount)) + L"\r\n" +
		   formatResource( IDS_PREPARATION_CAP, std::to_wstring( target.maximumBytes)) + L"\r\n" +
		   loadString( terms) +
		   (target.eulaSourceSubject.empty()
				? L""
				: L"\r\n" + formatResource( IDS_INDEX_TERMS_SUBJECT, target.eulaSourceSubject)) +
		   (target.prerequisiteText.empty() ? L"" : L"\r\n" + target.prerequisiteText) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 取得確認用の標準dialogを表示する。既定は取得拒否で、network checkboxは未選択。Dialog失敗時の自動承認は行わない
 * @param[in] content Dialogの要約
 * @param[in] details 対象明細。 固定対象の明細
 * @param[in] select trueは一対象の取得可否確認、falseは閲覧のみ
 * @param[out] network 今回だけの課金／不明network承認。閲覧時と拒否時はfalse。 当該対象への明示network承認。拒否と閲覧はfalse
 * @return Button ID。表示失敗はIDCANCELとして通信を開始しない。 選択button ID。表示失敗はIDCANCEL
 */
//------------------------------------------------------------------------------
int MainWindow::showPreparationDialog( const std::wstring &content, const std::wstring &details,
									  const bool select, bool &network) const
{
	const std::wstring title   = loadString( IDS_PREPARATION_TITLE) ;			// 取得と導入を区別するtitle
	const std::wstring acquire = loadString( IDS_PREPARATION_SELECT) ;			// 取得を選ぶbutton caption
	const std::wstring skip	   = loadString( IDS_PREPARATION_SKIP) ;			// 取得しないbutton caption
	const std::wstring verification = loadString( IDS_PREPARATION_NETWORK) ;	// 対象限定の同意文
	// Captionは本同期dialog中だけ参照され、取得拒否を既定buttonとする
	const std::array<TASKDIALOG_BUTTON, 2> buttons{
		{{IDYES, acquire.c_str()}, {IDNO, skip.c_str()}}} ;
	// Custom buttonは本同期dialog中だけ文字列を参照する
	TASKDIALOGCONFIG dialog{} ;	// 標準dialog設定。内部pointerは本呼出し中だけ有効
	dialog.cbSize	  = sizeof( dialog) ;
	dialog.hwndParent = window_ ;
	dialog.hInstance  = instance_ ;
	dialog.dwFlags = TDF_SIZE_TO_CONTENT | TDF_ALLOW_DIALOG_CANCELLATION | TDF_EXPANDED_BY_DEFAULT ;
	dialog.dwCommonButtons = select ? TDCBF_CANCEL_BUTTON : (TDCBF_OK_BUTTON | TDCBF_CANCEL_BUTTON) ;
	dialog.pszWindowTitle  = title.c_str() ;
	dialog.pszMainInstruction	  = title.c_str() ;
	dialog.pszContent			  = content.c_str() ;
	dialog.pszExpandedInformation = details.empty() ? nullptr : details.c_str() ;
	dialog.nDefaultButton		  = select ? IDNO : IDCANCEL ;
	// 取得対象を選ぶdialogにだけ選択buttonとnetwork同意欄を設ける
	if( select) {
		dialog.cButtons			   = static_cast<UINT>( buttons.size()) ;
		dialog.pButtons			   = buttons.data() ;
		dialog.pszVerificationText = verification.c_str() ;
	}

	int			  selected{} ;															// Task Dialogが返すbutton ID
	BOOL		  checked{} ;															// network checkboxは既定未選択
	const HRESULT error = TaskDialogIndirect( &dialog, &selected, nullptr, &checked) ;	// 表示結果
	network				= SUCCEEDED( error) && select && selected == IDYES && checked != FALSE ;
	// 確認dialogの表示失敗は診断を示して取消扱いにする
	if( FAILED( error)) {
		MessageBoxW( window_, formatNativeError( static_cast<NativeError>( error)).c_str(),
					title.c_str(), MB_OK | MB_ICONERROR) ;
		// 表示失敗を取得同意として扱わない
		return IDCANCEL ;
	}

	return selected ;
}

//------------------------------------------------------------------------------
/**
 * @brief 取得中は協調取消しだけを送り、未使用計画があれば確認し、消費後は結果だけを表示する
 */
//------------------------------------------------------------------------------
void MainWindow::handlePreparationCommand()
{
	// Modal確認の再入と終了開始後の新規操作を拒否する
	if( preparationReviewOpen_ || closing_) {
		return ;
	}

	// 明示取消しや検査単独要求へ、以前のInstall継続意図を流用しません
	continueInstallAfterPreparation_ = false ;
	wixTermsBeforePreparation_.clear() ;

	// 取得中の再操作は新規取得ではなく現在処理への取消要求とする
	if( controller_.state() == ApplicationState::PREPARING) {
		// 稼働中workerがある場合にだけ準備処理の協調取消を送る
		if( worker_ != nullptr) {
			static_cast<void>( worker_->requestPreparationCancel( controller_.activeOperationId())) ;
		}

		static_cast<void>( controller_.markPreparationCancelling( controller_.activeOperationId())) ;
		SetWindowTextW( status_, loadString( IDS_PREPARATION_CANCELLING).c_str()) ;
		updateCommandState() ;
		// Worker完了通知まではscan／installを許可しない
		return ;
	}

	// scan結果確定または失敗状態以外では新たな準備確認を始めない
	if( controller_.state() != ApplicationState::SCAN_READY &&
	   controller_.state() != ApplicationState::FAILURE) {
		return ;
	}

	preparationReviewOpen_ = true ;
	try {
		// 未使用の準備計画がある場合は対象ごとの確認へ進む
		if( controller_.preparationPlan() != nullptr) {
			beginPreparationReview() ;
		}
		// 新しい計画がなく結果だけが残る場合は閲覧専用で表示する
		else if( !preparationResultText_.empty()) {
			bool ignored{} ;	// 閲覧dialogからnetwork承認を取得しない
			static_cast<void>( showPreparationDialog( loadString( IDS_PREPARATION_TITLE),
													preparationResultText_, false, ignored)) ;
		}
	} catch( ...) {
		// Win32境界の既存例外処理へ渡す前に再入guardを解く
		preparationReviewOpen_ = false ;
		throw ;
	}

	preparationReviewOpen_ = false ;
}

//------------------------------------------------------------------------------
/**
 * @brief 個別取得条件を確認し、承認された対象だけをworkerへ送る。確認の最後まで通信しない。EULA本文未提示対象を選択不可とし、全承認をworkerへ渡す
 */
//------------------------------------------------------------------------------
void MainWindow::beginPreparationReview()
{
	const OfficialPreparationPlan *plan = controller_.preparationPlan() ;	// 同期確認中の非所有計画
	// 有効な準備計画がない状態では確認対象を組み立てない
	if( plan == nullptr) {
		return ;
	}

	OfficialPreparationApproval approval ;	// 最終確認まで操作IDを持たない全対象判断
	approval.scanSessionId = plan->scanSessionId ;
	approval.planId		   = plan->planId ;
	approval.limits		   = plan->limits ;
	std::wstring details ;	// 最大256対象から作る端末内の明細
	// 全対象を未選択で固定し、拒否した対象も承認snapshotへ残す
	for( std::size_t index = 0; index < plan->targets.size(); ++index) {
		approval.decisions.push_back( {.target = plan->targets[index]}) ;
		details += formatPreparationTarget( plan->targets[index], index) + L"\r\n\r\n" ;
	}

	const std::wstring capacities =	// 予約上限を実転送サイズと混同しない表示
		std::to_wstring( plan->limits.maximumFileBytes) + L" / " +
		std::to_wstring( plan->limits.maximumProviderBytes) + L" / " +
		std::to_wstring( plan->limits.maximumSessionBytes) ;
	const std::wstring counts = std::to_wstring( plan->limits.maximumProviderFiles) + L" / " +
								// 件数予算
								std::to_wstring( plan->limits.maximumSessionFiles) ;
	const std::wstring overview = loadString( IDS_PREPARATION_INTRO) + L"\r\n\r\n" +
								  formatResource( IDS_PREPARATION_LIMITS, capacities) + L"\r\n" +
								  // 最初に提示する全体条件
								  formatResource( IDS_PREPARATION_FILES, counts) ;
	bool ignored{} ;	// 閲覧時にはnetwork承認を使用しない
	// 一覧確認を取消した場合は何も取得しない
	if( showPreparationDialog( overview, details, false, ignored) != IDOK) {
		setStatus( loadString( IDS_PREPARATION_REVIEW_CANCELLED), false) ;
		return ;
	}

	std::uint32_t selected{} ;								// 最終確認へ表示する取得対象数
	bool		  eulaDeclined{} ;							// 全対象未選択時に規約拒否と取得対象未選択を区別します
	std::vector<ReviewedPreparationEula> reviewedEulas ;	// 同一tokenの再表示を防ぐ短命判断
	reviewedEulas.reserve( approval.decisions.size()) ;
	// EULAが必要な対象は全文を表示し、当該対象への同意がある場合だけ取得可否へ進める
	for( std::size_t index = 0; index < approval.decisions.size(); ++index) {
		OfficialPreparationDecision &decision = approval.decisions[index] ;	// 一対象への今回の判断
		bool						 eulaAccepted{} ;						// 今回の対象本文にだけ有効な明示同意
		// EULA同意が必要な対象は本文確認を経てから選択へ組み込む
		if( decision.target.terms == OfficialPreparationTerms::ACCEPTANCE_REQUIRED) {
			const auto reviewed = std::find_if(
				reviewedEulas.begin(), reviewedEulas.end(), [&decision]( const auto &entry) {
					return decision.target.sharedEulaToken != 0U &&
						   entry.token == decision.target.sharedEulaToken ;
				}) ; // 同じworker group tokenへの先行判断
			// 共有tokenの二件目以降はProvider、revision、本文の完全一致を再確認する
			if( reviewed != reviewedEulas.end()) {
				// Token衝突やsnapshot差替えでは先行同意を別本文へ流用せず確認全体を中止する
				if( reviewed->providerId != decision.target.providerId ||
				   reviewed->sourceSubject != decision.target.eulaSourceSubject ||
				   reviewed->revision != decision.target.eulaRevision ||
				   reviewed->text != decision.target.eulaText) {
					setStatus( loadString( IDS_PREPARATION_ERROR), false) ;
					return ;
				}

				eulaAccepted = reviewed->accepted ;
			} else {
				// 全文への今回判断
				eulaAccepted = confirmPreparationEula( decision.target) ;
				// 0は従来対象なので共有せず、非zero tokenだけを一回判断へ固定する
				if( decision.target.sharedEulaToken != 0U) {
					reviewedEulas.push_back( {.token			= decision.target.sharedEulaToken,
											 .providerId	= decision.target.providerId,
											 .sourceSubject = decision.target.eulaSourceSubject,
											 .revision		= decision.target.eulaRevision,
											 .text			= decision.target.eulaText,
											 .accepted		= eulaAccepted}) ;
				}
			}

			// 本文拒否では同じgroupの全対象を未選択のまま維持する
			if( !eulaAccepted) {
				eulaDeclined = true ;
				continue ;
			}
		}
		// 条件未確定の場合は取得の選択肢を表示しない
		else if( decision.target.terms != OfficialPreparationTerms::CONFIRMED_NO_CONSENT) {
			continue ;
		}

		bool prerequisites = !decision.target.requiresPrerequisiteConfirmation ||
							 (decision.target.providerId != SIGNED_INDEX_PROVIDER_ID &&
							  eulaAccepted) ;	// EULAと独立した今回判断です
		// 索引の具体的条件は同意不要でも表示し、別の明示判断へ結びます
		if( decision.target.requiresPrerequisiteConfirmation &&
		   decision.target.providerId == SIGNED_INDEX_PROVIDER_ID) {
			prerequisites = MessageBoxW( window_,
										(loadString( IDS_INDEX_PREREQUISITE_CONFIRM) + L"\r\n\r\n" +
										 decision.target.prerequisiteText)
											.c_str(),
										loadString( IDS_PREPARATION_TITLE).c_str(),
										MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES ;
			// 未確認条件の対象だけを未選択へ保持し、他対象の権限を合算しません
			if( !prerequisites) {
				continue ;
			}
		}

		bool	  network{} ;						// この対象だけに有効なnetwork同意
		const int response = showPreparationDialog(	// 対象別の取得可否
			loadString( IDS_PREPARATION_INTRO), formatPreparationTarget( decision.target, index),
			true, network) ;
		// 全体取消しでは先に選んだ対象も未送信のまま破棄する
		if( response == IDCANCEL) {
			setStatus( loadString( IDS_PREPARATION_REVIEW_CANCELLED), false) ;
			return ;
		}

		decision.acquire				   = response == IDYES ;
		decision.eulaAccepted			   = decision.acquire && eulaAccepted ;
		decision.restrictedNetworkApproved = decision.acquire && network ;
		// 確認必須dialogは未チェックでは成功しない。未選択には確認値を残さない
		decision.prerequisitesConfirmed =
			decision.acquire && prerequisites && decision.target.requiresPrerequisiteConfirmation ;
		selected += decision.acquire ? 1U : 0U ;
	}

	// 承認対象が一件もない場合は取得を開始せず選択なしを案内する
	if( selected == 0) {
		setStatus( loadString( eulaDeclined ? IDS_PREPARATION_EULA_DECLINED : IDS_PREPARATION_NONE),
				  false) ;
		return ;
	}

	// 件数の最終確認に同意がなければ準備取得を開始しない
	if( MessageBoxW( window_,
				   formatResource( IDS_PREPARATION_CONFIRM, std::to_wstring( selected)).c_str(),
				   loadString( IDS_PREPARATION_TITLE).c_str(),
				   MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
		setStatus( loadString( IDS_PREPARATION_REVIEW_CANCELLED), false) ;
		return ;
	}

	startPreparation( std::move( approval), false) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元候補と同じ通常検索に属する検査専用計画を照合します
 * @param[in] candidate 現在の一覧から呼出し中だけ借用する一候補です
 * @return 現計画の一件です。処理中、失効、別の取得方式はnullptrです
 * @note 計画を入れ替える処理やダイアログを越えて戻り値を保持しません
 */
//------------------------------------------------------------------------------
const OfficialPreparationTarget *MainWindow::inspectionTargetFor(
	const UpdateCandidate &candidate) const noexcept
{
	const auto *plan = controller_.preparationPlan() ;	// 現在表示している通常検索の元計画です
	// 取得前の一候補だけから参加を許し、現在のドライバーや通常導入の選択と混ぜません
	if( !plan || controller_.state() != ApplicationState::SCAN_READY ||
	   controller_.scanPurpose() != ScanPurpose::STANDARD || plan->scanSessionId == 0U ||
	   plan->scanSessionId != controller_.scanSessionId() || plan->planId == 0U ||
	   candidate.current || candidate.installable || candidate.action != DriverAction::NONE ||
	   candidate.providerId != SIGNED_INDEX_PROVIDER_ID || candidate.deviceIdentity.empty() ||
	   candidate.inspectionTargetIdentity.empty() || !candidate.preparationTargetIdentity.empty()) {
		return nullptr ;
	}

	const auto target = std::ranges::find(
		plan->targets, candidate.inspectionTargetIdentity,
		&OfficialPreparationTarget::identity) ;	// 表示名でなく署名索引workerが結んだIDです
	return target != plan->targets.end() && target->providerId == SIGNED_INDEX_PROVIDER_ID &&
				   target->terms == OfficialPreparationTerms::INSPECTION_ONLY &&
				   target->deviceCount == 1U
			   ? &*target
			   : nullptr ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元候補で明示した検査を一件だけ既存workerに依頼します
 * @param[in] candidate ダイアログ終了後に照合した現在一覧の一候補です
 * @note ASUS機種別ZIPはファイル選択後に元候補と計画を再照合します。規約、従量回線又は導入の同意を発行しません
 */
//------------------------------------------------------------------------------
void MainWindow::beginInspectionPreparation( const UpdateCandidate &candidate)
{
	OfficialPreparationApproval approval ;	// 一件選択と元計画の全対象を所有します
	// ファイル選択に入る前に計画と対象の借用を終えます
	{
		const auto *target = inspectionTargetFor( candidate) ;	// 一候補の現在の検査対象です
		const auto *plan   = controller_.preparationPlan() ;	// 検査対象を発行した元計画です
		// 処理開始前に同じ候補と計画を再照合します
		if( closing_ || !target || !plan) {
			setStatus( loadString( IDS_DETAIL_TIP_STALE), false) ;
			return ;
		}

		approval.scanSessionId = plan->scanSessionId ;
		approval.planId		   = plan->planId ;
		approval.limits		   = plan->limits ;
		approval.decisions.reserve( plan->targets.size()) ;
		// 他の元対象は未選択とし、次の操作へ引き継ぐ元条件を保持します
		for( const auto &entry : plan->targets) {
			approval.decisions.push_back( {.target = entry, .acquire = &entry == target}) ;
		}
	}

	std::wstring localArchivePath ;	// 今回のworker commandだけが受け取る選択経路です
	const auto	 asusSelection =
		std::ranges::find_if( approval.decisions,
							 isAsusLocalArchiveSelection) ;	// 所有した元選択です
	// ASUS機種別だけは本人が用意したZIPを一件選びます
	if( asusSelection != approval.decisions.end()) {
		const auto candidateIdentity = candidate.identity ;			// ダイアログへ入る前の元候補です
		const auto deviceIdentity	 = candidate.deviceIdentity ;	// 同じ候補を持つ元機器です
		// 選択の取消しや画面の終了では元計画を消費しません
		if( !selectUserPackage( IDS_ASUS_ZIP_SELECTION_NOTICE, IDS_ASUS_ZIP_DIALOG_TITLE,
							  IDS_ASUS_ZIP_FILTER_NAME, localArchivePath) ||
		   closing_) {
			return ;
		}

		const auto *currentPlan = controller_.preparationPlan() ;	// 選択後の現計画だけを借用します
		// 変更されたscan、計画、上限、元対象に選択ZIPを結び直しません
		if( !currentPlan || controller_.scanSessionId() != approval.scanSessionId ||
		   currentPlan->scanSessionId != approval.scanSessionId ||
		   currentPlan->planId != approval.planId || currentPlan->limits != approval.limits ||
		   !std::ranges::equal( currentPlan->targets, approval.decisions, std::ranges::equal_to{},
							   std::identity{}, &OfficialPreparationDecision::target)) {
			setStatus( loadString( IDS_DETAIL_TIP_STALE), false) ;
			return ;
		}

		const auto currentCandidate = std::ranges::find(
			candidates_, candidateIdentity, &UpdateCandidate::identity) ;	// 選択後の同じ匿名候補です
		// 失効した機器や対象の候補にはファイル選択を適用しません
		if( currentCandidate == candidates_.end() ||
		   currentCandidate->deviceIdentity != deviceIdentity ||
		   currentCandidate->inspectionTargetIdentity != asusSelection->target.identity ||
		   !inspectionTargetFor( *currentCandidate)) {
			setStatus( loadString( IDS_DETAIL_TIP_STALE), false) ;
			return ;
		}
	}

	startPreparation( std::move( approval), false, std::move( localArchivePath)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 全snapshot照合を経て既存workerへ取得を一回だけ登録します
 * @param[in] approval 対象別判断と任意の元Install選択を持つ所有値です
 * @param[in] continueInstall 元選択を検査後の唯一候補へ解決して継続する場合trueです
 * @param[in] localArchivePath ASUS機種別検査用に利用者が選んだZIPの経路です。Workerの一操作だけへ渡し、他の取得では空です
 */
//------------------------------------------------------------------------------
void MainWindow::startPreparation( OfficialPreparationApproval approval, const bool continueInstall,
								  std::wstring localArchivePath)
{
	const auto selected = static_cast<std::uint32_t>(
		std::ranges::count_if( approval.decisions, []( const auto &decision) {
			return decision.acquire ;
		})) ; // 実際に選択した共有payload数です
	// 状態遷移後のcopy例外でworker未送信のまま停止しないよう、表示snapshotを先に確保する
	preparationApproval_			 = approval ;
	continueInstallAfterPreparation_ = continueInstall ;
	const BeginResult begin = controller_.beginPreparation( approval) ;	// UI側の全snapshot照合
	// 状態機械が開始を拒否した場合は承認を破棄し、理由を表示する
	if( !begin.accepted) {
		recordPreparationBeginRejectedDiagnostics( controller_.activeOperationId(), approval, begin) ;
		continueInstallAfterPreparation_ = false ;
		preparationApproval_			 = {} ;
		UINT resource = IDS_PREPARATION_BEGIN_ERROR ;	// 同じ原理由で実表示を選びます
		// 予算超過だけへ具体的な容量/件数の説明を使います
		if( begin.preparationError == OfficialPreparationError::BUDGET_EXCEEDED) {
			resource = IDS_PREPARATION_BEGIN_BUDGET ;
		}
		// 完全snapshotや同意不一致を、予算超過と表示しません
		else if( begin.preparationError == OfficialPreparationError::INVALID_APPROVAL) {
			resource = IDS_PREPARATION_BEGIN_SNAPSHOT ;
		}
		// 使用済み/古い計画は再承認せず、元理由に対応した再検索を案内します
		else if( begin.preparationError == OfficialPreparationError::STALE_PLAN ||
				begin.preparationError == OfficialPreparationError::STALE_OPERATION ||
				begin.preparationError == OfficialPreparationError::NO_PLAN ||
				begin.preparationStage == PreparationBeginStage::REPLAY) {
			resource = IDS_PREPARATION_BEGIN_STALE ;
		}

		preparationResultText_ =
			formatResource( resource, std::to_wstring( static_cast<int>( begin.error)) + L" / " +
										 std::to_wstring( static_cast<int>( begin.preparationError))) ;
		setStatus( preparationResultText_, false) ;
		MessageBoxW( window_, preparationResultText_.c_str(),
					loadString( IDS_PREPARATION_TITLE).c_str(), MB_OK | MB_ICONWARNING) ;
		return ;
	}

	preparationApproval_.operationId = begin.operationId ;
	recordPreparationDiagnostics( preparationApproval_, nullptr,
								 static_cast<std::int32_t>( controller_.state())) ;
	preparationTotal_	  = selected ;
	preparationCompleted_ = 0 ;
	preparationResultText_.clear() ;
	const UINT progressResource = localArchivePath.empty()
									  ? IDS_PREPARATION_PROGRESS
									  : IDS_ASUS_ZIP_INSPECTION_PROGRESS ;	// 元操作の進捗です
	setStatus( formatResource( progressResource, L"0 / " + std::to_wstring( selected) + L" (0%)"),
			  true) ;
	updateCommandState() ;
	bool queued{} ;	// 有限queueが取得commandを受理した場合true
	try {
		queued = worker_ != nullptr &&
				 worker_->requestPreparation( approval, std::move( localArchivePath)) ;
	} catch( ...) {
		// Queue用copyの例外も未実行の制御エラーとして完了し、同意を自動再送しない
		queued = false ;
	}

	// workerへの登録失敗を未実行の完了通知へ変換して処理中状態を残さない
	if( !queued) {
		OfficialPreparationOperationResult failure ;	// 未実行を表す合成完了通知
		failure.operationId	  = begin.operationId ;
		failure.scanSessionId = approval.scanSessionId ;
		failure.planId		  = approval.planId ;
		failure.controlError  = static_cast<NativeError>( E_UNEXPECTED) ;
		processPreparationCompleted( failure) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 取得対象の確定件数を下部progressへ反映する。件数に整合する単調な進捗だけを表示し、時間経過による推定率を使わない
 * @param[in] event 現在操作の取得進捗。 workerが確定した取得件数
 */
//------------------------------------------------------------------------------
void MainWindow::processPreparationProgress( const WorkerEvent &event)
{
	// 古い操作、総件数変更、範囲外、逆行する進捗を適用しない
	if( event.operationId != controller_.activeOperationId() ||
	   (controller_.state() != ApplicationState::PREPARING &&
		controller_.state() != ApplicationState::CANCELLING_PREPARATION) ||
	   event.preparationProgress.total != preparationTotal_ || preparationTotal_ == 0 ||
	   event.preparationProgress.completed > preparationTotal_ ||
	   event.preparationProgress.completed < preparationCompleted_) {
		return ;
	}

	preparationCompleted_		= event.preparationProgress.completed ;
	const std::uint32_t percent = preparationCompleted_ * 100U / preparationTotal_ ;	// 最大256件
	const std::wstring	counts	= std::to_wstring( preparationCompleted_) + L" / " +
								std::to_wstring( preparationTotal_) + L" (" +
								// 確定件数
								std::to_wstring( percent) + L"%)" ;
	const UINT progressResource = std::ranges::any_of( preparationApproval_.decisions,
													  isAsusLocalArchiveSelection)
									  ? IDS_ASUS_ZIP_INSPECTION_PROGRESS
									  : IDS_PREPARATION_PROGRESS ;	// 元承認が示す進捗の用途です
	setStatus( formatResource( progressResource, counts) +
				  (controller_.state() == ApplicationState::CANCELLING_PREPARATION
					   ? L" / " + loadString( IDS_PREPARATION_CANCELLING)
					   : L""),
			  true) ;
	statusPercentage_ = percent ;
	InvalidateRect( status_, nullptr, TRUE) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 取得結果を検証し、対象別に表示して元の一覧を保持する。既存行の監査を更新し、全監査合格候補を未選択で追加する。現在版と既存選択を保ち、自動scanしない
 * @param[in] result workerの取得完了内容。 非機密の取得結果と独立した監査report
 * @param[in] indexSummary 同operation／scan／planの有限な索引内容結果。空では索引未実施です
 * @param[in] remainingPlan 同終端で発行した未選択の原plan subsetです
 * @note 元承認・確定transfer・通常内容上限と矛盾する索引summaryは全拒否し、未確認理由を表示します
 */
//------------------------------------------------------------------------------
void MainWindow::processPreparationCompleted( const OfficialPreparationOperationResult &result,
											 const IndexPreparationSummary			  &indexSummary,
											 const OfficialPreparationPlan *remainingPlan)
{
	const bool cancelled = controller_.state() ==
						   ApplicationState::CANCELLING_PREPARATION ;	// 終端受理前の取消し意図です
	const auto displaySession  = controller_.scanSessionId() ;			// plan失効前の表示結合です
	auto	   displayBindings = capturePreparationDisplayBindings() ;	// 未受理ならcommitしません
	// 取消し後も元Install要求があった事実だけを保持します
	const bool hadInstallIntent = !preparationApproval_.installIntentIdentities.empty() ;
	// 古いsession／planの通知は現在のUIを変更しない
	if( !controller_.completePreparation( result, candidates_, remainingPlan)) {
		return ;
	}

	// 元終端が受理された後だけ、失効前に取得した表示snapshotを採用します
	preparationDisplaySession_	= displaySession ;
	preparationDisplayBindings_ = std::move( displayBindings) ;

	recordPreparationDiagnostics( preparationApproval_, &result,
								 static_cast<std::int32_t>( controller_.state())) ;

	const bool continueInstall = std::exchange( continueInstallAfterPreparation_, false) &&
								 !cancelled ;	// 同操作だけ一回消費します
	const auto indexTargetCount	  = static_cast<std::size_t>( std::ranges::count_if(
		  preparationApproval_.decisions, []( const OfficialPreparationDecision &value) {
			  return value.target.providerId == SIGNED_INDEX_PROVIDER_ID ;
		  })) ; // 未選択も含む元計画の索引対象数
	const auto selectedIndexCount = static_cast<std::size_t>( std::ranges::count_if(
		preparationApproval_.decisions, []( const OfficialPreparationDecision &value) {
			return value.target.providerId == SIGNED_INDEX_PROVIDER_ID && value.acquire &&
				   !isAsusLocalArchiveSelection( value) ;
		})) ; // 取得と別に索引summaryを受け取る元選択数です
	const bool inspectAsusZip	  = std::ranges::any_of(
		preparationApproval_.decisions, isAsusLocalArchiveSelection) ;	// 今回の検査専用操作です
	// 各保持関係と追加の公開IDに、独立したASUS専用索引の行を加えた表示集計の上限です
	constexpr auto MAXIMUM_INDEX_SUMMARY_RELATIONS = index_capacity::RETAINED_RELATIONS +
													 index_capacity::WHOLE_PUBLIC_IDS +
													 index_capacity::RECORDS ;
	bool indexBound =
		controller_.state() != ApplicationState::FAILURE &&
		result.approvalError == OfficialPreparationError::NONE &&
		indexSummary.operationId == result.operationId &&
		indexSummary.scanSessionId == result.scanSessionId &&
		indexSummary.planId == result.planId && indexSummary.items.size() <= 256U &&
		indexSummary.items.size() <= selectedIndexCount && indexSummary.plannedTargets <= 256U &&
		indexSummary.plannedTargets == indexTargetCount && indexSummary.authorityError <= 0 &&
		indexSummary.unavailableRelations <= MAXIMUM_INDEX_SUMMARY_RELATIONS &&
		indexSummary.plannedTargets <=
			MAXIMUM_INDEX_SUMMARY_RELATIONS - indexSummary.unavailableRelations &&
		indexSummary.capacityRejectedRelations <=
			MAXIMUM_INDEX_SUMMARY_RELATIONS - indexSummary.unavailableRelations -
				indexSummary.plannedTargets ;			// 全lookupの診断件数と元計画対象数の合計
	std::vector<std::wstring_view> indexIdentities ;	// 画面へ適用する一意opaqueだけを借用します
	// 全有限結果を元承認・取得結果へ照合し、一件不正なら索引表示全体を拒否します
	for( const auto &item : indexSummary.items) {
		// 上限拒否や先行不整合の後は巨大な追加通知を反復せず全体拒否を維持します
		if( !indexBound) {
			break ;
		}

		const auto decision = std::ranges::find_if(
			preparationApproval_.decisions, [&item]( const OfficialPreparationDecision &value) {
				return value.target.providerId == SIGNED_INDEX_PROVIDER_ID &&
					   value.target.identity == item.targetIdentity ;
			}) ; // 索引取得用途だけの元対象snapshot
		const auto transfer =
			std::ranges::find_if( result.items, [&]( const OfficialPreparationItem &value) {
				return value.identity == item.targetIdentity ;
			}) ; // 同計画の確定取得結果
		indexBound &=
			decision != preparationApproval_.decisions.end() && transfer != result.items.end() &&
			validIndexContentSummary( item) &&
			std::ranges::find( indexIdentities, item.targetIdentity) == indexIdentities.end() ;
		// 欠落した元結果への参照から表示許可を補完しません
		if( decision == preparationApproval_.decisions.end() || transfer == result.items.end()) {
			continue ;
		}

		const auto expectedTransfer = indexTransferState(
			item.acquisition, decision->target.terms ==
								  OfficialPreparationTerms::INSPECTION_ONLY) ;	// 元方式の確定変換
		indexBound &= decision->acquire && item.acquisitionError == transfer->result.error ;
		// 閲覧用の本文を通常取得や検査失敗の結果へ結びません
		if( item.wixTerms) {
			const auto &terms = *item.wixTerms ;	// 元と同じ検査完了の通知からだけ借用します
			indexBound &= decision->target.terms == OfficialPreparationTerms::INSPECTION_ONLY &&
						  !item.reusedOwnedBody &&
						  item.acquisition == OfficialAcquisitionState::ACQUIRED_FOR_INSPECTION &&
						  item.content == IndexedDriverInspectionState::INSPECTION_COMPLETED &&
						  item.acceptedInfCount == 1U && item.contentError == 0U &&
						  terms.confirmedAtUtc > std::chrono::sys_seconds{} &&
						  terms.expiresAtUtc > terms.confirmedAtUtc && !terms.documents.empty() &&
						  terms.documents.size() <= 16U ;
		}

		// LOCALは同active taskの照合票と実検査事実を併せて要求します
		if( item.reusedOwnedBody) {
			const OfficialPreparationTask task{
				preparationApproval_.operationId, preparationApproval_.scanSessionId,
				preparationApproval_.planId, decision->target,
				decision->restrictedNetworkApproved} ;	// 当該新承認です
			indexBound &= item.acquisition == OfficialAcquisitionState::NOT_STARTED &&
						  transfer->result.state ==
							  OfficialPreparationItemState::LOCAL_INSPECTION_COMPLETED &&
						  transfer->result.localInspection &&
						  transfer->result.localInspection->matches( task) &&
						  transfer->result.byteCount == 0U && item.acquisitionError == 0U &&
						  item.content == IndexedDriverInspectionState::INSPECTION_COMPLETED &&
						  item.inputBound && item.contentError == 0U ;
		}
		// 取得成功の内容到達は共通executorが確定した取得成功とだけ結合します
		else if( item.acquisition == OfficialAcquisitionState::ACQUIRED_FOR_INSPECTION) {
			indexBound &= expectedTransfer && *expectedTransfer == transfer->result.state ;
			indexBound &=
				transfer->result.state == OfficialPreparationItemState::ACQUIRED_FOR_INSPECTION &&
				item.acquisitionError == 0U &&
				((item.content != IndexedDriverInspectionState::INSPECTION_COMPLETED &&
				  item.content != IndexedDriverInspectionState::INSTALLER_INSPECTION_COMPLETED) ||
				 (item.inputBound && item.contentError == 0U)) ;
		} else {
			indexBound &= expectedTransfer && *expectedTransfer == transfer->result.state ;
			indexBound &=
				transfer->result.state != OfficialPreparationItemState::ACQUIRED_FOR_INSPECTION &&
				item.content == IndexedDriverInspectionState::NOT_STARTED && !item.inputBound &&
				item.infCount == 0U ;
		}

		indexIdentities.push_back( item.targetIdentity) ;
	}

	// 同planの未変更有限summaryだけを次scanまで表示所有します
	if( indexBound) {
		indexPreparationSummary_ = indexSummary ;
		// 順位の通知は他の共通取得結果と分け、同じ保護検査の終端へ照合します
		if( indexPreparationSummary_.asusRank &&
		   (cancelled || !validAsusZipRankSummary( *indexPreparationSummary_.asusRank,
												  preparationApproval_, result))) {
			indexPreparationSummary_.asusRank.reset() ;
		}
	} else {
		indexPreparationSummary_ = {} ;
	}

	finishInspectionPreparation( result, cancelled) ;
	// 結果を元候補へ戻した後で取得したtargetだけを消費します
	for( auto &candidate : candidates_) {
		const auto decision = std::ranges::find(
			preparationApproval_.decisions, candidate.preparationTargetIdentity,
			[]( const auto &entry) { return entry.target.identity ; }) ;	// 原承認です
		// 使用済み/不明targetを再選択させず、未選択の権限は残plan検証まで作りません
		if( controller_.state() == ApplicationState::FAILURE ||
		   decision == preparationApproval_.decisions.end() || decision->acquire) {
			candidate.preparationTargetIdentity.clear() ;
		}
	}

	const auto *asusRank = indexPreparationSummary_.asusRank
							   ? &*indexPreparationSummary_.asusRank
							   : nullptr ;	// 同じ元検査として受理した順位です

	recordPreparationResultDiagnostics( preparationApproval_, result,
									   indexBound ? &indexPreparationSummary_ : nullptr) ;

	const bool controlFailed = controller_.state() == ApplicationState::FAILURE ||
							   result.approvalError != OfficialPreparationError::NONE ||
							   result.controlError != 0 ;	// 操作全体の終端を確認します
	UINT asusResultResource =
		IDS_DETAIL_INSPECTION_FAILED ;	// 同じローカル検査の終端だけで確定します
	// 完了結果を状態機械が失敗とした場合は正常完了の説明を使用しない
	if( controller_.state() == ApplicationState::FAILURE) {
		preparationResultText_ = loadString( IDS_PREPARATION_FAILED) + L"\r\n" +
								 formatNativeError( static_cast<NativeError>( E_UNEXPECTED)) ;
	} else {
		preparationResultText_ =
			inspectAsusZip ? std::wstring{} : loadString( IDS_PREPARATION_INTRO) + L"\r\n\r\n" ;
		// 承認検証または処理制御のerrorを対象別結果と併せて表示する
		if( result.approvalError != OfficialPreparationError::NONE || result.controlError != 0) {
			preparationResultText_ +=
				formatResource( IDS_PREPARATION_ERROR,
							   std::to_wstring( static_cast<int>( result.approvalError)) + L" / " +
								   formatNativeError( result.controlError)) +
				L"\r\n\r\n" ;
		}

		// 検証済みの取得結果と独立した監査件数を、開始時の固定対象へ戻して表示する
		for( std::size_t index = 0; index < preparationApproval_.decisions.size(); ++index) {
			// 結果の表示名と上限を取得する開始時の固定対象
			const OfficialPreparationDecision &decision = preparationApproval_.decisions[index] ;
			// ローカル検査の説明には本人が選択した一件の結果だけを表示します
			if( inspectAsusZip && !isAsusLocalArchiveSelection( decision)) {
				continue ;
			}

			// 対象snapshotに対応する一意の結果
			const auto item = std::find_if( result.items.begin(), result.items.end(),
										   [&]( const OfficialPreparationItem &entry) {
											   return entry.identity == decision.target.identity ;
										   }) ;
			// 承認／制御エラーの結果欠落を成功で補わない
			if( item == result.items.end()) {
				continue ;
			}

			// ASUS機種別の検査は、元タスクの終端と数値だけを表示します
			if( inspectAsusZip) {
				asusResultResource =
					controlFailed ? IDS_DETAIL_INSPECTION_FAILED
								  : asusZipInspectionResultResource( item->result.state, asusRank) ;
				const auto error =
					asusRank ? asusRank->error : item->result.error ;	// 元の診断値です
				preparationResultText_ +=
					loadString( asusResultResource) +
					(error != 0 && asusResultResource != IDS_PREPARATION_CANCELLED
						 ? L"\r\n" + formatNativeError( error)
						 : L"") +
					L"\r\n\r\n" ;
				continue ;
			}

			const UINT hint =
				// 元診断に該当する案内
				preparationTransferHintResource( item->result.error) ;
			preparationResultText_ +=
				formatPreparationTarget( decision.target, index) + L"\r\n" +
				loadString( preparationStateResource( item->result.state)) + L"\r\n" +
				formatResource( IDS_PREPARATION_ACTUAL, std::to_wstring( item->result.byteCount)) +
				(item->result.error != 0 ? L"\r\n" + formatNativeError( item->result.error) : L"") +
				(hint != 0U ? L"\r\n" + loadString( hint) : L"") + L"\r\n\r\n" ;
			// 同じ対象だけの監査結果を取得結果の直後へ表示する
			for( const OfficialPreparationAuditReport &report : result.auditReports) {
				// 別対象の監査結果を現在の対象説明へ混在させない
				if( report.targetIdentity != item->identity) {
					continue ;
				}

				preparationResultText_ +=
					loadString( preparationPublicationResource( report.publication.state)) + L"\r\n" +
					loadString( IDS_AUDIT_CONTENT_LABEL) +
					formatCandidateAuditGate( report.content, IDS_AUDIT_CONTENT_PASSED,
											 IDS_AUDIT_CONTENT_PENDING) +
					L"\r\n" +
					formatResource( IDS_PREPARATION_AUDIT_INF,
								   std::to_wstring( report.acceptedInfCount) + L" / " +
									   std::to_wstring( report.infCount)) +
					L"\r\n" + loadString( IDS_AUDIT_SYSTEM_LABEL) +
					formatCandidateAuditGate( report.applicability, IDS_AUDIT_SYSTEM_PASSED,
											 IDS_AUDIT_SYSTEM_PENDING) +
					L"\r\n" +
					formatResource( IDS_PREPARATION_AUDIT_PAIRS,
								   std::to_wstring( report.applicablePairCount) + L" / " +
									   std::to_wstring( report.examinedPairCount) + L" / " +
									   std::to_wstring( report.failedPairCount)) +
					L"\r\n" +
					formatResource( IDS_PREPARATION_PUBLICATION_COUNTS,
								   std::to_wstring( report.publication.examinedPairCount) + L" / " +
									   std::to_wstring( report.publication.publishedCount) + L" / " +
									   std::to_wstring( report.publication.excludedPairCount)) +
					L"\r\n" ;
				// 新たな候補が発行された対象にだけその件数を表示する
				if( !report.publishedCandidates.empty()) {
					preparationResultText_ +=
						formatResource( IDS_PREPARATION_CANDIDATES,
									   std::to_wstring( report.publishedCandidates.size())) +
						L"\r\n" ;
				}

				// 診断値だけを表示し、INF名・path・hardware IDを含めない
				for( const NativeError error :
					{report.contentError, report.firstContentRejection, report.applicabilityError,
					 report.firstPairError, report.publication.firstError}) {
					// 対象に診断値がある場合は失敗原因を追跡できる数値を付記する
					if( error != 0) {
						preparationResultText_ += formatNativeError( error) + L"\r\n" ;
					}
				}

				preparationResultText_ += L"\r\n" ;
			}
		}

		// 監査reportがある場合は候補と選択の複製を検証してから一括反映する
		if( !result.auditReports.empty()) {
			std::vector<UpdateCandidate> nextCandidates = candidates_ ;	// 成功時だけ反映する複製一覧
			std::vector<bool> nextSelected = candidateSelected_ ;		// 既存選択と新規未選択の複製状態
			// 候補数と選択状態数の不一致を黙認せず反映処理を中止する
			if( nextCandidates.size() != nextSelected.size()) {
				throw std::logic_error( "invalid prepared candidate selection state") ;
			}

			// 全行を書き換える前に非所有索引を確保し、行ごとの全件探索を避ける
			std::unordered_map<std::wstring_view, const OfficialPreparationCandidateAudit *>
				updates ;	// Reportの所有値を本呼出し中だけ参照する監査索引
			// Controllerが全件照合した一意な監査行を索引化する
			for( const OfficialPreparationAuditReport &report : result.auditReports) {
				// UI stateへpointerを保持せず、複製一覧の更新中だけ参照する
				for( const OfficialPreparationCandidateAudit &row : report.candidates) {
					updates.emplace( row.identity, &row) ;
				}
			}

			// 既存順序とselectionを維持し、監査と取得済みflagだけを複製へ反映する
			for( UpdateCandidate &candidate : nextCandidates) {
				const auto updated = updates.find( candidate.identity) ;	// 同じ行の監査結果
				// 対象に対応する監査reportがある既存候補だけを取得済み状態へ更新する
				if( updated != updates.end()) {
					candidate.audit			   = updated->second->audit ;
					candidate.allContentCached = true ;
					// Scan時点の未取得評価を取得後の現在値として表示しない
					if( candidate.assessment && candidate.assessment->acquisition.reason ==
												   CandidateAssessmentReason::NOT_ACQUIRED) {
						candidate.assessment.reset() ;
					}
				}
			}

			// Controllerが検証済みの候補だけを未選択で複製一覧の末尾へ追加する
			for( const OfficialPreparationAuditReport &report : result.auditReports) {
				// Report内の発行順を保ち、一候補ごとに選択なしを明示する
				for( const UpdateCandidate &candidate : report.publishedCandidates) {
					nextCandidates.push_back( candidate) ;
					nextSelected.push_back( false) ;
				}
			}

			// 全候補のannotationを消し、同一版取得元groupを複製上で再計算する
			for( UpdateCandidate &candidate : nextCandidates) {
				candidate.equivalentSourceCount = 1U ;
				candidate.preferredSource		= true ;
			}

			const auto sourceGroups = groupEquivalentCandidateSources(
				nextCandidates, builtInProviderDescriptors()) ;	// 全表示候補の取得元group
			// 同一版取得元groupを検証できない候補集合はUIへ反映しない
			if( !sourceGroups.has_value()) {
				throw std::logic_error( "invalid prepared candidate source group") ;
			}

			// 同一device／action／明示versionの取得元数と既定表示元だけを注釈する
			for( const CandidateSourceGroup &group : sourceGroups.value()) {
				const auto sourceCount = static_cast<std::uint32_t>(
					// 同一版の明示取得元数
					group.candidateIndexes.size()) ;
				// Group内の全候補へ同じ件数と一つの既定表示元を設定する
				for( const std::size_t candidateIndex : group.candidateIndexes) {
					UpdateCandidate &candidate		= nextCandidates.at( candidateIndex) ;	// 注釈対象
					candidate.equivalentSourceCount = sourceCount ;
					candidate.preferredSource = candidateIndex == group.preferredCandidateIndex ;
				}
			}

			auto coverage = aggregateLocalCoverage(
				nextCandidates, builtInProviderDescriptors()) ;	// 反映後の端末内到達集計
			// 到達件数の整合を検証できない場合は候補集合の反映を中止する
			if( !coverage.has_value()) {
				throw std::logic_error( "invalid prepared candidate coverage") ;
			}

			// 追加候補で従来到達件数だけを更新し、scan完了時点の段階別計測は数え直さない
			if( !preserveLocalCoverageMeasurements( localCoverage_, coverage.value())) {
				throw std::logic_error( "invalid prepared candidate measurement groups") ;
			}

			// 全検証後だけ一覧を一括反映する
			candidates_		   = std::move( nextCandidates) ;
			candidateSelected_ = std::move( nextSelected) ;
			localCoverage_	   = std::move( coverage.value()) ;
			// Installの中間描画は元itemを維持し、準備された一候補だけも既行へ結合します
			if( hadInstallIntent) {
				refreshCandidateRows() ;
			} else {
				// 独立した検査操作は従来どおり現在filterから一覧を構成します
				populateCandidates( candidates_) ;
			}
		}
	}

	bool indexIncomplete = indexTargetCount != 0U &&
						   (!indexBound || indexSummary.items.size() < selectedIndexCount ||
							indexSummary.unavailableRelations != 0U ||
							indexSummary.capacityRejectedRelations != 0U) ;	// 未確認も保持します
	// 同じ取得結果を保持しても、不正summaryの破棄を内容検査成功へ昇格しません
	if( !inspectAsusZip && indexTargetCount != 0U && !indexBound) {
		preparationResultText_ +=
			loadString( IDS_INDEX_CONTENT_FAILED) + L"\r\n" + loadString( IDS_INDEX_ROUTING_PENDING) +
			L"\r\n" + formatNativeError( static_cast<NativeError>( E_UNEXPECTED)) + L"\r\n\r\n" ;
	}

	// 同じ操作へ再照合した有限内容結果を、取得成功とは独立に表示します
	for( const auto &item : indexPreparationSummary_.items) {
		const auto decision = std::ranges::find_if(
			preparationApproval_.decisions, [&item]( const OfficialPreparationDecision &value) {
				return value.target.identity == item.targetIdentity ;
			}) ; // 検証済みの元承認内位置だけを表示します
		preparationResultText_ +=
			formatResource( IDS_INDEX_CONTENT_ITEM,
						   std::to_wstring( static_cast<std::size_t>(
											   decision - preparationApproval_.decisions.begin()) +
										   1U)) +
			L"\r\n" ;
		const auto contentStatus =
			(item.content == IndexedDriverInspectionState::INSPECTION_COMPLETED ||
			 item.content == IndexedDriverInspectionState::INSTALLER_INSPECTION_COMPLETED)
				? IDS_INDEX_CONTENT_COMPLETED
				: IDS_INDEX_CONTENT_FAILED ;	// 検査完了は個別合格と異なります
		preparationResultText_ +=
			loadString( contentStatus) + L"\r\n" +
			formatResource( IDS_INDEX_CONTENT_COUNTS,
						   std::to_wstring( item.inventoryFileCount) + L" / " +
							   std::to_wstring( item.infCount) + L" / " +
							   std::to_wstring( item.parsedInfCount) + L" / " +
							   std::to_wstring( item.signatureRejectedInfCount) + L" / " +
							   std::to_wstring( item.acceptedInfCount)) +
			L"\r\n" ;
		// 内容HRESULTと個別拒否を取得エラーで置換しません
		for( const auto error : {item.acquisitionError, item.contentError, item.firstInfRejection}) {
			// 実診断値がある段階だけを数値で付記します
			if( error != 0U) {
				preparationResultText_ += formatNativeError( error) + L"\r\n" ;
			}
		}

		indexIncomplete |=
			item.content == IndexedDriverInspectionState::INSTALLER_INSPECTION_COMPLETED
				? item.contentError != 0 || !item.inputBound
				: item.content != IndexedDriverInspectionState::INSPECTION_COMPLETED ||
					  item.infCount == 0U || item.acceptedInfCount != item.infCount ;
		preparationResultText_ += loadString( IDS_INDEX_ROUTING_PENDING) + L"\r\n\r\n" ;
	}

	const UINT statusResource = inspectAsusZip ? asusResultResource
								: indexIncomplete
									? IDS_INDEX_CONTENT_PARTIAL
									: IDS_PREPARATION_DONE ;	// 確定した操作別の状態です
	setStatus( loadString( controlFailed ? IDS_PREPARATION_FAILED : statusResource), false) ;
	updateCommandState() ;
	// 準備完了待ちの終了要求がある場合は通常のwindow終了処理へ戻す
	if( closeAfterPreparation_) {
		closeAfterPreparation_ = false ;
		// 完了後は長時間取得がなく、通常のworker停止とWindow破棄へ戻せる
		PostMessageW( window_, WM_CLOSE, 0, 0) ;
		return ;
	}

	applyCandidateSelectionToTree() ;
	// 元Install操作と同じ有効sessionの終端だけを導入へ継続します
	if( continueInstall && !closing_ && !closeAfterPreparation_ &&
	   controller_.state() == ApplicationState::SCAN_READY &&
	   controller_.activeOperationId() == result.operationId &&
	   controller_.scanSessionId() == result.scanSessionId &&
	   result.approvalError == OfficialPreparationError::NONE && result.controlError == 0 &&
	   (selectedIndexCount == 0U || indexBound)) {
		continuePreparedInstall( result) ;
	}
	// 内容summaryや文脈の拒否でも、非終了の元Install意図は全deviceへ戻します
	else if( hadInstallIntent) {
		failPreparedInstall( result, cancelled ? PreparationContinuationReason::CANCELLED
									: selectedIndexCount != 0U && !indexBound
										? PreparationContinuationReason::INDEX_SUMMARY_REJECTED
										: PreparationContinuationReason::CONTEXT_REJECTED) ;
	}

	// 長い技術reportは保持し、利用者が開くdevice詳細から閲覧する
}

//------------------------------------------------------------------------------
/**
 * @brief 検査専用操作と通常取得の配置付きSFXの結果を元候補だけへ戻し、失効した検査対象を除きます
 * @param[in] result 同operationへ受理済みの終端です
 * @param[in] cancelled 終端受理前に利用者が取得を取り消した場合trueです
 * @note 受理した内容summaryを使い、現在のバージョンや導入選択は変更しません
 */
//------------------------------------------------------------------------------
void MainWindow::finishInspectionPreparation( const OfficialPreparationOperationResult &result,
											 const bool								   cancelled)
{
	// 元候補と全結果は同じ走査の識別子で結び、表示名から結果を推測しません
	for( std::size_t index = 0U; index < candidates_.size(); ++index) {
		auto	  &candidate = candidates_[index] ;	// 第三者へ渡さない元候補です
		const bool dedicated =
			!candidate.inspectionTargetIdentity.empty() ;	// 詳細からの検査専用操作です
		const auto &targetIdentity =
			dedicated ? candidate.inspectionTargetIdentity
					  : candidate.preparationTargetIdentity ;	// 通常取得と別の元識別子です
		// 同じスキャンで検査対象に結ばれた元索引候補だけを調べます
		if( targetIdentity.empty() ||
		   (!dedicated && candidate.providerId != SIGNED_INDEX_PROVIDER_ID)) {
			continue ;
		}

		const auto decision = std::ranges::find( preparationApproval_.decisions, targetIdentity,
												[]( const auto &entry) {
													return entry.target.identity ;
												}) ; // 元承認にあるときだけ照合します
		// 選択されていた検査対象だけに受理した結果を戻します
		if( decision != preparationApproval_.decisions.end() && decision->acquire &&
		   (!dedicated || decision->target.terms == OfficialPreparationTerms::INSPECTION_ONLY)) {
			const auto transfer =
				std::ranges::find( result.items, decision->target.identity,
								  &OfficialPreparationItem::identity) ;	// 受理済みの元操作結果です
			const auto item = std::ranges::find(
				indexPreparationSummary_.items, decision->target.identity,
				&IndexPreparationItemSummary::targetIdentity) ;	// 取得とは別に確認した内容状態です
			// 通常の取得結果は、配置付きSFXの受理済み内容通知がある場合だけ個別の詳細に反映します
			if( !dedicated &&
			   (item == indexPreparationSummary_.items.end() || !item->copyInfInspection)) {
				continue ;
			}

			UINT resource =
				transfer == result.items.end()
					? IDS_PREPARATION_FAILED
					: preparationStateResource( transfer->result.state) ;	// 元の取得・取消し状態です
			NativeError error = transfer == result.items.end()
									? result.controlError
									: transfer->result.error ;	// 元数値のみです
			// ASUS機種別では元タスクのローカル検査結果を直接表示します
			if( isAsusLocalArchiveSelection( *decision)) {
				const auto *rank = indexPreparationSummary_.asusRank
									   ? &*indexPreparationSummary_.asusRank
									   : nullptr ;	// 同じ対象の受理済み順位です
				resource		 = transfer != result.items.end() &&
								   controller_.state() != ApplicationState::FAILURE &&
								   result.approvalError == OfficialPreparationError::NONE &&
								   result.controlError == 0
									   ? asusZipInspectionResultResource( transfer->result.state, rank)
									   : IDS_DETAIL_INSPECTION_FAILED ;
				error			 = rank ? rank->error : error ;
			}
			// 完全受信後は内容未確認・内容拒否・検査完了を別々に表示します
			else if( transfer != result.items.end() &&
					transfer->result.state ==
						OfficialPreparationItemState::ACQUIRED_FOR_INSPECTION) {
				const bool observed =
					item != indexPreparationSummary_.items.end() ;	// 受理した内容通知だけを使います
				resource = !observed ? IDS_DETAIL_INSPECTION_PENDING
						   : item->content == IndexedDriverInspectionState::INSPECTION_COMPLETED
							   ? IDS_DETAIL_INSPECTION_VERIFIED
						   : item->content == IndexedDriverInspectionState::CANCELLED
							   ? IDS_PREPARATION_CANCELLED
							   : IDS_DETAIL_INSPECTION_FAILED ;
				error	 = observed ? item->contentError : 0U ;
				// 配置付きSFXは同端末の順位と導入保留を内容検査の結果として表示する
				if( observed && item->copyInfInspection &&
				   resource == IDS_DETAIL_INSPECTION_VERIFIED) {
					resource = item->copyInfRank == OfficialDriverRankDecision::APPLICABLE &&
									   item->copyInfRankError == 0U
								   ? IDS_DETAIL_COPY_INF_RANK_APPLICABLE
								   : IDS_DETAIL_COPY_INF_RANK_UNCONFIRMED ;
					error	 = item->copyInfRankError ;
				}

				// 全言語の照合を通過した同候補の閲覧値だけを、新たな取得の結果から独立に残します
				if( !cancelled && observed && item->wixTerms &&
				   resource == IDS_DETAIL_INSPECTION_VERIFIED &&
				   result.approvalError == OfficialPreparationError::NONE &&
				   result.controlError == 0U &&
				   controller_.state() == ApplicationState::SCAN_READY) {
					wixTermsByCandidate_.insert_or_assign(
						candidate.identity,
						WixTermsDisplay{candidate.deviceIdentity, item->wixTerms}) ;
				}
			}

			candidateResultTexts_.resize( candidates_.size()) ;
			candidateResultTexts_[index] = loadString( resource) ;
			// 内容未確認や利用者の取消しに不要な診断番号を追加しません
			if( error != 0U && resource != IDS_PREPARATION_CANCELLED) {
				candidateResultTexts_[index] += L" / " + formatNativeError( error) ;
			}
		}

		// 終端操作で消費済み又は失効した取得用IDを、候補を残したまま破棄します
		if( dedicated && !inspectionTargetFor( candidate)) {
			candidate.inspectionTargetIdentity.clear() ;
		}
	}
}

} // namespace drivercrate
