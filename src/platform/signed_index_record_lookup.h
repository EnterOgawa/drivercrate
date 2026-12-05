//------------------------------------------------------------------------------
/**
 * @file signed_index_record_lookup.h
 * @brief 保存済み署名索引と同worker公開ID照合の読取り境界を定義します
 * @version 01.15.00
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
 * Ver.01.00.01 Shunji Ogawa  2026/10/11  直接使用する型の定義headerを明示
 * Ver.01.01.00 Shunji Ogawa  2026/10/12  同snapshotと全context限定の私有batch集約を追加
 * Ver.01.01.01 Shunji Ogawa  2026/10/12  Friend宣言のparameter名を契約と一致させます
 * Ver.01.02.00 Shunji Ogawa  2026/10/14  Native私有証拠付き部分positiveと元公開ID役割を区別
 * Ver.01.03.00 Shunji Ogawa  2026/10/27  元aggregateを保持した認証済み個別device投影を宣言
 * Ver.01.04.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.04.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.04.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.05.00 Shunji Ogawa  2026/11/19  取得済み根拠を元native列挙の寿命へ照合
 * Ver.01.06.00 Shunji Ogawa  2026/11/20  端末Hardware ID限定の照合入口と元観測を追加
 * Ver.01.07.00 Shunji Ogawa  2026/11/20  端末用レコード位置と領域の期限切れ理由を追加
 * Ver.01.08.00 Shunji Ogawa  2026/11/20  同スキャンの機種確認と対象Hardware IDの判定を追加
 * Ver.01.09.00 Shunji Ogawa  2026/11/20  完全なHardwareIds観測を同一端末の必須群判定へ接続
 * Ver.01.10.00 Shunji Ogawa  2026/11/23  WiX配布のWindows観測不足と対象外を照合理由に追加
 * Ver.01.11.00 Shunji Ogawa  2026/11/29  Catalogの端末属性観測を区別する専用照合を宣言
 * Ver.01.12.00 Shunji Ogawa  2026/11/29  同端末の公式Catalog取得に使う元ID位置を固定
 * Ver.01.13.00 Shunji Ogawa  2026/11/29  二段規約索引からの完全Hardware ID制約を共有
 * Ver.01.14.00 Shunji Ogawa  2026/12/02  連続する端末属性欠損を表す照合範囲を追加
 * Ver.01.15.00 Shunji Ogawa  2026/12/02  専用検査のWindows不一致を記録
 * </pre>
 *
 * @note Worker内だけの読取りです。索引一致はWindows適合・導入許可ではありません
 * @see docs/adr/0329-minimal-index-and-install-binding-contract.md
 * @see docs/adr/0413-authenticated-per-device-index-projection.md
 */
//------------------------------------------------------------------------------
#pragma once
#include "core/index_capacity_limits.h"

#include "core/update_types.h"
#include "platform/signed_index_manifest.h"
#include "platform/signed_index_records.h"
#include "platform/signed_index_store.h"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace drivercrate {
namespace signed_index_acquisition_detail {
struct Access ;
}
class SignedIndexScanSession ;
class DriverStoreProvider ;

// 一回の有限batch枠。全driver対応数の上限ではありません
inline constexpr std::size_t INDEX_LOOKUP_RECORD_BATCH_MAX = index_capacity::BATCH_RECORDS ;
// 一回のworker present集合の有限枠
inline constexpr std::size_t INDEX_LOOKUP_PRESENT_MAX = index_capacity::PRESENT ;
// 一batchで呼び出せる同期resolverの最大回数
inline constexpr std::size_t INDEX_LOOKUP_RESOLVER_CALL_MAX = index_capacity::BATCH_PUBLIC_IDS ;

/** @brief 完全record prefixの後に停止した原因です。未実行IDを成功へしません */
enum class IndexLookupStopReason {
	/// 要求した全recordをcommitしました
	NONE,
	/// 次record全体のcallback枠がありません
	CALL_BUDGET,
	/// 全record結果と投影の保持枠がありません
	RETAINED_CAPACITY,
	/// 同期呼出し中に取消し又は協調期限へ達しました
	STOP_REQUESTED
} ;

/** @brief 私有構築済みbatchの完全record範囲と実処理件数です */
struct IndexLookupProgress {
	/// 同snapshot内の先頭record位置です
	std::size_t			  recordOffset{} ;
	/// 全ID結果をcommitしたrecord数です
	std::size_t			  completedRecords{} ;
	/// 次に処理する原record位置です
	std::size_t			  nextRecordOffset{} ;
	/// 完全recordに含まれる公開ID数です。領域の失効で照合しなかったIDも含みます
	std::size_t			  processedPublicIds{} ;
	/// 完了・error0・device/proofなしの確定不一致ID数です
	std::size_t			  definitiveNoRelationIds{} ;
	/// 私有coverageへ集約しtupleを保持しない確定不一致ID数です
	std::size_t			  compactedNoRelationIds{} ;
	/// 未commit recordも含む実callback数です
	std::size_t			  resolverCalls{} ;
	/// 完全prefixの後に残件がある停止原因です
	IndexLookupStopReason stopReason{IndexLookupStopReason::NONE} ;
} ;

