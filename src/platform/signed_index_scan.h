//------------------------------------------------------------------------------
/**
 * @file signed_index_scan.h
 * @brief 通常worker scanに結合する署名索引の秘密sessionを定義します
 * @version 01.23.00
 * @date 2026/10/11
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/11  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/10/12  私有batch凍結と同active taskの取得・内容結果を追加
 * Ver.01.01.01 Shunji Ogawa  2026/10/12  取得callback例外時の能力失効と確定所有保持を明示
 * Ver.01.02.00 Shunji Ogawa  2026/10/12  同署名索引候補の所有・表示・指定導入境界を接続
 * Ver.01.03.00 Shunji Ogawa  2026/10/14  元未判定の中から私有証拠付き部分positive件数を分離
 * Ver.01.04.00 Shunji Ogawa  2026/10/16  通常索引refreshと非通信worker/UI境界を接続
 * Ver.01.05.00 Shunji Ogawa  2026/11/03  匿名CDNの同record二要求と有限予約を接続
 * Ver.01.06.00 Shunji Ogawa  2026/11/03  拡大recordと有限保持quotaを通常経路へ整合
 * Ver.01.07.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.08.00 Shunji Ogawa  2026/11/10  対象限定の完了更新と未処理所有・本体再検証を接続
 * Ver.01.08.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.08.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.09.00 Shunji Ogawa  2026/11/18  P3同scan fullhost観測と取得直前拒否を接続
 * Ver.01.10.00 Shunji Ogawa  2026/11/20  署名済み追加欄の検査と元診断を通常検索へ接続
 * Ver.01.11.00 Shunji Ogawa  2026/11/20  取得計画へ同一スキャンの現在デバイス表示を渡す
 * Ver.01.12.00 Shunji Ogawa  2026/11/22  元Modelsの専用欄で同取得の内容を検査する
 * Ver.01.13.00 Shunji Ogawa  2026/11/23  検査専用取得の配布元待機を同じworkerで保持する
 * Ver.01.14.00 Shunji Ogawa  2026/11/23  封印済みWiXの内容検査と規約原文保持を接続
 * Ver.01.15.00 Shunji Ogawa  2026/11/23  閲覧用に限定した規約通知を同取得結果へ追加
 * Ver.01.16.00 Shunji Ogawa  2026/11/29  ASUS機種別索引の独立結果と再利用用本文を保持
 * Ver.01.17.00 Shunji Ogawa  2026/11/29  元機種別行を同スキャンの端末証拠と閲覧用候補へ結合
 * Ver.01.18.00 Shunji Ogawa  2026/11/29  機種別行と元端末を一回の明示検査タスクへ結合
 * Ver.01.19.00 Shunji Ogawa  2026/11/29  明示指定ZIPを同じ元行の内容検査へ接続
 * Ver.01.20.00 Shunji Ogawa  2026/11/29  機種別ZIPの端末適合性を個別結果に保持
 * Ver.01.21.00 Shunji Ogawa  2026/11/29  二段規約索引の通信と本文件数を独立して保持
 * Ver.01.22.00 Shunji Ogawa  2026/11/29  公式Catalog別配布の数値診断を保持
 * Ver.01.23.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の匿名診断を追加
 * </pre>
 *
 * @note 全秘密所有はworker限定です。索引一致は導入権限を作りません
 * @see docs/adr/0329-minimal-index-and-install-binding-contract.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "core/update_provider.h"
#include "core/official_driver_rank.h"
#include "platform/signed_index_record_lookup.h"
#include "platform/signed_index_refresh.h"
#include "platform/signed_index_acquisition_adapter.h"
#include "platform/signed_index_candidate_binding.h"
#include "platform/signed_index_wix_content.h"
#include "core/official_preparation_operation.h"
#include "platform/official_delegated_http_request.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace drivercrate {

struct AsusSupportPageRequest ;

inline constexpr std::wstring_view ASUS_MODEL_ZIP_INSPECTION_RESOURCE =
	L"index-asus-model-zip-inspection" ;	// 同じ機種別検査を画面とworkerで識別する固定値です

// 検査済みworkspaceの一意member保持枠。転送量や対応driver総数の上限ではない
inline constexpr std::uint64_t INDEX_SCAN_RETAINED_MAX_BYTES = 3ULL * 1024ULL * 1024ULL * 1024ULL ;

//------------------------------------------------------------------------------
/**
 * @brief 同scanの保持量を有限枠内だけで加算する
 * @param[in] additional 今回検査が実保持したbyte数
 * @param[in,out] total 元累計。失敗時は変更しない
 * @return overflowせず3GiB以内へ加算できた場合true
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool			   tryRetainIndexedInspectionBytes( std::uint64_t  additional,
															   std::uint64_t &total) noexcept ;
namespace provider_worker_index_detail {
struct Services ;
}

/** @brief 同じ通常scanのDriver Store秘密stateを借りる独立seamです */
class IIndexScanInventory {
public:
	/**
	 * @brief 所有Providerの派生資源を解放します
	 */
	virtual ~IIndexScanInventory() = default ;
	/**
	 * @brief 同scanの全presentとweak resolverを発行します
	 * @param[in] operationId 正のworker operation
	 * @param[out] context 同scanの正のcontext。拒否時空です
	 * @param[out] present 全present opaque。拒否時空です
	 * @return 同threadの秘密snapshotだけを借りるcallback。拒否時nullptrです
	 */
	[[nodiscard]] virtual std::unique_ptr<IndexPublicIdResolver> indexScanInventory(
		OperationId operationId, IndexLookupContext &context,
		std::vector<std::wstring> &present) = 0 ;
} ;

