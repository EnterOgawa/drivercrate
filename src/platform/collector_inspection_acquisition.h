//------------------------------------------------------------------------------
/**
 * @file collector_inspection_acquisition.h
 * @brief 外部台帳の一recordを生存検査取得へ接続する収集専用境界
 * @version 01.21.01
 * @date 2026/10/06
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/06  新規作成
 * Ver.01.00.01  Shunji Ogawa  2026/10/16  特殊メンバーの所有権・既定動作の契約を明記
 * Ver.01.00.02   Shunji Ogawa  2026/10/16 型と関数の契約コメントを宣言と実装へ対応付ける
 * Ver.01.01.00 Shunji Ogawa  2026/10/23  原page観測と取得上限・公開hash・確認本文の固定を追加
 * Ver.01.02.00 Shunji Ogawa  2026/10/23  同run専用の不変PAGE証拠と有限借用scopeを追加
 * Ver.01.03.00 Shunji Ogawa  2026/10/25  原byteを維持した限定末尾診断コメントの比較digestを追加
 * Ver.01.04.00 Shunji Ogawa  2026/11/04  定義候補の同process metadata再確認付き取得を追加
 * Ver.01.05.00 Shunji Ogawa  2026/11/04  通常resolverの公開本文・Catalog family・現在EULA照合を追加
 * Ver.01.05.01 Shunji Ogawa  2026/11/05  静的取得と定義専用固定queryの契約を区別
 * Ver.01.05.02 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.05.03 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.06.00 Shunji Ogawa  2026/11/17  同Catalog updateの可視詳細版を非権限で共有照合
 * Ver.01.07.00 Shunji Ogawa  2026/11/19  三頁形式のredirect禁止を宣言
 * Ver.01.08.00 Shunji Ogawa  2026/11/20  同Catalog更新の配布対象Hardware IDの読取りを宣言
 * Ver.01.09.00 Shunji Ogawa  2026/11/20  Catalog定義の必須対象と取得前の集合照合を宣言
 * Ver.01.10.00 Shunji Ogawa  2026/11/20  一致した公式対象表の原順序と大小文字の返却を宣言
 * Ver.01.11.00 Shunji Ogawa  2026/11/20  固定PCI検索語の配布対象照合を明記
 * Ver.01.12.00 Shunji Ogawa  2026/11/20  Server 2025向けのCatalog製品条件と版を宣言
 * Ver.01.13.00 Shunji Ogawa  2026/11/21  可視Server製品名による詳細バージョンの確認を対象版に結合
 * Ver.01.14.00 Shunji Ogawa  2026/11/23  同じ元アンカーからの限定転送条件を保持
 * Ver.01.15.00 Shunji Ogawa  2026/11/23  私有版別EXEの公開長を元二頁の再照合へ結合
 * Ver.01.16.00 Shunji Ogawa  2026/11/23  初回選択と取得直前で固定GooGet索引の読取りを共有
 * Ver.01.16.01 Shunji Ogawa  2026/11/24  公開メタデータのWCH固定API用途を契約に明記
 * Ver.01.17.00 Shunji Ogawa  2026/11/24  元掲載と再照合した一段転送ZIPの取得先を保持
 * Ver.01.18.00 Shunji Ogawa  2026/11/24  二つの公式掲載を同じCAB取得と封印へ結合
 * Ver.01.19.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの公式一覧を読む定義用入口を追加
 * Ver.01.20.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの元行と原期限を一回の封印取得へ結合
 * Ver.01.21.00 Shunji Ogawa  2026/12/02  同じ収集中の本体の共有状態を借用
 * Ver.01.21.01 Shunji Ogawa  2026/12/25  CatalogのWindows 10以降の製品表記を判定する関数を宣言
 * </pre>
 *
 * @note 同期収集workerで所有し、公開JSONから取得証拠を復元しない
 * @see docs/adr/0280-collector-scoped-inspection-acquisition.md
 */
//------------------------------------------------------------------------------
#pragma once
#include "platform/official_acquisition.h"
#include "platform/official_cdn_token.h"
#include "platform/secret_official_url.h"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace winrt::Windows::Data::Json {
struct JsonObject ;
}