/** @brief DriverStoreだけが元read-open inventoryへ結ぶ私有lease証拠です */
class NativeIndexLookupLease final {
private:
	/** @brief DriverStoreの元factoryだけが作れるmint keyです */
	class MintKey final {
	public:
		/**
		 * @brief 同発行呼出し内でkeyを値として渡します
		 * @param[in] other 同factoryのkeyです。別の権限を追加しません
		 */
		MintKey( const MintKey &other) = default ;

	private:
		/**
		 * @brief 元inventoryのfactoryだけから初期化します
		 */
		MintKey() = default ;
		friend class DriverStoreProvider ;
	} ;
	friend class DriverStoreProvider ;

public:
	/**
	 * @brief 元context/ownerとweak寿命にread-open fieldの借用を結びます
	 * @param[in] key 元DriverStoreのmint keyです
	 * @param[in] context 元operation/scan/inventoryです
	 * @param[in] ownerThread 元inventoryのthreadです
	 * @param[in] owner 元stateのweak寿命です。強所有しません
	 * @param[in] readOpen owner内の元read-open fieldです。lock成功時だけ参照します
	 */
	NativeIndexLookupLease( MintKey key, IndexLookupContext context, std::uint32_t ownerThread,
						   std::weak_ptr<const void> owner, const bool *readOpen) ;
	/**
	 * @brief 同context/owner thread・元state寿命/read-openを確認します
	 * @param[in] context 元完全contextです
	 * @param[in] ownerThread 現在実行中のthreadです
	 * @return 元stateが同threadでread-openのときだけtrueです。I/Oを行いません
	 */
	[[nodiscard]] bool matches( IndexLookupContext context,
							   std::uint32_t	  ownerThread) const noexcept ;

private:
	/**
	 * @brief 取得済み根拠用に元contextと所有threadで列挙の生存を検査します
	 * @param[in] context 元operation、scan、inventoryの全条件です
	 * @param[in] ownerThread 現在処理を行うthreadです
	 * @return 同じ元列挙が生存する場合trueです。lookup作成用read-openは参照しません
	 */
	[[nodiscard]] bool matchesOwner( IndexLookupContext context,
									std::uint32_t	   ownerThread) const noexcept ;
	friend class SignedIndexRecordLookup ;
	/// 元発行の完全contextです
	IndexLookupContext		  context_ ;
	/// 元Windows owner threadです
	std::uint32_t			  ownerThread_{} ;
	/// 元stateの寿命を延ばさない所有根拠です
	std::weak_ptr<const void> owner_ ;
	/// 元stateをlockできた期間だけ参照する非所有fieldです
	const bool				 *readOpen_{} ;
} ;

/** @brief 同snapshotから読む有限batchとcallback回数の指定です */
struct IndexLookupBudget {
	/// 先頭recordの0起点位置。record数と同値なら空batchです
	std::size_t			  recordOffset{} ;
	/// 最大256record。残り件数より大きい場合は残りまで読みます
	std::size_t			  recordCount{INDEX_LOOKUP_RECORD_BATCH_MAX} ;
	/// 最大32768回。次record全体が入らなければ残件へ残します
	std::size_t			  resolverCalls{INDEX_LOOKUP_RESOLVER_CALL_MAX} ;
	/// 同scan残りの保持tuple枠です
	std::size_t			  maximumRelations{index_capacity::RETAINED_RELATIONS} ;
	/// 同scan残りの保持opaque枠です
	std::size_t			  maximumRelatedIdentities{index_capacity::RETAINED_OPAQUE_IDENTITIES} ;
	/// trueは確定不一致だけを私有coverageへ集約します
	bool				  compactNoRelations{} ;
	/// 同期lookup期間だけ呼ぶ取消し/期限確認です。参照を保持しません
	std::function<bool()> stopRequested ;
	/// 端末も証拠も返らない連続した属性欠損を同record内で集約します
	bool				  compactMissingProperties{} ;
} ;

/** @brief 同scanの既知Class positiveだけをDriverStoreが発行する不変証拠です
 * @note 公開DTOから構築できません。Windows適合・rank・導入許可は発行しません
 */
class NativeIndexPositiveProof final {
private:
	/** @brief DriverStoreだけが初期構築できる非公開mint keyです */
	class MintKey final {
	public:
		/**
		 * @brief 発行済みkeyを標準所有factory内へ値として渡します
		 * @param[in] other 同じ発行呼出しのkeyです。状態や権限を追加しません
		 */
		MintKey( const MintKey &other) = default ;