/** @brief 索引の未実行・不足・失敗と全読取り完了を区別します */
enum class IndexScanStatus {
	/// 索引段階を実行していません
	NOT_RUN,
	/// 元の通常scanが失敗しました
	SCAN_FAILED,
	/// Binary固定trustが未配備です
	TRUST_UNAVAILABLE,
	/// 有効な保存世代がありません
	EMPTY_STORE,
	/// 保護・認証・schemaまたはI/Oが拒否されました
	LOAD_REJECTED,
	/// 現在のUTCを確認できません
	TIME_UNAVAILABLE,
	/// 署名発行前です
	NOT_YET_VALID,
	/// 署名期限以上です
	EXPIRED,
	/// 同scan inventory seamがありません
	INVENTORY_UNAVAILABLE,
	/// Operation・session・inventoryの結合が成立しません
	STALE_CONTEXT,
	/// 同operationの取消しで秘密sessionを失効しました
	CANCELLED,
	/// 全operationの有限予算で残件を未判定へ残しました
	BUDGET_EXHAUSTED,
	/// 全recordを読んだが未判定の関係があります
	PARTIAL,
	/// 全recordを読取り、各関係の照合が完了しました。適合ではありません
	COMPLETED,
	/// 例外等で秘密sessionを破棄しました
	INTERNAL_FAILURE
} ;

/** @brief 型番・URL・候補内容を含まない機種別索引の観測です */
struct AsusModelZipScanObservation {
	/// 端末内で対象のASUS基板を確認した場合だけtrueです
	bool							  eligible{} ;
	/// 通信を試みた場合の終端区分です
	std::optional<IndexRefreshStatus> refreshStatus ;
	/// 端末観測又は取得の元エラーです
	NativeError						  error{} ;
	/// 固定入口の実HTTP statusです
	std::uint32_t					  httpStatus{} ;
	/// 送信した実要求数です
	std::uint32_t					  sends{} ;
	/// 索引本文に含まれる行数です。端末適合の件数ではありません
	std::size_t						  authenticatedRecords{} ;
	/// 同じ機種・OSに一致した行数です。期限切れを含みます
	std::size_t						  scopedRecords{} ;
	/// 同じ機種・OSで元の個別期限に達した行数です
	std::size_t						  expiredRecords{} ;
	/// 一意な端末の完全Hardware IDと検証済みの元行数です
	std::size_t						  matchedRecords{} ;
	/// 複数端末へ結ぶ一致結果が観測された行数です
	std::size_t						  nonUniqueRecords{} ;
	/// Windowsの照合が完了せず、個別証拠もない行数です
	std::size_t						  unconfirmedRecords{} ;
} ;

/** @brief 親に認証した別配布の非機密観測です */
struct IndexCompanionScanObservation {
	/// 専用取得の終端です
	IndexRefreshStatus				  status{IndexRefreshStatus::INTERNAL_FAILURE} ;
	/// 専用取得の原診断です
	NativeError						  error{} ;
	/// 最後に確認したHTTP statusです
	std::uint32_t					  httpStatus{} ;
	/// 専用索引の実送信数です
	std::uint32_t					  sends{} ;
	/// 同じ親へ認証した専用本文の件数です
	std::size_t						  authenticatedRecords{} ;
	/// 受信を確認した元バイト数です
	std::uint64_t					  receivedBytes{} ;
	/// 元本文又は既存領域との合算検査を実施した場合の数値です
	std::optional<IndexRecordsStatus> recordsStatus ;
} ;