namespace drivercrate {
struct CollectorAsusModelDriverZipList ;
struct CollectorDefinitionRequest ;
struct CollectorDefinitionMetadataObservation ;
struct CollectorDefinitionPublicMetadata ;
struct CollectorGooGetPolicy ;
struct CollectorGooGetSelection ;
struct PublicReleaseIndexSelection ;
struct CollectorSharedMediaUse ;
enum class ServerIndexRelease ;
enum class AsusModelDriverZipOs ;
inline constexpr std::wstring_view COLLECTOR_INSPECTION_PROVIDER_ID =
	L"collector-inspection" ;	// 既存workspaceの24文字内で製品Providerに登録しない収集scope
inline constexpr std::uint64_t COLLECTOR_INSPECTION_MAXIMUM_BYTES =
	32ULL * 1024ULL * 1024ULL ;	// 一record・一sessionのpayload予算

/** @brief 保守担当が一次資料で確認した一公式起点と対象の定義
 * @note 認証結果ではない。任意Web応答や端末情報から起点を作らない
 */
struct CollectorInspectionSource {
	/// 手動調査済みの絶対HTTPS起点。静的取得はqueryなし、定義protocolだけ明示固定queryを別検証します
	std::wstring rootUrl ;
	/// 起点の小文字ASCII exact DNS host。Suffix指定は許可しない
	std::wstring rootHost ;
	/// 起点hrefから再解決するexact HTTPS配布URL
	std::wstring payloadUrl ;
	/// 今回の一recordだけに許可する小文字ASCII exact配布host
	std::wstring payloadHost ;
	/// 一意なanchorで確認する原href。最大480文字、entity・queryは扱わない
	std::wstring href ;
} ;
//------------------------------------------------------------------------------
/**
 * @brief 定義のexact URLとhref解決を非通信で照合する
 * @param[in] source 保守担当の一record定義
 * @return 有限・exact host・href解決が一致する場合true。公式性の認定ではない
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validateCollectorInspectionSource( const CollectorInspectionSource &source) ;
//------------------------------------------------------------------------------
/**
 * @brief Catalog詳細の四要素ASCII版を補完せず数値字句だけ正規化します
 * @param[in] literal 借用する最大23文字の四要素版です。各要素は16bitで全ゼロを拒否します
 * @param[out] normalized 成功時の所有四要素版です。失敗時は空です
 * @return 完全な非ゼロ四要素版だけtrueです。取得や内容検査の権限は発行しません
 * @note 同期・非通信・再入可能で、例外を外へ出しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool normalizeCollectorCatalogDetailVersion( std::wstring_view literal,
														  std::wstring	   &normalized) noexcept ;
//------------------------------------------------------------------------------
/**
 * @brief Catalogの同じWindows 10製品表記に続く「and later」を大小文字を区別せず確認する
 * @param[in] products 同一更新の有限な詳細本文または可視製品欄を同期中だけ借用する
 * @return Windows 10の直後または既知のリリース名に続く明示表記がある場合だけtrue
 * @throws std::bad_alloc 比較用文字列の確保に失敗した場合
 * @throws std::regex_error 固定比較式の処理に失敗した場合
 * @note 他製品や別の欄をまたいで対象を広げない。最低buildと実機の適用性は別に確認する
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool catalogHasWindows10AndLater( std::wstring_view products) ;
//------------------------------------------------------------------------------
/**
 * @brief 同じupdateの一意な可視IDと詳細版を有限HTMLから照合します
 * @param[in] html 借用するNULなし最大2Mi UTF-16 code unitの原HTMLです
 * @param[in] expectedUpdateId 元検索行と要求URLへ結ぶ36文字のGUIDです
 * @param[out] normalizedVersion 成功時だけ所有四要素版を返し、失敗時は空です
 * @return 一意な可視spanと同GUIDで成功0、不正/欠落/正規化不能はE_INVALIDARG、HTML走査の割当失敗はE_OUTOFMEMORYです
 * @pre 入力の借用範囲は出力string内部を参照しません
 * @note 同期・非通信・再入可能です。取得証拠や内容/導入資格を作らず例外を外へ出しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError readCollectorCatalogDetailVersion(
	std::wstring_view html, std::wstring_view expectedUpdateId,
	std::wstring &normalizedVersion) noexcept ;
//------------------------------------------------------------------------------
/**
 * @brief 同更新の可視製品欄から対応するServer向けの正規版を確認する
 * @param[in] html 最大2 Mi UTF-16 code unitの元Catalog詳細HTMLです
 * @param[in] expectedUpdateId 通常順位で選んだ同じ更新のGUIDです
 * @param[in] release 定義が単独で宣言したServerのリリース
 * @return 単独AMD64と対応する製品欄が一致するときだけ正規四要素版
 * @pre 呼出し側で対象を指定のWindows Server単独に限定する
 * @throws std::bad_alloc 比較本文を確保できません
 * @throws std::regex_error 固定比較式を処理できません
 * @note 読み取り結果は配布メタデータです。実端末の適用性や取得許可を発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<std::wstring> readCollectorCatalogServerProductVersion(
	std::wstring_view html, std::wstring_view expectedUpdateId, ServerIndexRelease release) ;
//------------------------------------------------------------------------------
/**
 * @brief 同じ更新のPackage Details表から配布対象Hardware IDを読み取る
 * @param[in] html NULなし最大2 Mi UTF-16 code unitの元詳細HTML
 * @param[in] expectedUpdateId 検索結果と取得先が指定した同更新の完全GUID
 * @param[out] hardwareIds 成功時だけ元順・元caseの完全ID、失敗時は空
 * @return 成功0、本文・更新・表の不一致はE_INVALIDARG、割当て失敗はE_OUTOFMEMORY
 * @pre 入力は出力配列が所有する文字列を参照していないこと
 * @note 同期の非通信処理で、配布物や端末への適用性を認定しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError readCollectorCatalogSupportedHardwareIds(
	std::wstring_view html, std::wstring_view expectedUpdateId,
	std::vector<std::wstring> &hardwareIds) noexcept ;
//------------------------------------------------------------------------------
/**
 * @brief Catalog定義に明示された必須対象Hardware IDを検査する
 * @param[in] discovery 定義の探索設定を同期中だけ借用する
 * @return 宣言があればASCII小文字の昇順の完全ID集合、省略時は空集合
 * @throws winrt::hresult_error 別形式、空配列、重複、不正なID、許可されないPCI検索語の場合
 * @throws std::bad_alloc 出力または比較用の割当て失敗
 * @note 固定PCI検索語はCatalogの元起点と明示配布対象の完全一致を要求する
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::vector<std::wstring> readRequiredCollectorCatalogHardwareIds(
	const winrt::Windows::Data::Json::JsonObject &discovery) ;
//------------------------------------------------------------------------------
/**
 * @brief 同じCatalog更新の配布対象を定義の完全ID集合と照合する
 * @param[in] html 最大2 Mi UTF-16 code unitの元詳細HTML
 * @param[in] expectedUpdateId 確認する同更新の完全GUID
 * @param[in] requiredIds 読取り関数が返した非空の小文字昇順の対象集合
 * @param[out] originalIds 指定時、一致した原表の順序・大小文字を保持する出力
 * @return 完全一致なら0、別集合ならERROR_REVISION_MISMATCHのHRESULT、本文不正ならE_INVALIDARG
 * @note 取得権限を発行せず、同じ集合内の順序とASCII caseだけを比較から除く
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError verifyCollectorCatalogHardwareIds(
	std::wstring_view html, std::wstring_view expectedUpdateId,
	const std::vector<std::wstring> &requiredIds,
	std::vector<std::wstring>		*originalIds = nullptr) noexcept ;
//------------------------------------------------------------------------------
/**
 * @brief 静的HTMLの有効な一意anchorを確認する
 * @param[in] html 実本文またはfixture。最大2 Mi UTF-16 code unit
 * @param[in] source 非通信検査を通る対象定義
 * @return 対象hrefが一意な有効anchorである場合true。権限は発行しない
 * @note Comment・script・style・template・noscript内を根拠にしない
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		  verifyCollectorInspectionLink( std::wstring_view				 html,
														const CollectorInspectionSource &source) ;

//------------------------------------------------------------------------------
/**
 * @brief 原PAGEの厳密末尾診断コメントだけを区別する比較SHA-256を計算します
 * @param[in] raw 1 byte以上2 MiB以下の原本文です。呼出し中に不変とします
 * @param[out] sha256 成功時は小文字64桁、失敗時は空です。原本文hashとは別の値です
 * @return 成功0、入力不正またはCNG失敗のHRESULTです
 * @note ADR0399の完全末尾書式と実HTML終端だけを除外し、その他は全rawをhashします。本文・原観測を変更せず、公式性や権限を発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError computeCollectorPageContentSha256( std::string_view raw,
															std::wstring	&sha256) ;

class CollectorRegistryJobProtectedCaller ;
class CollectorRegistryJobTestAccess ;
class CollectorRegistryJobRunner ;
class CollectorRunPageScope ;
struct CollectorRunPageLifetime ;

/** @brief 同じ実PAGEを親run内だけで再確認する不変証拠です
 * @note 外部構築・JSON復元・保存cache復元はなく、grantや別jobの成功を保持しません
 */
class CollectorRunPageProof final {
public:
	/**
	 * @brief 私有生成値の所有権移動だけを許します
	 * @param[in,out] other 既に私有生成された一証拠です
	 */
	CollectorRunPageProof( CollectorRunPageProof &&other) noexcept = default ;
	/**
	 * @brief 元本文と所有境界の暗黙複写を禁止します
	 * @param[in] other 複写しない元証拠です
	 */
	CollectorRunPageProof( const CollectorRunPageProof &other) = delete ;

private:
	friend class CollectorRunPageScope ;
	friend class CollectorInspectionAcquisition ;
	friend class CollectorRegistryJobProtectedCaller ;
	friend class CollectorRegistryJobTestAccess ;
	/**
	 * @brief 実HTTPの完全本文だけを不変所有へ移します
	 * @param[in] lifetime 元runの生存と全bindingです
	 * @param[in] source 元exact起点です。payload/grantは保存しません
	 * @param[in] raw 同HTTPの原byteです
	 * @param[in] html 同原byteから厳密復号した本文です
	 * @param[in] observation 同原byte/hash/最終URL/UTCです
	 * @param[in] transfer 同低位I/Oが発行したCOMPLETEです
	 */
	CollectorRunPageProof( const std::shared_ptr<CollectorRunPageLifetime> &lifetime,
						  const CollectorInspectionSource &source, std::vector<std::byte> raw,
						  std::wstring html, CollectorInspectionPageObservation observation,
						  CollectorHttpTransferObservation transfer) ;
	/// 別run・終了・破棄後の借用を拒否する元scopeです
	std::weak_ptr<CollectorRunPageLifetime> lifetime_ ;
	/// 原入力の起点URLです
	std::wstring							rootUrl_ ;
	/// 原入力のexact起点hostです
	std::wstring							rootHost_ ;
	/// 同じ実取得のBOMを含む原本文です
	std::vector<std::byte>					raw_ ;
	/// 同じ原本文の厳密UTF-8復号結果です
	std::wstring							html_ ;
	/// 原本文hash・実最終URL・時刻です
	CollectorInspectionPageObservation		observation_ ;
	/// 同じ実PAGEの完全転送観測です
	CollectorHttpTransferObservation		transfer_ ;
} ;

/** @brief 保護parent専用の同run最大32entry/raw32MiB境界です
 * @note ctorは将来callerが固定するrun/lease/child/全入力hash/plan/期限を受けます
 *       本型自体はnative admissionや子監督の実検証を代行しません。直列worker専用です
 */
class CollectorRunPageScope final {
public:
	/**
	 * @brief 残る借用を失効し、所有本文を解放します
	 */
	~CollectorRunPageScope() ;
	/**
	 * @brief Run所有権の複写を禁止します
	 * @param[in] other 複写しないscopeです
	 */
	CollectorRunPageScope( const CollectorRunPageScope &other) = delete ;
	/**
	 * @brief Run所有権の上書きを禁止します
	 * @param[in] other 代入しないscopeです
	 */
	CollectorRunPageScope &operator=( const CollectorRunPageScope &other) = delete ;

private:
	friend class CollectorRegistryJobProtectedCaller ;
	friend class CollectorRegistryJobTestAccess ;
	friend class CollectorInspectionAcquisition ;
	/**
	 * @brief 将来parentが実検証して固定する全bindingから有限scopeを作ります
	 * @param[in] runId 親が所有する空でないrun識別子です
	 * @param[in] parentLease 元writer leaseの0でないidentityです
	 * @param[in] childProcess 元監督childの0でないprocess identityです
	 * @param[in] inputHashes 全固定入力の順序付きSHA-256です。1～32個です
	 * @param[in] planHash 固定planの小文字SHA-256です
	 * @param[in] deadline 延長しない単調期限です
	 * @param[in] cancellation 子停止等を確認する非blocking関数です
	 * @param[in] now 空は実steady clock、試験だけ完全fake時計です
	 */
	CollectorRunPageScope( std::wstring runId, std::uint64_t parentLease, std::uint64_t childProcess,
						  std::vector<std::wstring> inputHashes, std::wstring planHash,
						  std::chrono::steady_clock::time_point					 deadline,
						  HttpCancellationCallback								 cancellation,
						  std::function<std::chrono::steady_clock::time_point()> now = {}) ;
	/**
	 * @brief 終了後の借用を永久拒否し、cacheを破棄します
	 */
	void													   finish() noexcept ;
	/**
	 * @brief 生存・単調時計・取消しを同じrunへ確認します
	 * @return 継続時true、停止時は全proofを失効してfalseです
	 */
	[[nodiscard]] bool										   checkpoint() noexcept ;
	/**
	 * @brief 先行予約前に同runの完全PAGEだけを検索します
	 * @param[in] source 今回のexact起点です
	 * @return 同scope/期限内の共有不変証拠、未取得または停止時はnullです
	 */
	[[nodiscard]] std::shared_ptr<const CollectorRunPageProof> find(
		const CollectorInspectionSource &source) noexcept ;
	/**
	 * @brief 借用証拠の全bindingと当該起点を再確認します
	 * @param[in] proof 借用する私有証拠です
	 * @param[in] source 今回のexact起点です
	 * @return 同じ生存scopeと完全PAGEの場合だけtrueです
	 */
	[[nodiscard]] bool accepts( const CollectorRunPageProof	   &proof,
							   const CollectorInspectionSource &source) noexcept ;
	/**
	 * @brief 同HTTPの完全本文を有限cacheへ保存します
	 * @param[in] source 原起点です
	 * @param[in] raw 実原本文です
	 * @param[in] html 同じ復号本文です
	 * @param[in] observation 同原byteのhash/URL/UTCです
	 * @param[in] transfer 同低位HTTPが発行した完全観測です
	 * @return 所有済み不変証拠。停止/上限/重複/未完時nullです
	 */
	[[nodiscard]] std::shared_ptr<const CollectorRunPageProof> retain(
		const CollectorInspectionSource &source, std::vector<std::byte> raw, std::wstring html,
		CollectorInspectionPageObservation observation, CollectorHttpTransferObservation transfer) ;
	/// 全bindingと一方向の生存状態です
	std::shared_ptr<CollectorRunPageLifetime>				  lifetime_ ;
	/// 同runだけの不変本文です。退避・復活しません
	std::vector<std::shared_ptr<const CollectorRunPageProof>> pages_ ;
	/// 所有raw合計byteです。32MiBを超えません
	std::uint64_t											  rawBytes_{} ;
} ;

/** @brief 実HTTP起点とpayloadを一回scopeに限定する収集adapter
 * @note 初回試行後は再使用不可。導入・日次予約・同意を代行しない
 */
class CollectorInspectionAcquisition final : private IOfficialAcquisitionTransport {
public:
	/**
	 * @brief Cacheなしの実HTTPを作る。構築だけでは通信しない
	 */
	CollectorInspectionAcquisition() ;
	/**
	 * @brief 非通信fixtureの低位HTTP表を所有する
	 * @param[in] transport Native関数を使用しない完全な試験I/O表
	 * @note 通常collector設定から指定しない
	 */
	explicit CollectorInspectionAcquisition( OfficialHttpTransport transport) ;
	/**
	 * @brief 内部scopeを解放する。取得領域はcallerが所有する
	 */
	~CollectorInspectionAcquisition() = default ;
	/**
	 * @brief 定義resolver向けの未認証公開本文を同じ通常HTTPで取得します
	 * @param[in] url 登録済み公開起点またはCatalogの有限endpointです
	 * @param[in] host 同じ定義のexact公開hostです
	 * @param[in] collectorJson 閉model API、固定GooGet索引またはWCHの固定公式APIをJSONで取得する場合true
	 * @param[out] raw 成功時だけ原byteです。取得権限ではありません
	 * @param[out] text 成功時だけ厳密UTF-8復号結果です
	 * @param[out] observation 同じ原HTTPの時刻/hashです
	 * @param[out] transfer 失敗時も実要求/byteを保持します
	 * @param[in] cancellation 所有callerの期限/取消しです
	 * @param[in] allowRedirects 旧形式の同一origin二回までの追随を許す場合trueです
	 * @return 元HTTPのHRESULTです。Cacheや封印proofを復元しません
	 */
	[[nodiscard]] NativeError readDefinitionMetadata(
		std::wstring_view url, std::wstring_view host, bool collectorJson,
		std::vector<std::byte> &raw, std::wstring &text,
		CollectorInspectionPageObservation &observation, CollectorHttpTransferObservation &transfer,
		const HttpCancellationCallback &cancellation, bool allowRedirects = true) ;
	/**
	 * @brief 定義の機種とOSで指定したASUS公式ドライバー一覧を一度読み取ります
	 * @param[in] model 符号化前の元公式機種名です
	 * @param[in] os 元要求に結ぶWindowsクライアントx64の公式選択肢です
	 * @param[out] raw 成功時だけ同じJSON応答の原byteです。失敗時は空です
	 * @param[out] text 成功時だけ厳密UTF-8から復号した原本文です
	 * @param[out] observation 成功したHTTP応答の原時刻・hash・固定URLです
	 * @param[out] transfer 失敗時も実要求数と応答診断を保持します
	 * @param[in] cancellation 同じworkerの期限と取消しです
	 * @return 固定URLから転送なしで全受信した場合は0、拒否はHRESULTです
	 * @note 一覧の照合と本体取得の許可は後段で扱います
	 */
	[[nodiscard]] NativeError readAsusModelDriverZipList(
		std::wstring_view model, AsusModelDriverZipOs os, std::vector<std::byte> &raw,
		std::wstring &text, CollectorInspectionPageObservation &observation,
		CollectorHttpTransferObservation &transfer, const HttpCancellationCallback &cancellation) ;
	/**
	 * @brief 固定GooGet索引を一度だけ取得し、同じ原応答の一意な配布を選びます
	 * @param[in] policy 固定取得元と対象パッケージの定義です
	 * @param[out] selected 成功時の原索引観測と配布値。失敗時は空です
	 * @param[out] transfer 成否を問わず同じHTTPの観測です
	 * @param[in] cancellation 同じworkerの期限と協調停止です
	 * @return 選択成功時0、取得、対象不明、形式、取消しはHRESULTです
	 * @note リダイレクトを認めず、本体の取得や取得権限の発行を行いません
	 */
	[[nodiscard]] NativeError readDefinitionGooGetIndex(
		const CollectorGooGetPolicy &policy, CollectorGooGetSelection &selected,
		CollectorHttpTransferObservation &transfer, const HttpCancellationCallback &cancellation) ;
	/**
	 * @brief 一回取得の使用状態とHTTP境界の二重管理を防ぐため、コピー構築を禁止する
	 */
	CollectorInspectionAcquisition( const CollectorInspectionAcquisition &) = delete ;
	/**
	 * @brief 一回取得の使用状態とHTTP境界を別個体の状態で上書きさせないため、コピー代入を禁止する
	 */
	CollectorInspectionAcquisition &operator=( const CollectorInspectionAcquisition &) = delete ;
	/**
	 * @brief 実起点本文の確認後、一payloadを共通保護sessionへ取得する
	 * @param[in] scanSessionId 同じsessionに固定した0でないID
	 * @param[in] source 手動調査済みの対象定義。成功boolは含めない
	 * @param[in,out] session 初期化済みの有限元取得session
	 * @param[in,out] workspace 同じID・収集scopeの空保護領域
	 * @param[in,out] costReader 実OSまたは試験回線照会
	 * @param[in] cancellation 空または非blocking取消し関数
	 * @param[out] result 共通取得結果。失敗時に旧成功を残さない
	 * @param[in] maximumBytes 今回だけの1～32MiB上限です。既定は従来上限です
	 * @param[in] publishedSha256 空または実byteへ比較する小文字SHA-256です
	 * @param[in] expectedPageContentSha256 空または手動確認の比較digestです。不一致時はpayloadを開始しません
	 * @return 全固定成功0、起点・回線・共通検証拒否のHRESULT
	 * @note 同期COM内で直列に使用し、制限付き／不明回線を自動承認しない
	 */
	[[nodiscard]] NativeError		acquire(
			  ScanSessionId scanSessionId, const CollectorInspectionSource &source,
			  OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
			  IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
			  OfficialAcquisitionResult &result,
			  std::uint64_t				 maximumBytes = COLLECTOR_INSPECTION_MAXIMUM_BYTES,
			  std::wstring_view publishedSha256 = {}, std::wstring_view expectedPageContentSha256 = {}) ;
	/**
	 * @brief 未認証定義候補を同processの実metadataへ再結合して一回取得します
	 * @param[in] scanSessionId 初期化済み元sessionと一致する非零ID
	 * @param[in] definition ローカル定義と未認証選択。成功boolや外部proofを持ちません
	 * @param[in,out] session 元取得と封印issuerを所有するsession
	 * @param[in,out] workspace 同じIDの空保護領域
	 * @param[in,out] costReader 元回線照会
	 * @param[in] cancellation 元runの固定期限/取消し照会
	 * @param[out] result 実取得の元結果。metadata拒否時は取得しません
	 * @param[out] metadata 同じI/Oの実要求数/byte/status
	 * @param[out] confirmed 同取得で確認済み公開metadata。対象集合付きCatalogでは必須。失敗時は空
	 * @param[in] companion nullなら単一取得。非nullなら同じ元CABと異なる元掲載を示す第二定義
	 * @param[out] companionConfirmed 第二の原詳細と配布票の観測。第二定義指定時に必須で、失敗時は空
	 * @return 全固定成功0、入力/HTTP/metadata/取得の元HRESULT
	 * @pre 二つのmetadata出力は別領域です。どちらの定義も同期呼出し中だけ借用します
	 * @note 管理workspaceの所有/待機/予算/同意は外側callerが要求前に検査します
	 */
	[[nodiscard]] NativeError acquireDefinition(
		ScanSessionId scanSessionId, const CollectorDefinitionRequest &definition,
		OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
		IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
		OfficialAcquisitionResult &result, CollectorDefinitionMetadataObservation &metadata,
		CollectorDefinitionPublicMetadata *confirmed		  = nullptr,
		const CollectorDefinitionRequest  *companion		  = nullptr,
		CollectorDefinitionPublicMetadata *companionConfirmed = nullptr) ;
	/**
	 * @brief 同じ実起点GETの成功観測を同期借用します
	 * @return 次の破棄まで有効な原byte観測です。入力JSONから復元しません
	 */
	[[nodiscard]] const CollectorInspectionPageObservation &pageObservation() const noexcept ;
	/**
	 * @brief 同じ実PAGE転送を借用します
	 * @return 共有時も元PAGEの原観測です
	 */
	[[nodiscard]] const CollectorHttpTransferObservation   &pageTransfer() const noexcept ;
	/**
	 * @brief 今回の実payload転送を借用します
	 * @return 未送信・失敗でも実数とUNKNOWNを保持します
	 */
	[[nodiscard]] const CollectorHttpTransferObservation   &payloadTransfer() const noexcept ;
	/**
	 * @brief 同runのPAGEを借用した事実を返します
	 * @return trueなら今回のPAGE増分は0要求/0byteです
	 */
	[[nodiscard]] bool										pageReusedInRun() const noexcept ;
	/**
	 * @brief 同じ実HTTP二段のprivate完了を観測する
	 * @return Private起点確認とpayload保存が両方成功した場合true
	 * @note このboolで封印証拠の再照合を代替しない
	 */
	[[nodiscard]] bool										sourceVerified() const noexcept ;

private:
	friend class OfficialAcquisitionSession ;
	friend class CollectorRegistryJobRunner ;
	friend class CollectorDefinitionNativeStep ;
	/**
	 * @brief 同じ公式一覧で再照合した機種別ZIPを、原期限内に一回だけ封印取得します
	 * @param[in] scanSessionId 初期化済みの元取得sessionと一致する非零IDです
	 * @param[in] live 呼出し中だけ借用する、元行と一致した固定公式一覧の観測です
	 * @param[in] latestObservedAtUtc 共有取得に参加する公式一覧のうち最後に観測したUTC秒です
	 * @param[in] validUntilUtc 参加する元選択のうち最も早い排他的なUTC期限です
	 * @param[in,out] session 元取得証拠を所有する同一workerのsessionです
	 * @param[in,out] workspace 同sessionで初期化した本人専用の空保護領域です
	 * @param[in,out] costReader TokenHQと本体の各送信前に確認する元回線照会です
	 * @param[in] cancellation 同じworkerの固定期限と協調停止を返す非blocking関数です
	 * @param[out] result 公表SHA-256を照合した封印結果です。失敗時も非秘密の元補助HTTP診断を保持します
	 * @return 取得と原期限照合の成功時は0、拒否や取得の失敗時は元HRESULTです
	 * @note 通常収集が行う元一覧と元選択の完全照合後だけ呼び出します。匿名URLは同じ同期取得中だけ所有します
	 */
	[[nodiscard]] NativeError acquireAsusModelDriverZip(
		ScanSessionId scanSessionId, const CollectorAsusModelDriverZipList &live,
		std::chrono::sys_seconds latestObservedAtUtc, std::chrono::sys_seconds validUntilUtc,
		OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
		IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
		OfficialAcquisitionResult &result) ;
	/**
	 * @brief 確認済みのASUS公開元配布を、今回の匿名CDNのexact targetに一回だけ解決します
	 * @param[in] plan 呼出し中だけ借用する、公開機種・元パス・取得用途です
	 * @param[in] cancellation 同じworkerの固定期限と協調停止です
	 * @param[in] checkpoint TokenHQ送信と応答中、解決結果確定の時刻・停止を照合します
	 * @param[in,out] auxiliary 同じPOSTの実要求数、本文量、HTTP状態です。要求の構成に失敗した場合は不変です
	 * @return 解決と有効期限照合が成立すれば0、元HTTPまたは検証のHRESULTです
	 * @pre 呼出し側が公式の元配布と対象用途を照合し、同取得のUTC枠を初期化済みです
	 * @note 成功時だけ期限を短縮し、秘密URLの所有権をこの取得adapterへ移します
	 */
	[[nodiscard]] NativeError resolveDefinitionAsusCdn(
		const OfficialAnonymousCdnPlan &plan, const HttpCancellationCallback &cancellation,
		const std::function<NativeError()> &checkpoint,
		OfficialAuxiliaryHttpObservation   &auxiliary) ;
	/**
	 * @brief 同CDN取得scopeのUTC秒を返します
	 * @return 有効なUTC Unix秒。不正時計は0です
	 */
	[[nodiscard]] std::uint64_t definitionUtcNow() const ;
	/**
	 * @brief 私有三頁形式を元HTTPで再読して通常取得の導線を確認します
	 * @param[in] definition 同一scopeの外部定義と未認証選択です
	 * @param[in] cancellation 同じ取得の期限・取消しです
	 * @param[in,out] metadata 実要求数・本文量・HTTP状態だけを加算します
	 * @param[out] html 照合後の元配布表だけです。失敗は空です
	 * @param[out] confirmed 同一照合が成功した元三頁です。失敗は空です
	 * @return 全照合成功0、拒否又は元HTTPエラーです
	 * @note 私有収集engineを含む場合だけ定義します。取得許可と内容証拠は既処理からだけ発行します
	 */
	[[nodiscard]] NativeError	verifyDefinitionReleaseIndex(
		  const CollectorDefinitionRequest &definition, const HttpCancellationCallback &cancellation,
		  CollectorDefinitionMetadataObservation &metadata, std::wstring &html,
		  std::shared_ptr<const PublicReleaseIndexSelection> &confirmed) ;
	/**
	 * @brief 元scopeの時計と取消しを実send直前に再検査します
	 * @param[in] cancellation 同じworkerの協調停止です
	 * @return 開始可能0、時計後退・期限・取消しの元HRESULTです
	 */
	[[nodiscard]] NativeError definitionCheckpoint(
		const HttpCancellationCallback &cancellation) const ;
	/**
	 * @brief 私有runの実PAGEを確定し、同じ元取得境界で一jobだけ取得します
	 * @param[in] scanSessionId 同じsessionに固定した0でないID
	 * @param[in] source 手動調査済みの対象定義。成功boolは含めない
	 * @param[in,out] session 初期化済みの有限元取得session
	 * @param[in,out] workspace 同じID・収集scopeの空保護領域
	 * @param[in,out] costReader 実OSまたは試験回線照会
	 * @param[in] cancellation 空または非blocking取消し関数
	 * @param[out] result 共通取得結果。失敗時に旧成功を残さない
	 * @param[in] maximumBytes 今回だけの1～32MiB上限です。既定は従来上限です
	 * @param[in] publishedSha256 空または実byteへ比較する小文字SHA-256です
	 * @param[in] expectedPageContentSha256 空または手動確認の比較digestです。不一致時はpayloadを開始しません
	 * @param[in,out] scope 元parentの生存runです。呼出し中だけ借用し、runのcheckpointを検証します
	 * @param[in] proof nullなら元PAGEを取得し、非nullならscope内の完全本文を検証して借用します
	 * @return 全固定成功0、起点・回線・共通検証拒否のHRESULT
	 * @note 同期COM内で直列に使用し、制限付き／不明回線を自動承認しない
	 */
	[[nodiscard]] NativeError acquireWithRunPage(
		ScanSessionId scanSessionId, const CollectorInspectionSource &source,
		OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
		IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
		OfficialAcquisitionResult &result, std::uint64_t maximumBytes,
		std::wstring_view publishedSha256, std::wstring_view expectedPageContentSha256,
		CollectorRunPageScope &scope, const CollectorRunPageProof *proof) ;
	/**
	 * @brief 通常一回取得と私有run取得の共通検証・一回消費を実行します
	 * @param[in] scanSessionId 同じsessionに固定した0でないID
	 * @param[in] source 手動調査済みの対象定義。成功boolは含めない
	 * @param[in,out] session 初期化済みの有限元取得session
	 * @param[in,out] workspace 同じID・収集scopeの空保護領域
	 * @param[in,out] costReader 実OSまたは試験回線照会
	 * @param[in] cancellation 空または非blocking取消し関数
	 * @param[out] result 共通取得結果。失敗時に旧成功を残さない
	 * @param[in] maximumBytes 今回だけの1～32MiB上限です。既定は従来上限です
	 * @param[in] publishedSha256 空または実byteへ比較する小文字SHA-256です
	 * @param[in] expectedPageContentSha256 空または手動確認の比較digestです。不一致時はpayloadを開始しません
	 * @param[in,out] scope nullは通常一回入口でproofもnullです。非nullは呼出し中だけ借用する同runです
	 * @param[in] proof nullなら元PAGEを取得し、非nullならscope内の完全本文を検証して借用します
	 * @return 全固定成功0、起点・回線・共通検証拒否のHRESULT
	 * @note 同期COM内で直列に使用し、制限付き／不明回線を自動承認しない
	 */
	[[nodiscard]] NativeError acquireCore(
		ScanSessionId scanSessionId, const CollectorInspectionSource &source,
		OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
		IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
		OfficialAcquisitionResult &result, std::uint64_t maximumBytes,
		std::wstring_view publishedSha256, std::wstring_view expectedPageContentSha256,
		CollectorRunPageScope *scope, const CollectorRunPageProof *proof) ;
	/**
	 * @brief 同じprivate scopeへ共通sessionの要求を完全一致させる
	 * @param[in] scanSessionId 元取得sessionのID
	 * @param[in] request adapter自身が生成した要求
	 * @return 起点確認後・payload未取得の同じ要求の場合true
	 */
	[[nodiscard]] bool		  matches( ScanSessionId						scanSessionId,
									  const OfficialAcquisitionRequest &request) const noexcept ;
	/**
	 * @brief 公式source policyを使用して一fileを保存する
	 * @param[in] url 登録済み公式payloadの絶対HTTPS URL
	 * @param[in] resourceId Payload用途の組み込みresource ID
	 * @param[in] maximumBytes 受信を許可する有限byte数
	 * @param[in] outputFile 書込み可能な所有外file handle
	 * @param[in] progressCallback 確定済み受信進捗の通知先
	 * @param[in] cancellationCallback 取消し状態を返す非blocking関数
	 * @return 保存と公式取得根拠記録の成功時は0、失敗時はHRESULT bit pattern
	 * @note 起点確認後の同じ一payload要求だけを受理します。元HTTP/保存境界の成功と内容検査成功は区別します
	 */
	[[nodiscard]] NativeError download(
		std::wstring_view url, std::wstring_view resourceId, std::uint64_t maximumBytes,
		HANDLE outputFile, const HttpDownloadProgressCallback &progressCallback,
		const HttpCancellationCallback &cancellationCallback) override ;
	/**
	 * @brief この収集adapterでは委譲grantによる取得を固定拒否します
	 * @param[in] request 使用せず変更しない委譲要求です
	 * @param[in] outputFile 使用せず書き込まない非所有handleです
	 * @param[in] progressCallback 呼び出さない進捗関数です
	 * @param[in] cancellationCallback 呼び出さない取消し関数です
	 * @param[out] destinationEvidence 常に空へ初期化します
	 * @return 常にE_ACCESSDENIEDです
	 * @note HTTP・file書込み・grant消費を行いません。基底interfaceの実取得能力はこのoverrideでは提供しません
	 */
	[[nodiscard]] NativeError downloadDelegated(
		OfficialDelegatedGetRequest &request, HANDLE outputFile,
		const HttpDownloadProgressCallback &progressCallback,
		const HttpCancellationCallback	   &cancellationCallback,
		OfficialPublicDestinationEvidence  &destinationEvidence) override ;
	/**
	 * @brief 指定sessionとresourceに有効な公式取得根拠があるか確認する
	 * @param[in] scanSessionId 照合するscan session ID
	 * @param[in] providerId 照合する組み込みProvider ID
	 * @param[in] resourceId 照合するpayload resource ID
	 * @return 取得根拠ledger全体と指定resourceが有効な場合は`true`
	 * @note 保存済みのused/root/payload状態と元session/provider/resourceの完全一致を読むだけで、追加取得や状態更新を行いません
	 */
	[[nodiscard]] bool hasSourceEvidence( ScanSessionId scanSessionId, std::wstring_view providerId,
										 std::wstring_view resourceId) const noexcept override ;
	/// Cacheなしの同じHTTP client
	OfficialHttpClient http_ ;
	/// 一試行で固定する定義。外部の成功結果を取り込まない
	CollectorInspectionSource		   source_ ;
	/// 同じ実起点GETが所有する観測です。Anchor不一致時も本文取得の事実を保持します
	CollectorInspectionPageObservation pageObservation_ ;
	/// 低位I/Oだけが生成した原PAGE転送です
	CollectorHttpTransferObservation   pageTransfer_ ;
	/// 同jobのpayload転送です。別jobから貸しません
	CollectorHttpTransferObservation   payloadTransfer_ ;
	/// 元完全PAGEを借用した今回の事実です
	bool							   pageReusedInRun_{} ;
	/// 今回の保守jobが固定したpayload容量上限です
	std::uint64_t					   maximumBytes_{} ;
	/// 実二頁で再照合した元EXEの公開長。通常形式では空
	std::optional<std::uint64_t>	   reviewedPayloadBytes_ ;
	/// 実byteと比較する今回の公開hashです。空は未公開です
	std::wstring					   publishedSha256_ ;
	/// 同runの公表SHA-512。旧static取得では空です
	std::wstring					   publishedSha512_ ;
	/// 同じ公式アンカーからの一回転送でだけ許可する公開hostです
	std::wstring					   payloadRedirectHost_ ;
	/// 審査済みZIPでだけ保持する元301の完全転送先です。従来のEXE形式では空です
	std::wstring					   reviewedZipRedirectUrl_ ;
	/// 元canonical URLと同modelへ解決した秘密URL。一回の取得だけで保持します
	SecretOfficialUrl				   definitionCdn_ ;
	/// model取得scopeの原UTC開始秒。0は非CDNです
	std::uint64_t					   definitionIssuedUtc_{} ;
	/// 元token期限と15分枠の小さい方。永続化しません
	std::uint64_t					   definitionDeadlineUtc_{} ;
	/// 同じ元取得session ID。未開始時0
	ScanSessionId					   scanSessionId_{} ;
	/// 初回試行の成否にかかわらずtrue
	bool							   used_{} ;
	/// 実起点の有効anchor確認だけでtrue
	bool							   rootVerified_{} ;
	/// Payload開始前にtrueとし再送を拒否する
	bool							   payloadAttempted_{} ;
	/// 同じ共通HTTPの全保存成功時だけtrue
	bool							   payloadVerified_{} ;
	/// 複数頁で照合した元URLからのredirectを禁止する
	bool							   exactPayloadUrl_{} ;
	/// 同じ収集だけが渡す非所有の共有状態です。従来経路と未指定のときはnullです
	CollectorSharedMediaUse			  *sharedMediaUse_{} ;
} ;
} // namespace drivercrate