	private:
		/**
		 * @brief DriverStoreの内部発行だけで空のkeyを構築します
		 */
		MintKey() = default ;
		friend class DriverStoreProvider ;
	} ;
	friend class DriverStoreProvider ;

public:
	/**
	 * @brief 同scanから確認した元公開tupleと既知device集合を不変保存します
	 * @param[in] key DriverStoreだけが構築した発行keyです
	 * @param[in] context 元worker／scan／inventoryの全contextです
	 * @param[in] kind 元公開INF側のidentifier役割です
	 * @param[in] publishedId 元公開ASCII identifierを本呼出し中だけ借用してcopyします
	 * @param[in] classGuid 元公開Class文字列を本呼出し中だけ借用してcopyします
	 * @param[in] ownerThread 同inventoryを所有するWindows thread IDです
	 * @param[in] lease Providerが強所有する元scan stateへのweak leaseです
	 * @param[in] devices 両native属性と既知Classが検証されたopaque集合を所有moveします
	 * @param[in] error 同callbackが保持した元不足診断です
	 * @note 元列挙完了と必要属性の検証は発行側の前提です。秘密IDやURLを保持しません
	 */
	NativeIndexPositiveProof( MintKey key, IndexLookupContext context, IndexPnpIdKind kind,
							 std::string_view publishedId, std::string_view classGuid,
							 std::uint32_t ownerThread, std::weak_ptr<const void> lease,
							 std::vector<std::wstring> devices, NativeError error) ;
	/**
	 * @brief 元tupleとdevice集合の完全一致および同ownerの生存を確認します
	 * @param[in] context 現callbackの全contextです
	 * @param[in] kind lookupが元recordから読んだ公開役割です
	 * @param[in] publishedId lookupが元recordから読んだ公開identifierです
	 * @param[in] classGuid lookupが元recordから読んだ公開Classです
	 * @param[in] ownerThread lookupを実行中のWindows thread IDです
	 * @param[in] devices callbackが返した全opaque集合を本呼出し中だけ借用します
	 * @param[in] error callbackまたは私有relationが保持した元不足診断です
	 * @return 全一致と生存確認が成立した場合だけtrueです
	 * @note I/Oや参照の保持は行いません。失効したscanを再有効化しません
	 */
	[[nodiscard]] bool matches( IndexLookupContext context, IndexPnpIdKind kind,
							   std::string_view publishedId, std::string_view classGuid,
							   std::uint32_t ownerThread, std::span<const std::wstring> devices,
							   NativeError error) const noexcept ;

private:
	/// 元発行の全contextです
	IndexLookupContext		  context_ ;
	/// 元公開identifierの役割です。native property指定へ読み替えません
	IndexPnpIdKind			  kind_ ;
	/// 元公開identifierだけのcopyです。端末raw IDを含みません
	std::string				  publishedId_ ;
	/// 元公開Classだけのcopyです
	std::string				  classGuid_ ;
	/// 同scanのWindows owner thread IDです
	std::uint32_t			  ownerThread_{} ;
	/// Providerが失効させる元stateを強所有しないleaseです
	std::weak_ptr<const void> lease_ ;
	/// 必要な両native属性と既知Classを確認したopaque集合です
	std::vector<std::wstring> devices_ ;
	/// 同callbackの元不足診断です。後続の成功値で上書きしません
	NativeError				  error_{} ;
} ;

/** @brief 同scanの完全個別観測を元cohortと一deviceへ結ぶ私有証拠です
 * @note DriverStoreだけが発行します。未知Classは完全な初回Hardware観測を必要とし、適合や導入許可は示しません
 */
class NativeIndexDeviceProof final {
private:
	/** @brief DriverStoreだけが構築する個別観測用の発行keyです */
	class MintKey final {
	public:
		/**
		 * @brief 発行済みkeyを同じ標準所有factoryへ渡します
		 * @param[in] other 同じ発行呼出しのkeyです
		 */
		MintKey( const MintKey &other) = default ;