/** @brief 通常eventへ渡せる文字列・byte・identityを持たない値です */
struct IndexScanSummary {
	/// 独立した索引段階の区分
	IndexScanStatus								 status{IndexScanStatus::NOT_RUN} ;
	/// Storeの元拒否区分。Load前はnulloptです
	std::optional<IndexStoreStatus>				 storeStatus ;
	/// Lookupの元拒否区分。Lookup前はnulloptです
	std::optional<IndexRecordLookupStatus>		 lookupStatus ;
	/// 元HRESULTまたはWin32診断。未発生時0です
	NativeError									 error{} ;
	/// 保存snapshotのrecord総数。未取得時0です
	std::size_t									 totalRecords{} ;
	/// 関係を保持できたrecord数
	std::size_t									 processedRecords{} ;
	/// 未実行record数。適合なしへ換算しません
	std::size_t									 remainingRecords{} ;
	/// 全原recordに含まれる公開ID入力数です
	std::size_t									 totalPublicIds{} ;
	/// 完全recordとしてcommitした公開ID数です
	std::size_t									 processedPublicIds{} ;
	/// 元完全観測で確定した不一致ID数です。未実行/失敗を含めません
	std::size_t									 definitiveNoRelationIds{} ;
	/// 保持した関係tuple数
	std::size_t									 relationCount{} ;
	/// 全batchで保持したopaque関係数。最大32,768です
	std::size_t									 relatedDeviceCount{} ;
	/// 一意な公開ID関係数。driver適合数ではありません
	std::size_t									 matchedRelations{} ;
	/// 完了した非一意関係数
	std::size_t									 nonUniqueRelations{} ;
	/// 未判定関係数。残record数とは別です
	std::size_t									 undeterminedRelations{} ;
	/// 未判定総数に含む私有証拠付き部分positive関係数。完全MATCHEDとは別です
	std::size_t									 verifiedPartialRelations{} ;
	/// 全operationの実resolver呼出し数
	std::size_t									 resolverCalls{} ;
	/// 一batchで実行したresolver数の最大値です
	std::size_t									 maximumBatchResolverCalls{} ;
	/// 協調時計で観測した一batch時間の最大millisecond値です
	std::size_t									 maximumBatchMilliseconds{} ;
	/// 通信を試みた場合だけ元失敗・明示cache・commit事実を保持します。秘密能力を含みません
	std::optional<IndexRefreshSummary>			 refresh ;
	/// 追加欄の検査結果です。原byteの読取り前はnulloptです
	std::optional<IndexAssetSupplementStatus>	 supplementStatus ;
	/// 展開済み追加欄の構造検査結果です。展開できない場合はnulloptです
	std::optional<IndexRecordsStatus>			 supplementRecordsStatus ;
	/// ASUSの端末観測と固定索引取得の数値だけです。通常索引と独立します
	std::optional<AsusModelZipScanObservation>	 asusModelZip ;
	/// 二段規約の固定取得を試みた場合の数値です。通常索引と独立します
	std::optional<IndexCompanionScanObservation> linkedTerms ;
	/// Catalog別配布の固定取得と受付の数値です。通常本文と独立します
	std::optional<IndexCompanionScanObservation> catalogOverflow ;
	/// 配置付きSFX専用の取得と併存検査に関する匿名診断
	std::optional<IndexCompanionScanObservation> copyInf ;
} ;

/** @brief 一取得で確認した言語別規約の閲覧専用スナップショットです */
struct WixTermsPresentation {
	/// 元機器と元期限を最後に確認したUTCです
	std::chrono::sys_seconds	  confirmedAtUtc ;
	/// 元manifest、索引領域、個別取得証拠の最短期限です
	std::chrono::sys_seconds	  expiresAtUtc ;
	/// 各原バイトを再照合して変換した元順の全文です
	std::vector<WixTermsDocument> documents ;
} ;