	private:
		/**
		 * @brief DriverStoreの認証済み観測だけから発行します
		 */
		MintKey() = default ;
		friend class DriverStoreProvider ;
	} ;
	friend class DriverStoreProvider ;

public:
	/**
	 * @brief 元公開tupleと全cohort、一deviceの完全観測を不変保存します
	 * @param[in] key DriverStoreだけが構築した発行keyです
	 * @param[in] context 元operation/scan/inventoryです
	 * @param[in] kind 元公開IDの役割です
	 * @param[in] publishedId 元公開IDをcopyします。端末raw IDではありません
	 * @param[in] classGuid 元公開Classをcopyします
	 * @param[in] ownerThread 元scanのWindows owner threadです
	 * @param[in] lease Providerだけが強所有する元stateです
	 * @param[in] devices 同callbackが返す全opaque cohortをcopyします
	 * @param[in] error 他node不足も保持する元診断です
	 * @param[in] completed 元callbackの全体完了区分です
	 * @param[in] deviceIdentity 完全個別観測が成立したopaque一件をcopyします
	 * @param[in] hardwareOnly 端末HardwareIdsの完全一致で照合した場合true
	 * @param[in] hardwareIds 同じ端末で完全読取りしたHardwareIdsの弱参照です
	 * @param[in] catalogCompatible 同じ既登録端末のCompatibleIdsを公式Catalog用途で完全照合した場合true
	 */
	NativeIndexDeviceProof( MintKey key, IndexLookupContext context, IndexPnpIdKind kind,
						   std::string_view publishedId, std::string_view classGuid,
						   std::uint32_t ownerThread, std::weak_ptr<const void> lease,
						   std::vector<std::wstring> devices, NativeError error, bool completed,
						   std::wstring deviceIdentity, bool hardwareOnly,
						   std::weak_ptr<const std::vector<std::wstring>> hardwareIds,
						   bool catalogCompatible = false) ;
	/**
	 * @brief 元tuple/診断/全cohortと対象一件、同ownerの生存を完全照合します
	 * @param[in] context 使用時の全contextです
	 * @param[in] kind 原recordの公開ID役割です
	 * @param[in] publishedId 原recordの公開IDです
	 * @param[in] classGuid 原recordの公開Classです
	 * @param[in] ownerThread 使用中のWindows threadです
	 * @param[in] devices 元callbackの全opaque cohortです
	 * @param[in] error 消去しない元診断です
	 * @param[in] completed 元callbackの完了区分です
	 * @param[in] deviceIdentity 使用対象のopaque一件です。同cohortの他deviceも拒否します
	 * @param[in] hardwareOnly 使用時に要求する端末HardwareIds限定の照合区分
	 * @param[in] allowCatalogCompatible 同じ公開用途と端末条件で互換属性の証拠を許可する場合true
	 * @return 全一致と元leaseの生存が成立した場合だけtrueです
	 */
	[[nodiscard]] bool matches( IndexLookupContext context, IndexPnpIdKind kind,
							   std::string_view publishedId, std::string_view classGuid,
							   std::uint32_t ownerThread, std::span<const std::wstring> devices,
							   NativeError error, bool completed, std::wstring_view deviceIdentity,
							   bool hardwareOnly		   = false,
							   bool allowCatalogCompatible = false) const noexcept ;
	/**
	 * @brief 一致に使った端末属性がCatalog用途のCompatibleIdsかを返します
	 * @return 発行元が既登録・既知Classと同じCompatibleIdsを完全照合した場合trueです
	 * @note 取得や導入の前には、同じ公開位置と端末についてmatchesと現在の属性を検証します
	 */
	[[nodiscard]] bool catalogCompatible() const noexcept ;
	/**
	 * @brief 同じ端末で完全読取りしたHardwareIdsから公式の必須群を判定します
	 * @param[in] record 元の照合関係と一致する署名済みレコードです
	 * @param[in] context 使用時のスキャン・インベントリです
	 * @param[in] ownerThread 使用時のWindowsスレッドです
	 * @param[in] deviceIdentity 使用対象の同じopaque端末IDです
	 * @return 同一端末で確認した公式群の判定です。観測や署名条件が欠ける場合は判定不能です
	 * @pre 元のレコードと照合関係に対するmatchesが成立しています
	 */
	[[nodiscard]] IndexPlatformFirmwareMatch platformFirmwareMatch(
		const IndexDistributionRecord &record, IndexLookupContext context,
		std::uint32_t ownerThread, std::wstring_view deviceIdentity) const noexcept ;

private:
	/// 発行元の全contextです
	IndexLookupContext							   context_ ;
	/// 元公開ID役割です
	IndexPnpIdKind								   kind_ ;
	/// 元公開IDを所有します
	std::string									   publishedId_ ;
	/// 元公開Classを所有します
	std::string									   classGuid_ ;
	/// 同scanのWindows owner threadです
	std::uint32_t								   ownerThread_{} ;
	/// 元scanの強所有を増やさない生存根拠です
	std::weak_ptr<const void>					   lease_ ;
	/// 元callbackの全opaque cohortです
	std::vector<std::wstring>					   devices_ ;
	/// 元不足診断です
	NativeError									   error_{} ;
	/// 元callbackの全体完了区分です
	bool										   completed_{} ;
	/// 完全個別観測が成立した一件です
	std::wstring								   deviceIdentity_ ;
	/// 端末HardwareIds限定の完全一致を発行したか
	bool										   hardwareOnly_{} ;
	/// 公式Catalog用途で、既登録端末のCompatibleIdsに直接一致した発行区分です
	bool										   catalogCompatible_{} ;
	/// 同一端末の全HardwareIdsを同じ所有stateから参照します
	std::weak_ptr<const std::vector<std::wstring>> hardwareIds_ ;
} ;

/** @brief 公開ID一つの同期照合結果です。適合結果ではありません */
struct IndexPublicIdResolution {
	/// 結果を観測した同worker context
	IndexLookupContext										   context ;
	/// 同contextのinventory列挙と照合が全て完了した場合だけtrueです
	/// 部分inventory・入力不足・未実行ではfalseです
	bool													   completed{} ;
	/// Callbackの元HRESULT。失敗を成功へまとめません
	NativeError												   error{} ;
	/// 最大4096件のopaque identity。端末raw IDを入れません
	std::vector<std::wstring>								   devices ;
	/// 全列挙完了と既知Class positiveの私有根拠です。一般partial DTOではnullです
	std::shared_ptr<const NativeIndexPositiveProof>			   positiveProof ;
	/// 最大32deviceの元cohortと同順の個別証拠です。未認証nodeのslotはnullです
	std::vector<std::shared_ptr<const NativeIndexDeviceProof>> deviceProofs ;
} ;

/** @brief 公開側IDだけを同worker present集合へ照合するread-only callbackです
 * @note 借用は呼出し中だけ有効です。有限同期処理で戻り、参照を保持せず、I/O・導入を行いません
 */
class IndexPublicIdResolver {
public:
	/**
	 * @brief Callbackの所有者が派生資源を解放します
	 */
	virtual ~IndexPublicIdResolver() = default ;
	/**
	 * @brief Nativeだけが元inventoryの私有leaseを共有します
	 * @return 元factory発行の不変証拠の共有所有です。generic callbackでは空です。証拠objectは共有しても元inventory/contextの有効性や権限を
	 *         延長しません
	 */
	[[nodiscard]] virtual std::shared_ptr<const NativeIndexLookupLease> leaseProof() const noexcept
	{
		return {} ;
	}
	/**
	 * @brief 元公開ID役割を保持し、native両集合とClassGUIDを照合します
	 * @param[in] kind メーカー公表INF側identifierの元役割。native property指定ではありません
	 * @param[in] publishedId 元公開ASCII ID。端末actual IDではありません
	 * @param[in] classGuid 元申告ClassGUID
	 * @param[in] context 現在のworker context
	 * @param[in] present 現在の有限opaque集合。本呼出し中だけ借用します
	 * @return 完了区分・元HRESULTとopaque候補集合。全inventory列挙と照合の全完了だけがcompleted trueです。部分集合・列挙失敗・全presentか不明
	 *         な入力ではcompleted falseを返します。DriverStoreの私有証拠がある既知positiveだけを全体不足と分離でき、適合やrankは示しません
	 * @note 例外は共通入口で診断へ変換されます。同workerから呼び、再入しません
	 */
	[[nodiscard]] virtual IndexPublicIdResolution resolve(
		IndexPnpIdKind kind, std::string_view publishedId, std::string_view classGuid,
		IndexLookupContext context, std::span<const std::wstring> present) const = 0 ;
	/**
	 * @brief 公表Hardware IDを同scanの端末HardwareIdsだけに完全照合する
	 * @param[in] publishedId 認証済みレコードの元Hardware ID
	 * @param[in] classGuid 同じレコードの元ClassGUID
	 * @param[in] context 元scan・inventoryを指定する照合context
	 * @param[in] present 照合同期中だけ借用する全present opaque
	 * @return 候補と元照合状態。未対応callbackは照合未完了
	 * @note 適合や導入権限は発行せず、証拠は同scan内だけで有効
	 */
	[[nodiscard]] virtual IndexPublicIdResolution resolveHardwareId(
		std::string_view publishedId, std::string_view classGuid, IndexLookupContext context,
		std::span<const std::wstring> present) const ;
	/**
	 * @brief 公式Catalogの公表IDをHardwareIds、次に既登録端末のCompatibleIdsへ照合します
	 * @param[in] publishedId 同じ公開対象表とModels行に載る公表Hardware IDです
	 * @param[in] classGuid 元Catalog配布のClassGUIDです
	 * @param[in] context 元scanとinventoryの照合contextです
	 * @param[in] present 同期中に借用する同scanの全present opaqueです
	 * @return 元照合状態と候補です。既定実装はHardwareIds限定の照合を使います
	 * @pre 呼出側が同じレコードの公開用途とWindows条件を確認済みです
	 */
	[[nodiscard]] virtual IndexPublicIdResolution resolveCatalogId(
		std::string_view publishedId, std::string_view classGuid, IndexLookupContext context,
		std::span<const std::wstring> present) const ;
} ;