/** @brief 原ID・URL・hash・pathを持たない一取得対象の確定内容結果です */
struct IndexPreparationItemSummary {
	/// 同計画内だけで意味を持つopaque取得対象ID
	std::wstring								targetIdentity ;
	/// 実byte取得の確定状態。内容合格とは独立です
	OfficialAcquisitionState					acquisition{OfficialAcquisitionState::NOT_STARTED} ;
	/// 同owned byteをこのtaskで独立検査した場合trueです。成功許可ではありません
	bool										reusedOwnedBody{} ;
	/// 実byte取得の元HRESULT。未実行は0です
	NativeError									acquisitionError{} ;
	/// 共通内容検査の到達段階。Windows適合を示しません
	IndexedDriverInspectionState				content{IndexedDriverInspectionState::NOT_STARTED} ;
	/// 入力結合または全体内容検査の元HRESULT
	NativeError									contentError{} ;
	/// 個別INFの最初の拒否診断。全体成功でも保持します
	NativeError									firstInfRejection{} ;
	/// 実file hash/sizeを元hintへ結合した場合だけtrueです
	bool										inputBound{} ;
	/// 共通検査で確定した通常file数
	std::size_t									inventoryFileCount{} ;
	/// 共通検査で発見したINF数。候補数ではありません
	std::size_t									infCount{} ;
	/// 共通閉包の構造・INF解析を通過した数。署名合格ではありません
	std::size_t									parsedInfCount{} ;
	/// 構造解析後に通常Windows署名policyで拒否したINF数
	std::size_t									signatureRejectedInfCount{} ;
	/// 通常署名・内容policyを通過したINF数。Windows適合ではありません
	std::size_t									acceptedInfCount{} ;
	/// 実補助要求数/本文量/statusだけの診断。token/URLはない
	OfficialAuxiliaryHttpObservation			auxiliaryHttp ;
	/// 検査済みの全言語が読取り可能な場合だけ含む表示専用本文です。診断へ出しません
	std::shared_ptr<const WixTermsPresentation> wixTerms ;
	/// 配置付きSFXの内容専用操作です。導入判断に変換しません
	bool										copyInfInspection{} ;
	/// 同じ一台に対する読み取り専用のWindows順位です
	OfficialDriverRankDecision copyInfRank{OfficialDriverRankDecision::NOT_EVALUATED} ;
	/// 端末・時刻の再観測又は順位確認の元HRESULTです
	NativeError				   copyInfRankError{} ;
} ;

/** @brief 機種別ZIPの同じ一件で確認したWindows順位の表示値です */
struct AsusModelZipRankSummary {
	/// 同じ操作で内容に合格したローカル検査対象です
	std::wstring			   targetIdentity ;
	/// Windowsの互換性と現在driverとの順位比較の判断です
	OfficialDriverRankDecision decision{OfficialDriverRankDecision::NOT_EVALUATED} ;
	/// 同端末の再観測またはWindows APIが返した元HRESULTです
	NativeError				   error{} ;
} ;

/** @brief 同operation・scan・planへ結合する有限な索引取得結果です */
struct IndexPreparationSummary {
	/// 取得操作ID。scan時の計画summaryでは0です
	OperationId								 operationId{} ;
	/// 元通常scanのsession
	ScanSessionId							 scanSessionId{} ;
	/// 元取得計画のID
	std::uint64_t							 planId{} ;
	/// 私有lookup／取得能力の開始拒否診断。未試行または成立は0です
	NativeError								 authorityError{} ;
	/// 計画へ結合した索引対象数。最大256です
	std::size_t								 plannedTargets{} ;
	/// 元UNKNOWN・未対応・非一意など取得対象を作れなかった関係数
	std::size_t								 unavailableRelations{} ;
	/// 共通計画の保持枠を越えた関係数
	std::size_t								 capacityRejectedRelations{} ;
	/// 最大256件。個別結果だけを表示しcandidate／install能力へ昇格しません
	std::vector<IndexPreparationItemSummary> items ;
	/// 同じ機種別ZIPの内容検査に合格した操作だけが持つ端末適合性です
	std::optional<AsusModelZipRankSummary>	 asusRank ;
} ;