/** @brief 元公開IDとopaque集合とのread-only関係を区別します */
enum class IndexRecordMatchState {
	/// 一公開IDが一つのpresent opaqueへ結ばれました。Windows適合ではありません
	MATCHED,
	/// 完了結果が空または非一意です
	UNMATCHED,
	/// 未実行・不足・障害・不正結果を保持します
	UNDETERMINED,
	/// 全体は未判定ですが、私有native証拠で既知deviceだけのexact関係を確認しました
	VERIFIED_PARTIAL,
	/// 元aggregateを保持したままprivate個別観測を一deviceへ投影しました
	VERIFIED_DEVICE
} ;

/** @brief 一致の有無から独立した読取り理由です */
enum class IndexRecordMatchReason {
	/// 一意なopaque関係です
	UNIQUE_RELATION,
	/// 元申告の公開identityまたはclassが不足しています
	PUBLIC_IDENTITY_UNKNOWN,
	/// Callbackがありません
	RESOLVER_UNAVAILABLE,
	/// 有限callback予算を使い切りました
	BUDGET_EXHAUSTED,
	/// Callbackが完了していません
	RESOLVER_INCOMPLETE,
	/// Callbackの元HRESULTが失敗しました
	RESOLVER_FAILED,
	/// Callbackが例外を送出しました
	RESOLVER_EXCEPTION,
	/// Callbackのcontextが一致しません
	RESOLVER_CONTEXT_MISMATCH,
	/// Callbackが未知・重複・上限超過opaqueを返しました
	INVALID_OPAQUE_RESULT,
	/// 完了した照合でidentityがありません
	NO_RELATION,
	/// 完了した照合が複数の異なるidentityを返しました
	NON_UNIQUE_RELATION,
	/// 全体不足と元診断を保持した私有証拠付き既知positiveです
	VERIFIED_POSITIVE_PARTIAL,
	/// 元tuple/診断/cohortと対象一件がprivate個別証拠へ結ばれています
	VERIFIED_DEVICE_PROJECTION,
	/// 元レコードの領域が期限に達し、端末への関係を使用できません
	RECORD_REGION_EXPIRED,
	/// 同じ配布表の機種と端末型番の照合に必要な観測が不足しています
	PLATFORM_MACHINE_UNAVAILABLE,
	/// 端末は別の製造元又は型番です
	PLATFORM_MACHINE_MISMATCH,
	/// 同じスキャンのWindows観測又は元のOS条件が確認できません
	INSPECTION_HOST_UNAVAILABLE,
	/// 観測したWindows製品又はアーキテクチャが元配布の対象外です
	INSPECTION_HOST_MISMATCH
} ;

/** @brief 公開文字列を持たないrecordとopaque deviceの結果tupleです */
struct IndexRecordRelation {
	/// 所有snapshotの端末用ビュー内の0起点record位置
	std::size_t					recordIndex{} ;
	/// 同record内の公開ID位置。公開identity不明又は期限切れのrecord集約ではnulloptです
	std::optional<std::size_t>	publicIdIndex ;
	/// 同operation・scan・inventoryの観測context
	IndexLookupContext			context ;
	/// 元record原byteだけのSHA-256
	IndexManifestSha256			recordSha256{} ;
	/// 元source identity。取得URLではありません
	std::string					sourceId ;
	/// 元record identity。実package identityではありません
	std::string					recordId ;
	/// 完全一意・部分一件または認証済み個別投影の対象opaqueです
	std::optional<std::wstring> deviceIdentity ;
	/// 完了結果または私有証拠で確認した有効opaque集合。未読nodeを含めません
	std::vector<std::wstring>	relatedDevices ;
	/// 一致・完了不一致・未判定を区別します
	IndexRecordMatchState		state{IndexRecordMatchState::UNDETERMINED} ;
	/// 不足や障害を一致状態へ読み替えない理由です
	IndexRecordMatchReason		reason{IndexRecordMatchReason::PUBLIC_IDENTITY_UNKNOWN} ;
	/// Callbackの元HRESULTまたは例外変換診断
	NativeError					error{} ;
	/// VERIFIED_PARTIALだけの元native私有証拠です。同scan失効後は使用できません
	std::shared_ptr<const NativeIndexPositiveProof> positiveProof ;
	/// 個別投影とHardwareIds限定の一意照合が保持する元個別証拠
	std::shared_ptr<const NativeIndexDeviceProof>	deviceProof ;
	/// 個別投影の元callback完了区分です。全体不足を成功へ変更しません
	bool											resolutionCompleted{} ;
	/// publicIdIndex直後に同じ端末属性欠損を確認した連続ID数です。通常の関係では0です
	std::size_t										additionalMissingPropertyIds{} ;
} ;

struct IndexRecordLookupResult ;

//------------------------------------------------------------------------------
/**
 * @brief Windowsが保持する製造元と製品名からメーカー型番を確認します
 * @param[in] manufacturer SMBIOS由来のSystemManufacturerです
 * @param[in] productName SMBIOS由来のSystemProductNameです
 * @return 製造元の区分と確認済みの型番です。未確認型番は空です
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexPlatformMachineIdentity parseIndexPlatformMachine( std::wstring_view manufacturer,
																	 std::wstring_view productName) ;

//------------------------------------------------------------------------------
/**
 * @brief 元ModelsのID位置が索引レコードの配布条件に含まれるか確かめる
 * @param[in] record 元Modelsを保持する型付き索引レコード
 * @param[in] publicIdIndex 元ModelsでのID位置
 * @param[in] requireExactHardware 真の場合は完全なHardware IDだけを認めます
 * @return 位置と元対象条件が成立した場合trueです。WiXでも完全Hardware IDに限ります
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool			  isIndexLookupIdEligible( const IndexDistributionRecord &record,
													  std::size_t					 publicIdIndex,
													  bool requireExactHardware = false) noexcept ;

/** @brief 保存snapshotと有限関係を所有するworker専用の不変読取り結果です
 * @note 各借用参照は本objectの寿命まで有効で、move・破棄後は使えません。通常UIへ渡しません
 */
class SignedIndexRecordLookup final {
public:
	/**
	 * @brief 原hash・世代・policy・source／record／UNKNOWNを保持するsnapshotを借用します
	 * @return 本lookupが所有する不変snapshot
	 */
	[[nodiscard]] const AuthenticatedIndexSnapshot	  &snapshot() const noexcept ;
	/**
	 * @brief 公開ID文字列を含まない有限関係を借用します
	 * @return 本lookupの寿命まで有効な不変span
	 */
	[[nodiscard]] std::span<const IndexRecordRelation> relations() const noexcept ;
	/**
	 * @brief 完全record prefixと実callback数だけを借用します
	 * @return 同object寿命まで有効な私有構築済み進行です
	 */
	[[nodiscard]] const IndexLookupProgress			  &progress() const noexcept ;

private:
	/**
	 * @brief 取得権限をnative由来の元列挙の生存と同threadへ照合します
	 * @param[in] context 取得が参照する元操作と列挙の完全contextです
	 * @return nativeでは同じ元列挙が生存する場合trueです。非nativeは従来の関係検査へ進めます
	 */
	[[nodiscard]] bool hasLiveNativeOwner( IndexLookupContext context) const noexcept ;
	friend class SignedIndexAcquisitionAdapter ;
	friend class RecordScopedDownloadGrant ;
	/**
	 * @brief 同じ署名行と端末で取得に使う互換属性の証拠かを調べます
	 * @param[in] relationIndex 同lookupの元関係位置です
	 * @return 完全Hardware IDの一致がなく最初の互換属性証拠に結んだ位置だけtrueです
	 */
	[[nodiscard]] bool preferredCatalogCompatibleRelation( std::size_t relationIndex) const noexcept ;
	/**
	 * @brief 保存済みconst snapshotの所有を共有し、関係を所有します
	 * @param[in] snapshot 完全な原保存snapshot
	 * @param[in] relations 同contextの有限関係
	 * @param[in] context 元scanの完全context。取得operationへ書き換えません
	 * @param[in] progress 同じlookup内だけで検査・commitした原record範囲です
	 * @param[in] nativeLease Native元inventoryだけの共有weak寿命証拠です。genericでは空です
	 */
	SignedIndexRecordLookup( std::shared_ptr<const AuthenticatedIndexSnapshot> snapshot,
							std::vector<IndexRecordRelation> relations, IndexLookupContext context,
							IndexLookupProgress							  progress,
							std::shared_ptr<const NativeIndexLookupLease> nativeLease = {}) ;
	/**
	 * @brief 同ownerが発行した全batchだけを一つの不変lookupへ凍結します
	 * @param[in] snapshot 同scanの原保存snapshotの共有所有
	 * @param[in] context 元scanの完全context
	 * @param[in] batches 私有構築済みbatch。公開relationから再構築しません
	 * @param[in] nowUtc 現信頼UTC。元本文の期限を確認し、失効領域の正の関係を無効にします
	 * @return 同snapshot・全context・原record結合成立時だけ集約lookup
	 */
	[[nodiscard]] static IndexRecordLookupResult freezeOwnedBatches(
		std::shared_ptr<const AuthenticatedIndexSnapshot> snapshot, IndexLookupContext context,
		std::span<const SignedIndexRecordLookup> batches,
		std::optional<std::chrono::sys_seconds>	 nowUtc) noexcept ;
	friend class SignedIndexScanSession ;
	friend struct signed_index_acquisition_detail::Access ;
	/**
	 * @brief 原保存snapshotの有限record batchを同worker resolverへ結びます
	 * @param[in] snapshot Commit／reloadだけが発行した完全const snapshotの共有所有。Null・move元を拒否します。正規結果を一度moveして
	 *                   const所有とし、可変aliasを使いません
	 * @param[in] request 呼出しが要求する正のcontext
	 * @param[in] current 現workerが確認した正のcontext
	 * @param[in] present 同contextのopaque present集合。本呼出し中不変です
	 * @param[in] budget 有限batchとcallback枠
	 * @param[in] nowUtc 現信頼UTC。元本文の有効期間外・確認不能は拒否し、期限切れ領域は未判定です
	 * @param[in] resolver 同workerの借用callback。nullptrは未実行として保持します
	 * @return 入力拒否、または元snapshotと各関係を所有する読取り結果
	 * @note 参照を外へ保持せず、例外を境界で診断へ変換します。独立入力は独立workerで呼出し可能です
	 */
	friend IndexRecordLookupResult lookupSignedIndexRecords(
		std::shared_ptr<const AuthenticatedIndexSnapshot> snapshot, IndexLookupContext request,
		IndexLookupContext current, std::span<const std::wstring> present, IndexLookupBudget budget,
		std::optional<std::chrono::sys_seconds> nowUtc,
		const IndexPublicIdResolver			   *resolver) noexcept ;
	/// 保存済みconst原byteと全元申告を共有所有します。Batchごとに複製しません
	std::shared_ptr<const AuthenticatedIndexSnapshot> snapshot_ ;
	/// 同batchのread-only関係を単独所有します
	std::vector<IndexRecordRelation>				  relations_ ;
	/// 関係が空でも失わない元scanの完全context
	IndexLookupContext								  context_ ;
	/// DTOから構築できない完全record coverageです
	IndexLookupProgress								  progress_ ;
	/// 省略済み確定不一致を含む元native inventoryのread-open証拠です
	std::shared_ptr<const NativeIndexLookupLease>	  nativeLease_ ;
	/// 完全Hardware IDの優先後に選んだ、互換属性の取得用元位置を昇順に保持します
	std::vector<std::size_t>						  preferredCatalogCompatible_ ;
} ;