/** @brief 全record関係とconst原snapshotをworker内だけへ保持します */
class SignedIndexScanSession final {
public:
	/**
	 * @brief 秘密snapshot・callback・関係を全て解放します
	 */
	void						   invalidate() noexcept ;
	/**
	 * @brief 通常workerの同scan完了後に全operation予算内で読取ります
	 * @param[in,out] provider 実scanを終えた同worker Provider
	 * @param[in] operationId 正のworker operation
	 * @param[in] sessionId 実scan結果と一致する正のsession
	 * @param[in] services 固定製品入口または内部fixture能力
	 * @param[in] cancellation 同operation限定の協調取消し
	 * @param[in] progress 確定record数だけの同期通知。空では通知しません
	 * @return 非機密件数と独立status。元scanの成否を変更しません
	 * @note 例外は秘密所有を破棄して診断へ変換します
	 */
	[[nodiscard]] IndexScanSummary scan(
		IUpdateProvider &provider, OperationId operationId, ScanSessionId sessionId,
		const provider_worker_index_detail::Services		&services,
		const ProviderScanCancellation						&cancellation,
		const std::function<void( const IndexScanSummary &)> &progress = {}) noexcept ;
	/**
	 * @brief 同scanの全私有batchから既存計画へ取得対象だけを結合します
	 * @param[in,out] plan Providerの元計画または同じ有限上限の空計画
	 * @param[in] services Worker開始前に固定した依存。任意公開鍵を受けません
	 * @param[out] summary 非機密の件数と未接続診断。原UNKNOWNは元snapshotへ保持します
	 * @param[in] currentCandidates 同じスキャンで発行する現在デバイス表示です。機器別のみ使用します
	 * @return 計画の結合成立0。取得能力不足はsummaryへ独立保持して元Provider計画を維持します
	 */
	[[nodiscard]] NativeError augmentPreparationPlan(
		OfficialPreparationPlan &plan, const provider_worker_index_detail::Services &services,
		IndexPreparationSummary &summary, std::span<const UpdateCandidate> currentCandidates = {}) ;
	/**
	 * @brief 同active taskだけを共通grant・取得seal・通常内容検査へ接続します
	 * @param[in,out] preparation 実approve／claimNextしたworker session
	 * @param[in] task 同計画の未変更active task。元scan操作とは別です
	 * @param[in] services Worker固定のHTTP・時計・回線依存
	 * @param[in] cancellation 同取得操作の協調停止
	 * @param[in] localArchivePath 同じ機種別検査一件に明示したZIPです。通常の取得では空です
	 * @return 取得の確定結果。内容失敗は独立summaryへ残します
	 * @throws std::bad_alloc 内部allocationに失敗した場合
	 * @throws ... 内部serviceが送出した元例外
	 * @note Workerの取得callbackは例外を再throwする前にinvalidateAcquisitionを呼びます
	 */
	[[nodiscard]] OfficialPreparationTransferResult acquireForInspection(
		OfficialPreparationSession &preparation, const OfficialPreparationTask &task,
		const provider_worker_index_detail::Services &services,
		const PreparationCancellation &cancellation, std::wstring_view localArchivePath = {}) ;
	/**
	 * @brief 元計画と今回の操作へ非機密結果だけを複写します
	 * @param[in] operationId 実取得operation。0では計画summaryです
	 * @return 同scan／planと有限個別結果。秘密所有を含みません
	 */
	[[nodiscard]] IndexPreparationSummary preparationSummary( OperationId operationId) const ;
	/**
	 * @brief 原metadataだけで残planを検証し当該summaryを開始します
	 * @param[in,out] plan 原tuple/予算のsubsetです。失効対象だけを除きます
	 * @param[in] services 元信頼時計です。HTTPは呼びません
	 * @return 原context/新ID/予算が整合した場合trueです
	 */
	[[nodiscard]] bool					  retainPreparationPlan(
						   OfficialPreparationPlan &plan, const provider_worker_index_detail::Services &services) ;
	/**
	 * @brief Adapterの取得能力とissuer leaseを失効し、確定結果と内容所有を保持します
	 * @note 新しいgrantと未使用grantの使用を拒否し、snapshot、lookup、取得ledger、workspace、summary、検査閉包は解放しません。同期
	 *       callbackの借用を破壊しません
	 */
	void			   invalidateAcquisition() noexcept ;
	/**
	 * @brief 新取得だけを閉鎖し、同期限内の消費済み元根拠を導入終端まで保持します
	 */
	void			   closeAcquisitionForInstall() noexcept ;
	/**
	 * @brief 機種別の検査が選ばれた場合は、一件かつ検査以外の同意が含まれないことを確認します
	 * @param[in] approval 共通セッションで完全比較する前の選択全体です
	 * @param[in] localArchivePath 一件の製品検査に明示したファイルです。試験入口と通常取得では空です
	 * @param[in] localZipInspection 設定済みの製品検査入口を使用する場合trueです
	 * @return 機種別の選択がないか、機種別の単独検査の条件を満たした場合trueです
	 */
	[[nodiscard]] bool acceptsAsusInspectionSelection(
		const OfficialPreparationApproval &approval, std::wstring_view localArchivePath = {},
		bool localZipInspection = false) const noexcept ;

private:
	/**
	 * @brief 同taskに結合した元ファイルを所属領域の証拠で内容検査します
	 * @param[in] original 同taskの元認証レコードです
	 * @param[in] format 同取得の元archive形式です
	 * @param[in,out] record 元sealと入力に結んだ内容結果の所有者です
	 * @param[in] cancellation 同検査の取消しです
	 * @return 検査完了時0、拒否時は元HRESULTです
	 * @pre 元task、取得seal、元レコード、端末の再照合が成立済みです
	 */
	[[nodiscard]] NativeError inspectBoundArchive(
		const IndexDistributionRecord &original, OfficialDriverArchiveFormat format,
		SignedIndexCandidateBindingSession::PreparedRecord &record,
		const PreparationCancellation					   &cancellation) ;
	/**
	 * @brief 元WiXの内容を検査し、規約とドライバー閉包を同じprivate recordにだけ保持します
	 * @param[in] original 同じ元取得に結んだ認証済みv8レコードです
	 * @param[in] termsExpiry 同じ元索引と取得証拠から決まる最短の規約閲覧期限です
	 * @param[in,out] record 元sealと入力を所有します。成功時は保持枠と共にworkerへ所有を移します
	 * @param[in,out] item 元取得とは独立した検査結果です。内容が成立した場合だけ件数を設定します
	 * @param[in] services 元期限を最後に照合するworkerの依存です
	 * @param[in] cancellation 同取得の停止・時刻再照会です
	 * @pre 入力sealと元機器を同操作で再照合済みです
	 */
	void					  inspectBoundWix( const IndexDistributionRecord						 &original,
											  std::chrono::sys_seconds							  termsExpiry,
											  SignedIndexCandidateBindingSession::PreparedRecord &record,
											  IndexPreparationItemSummary						 &item,
											  const provider_worker_index_detail::Services		 &services,
											  const PreparationCancellation						 &cancellation) ;
	/**
	 * @brief 同意した配置付きSFXの封印済み本体と同じ機器のWindows順位を検査する
	 * @param[in] original 取得を許可した専用領域の元配布行
	 * @param[in] relation 同じ元行と一台を結ぶ完全Hardware IDの関係
	 * @param[in] record 同じ元taskと検査入力を所有する一時値
	 * @param[in,out] item 内容・順位を独立して残す表示用結果
	 * @param[in] services Windowsと信頼時刻のworker依存
	 * @param[in] cancellation 同じ操作の協調停止
	 * @pre 呼出し側が元taskの承認と転送sealを検査済み
	 * @note 内容と順位の検査に限定し、導入候補やトークンを発行しない
	 */
	void					  inspectBoundCopyInf( const IndexDistributionRecord							   &original,
												  const IndexRecordRelation								   &relation,
												  const SignedIndexCandidateBindingSession::PreparedRecord &record,
												  IndexPreparationItemSummary							   &item,
												  const provider_worker_index_detail::Services			   &services,
												  const PreparationCancellation &cancellation) ;
	/**
	 * @brief 内容診断を計数し、同スキャンの閉包保持枠へ加算します
	 * @param[in,out] record 同taskの内容結果です。枠超過なら閉包を解放します
	 * @param[in,out] item 同taskの準備側表示用の結果です
	 * @return 保持成立0、枠超過は元HRESULTです
	 */
	[[nodiscard]] NativeError retainInspection(
		SignedIndexCandidateBindingSession::PreparedRecord &record,
		IndexPreparationItemSummary						   &item) ;
	/**
	 * @brief 元owned bodyを新active taskで非通信再検査します
	 * @param[in,out] preparation 当該active taskの所有者です
	 * @param[in] task 新しい明示承認taskです
	 * @param[in] sourceIndex 元TRANSFER recordの安定indexです
	 * @param[in] services 元時計です。通信は呼びません
	 * @param[in] cancellation 同検査の取消しです
	 * @return 実検査の終端と当該local照合票です。取得成功は再発行しません
	 */
	[[nodiscard]] OfficialPreparationTransferResult inspectRetainedBody(
		OfficialPreparationSession &preparation, const OfficialPreparationTask &task,
		std::size_t sourceIndex, const provider_worker_index_detail::Services &services,
		const PreparationCancellation &cancellation) ;
	friend class CompositeUpdateProvider ;
	friend class SignedIndexCandidateBindingSession ;
	friend struct signed_index_candidate_binding_detail::Access ;
	/**
	 * @brief 同じ公式配布の二つの通信先について送信前に原待機を確認します
	 * @param[in] hosts 認証済み元アンカーと転送先の小文字DNSホストです
	 * @param[in] now 同workerが送信チェック時に観測したUTCです
	 * @return 送信可能なら0、時刻不明・逆行・要確認・待機中なら元の拒否HRESULTです
	 * @note UTC確認は同workerの有効な最大値を保持します。再走査で原待機を解放しません
	 */
	[[nodiscard]] NativeError checkWixPayloadWait(
		const std::array<std::string_view, 2U> &hosts,
		std::optional<std::chrono::sys_seconds> now) noexcept ;
	/**
	 * @brief 同じ配布の原HTTP応答から両ホストの待機下限と要確認状態を保持します
	 * @param[in] hosts 認証済み元アンカーと転送先の小文字DNSホストです
	 * @param[in] observation 共通HTTPの数値・UTC・要確認だけを持つ応答観測です
	 * @note 同workerで元下限を短縮しません。保持枠又は割当の失敗後は新しいWiX送信を拒否します
	 */
	void rememberWixPayloadWait( const std::array<std::string_view, 2U> &hosts,
								const OfficialPayloadRetryObservation  &observation) ;
	/**
	 * @brief 同じscanの基板確認後に機種別索引を認証し、端末照合に必要な元条件を返します
	 * @param[in] services 同じworkerの端末観測、取得、時計です
	 * @param[in] parent 同じスキャンが認証した親GZipです
	 * @param[out] board 認証成功時に端末内で観測した型番とOSを使用します
	 * @param[in] deadline 通常索引と同じ操作の単調期限です
	 * @param[in] cancellation 同じ操作の協調取消しです
	 * @return 対象外や個別取得の失敗を含む匿名観測です
	 */
	[[nodiscard]] AsusModelZipScanObservation fetchAsusModelZip(
		const provider_worker_index_detail::Services &services,
		const AuthenticatedIndexAssetBytes &parent, AsusSupportPageRequest &board,
		std::chrono::steady_clock::time_point deadline,
		const ProviderScanCancellation		 &cancellation) noexcept ;
	/** @brief 同じ署名済み機種別行とWindowsの個別証拠を結ぶscan内所有値です */
	struct AsusDeviceMatch {
		/// 同じ認証済み本文の元行位置です
		std::size_t								 rowIndex{} ;
		/// 一致に使った元公開Hardware IDです
		std::string								 publishedId ;
		/// 元行のClassGUIDのWindows標準表記です
		std::string								 classGuid ;
		/// 同端末の一意なWindows証拠と元の完了・診断を保持します
		IndexPublicIdResolution					 resolution ;
		/// 同スキャンで提示した機種別の検査対象です。閲覧だけの場合は空です
		std::optional<OfficialPreparationTarget> inspectionTarget ;
		/// 検査対象を提示したUTCです。時計の逆行で同じ対象を再使用しません
		std::chrono::sys_seconds				 inspectionPublishedAt{} ;
		/// 検査前の照合を含め、明示選択の実タスクを処理済みならtrueです
		bool									 inspectionClaimed{} ;
	} ;
	/**
	 * @brief 同じ認証済み機種別行と現在も有効な端末証拠を確認します
	 * @param[in] match 元検索の一件の端末結合です
	 * @param[in] now 確認済みUTCです。未観測または期限外では照合しません
	 * @return 同じ元行の借用アドレスです。不成立ならnullptrです
	 */
	[[nodiscard]] const AsusModelZipIndexRecord *matchedAsusRow(
		const AsusDeviceMatch &match, std::optional<std::chrono::sys_seconds> now) const noexcept ;
	/**
	 * @brief 検査入口のある機種別行を同じ準備計画の有限な選択対象にします
	 * @param[in,out] plan 元スキャンの準備計画です。既存対象を保持します
	 * @param[in] services 同じworkerの元時計と機種別検査入口です
	 * @param[in] current 同じスキャンの現在観測です
	 */
	void appendAsusInspectionTargets( OfficialPreparationPlan					  &plan,
									 const provider_worker_index_detail::Services &services,
									 std::span<const UpdateCandidate>			   current) ;
	/**
	 * @brief 同じ元行と現在も存在する元端末を再確認し、一度だけ検査入口を呼びます
	 * @param[in,out] preparation 選択済みの実タスクを所有する共通セッションです
	 * @param[in] task 照合する一件の検査対象です
	 * @param[in] services 同じworkerの時計・端末観測と検査入口です
	 * @param[in] cancellation 同じ操作の協調取消しです
	 * @param[in] localArchivePath 選択済みの元行だけへ照合する利用者指定ZIPです
	 * @return 同じ検査の結果です。未確認・取消し・失効の場合は元診断を返します
	 */
	[[nodiscard]] OfficialPreparationTransferResult acquireAsusForInspection(
		OfficialPreparationSession &preparation, const OfficialPreparationTask &task,
		const provider_worker_index_detail::Services &services,
		const PreparationCancellation &cancellation, std::wstring_view localArchivePath) ;
	/**
	 * @brief 同じ機種・OSの有効行をWindowsの完全Hardware IDへ照合します
	 * @param[in] boardModel 同scanで確認したASUS基板の型番です
	 * @param[in] os 同scanのクライアントOS区分です
	 * @param[in] resolver 同scanと同予算に結んだ端末内照合です
	 * @param[in] present 同スキャンの元端末集合です
	 * @param[in] services 信頼UTCと単調期限の観測です
	 * @param[in] deadline 同じ操作の有効な単調期限です
	 * @param[in] cancellation 同じ操作の停止確認です
	 * @param[in,out] observation 匿名件数です。照合成功と元の不足を区別します
	 */
	void matchAsusModelZipRows( std::wstring_view boardModel, AsusModelDriverZipOs os,
							   const IndexPublicIdResolver					&resolver,
							   std::span<const std::wstring>				 present,
							   const provider_worker_index_detail::Services &services,
							   std::chrono::steady_clock::time_point		 deadline,
							   const ProviderScanCancellation				&cancellation,
							   AsusModelZipScanObservation					&observation) ;
	/**
	 * @brief 同スキャンに結んだ機種別の元行を閲覧用候補へ変換します
	 * @param[in] plan 同じ通常検索の元計画です。検査対象は計画にある場合だけ表示へ結びます
	 * @param[in] current 同じ通常検索の現在観測だけを借用します
	 * @param[in] now 元期限の再照合用UTCです。確認不能なら表示を作りません
	 * @param[in,out] references 同じ通常検索の検査前参照候補の所有先です
	 */
	void appendAsusReferences( const OfficialPreparationPlan			 &plan,
							  std::span<const UpdateCandidate>		  current,
							  std::optional<std::chrono::sys_seconds> now,
							  std::vector<UpdateCandidate>			 &references) const ;
	/// ポインターを再認証できた場合の再利用専用です。新scanの適合証拠には使いません
	std::optional<AuthenticatedAsusModelZipIndex>	  asusModelZipCache_ ;
	/// 元scanの期限内に両方を検証した機種別行と個別端末の結合です
	std::vector<AsusDeviceMatch>					  asusDeviceMatches_ ;
	/// 原byteを複製せず共有するconst保存snapshot
	std::shared_ptr<const AuthenticatedIndexSnapshot> snapshot_ ;
	/// 同scan秘密inventoryをweak所有するcallback
	std::unique_ptr<IndexPublicIdResolver>			  resolver_ ;
	/// 有限な全batch関係。通常eventへ移しません
	std::vector<SignedIndexRecordLookup>			  batches_ ;
	/// 元scanの全context。取得operationへ変更しません
	IndexLookupContext								  context_ ;
	/// 同contextへ一度結んだ原host観測です。失敗を後の正常値へ置換しません
	std::optional<IndexScanHostSnapshot>			  host_ ;
	/// 全batchを一度だけ凍結した元lookup。global relation位置を使用します
	std::shared_ptr<const SignedIndexRecordLookup>	  acquisitionLookup_ ;
	/// 同scanだけの共通adapter。失効issuerをsnapshot寿命とは独立に保持します
	SignedIndexAcquisitionAdapter					  adapter_ ;
	/// 同scanの実成功取得byteを累積する共通ledger
	std::unique_ptr<OfficialAcquisitionSession>		  acquisition_ ;
	/// 同scanの取得fileを保護所有する領域
	std::unique_ptr<OfficialDownloadWorkspace>		  workspace_ ;
	/// 同scanへ固定した準備予算。計画再初期化で増やしません
	OfficialPreparationLimits						  limits_ ;
	/// UIへ渡せる有限な確定結果。秘密文字列は保持しません
	IndexPreparationSummary							  preparationSummary_ ;
	/// 元task/grant/sealと内容・pair/token/routeを同workerで私有所有します
	SignedIndexCandidateBindingSession				  binding_ ;
	/// Binding issuer。Compositeより長くsessionを保持し、detach時にnullptrへ戻します
	DriverStoreProvider								 *bindingStore_{} ;
	/// 同scanで保護file名を再使用しない単調ordinalです
	std::uint64_t									  nextOwnedPayloadOrdinal_{1U} ;
	/// 共通取得の元HTTP待機を小文字DNSホスト別に同workerの寿命まで保持します
	std::map<std::string, OfficialPayloadRetryObservation, std::less<>> wixPayloadWaits_ ;
	/// 送信前に確認した最大UTC Unix秒です。時計の逆行を送信許可へ使いません
	std::uint64_t														wixLatestUtcSeconds_{} ;
	/// 保持枠を確保できない場合に後続のWiX送信を停止するフラグです
	bool																wixWaitCapacityClosed_{} ;
} ;
} // namespace drivercrate