/** @brief 全体の入力拒否と読取り成立を区別します */
enum class IndexRecordLookupStatus {
	/// 読取りが成立しました。各関係は未判定の場合もあります
	LOOKUP_READY,
	/// Move元等の必須byteが不足しています
	INCOMPLETE_SNAPSHOT,
	/// 信頼UTCがありません
	TIME_UNAVAILABLE,
	/// 署名発行前です
	NOT_YET_VALID,
	/// 署名期限以上です
	EXPIRED,
	/// Contextは0または現在値と不一致です
	STALE_CONTEXT,
	/// Present集合の空identity・重複です
	INVALID_PRESENT_SET,
	/// Batch・present件数・callback枠が上限外です
	BUDGET_LIMIT,
	/// 所有結果の確保失敗です
	OUT_OF_MEMORY,
	/// 型不明の内部障害です
	INTERNAL_FAILURE
} ;

/** @brief 全入力成立時だけ所有読取り結果を持ちます */
struct IndexRecordLookupResult {
	/// 未検査を成功にしない初期区分
	IndexRecordLookupStatus				   status{IndexRecordLookupStatus::INCOMPLETE_SNAPSHOT} ;
	/// 内部API障害の診断。入力拒否では0です
	NativeError							   error{} ;
	/// 読取り成立時だけ存在し、snapshotを所有します
	std::optional<SignedIndexRecordLookup> lookup ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 原保存snapshotの有限record batchを同worker resolverへ結びます
 * @param[in] snapshot Commit／reloadだけが発行した完全const snapshotの共有所有。Null・move元を拒否します。正規結果を一度moveしてconst
 *                   所有とし、可変aliasを使いません
 * @param[in] request 呼出しが要求する正のcontext
 * @param[in] current 現workerが確認した正のcontext
 * @param[in] present 同contextのopaque present集合。本呼出し中不変です
 * @param[in] budget 有限batchとcallback枠
 * @param[in] nowUtc 現信頼UTC。元本文の有効期間外・確認不能は拒否し、期限切れ領域は未判定です
 * @param[in] resolver 同workerの借用callback。nullptrは未実行として保持します
 * @return 入力拒否、または元snapshotと各関係を所有する読取り結果
 * @note 参照を外へ保持せず、例外を境界で診断へ変換します。独立入力は独立workerで呼出し可能です
 */
//------------------------------------------------------------------------------
[[nodiscard]] IndexRecordLookupResult lookupSignedIndexRecords(
	std::shared_ptr<const AuthenticatedIndexSnapshot> snapshot, IndexLookupContext request,
	IndexLookupContext current, std::span<const std::wstring> present, IndexLookupBudget budget,
	std::optional<std::chrono::sys_seconds> nowUtc, const IndexPublicIdResolver *resolver) noexcept ;

} // namespace drivercrate
