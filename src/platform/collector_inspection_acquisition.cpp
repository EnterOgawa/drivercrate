//------------------------------------------------------------------------------
/**
 * @file collector_inspection_acquisition.cpp
 * @brief 台帳起点の実HTML確認と一回payload取得の共通接続
 * @version 01.47.01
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
 * Ver.01.01.00 Shunji Ogawa  2026/10/23  同原page観測と明示予算・公開hash・確認本文固定を追加
 * Ver.01.02.00 Shunji Ogawa  2026/10/23  実完全PAGEの同run有限共有とjob別再確認を追加
 * Ver.01.02.01 Shunji Ogawa  2026/10/23  重複照会中の停止を未取得へ読み替えない保持条件へ修正
 * Ver.01.03.00 Shunji Ogawa  2026/10/25  原byteと原SHAを維持した限定末尾診断コメント比較を追加
 * Ver.01.04.00 Shunji Ogawa  2026/11/04  定義候補を同native metadataへ結ぶ取得を追加
 * Ver.01.05.00 Shunji Ogawa  2026/11/04  通常resolver・Catalog row/OS・現在EULAの同native照合を追加
 * Ver.01.06.00 Shunji Ogawa  2026/11/05  NVIDIA同APIの原release再照合と規約未対応拒否を追加
 * Ver.01.07.00 Shunji Ogawa  2026/11/05  独立静的規約の原文書・公式リンクと既存同意を共通接続
 * Ver.01.07.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.07.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.08.00 Shunji Ogawa  2026/11/17  Catalogの同update可視詳細版を取得前に再照合
 * Ver.01.09.00 Shunji Ogawa  2026/11/17  同Catalog原detailsの宣言Server版を取得前に再照合
 * Ver.01.10.00 Shunji Ogawa  2026/11/18  厳密Catalog欄と同原URL・SHAへclient最低build観測を結合
 * Ver.01.11.00 Shunji Ogawa  2026/11/19  照合済み詳細proofを保持して通常routeのroot変更を撤去
 * Ver.01.11.01 Shunji Ogawa  2026/11/19  既知hidden VIEWSTATEだけを元上限内の非割当て走査で分離
 * Ver.01.12.00 Shunji Ogawa  2026/11/19  一般Client24H2の26100を期待scope別に結合
 * Ver.01.13.00 Shunji Ogawa  2026/11/19  同じ三頁の取得前照合とredirect禁止を追加
 * Ver.01.14.00 Shunji Ogawa  2026/11/20  同Catalog更新の配布対象Hardware IDを読み取る
 * Ver.01.15.00 Shunji Ogawa  2026/11/20  定義の対象ID集合と同更新の取得前再読を照合
 * Ver.01.16.00 Shunji Ogawa  2026/11/20  同Catalog詳細の原表と原応答を取得観測に保持
 * Ver.01.17.00 Shunji Ogawa  2026/11/20  同Catalog対象の確認後に私有収集の本体取得を続行
 * Ver.01.18.00 Shunji Ogawa  2026/11/20  公開配布対象に結び付く固定PCI検索語を検査
 * Ver.01.19.00 Shunji Ogawa  2026/11/20  Server 2025単独の公式製品欄と元版を取得前に再照合
 * Ver.01.20.00 Shunji Ogawa  2026/11/20  共通公開リンク取得で同じ原hrefの再掲を受理
 * Ver.01.21.00 Shunji Ogawa  2026/11/20  公式の固定PCI検索に末尾のREVを追加
 * Ver.01.22.00 Shunji Ogawa  2026/11/21  Server 21H2の正規製品表記を同GUIDと版の再検査へ追加
 * Ver.01.23.00 Shunji Ogawa  2026/11/22  公式表と収集定義で完全な汎用PnP IDを受理
 * Ver.01.24.00 Shunji Ogawa  2026/11/22  専用Modelsの詳細版と配布票の原応答を本体取得へ結合
 * Ver.01.25.00 Shunji Ogawa  2026/11/22  封印ZIPの規約指定を検査して固定の規約文書を照合
 * Ver.01.26.00 Shunji Ogawa  2026/11/22  対象機器確認を配布表と同じ審査済みZIPに結合
 * Ver.01.27.00 Shunji Ogawa  2026/11/22  版付き公式配布行を本体取得の直前に再選択
 * Ver.01.28.00 Shunji Ogawa  2026/11/22  版付きServerの元配布と機器確認を既存の取得境界へ結合
 * Ver.01.29.00 Shunji Ogawa  2026/11/22  公式ベンダー配布の元審査を完全ID付きServerレコードへ接続
 * Ver.01.30.00 Shunji Ogawa  2026/11/22  同じServer 21H2の公式製品欄にある二用途の併記を照合
 * Ver.01.31.00 Shunji Ogawa  2026/11/23  公式アンカーから同一EXEパスへの一回の転送を適用
 * Ver.01.32.00 Shunji Ogawa  2026/11/23  WiX検査用の元EXEを同じ取得領域へ封印
 * Ver.01.33.00 Shunji Ogawa  2026/11/23  私有版別EXEの元二頁・公開長・媒体型を取得へ結合
 * Ver.01.34.00 Shunji Ogawa  2026/11/23  GooGet取得の元索引再照合と公表SHA-256を封印へ結合
 * Ver.01.35.00 Shunji Ogawa  2026/11/23  静的配布表を同じ本文から再選択して審査済みZIPを封印
 * Ver.01.35.01 Shunji Ogawa  2026/11/24  公開メタデータのWCH固定API用途を契約に明記
 * Ver.01.36.00 Shunji Ogawa  2026/11/24  WCHの初回元観測と再照合を一回の本体取得へ結合
 * Ver.01.37.00 Shunji Ogawa  2026/11/24  私有シリアルZIPの元掲載と一段転送を同じ封印へ結合
 * Ver.01.38.00 Shunji Ogawa  2026/11/24  共有CABの二つの公式掲載を一回の取得と封印へ結合
 * Ver.01.38.01 Shunji Ogawa  2026/11/26  宣言・分岐・反復のコメントの意図を補足
 * Ver.01.39.00 Shunji Ogawa  2026/11/27  掲載確認済みAMD公式ページを同じ直接配布の参照元に使用
 * Ver.01.40.00 Shunji Ogawa  2026/11/27  公式規約一覧と規約全文の実導線を配布物へ結合
 * Ver.01.41.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの公式一覧を型付き収集HTTPへ接続
 * Ver.01.42.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの元行と原期限を一回の封印取得へ結合
 * Ver.01.43.00 Shunji Ogawa  2026/11/29  掲載別検索と明示AMD64を一回の共有CAB取得で再照合
 * Ver.01.44.00 Shunji Ogawa  2026/11/29  二段規約付き初回収集の固定本体と補助転送終端を保持
 * Ver.01.45.00 Shunji Ogawa  2026/12/02  規約文書の未完了転送を元配布ページの完了と分離
 * Ver.01.46.00 Shunji Ogawa  2026/12/02  同じ収集中の検証済み本体を共通取得の出力へ再利用
 * Ver.01.47.00 Shunji Ogawa  2026/12/03  一意なINF名の方式を公式Catalogの可視欄と完全対象へ結合
 * Ver.01.47.01 Shunji Ogawa  2026/12/25  CatalogのWindows 10以降の宣言を同一の製品表記で再確認
 * </pre>
 *
 * @note 同期収集worker専用。公開bool・研究hashで公式取得根拠を復元しない
 * @see docs/adr/0280-collector-scoped-inspection-acquisition.md
 */
//------------------------------------------------------------------------------
#include "platform/collector_inspection_acquisition.h"
#include "platform/asus_catalog_parser.h"
#include "platform/collector_definition_request.h"
#include "platform/common_driver_package.h"
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
#include "platform/collector_shared_media_use.h"
#include "platform/collector_public_release_index.h"
#include "platform/collector_public_version_rows.h"
#include "platform/collector_wch_metadata.h"
#endif
#include "core/index_capacity_limits.h"
#include "platform/nvidia_collector_metadata.h"
#include "core/official_source_policy.h"
#include "platform/official_static_record_parser.h"
#include "platform/official_cdn_token.h"
#include "platform/official_file_verifier.h"
#include "platform/official_download_workspace.h"
#include "platform/official_release_metadata.h"
#include "platform/official_html_terms.h"
#include "platform/official_prepared_acquisition.h"
#include "platform/official_inf_metadata_extraction.h"
#include "platform/official_mapped_file.h"
#include "platform/official_zip.h"
#include "platform/signed_index_acquisition_descriptor_internal.h"
#include "platform/signed_index_json_internal.h"
#include "platform/server_index_scope.h"
#include "platform/client_min_build_scope.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <new>
#include <regex>
#include <set>
#include <type_traits>
#include <utility>
#include <wincrypt.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>

namespace drivercrate {

/** @brief 私有scopeだけが作る全bindingと一方向の失効状態です */
struct CollectorRunPageLifetime {
	/// 元parentの固定run識別子です
	std::wstring										   runId ;
	/// 将来callerが検証して固定する元native leaseです
	std::uint64_t										   parentLease{} ;
	/// 将来callerが監督する元child identityです
	std::uint64_t										   childProcess{} ;
	/// 元runの全固定入力hashを順序付きで保持します
	std::vector<std::wstring>							   inputHashes ;
	/// 元runの固定plan hashです
	std::wstring										   planHash ;
	/// 延長しない単調期限です
	std::chrono::steady_clock::time_point				   deadline ;
	/// 停止したchild等の親照会です
	HttpCancellationCallback							   cancellation ;
	/// 空は実時計、非空は専用fixture時計です
	std::function<std::chrono::steady_clock::time_point()> now ;
	/// 最後の確認単調時刻です。時計後退を拒否します
	std::chrono::steady_clock::time_point				   lastNow{} ;
	/// 一度falseになれば再開しない元scopeの生存です
	bool												   active{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 実HTTPの完全本文だけを不変所有へ移します
 * @param[in] lifetime 元runの生存と全bindingです
 * @param[in] source 元exact起点です。payload/grantは保存しません
 * @param[in] raw 同HTTPの原byteです
 * @param[in] html 同原byteから厳密復号した本文です
 * @param[in] observation 同原byte/hash/最終URL/UTCです
 * @param[in] transfer 同低位I/Oが発行したCOMPLETEです
 */
//------------------------------------------------------------------------------
CollectorRunPageProof::CollectorRunPageProof(
	const std::shared_ptr<CollectorRunPageLifetime> &lifetime,
	const CollectorInspectionSource &source, std::vector<std::byte> raw, std::wstring html,
	CollectorInspectionPageObservation observation, CollectorHttpTransferObservation transfer)
	: lifetime_( lifetime), rootUrl_( source.rootUrl), rootHost_( source.rootHost),
	  raw_( std::move( raw)), html_( std::move( html)), observation_( std::move( observation)),
	  transfer_( std::move( transfer))
{
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
CollectorRunPageScope::CollectorRunPageScope(
	std::wstring runId, std::uint64_t parentLease, std::uint64_t childProcess,
	std::vector<std::wstring> inputHashes, std::wstring planHash,
	std::chrono::steady_clock::time_point deadline, HttpCancellationCallback cancellation,
	std::function<std::chrono::steady_clock::time_point()> now)
	: lifetime_( std::make_shared<CollectorRunPageLifetime>())
{
	// 全結合値を同じ私有lifetimeへ一度だけ所有させます
	lifetime_->runId		= std::move( runId) ;
	lifetime_->parentLease	= parentLease ;
	lifetime_->childProcess = childProcess ;
	lifetime_->inputHashes	= std::move( inputHashes) ;
	lifetime_->planHash		= std::move( planHash) ;
	lifetime_->deadline		= deadline ;
	lifetime_->cancellation = std::move( cancellation) ;
	lifetime_->now			= std::move( now) ;
	// Hash群の要素は順序付きで固定し、欠損した入力を暗黙補完しません
	const auto hashValid = []( std::wstring_view hash) {
		return hash.size() == 64U &&
			   hash.find_first_not_of( L"0123456789abcdef") == std::wstring_view::npos ;
	} ;
	lifetime_->active = !lifetime_->runId.empty() && lifetime_->runId.size() <= 128U &&
						parentLease != 0U && childProcess != 0U &&
						!lifetime_->inputHashes.empty() && lifetime_->inputHashes.size() <= 32U &&
						hashValid( lifetime_->planHash) &&
						std::ranges::all_of( lifetime_->inputHashes, hashValid) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 残る借用を失効し、所有本文を解放します
 */
//------------------------------------------------------------------------------
CollectorRunPageScope::~CollectorRunPageScope()
{
	finish() ;
}

//------------------------------------------------------------------------------
/**
 * @brief 終了後の借用を永久拒否し、cacheを破棄します
 */
//------------------------------------------------------------------------------
void CollectorRunPageScope::finish() noexcept
{
	lifetime_->active = false ;
	pages_.clear() ;
	rawBytes_ = 0U ;
}

//------------------------------------------------------------------------------
/**
 * @brief 生存・単調時計・取消しを同じrunへ確認します
 * @return 継続時true、停止時は全proofを失効してfalseです
 */
//------------------------------------------------------------------------------
bool CollectorRunPageScope::checkpoint() noexcept
{
	try {
		const auto now =
			lifetime_->now ? lifetime_->now() : std::chrono::steady_clock::now() ;	// 元単調時計です
		// 終了・期限・子停止・時計後退はいずれも同runの全借用を失効します
		if( !lifetime_->active || now < lifetime_->lastNow || now >= lifetime_->deadline ||
		   (lifetime_->cancellation && lifetime_->cancellation())) {
			finish() ;
			return false ;
		}

		lifetime_->lastNow = now ;
		return true ;
	} catch( ...) {
		// 取消し/時計の障害を生存証明へ変えません
		finish() ;
		return false ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 先行予約前に同runの完全PAGEだけを検索します
 * @param[in] source 今回のexact起点です
 * @return 同scope/期限内の共有不変証拠、未取得または停止時はnullです
 */
//------------------------------------------------------------------------------
std::shared_ptr<const CollectorRunPageProof> CollectorRunPageScope::find(
	const CollectorInspectionSource &source) noexcept
{
	// 停止後に保存済み本文から新しい権限を作りません
	if( !checkpoint()) {
		return {} ;
	}

	// 同じrunの有限集合からexact起点だけを検索します
	for( const auto &page : pages_) {
		// Payloadの一致や別jobの成功はcache keyへ使いません
		if( page->rootUrl_ == source.rootUrl && page->rootHost_ == source.rootHost) {
			return page ;
		}
	}

	return {} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 借用証拠の全bindingと当該起点を再確認します
 * @param[in] proof 借用する私有証拠です
 * @param[in] source 今回のexact起点です
 * @return 同じ生存scopeと完全PAGEの場合だけtrueです
 */
//------------------------------------------------------------------------------
bool CollectorRunPageScope::accepts( const CollectorRunPageProof		&proof,
									const CollectorInspectionSource &source) noexcept
{
	return checkpoint() && proof.lifetime_.lock() == lifetime_ &&
		   proof.rootUrl_ == source.rootUrl && proof.rootHost_ == source.rootHost &&
		   proof.transfer_.completion() == CollectorHttpTransferCompletion::COMPLETE &&
		   std::ranges::any_of( pages_, [&proof]( const auto &page) { return page.get() == &proof ; }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同HTTPの完全本文を有限cacheへ保存します
 * @param[in] source 原起点です
 * @param[in] raw 実原本文です
 * @param[in] html 同じ復号本文です
 * @param[in] observation 同原byteのhash/URL/UTCです
 * @param[in] transfer 同低位HTTPが発行した完全観測です
 * @return 所有済み不変証拠。停止/上限/重複/未完時nullです
 */
//------------------------------------------------------------------------------
std::shared_ptr<const CollectorRunPageProof> CollectorRunPageScope::retain(
	const CollectorInspectionSource &source, std::vector<std::byte> raw, std::wstring html,
	CollectorInspectionPageObservation observation, CollectorHttpTransferObservation transfer)
{
	constexpr std::uint64_t MAX_RAW_BYTES = 32ULL * 1024ULL * 1024ULL ;	// 同runの保有限度です
	// 同実HTTP完全終端と有限容量だけを保持し、過大集合を一部だけ保存しません
	if( !checkpoint() || pages_.size() >= 32U || raw.empty() || raw.size() > 2U * 1024U * 1024U ||
	   raw.size() > MAX_RAW_BYTES - rawBytes_ || html.empty() || observation.httpStatus != 200U ||
	   observation.bodyBytes != raw.size() || observation.bodySha256.size() != 64U ||
	   transfer.stage() != CollectorHttpTransferStage::PAGE ||
	   transfer.completion() != CollectorHttpTransferCompletion::COMPLETE ||
	   transfer.bodyBytesRead() != raw.size() ||
	   std::ranges::any_of( pages_, [&source]( const auto &page) {
		   return page->rootUrl_ == source.rootUrl && page->rootHost_ == source.rootHost ;
	   })) {
		return {} ;
	}

	const auto proof = std::make_shared<const CollectorRunPageProof>(
		CollectorRunPageProof( lifetime_, source, std::move( raw), std::move( html),
							  // 同run不変所有です
							  std::move( observation), std::move( transfer))) ;
	pages_.push_back( proof) ;
	rawBytes_ += proof->raw_.size() ;
	return proof ;
}

namespace {
//------------------------------------------------------------------------------
/**
 * @brief URLとhrefの有限な未解釈文字を確認する
 * @param[in] value 台帳のURLまたはhref
 * @param[in] maximum 文字数上限
 * @return 空・制御・認証query・entity・fragment等がない場合true
 */
//------------------------------------------------------------------------------
bool plainInspectionValue( std::wstring_view value, std::size_t maximum)
{
	return !value.empty() && value.size() <= maximum &&
		   value.find_first_of( L"?#@<>&\"'\\") == std::wstring_view::npos &&
		   value.find( L"..") == std::wstring_view::npos &&
		   std::ranges::none_of(
			   value, []( wchar_t character) { return character <= L' ' || character == L'\x7f' ; }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Exact hostだけの小文字ASCII集合を確認する
 * @param[in] host 台帳host
 * @return Suffix・大文字・制御・IP literalを含まないDNS形の場合true
 */
//------------------------------------------------------------------------------
bool exactInspectionHost( std::wstring_view host)
{
	return host.size() <= 253U && host.find( L'.') != std::wstring_view::npos &&
		   !host.starts_with( L'.') && !host.ends_with( L'.') &&
		   std::ranges::all_of( host, []( wchar_t character) {
			   return (character >= L'a' && character <= L'z') ||
					  (character >= L'0' && character <= L'9') || character == L'-' ||
					  character == L'.' ;
		   }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 定義hrefを起点URLから有限な文字列規則で解決する
 * @param[in] source 事前文字検査済みの定義
 * @return 絶対href、root相対、page相対だけの解決値
 * @note Dot segment・query・entity・scheme相対の補完は行わない
 */
//------------------------------------------------------------------------------
std::wstring resolvedInspectionHref( const CollectorInspectionSource &source)
{
	// 明示絶対HTTPSを別schemeへ補完しない
	if( source.href.starts_with( L"https://")) {
		return source.href ;
	}

	// Root相対は同じ起点originだけへ解決する
	if( source.href.starts_with( L"/")) {
		return L"https://" + source.rootHost + source.href ;
	}

	return source.rootUrl.substr( 0U, source.rootUrl.rfind( L'/') + 1U) + source.href ;
}
//------------------------------------------------------------------------------
/**
 * @brief 対象href markerが別属性の引用符内でないことを確認する
 * @param[in] tag 引用符終端を確認した原anchor開始tag
 * @param[in] marker 空白とhrefの正確な属性token
 * @return 引用符外の一意属性だけならtrue
 */
//------------------------------------------------------------------------------
bool inspectionMarkerIsAttribute( std::wstring_view tag, std::wstring_view marker)
{
	wchar_t		quote{} ;	// 0は属性値外
	std::size_t matches{} ;	// 属性値内の偽markerを数えない
	// 有限tag全体を走査し、属性tokenの文脈を確認する
	for( std::size_t index = 0U; index < tag.size(); ++index) {
		// Markerが属性値の外にある時だけ有効とする
		if( quote == 0U && tag.substr( index).starts_with( marker)) {
			++matches ;
		}

		// 同じ引用符だけが属性値を閉じる
		if( quote != 0U && tag[index] == quote) {
			quote = 0U ;
		}
		// 別引用符の開始は属性値外だけで認める
		else if( quote == 0U && (tag[index] == L'"' || tag[index] == L'\'')) {
			quote = tag[index] ;
		}
	}

	return quote == 0U && matches == 1U ;
}
} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 定義のexact URLとhref解決を非通信で照合する
 * @param[in] source 保守担当の一record定義
 * @return 有限・exact host・href解決が一致する場合true。公式性の認定ではない
 */
//------------------------------------------------------------------------------
bool validateCollectorInspectionSource( const CollectorInspectionSource &source)
{
	const std::array<std::wstring_view, 1U> rootHosts{source.rootHost} ;		// Exact起点host
	const std::array<std::wstring_view, 1U> payloadHosts{source.payloadHost} ;	// Record限定委譲先
	return exactInspectionHost( source.rootHost) && exactInspectionHost( source.payloadHost) &&
		   plainInspectionValue( source.rootUrl, 8192U) &&
		   plainInspectionValue( source.payloadUrl, 8192U) &&
		   plainInspectionValue( source.href, 480U) && !source.href.starts_with( L"//") &&
		   source.rootUrl.starts_with( L"https://" + source.rootHost + L"/") &&
		   source.payloadUrl.starts_with( L"https://" + source.payloadHost + L"/") &&
		   validateOfficialHttpsUrl( source.rootUrl, rootHosts) == 0 &&
		   validateOfficialHttpsUrl( source.payloadUrl, payloadHosts) == 0 &&
		   resolvedInspectionHref( source) == source.payloadUrl ;
}

namespace {
//------------------------------------------------------------------------------
/**
 * @brief 同じ有限HTML走査で有効な対象anchorまたは実末尾終了tagを確認します
 * @param[in] html 原文字順を維持した本文です
 * @param[in] href 空でない場合は対象anchor、空の場合は末尾終了tagを検査します
 * @param[in] allowRepeatedHref trueは独立した有効anchorに同じ原hrefの再掲を認めます
 * @return 完全な有限走査と当該条件が成立する場合trueです
 * @note Comment・属性文字列・非表示要素内の偽tagを根拠にしません
 */
//------------------------------------------------------------------------------
bool inspectCollectorHtml( std::wstring_view html, std::wstring_view href,
						  const bool allowRepeatedHref = false)
{
	// 台帳の不正形・過大／NUL本文を走査前に拒否する
	if( html.empty() || html.size() > 2U * 1024U * 1024U ||
	   html.find( L'\0') != std::wstring_view::npos) {
		return false ;
	}

	std::wstring lower( html) ;	// TagのASCII caseだけを走査用に統一する
	// 原属性値はhtmlから読み、大小文字を勝手に変換しない
	for( auto &character : lower) {
		// Tag比較用のASCII大文字だけを小文字へ揃える
		if( character >= L'A' && character <= L'Z') {
			character = static_cast<wchar_t>( character - L'A' + L'a') ;
		}
	}

	const std::wstring marker = L" href=\"" + std::wstring( href) + L"\"" ;	// 対象の原属性
	std::size_t		   offset{} ;											// 最後に処理したtag末尾。最大8192tagで終了する
	std::size_t		   tagCount{} ;											// Commentを含む有限走査数
	bool			   matched{} ;											// 検査済みの原hrefが見つかった場合trueです
	bool			   terminal{} ;											// 実tagとして確認した固定末尾だけでtrueです
	// 全開始tagを走査し、対象anchorまたは末尾位置を確認します
	while( (offset = lower.find( L'<', offset)) != std::wstring::npos) {
		// 過大tag集合を一部分だけ検査して成功にしない
		if( ++tagCount > 8192U) {
			return false ;
		}

		// Comment内markupを配布根拠にしない
		if( lower.compare( offset, 4U, L"<!--") == 0) {
			const auto end = lower.find( L"-->", offset + 4U) ;	// Commentの有限終端
			// 未終端comment以降を有効HTMLとみなさない
			if( end == std::wstring::npos) {
				return false ;
			}

			offset = end + 3U ;
			continue ;
		}

		std::size_t end = offset + 1U ;	// 引用符内の偽tagを読み飛ばす有限走査
		wchar_t		quote{} ;			// 0は属性値外、単／二重引用符を独立に扱う
		// 最大4096文字で引用符外のtag終端まで進める
		for( ; end < lower.size() && end - offset <= 4096U; ++end) {
			const wchar_t character = lower[end] ;	// 現在tagの文字
			// 同じ引用符だけが属性値を閉じる
			if( quote != 0U && character == quote) {
				quote = 0U ;
			}
			// 別引用符の開始を属性値外だけで認める
			else if( quote == 0U && (character == L'\"' || character == L'\'')) {
				quote = character ;
			}
			// 引用符外の終端だけをtag末尾とする
			else if( quote == 0U && character == L'>') {
				break ;
			}
		}

		// 未終端・過大tagは別parserへfallbackしない
		if( end >= lower.size() || end - offset > 4096U) {
			return false ;
		}

		const auto	 tag = std::wstring_view( lower).substr( offset, end - offset + 1U) ;	// Tagだけ
		std::wstring suppressed ;															// 非実行・非表示要素の開始だけで設定する
		// Script等の開始tagは大小文字以外を推測補正しない
		for( const auto name :
			{L"script", L"style", L"template", L"noscript", L"textarea", L"iframe", L"xmp",
			 L"title", L"plaintext", L"noembed", L"noframes", L"svg", L"math"}) {
			const std::wstring prefix = L"<" + std::wstring( name) ;	// 要素境界を確認するprefix
			// 別名要素を同じ非表示要素と誤認しない
			if( tag.starts_with( prefix) && tag.size() > prefix.size() &&
			   std::wstring_view( L">/ \t\n\r\f").find( tag[prefix.size()]) !=
				   std::wstring_view::npos) {
				suppressed = name ;
				break ;
			}
		}

		// 非表示内容内の偽anchorや引用符をtag走査へ戻さない
		if( !suppressed.empty()) {
			const auto close = lower.find( L"</" + suppressed + L">", end + 1U) ;	// 有限close
			// 未終端またはnested templateを独自に推測しない
			if( close == std::wstring::npos || (href.empty() && suppressed == L"plaintext") ||
			   ((suppressed == L"template" || suppressed == L"svg" || suppressed == L"math") &&
				lower.find( L"<" + suppressed, end + 1U) < close)) {
				return false ;
			}

			offset = close + suppressed.size() + 3U ;
			continue ;
		}

		// 元HTML終端と同じ位置の実body終了tagだけを比較境界にします
		if( href.empty() && html.ends_with( L"</body>\n</html>") && offset + 15U == html.size() &&
		   tag == L"</body>") {
			terminal = true ;
		}

		// 直前bodyと連続する実html終了tagを必要とします
		if( href.empty() && offset + 7U == html.size() && tag == L"</html>") {
			return terminal ;
		}

		// 有効anchorだけを属性parserへ渡す。終了tag・他要素は根拠にしない
		if( !href.empty() && suppressed.empty() &&
		   (tag.starts_with( L"<a ") || tag.starts_with( L"<a\n"))) {
			std::wstring actualHref ;											// 同じtagの原属性値です
			const auto	 original = html.substr( offset, end - offset + 1U) ;	// Case未変更の原tag
			// 同じ原hrefの一意属性だけを配布根拠にする
			if( tag.find( L"href") != std::wstring_view::npos &&
			   tag.find( L"href", tag.find( L"href") + 4U) == std::wstring_view::npos &&
			   inspectionMarkerIsAttribute( original, marker) &&
			   extractUniqueOfficialHtmlAttribute( original, marker, L"href", 480U, actualHref) &&
			   actualHref == href) {
				// 旧取得経路では同じ原hrefも一件に限ります
				if( matched && !allowRepeatedHref) {
					return false ;
				}

				matched = true ;
			}
		}

		offset = end + 1U ;
	}

	return !href.empty() && matched ;
}
} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 静的HTMLの有効な一意anchorを確認する
 * @param[in] html 実本文またはfixture。最大2 Mi UTF-16 code unit
 * @param[in] source 非通信検査を通る対象定義
 * @return 対象hrefが一意な有効anchorである場合true。権限は発行しない
 * @note Comment・script・style・template・noscript内を根拠にしない
 */
//------------------------------------------------------------------------------
bool verifyCollectorInspectionLink( std::wstring_view html, const CollectorInspectionSource &source)
{
	return validateCollectorInspectionSource( source) && inspectCollectorHtml( html, source.href) ;
}

namespace {
//------------------------------------------------------------------------------
/**
 * @brief Catalog HTML比較用のASCII文字だけを小文字へ揃えます
 * @param[in] value 同期中だけ借用する有限文字列です
 * @return 元の非ASCII文字を維持した所有文字列です
 */
//------------------------------------------------------------------------------
std::wstring catalogDetailLower( std::wstring_view value)
{
	std::wstring result( value) ;	// 原値から独立した比較専用文字列です
	// ASCII大文字だけを変更し、原HTMLや版literalは書き換えません
	for( auto &character : result) {
		// HTML名のASCII caseだけを同じ比較へ結びます
		if( character >= L'A' && character <= L'Z') {
			character = static_cast<wchar_t>( character - L'A' + L'a') ;
		}
	}

	return result ;
}
//------------------------------------------------------------------------------
/**
 * @brief HTMLのASCII表示空白を判定します
 * @param[in] value 一文字です
 * @return 限定したHTML空白ならtrueです
 */
//------------------------------------------------------------------------------
bool catalogDetailSpace( wchar_t value)
{
	return std::wstring_view{L" \t\r\n\f"}.find( value) != std::wstring_view::npos ;
}
//------------------------------------------------------------------------------
/**
 * @brief Catalogの公開GUIDを区切り位置まで検査します
 * @param[in] value ASCII caseを揃えた借用GUIDです
 * @return 36文字の正確なGUID文法だけtrueです
 */
//------------------------------------------------------------------------------
bool catalogDetailGuid( std::wstring_view value)
{
	// 省略GUIDや余分な本文を別updateとして補正しません
	if( value.size() != 36U) {
		return false ;
	}

	// 全位置を確認し、別の区切り位置や非hex文字を拒否します
	for( std::size_t index = 0U; index < value.size(); ++index) {
		const bool separator =
			// 固定位置です
			index == 8U || index == 13U || index == 18U || index == 23U ;
		// GUIDの四区切りと32桁をそれぞれ原文法へ照合します
		if( separator ? value[index] != L'-'
					 : (std::wstring_view{L"0123456789abcdef"}.find( value[index]) ==
						std::wstring_view::npos)) {
			return false ;
		}
	}

	return true ;
}
/** @brief 一つの引用符終端済みHTML tagの非権限観測です */
struct CatalogDetailTag {
	/// ASCII caseを揃えた要素名です
	std::wstring name ;
	/// 重複属性を拒否した原id値です
	std::wstring id ;
	/// 終了tagだけtrueです
	bool		 closing{} ;
	/// 自己終端tagだけtrueです
	bool		 selfClosing{} ;
	/// 明示hidden/非表示style/classのある要素です
	bool		 hidden{} ;
	/// 正規の初期非表示Package Detailsタブです
	bool		 inactivePackageTab{} ;
} ;
//------------------------------------------------------------------------------
/**
 * @brief 一つの有限tagの名前と属性を引用符境界に従って読みます
 * @param[in] raw 引用符外の山括弧で終端した最大4096文字のtagです
 * @param[out] result 成功時の所有観測です。失敗時は利用できません
 * @return 正常な属性集合だけtrueです。重複属性や不完全値は拒否します
 */
//------------------------------------------------------------------------------
bool readCatalogDetailTag( std::wstring_view raw, CatalogDetailTag &result)
{
	result		   = {} ;
	std::size_t at = 1U ;	// 開始山括弧の次だけから読みます
	// 終了tagを属性付き開始tagとして解釈しません
	if( at < raw.size() && raw[at] == L'/') {
		result.closing = true ;
		++at ;
	}

	const auto nameStart = at ;	// 要素名を原tag内で借用する開始です
	// HTMLの有限なASCII要素名だけを読みます
	while( at + 1U < raw.size() && !catalogDetailSpace( raw[at]) && raw[at] != L'/' &&
		  raw[at] != L'>') {
		++at ;
	}

	result.name = catalogDetailLower( raw.substr( nameStart, at - nameStart)) ;
	// 空の要素や宣言を通常のspanへ見立てません
	if( result.name.empty() ||
	   result.name.find_first_not_of( L"abcdefghijklmnopqrstuvwxyz0123456789:-") !=
		   std::wstring::npos) {
		return false ;
	}

	std::map<std::wstring, std::wstring> attributes ;	// 一つのtagだけの有限属性集合です
	// 引用符の内側を別属性や別tagとして採用しません
	while( at + 1U < raw.size()) {
		// 属性間のASCII空白だけを読み飛ばします
		while( at + 1U < raw.size() && catalogDetailSpace( raw[at])) {
			++at ;
		}

		// 自己終端slash以降へ別属性を許可しません
		if( at + 1U < raw.size() && raw[at] == L'/') {
			result.selfClosing = true ;
			++at ;
			// slashと山括弧の間の空白だけを許可します
			while( at + 1U < raw.size() && catalogDetailSpace( raw[at])) {
				++at ;
			}

			return at + 1U == raw.size() && !result.closing ;
		}

		// 終了山括弧まで到達すれば属性走査を終えます
		if( at + 1U == raw.size()) {
			break ;
		}

		// 終了tagに属性を付けた不完全markupを拒否します
		if( result.closing) {
			return false ;
		}

		const auto start = at ;	// 現属性名の開始だけです
		// 引用符や等号を属性名の内部へ取り込みません
		while( at + 1U < raw.size() && !catalogDetailSpace( raw[at]) && raw[at] != L'=' &&
			  raw[at] != L'/' && raw[at] != L'>') {
			++at ;
		}

		const auto key = catalogDetailLower( raw.substr( start, at - start)) ;	// 同tagの属性名です
		// 空名や過大集合から可視性を推測しません
		if( key.empty() ||
		   key.find_first_not_of( L"abcdefghijklmnopqrstuvwxyz0123456789_:-") !=
			   std::wstring::npos ||
		   attributes.size() >= 128U) {
			return false ;
		}

		// 等号の前後にある表示空白だけを読み飛ばします
		while( at + 1U < raw.size() && catalogDetailSpace( raw[at])) {
			++at ;
		}

		std::wstring value ;	// boolean属性は空値のままです
		// 値のある属性だけ引用符又は空白終端を読みます
		if( at + 1U < raw.size() && raw[at] == L'=') {
			++at ;
			// 値直前の表示空白だけを飛ばします
			while( at + 1U < raw.size() && catalogDetailSpace( raw[at])) {
				++at ;
			}

			// 空の等号を別属性の値で救済しません
			if( at + 1U >= raw.size()) {
				return false ;
			}

			const wchar_t quote =
				// 同じ引用符だけを閉じます
				raw[at] == L'\'' || raw[at] == L'"' ? raw[at++] : 0 ;
			const auto valueStart = at ;	// 原値を大小変更せず保持します
			// 一つのtag内で値の終端まで進みます
			while( at + 1U < raw.size() &&
				  (quote ? raw[at] != quote : !catalogDetailSpace( raw[at]))) {
				++at ;
			}

			value.assign( raw.substr( valueStart, at - valueStart)) ;
			// 引用符なしの山括弧終端と引用符ありの完全終端を区別します
			if( quote) {
				// 閉じない引用符から属性を合成しません
				if( at + 1U >= raw.size() || raw[at] != quote) {
					return false ;
				}

				++at ;
			}
		}

		// idを含む重複属性を先頭優先で採用しません
		if( !attributes.emplace( key, value).second) {
			return false ;
		}
	}

	result.id	  = attributes.contains( L"id") ? catalogDetailLower( attributes.at( L"id")) : L"" ;
	result.hidden = attributes.contains( L"hidden") ||
					(attributes.contains( L"aria-hidden") &&
					 catalogDetailLower( attributes.at( L"aria-hidden")) == L"true") ;
	// 明示された非表示styleを親からも継承します
	if( attributes.contains( L"style")) {
		auto style = catalogDetailLower( attributes.at( L"style")) ;	// 比較専用styleです
		std::erase_if( style,
					  []( wchar_t c) { return catalogDetailSpace( c) ; }) ;	// 表示空白だけ除きます
		result.inactivePackageTab = result.id == L"packagebox" && attributes.size() == 2U &&
									(style == L"display:none" || style == L"display:none;") ;
		result.hidden = result.hidden || style.find( L"display:none") != std::wstring::npos ||
						style.find( L"visibility:hidden") != std::wstring::npos ||
						style.find( L"visibility:collapse") != std::wstring::npos ;
	}

	// 明示的なhidden classの要素も可視spanの根拠にしません
	if( attributes.contains( L"class")) {
		auto classes =
			// 既知の非表示classだけを比較します
			catalogDetailLower( attributes.at( L"class")) ;
		// class tokenの区切りだけを表示空白へ揃えます
		for( auto &character : classes) {
			// HTMLの改行やtabを別のclass名へ接続しません
			if( catalogDetailSpace( character)) {
				character = L' ' ;
			}
		}

		classes		  = L" " + classes + L" " ;
		result.hidden = result.hidden || classes.find( L" hidden ") != std::wstring::npos ||
						classes.find( L" visually-hidden ") != std::wstring::npos ;
	}

	return true ;
}
//------------------------------------------------------------------------------
/**
 * @brief 正確な既知hidden入力だけを元body内で非割当て走査します
 * @param[in] html 元の有限本文です。値を所有又は復号しません
 * @param[in] start 一般walkerが見つけた開始山括弧の位置です
 * @return 正規入力なら終端直後の位置、それ以外は0です
 * @note 呼出側は製品/arch owner外だけに限定します。一般tag上限を変更しません
 */
//------------------------------------------------------------------------------
std::size_t catalogHiddenViewstateEnd( std::wstring_view html, const std::size_t start) noexcept
{
	constexpr std::wstring_view prefix =
		L"<input type=\"hidden\" name=\"__VIEWSTATE\" id=\"__VIEWSTATE\" value=\"" ;	// 元既知形だけです
	constexpr std::wstring_view suffix = L"\" />" ;										// 追加属性を許しません
	// 元body上限外や違う開始形を一般tagから救済しません
	if( html.size() > 2U * 1024U * 1024U || start > html.size() ||
	   !html.substr( start).starts_with( prefix)) {
		return 0U ;
	}

	const auto beginning = start + prefix.size() ;	// 参照位置だけです
	auto	   at		 = beginning ;				// 値bufferを作りません
	unsigned   padding{} ;							// 末尾の最大二文字だけです
	// ASCII Base64字句を元bodyの終端まで有限に確認します
	for( ; at < html.size() && html[at] != L'"'; ++at) {
		const auto c = html[at] ;	// 一文字だけを借用します
		// paddingは末尾二個までに限ります
		if( c == L'=') {
			// 三個以上を正規値と見なしません
			if( ++padding > 2U) {
				return 0U ;
			}
		} else {
			// padding後の通常文字や非ASCII/markupを拒否します
			if( padding || !((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') ||
							(c >= L'0' && c <= L'9') || c == L'+' || c == L'/')) {
				return 0U ;
			}
		}
	}

	const auto length = at - beginning ;	// 非空の四文字単位だけです
	// 引用符と正規終端を含め、欠損/追加属性を補完しません
	if( length == 0U || length % 4U != 0U || !html.substr( at).starts_with( suffix)) {
		return 0U ;
	}

	return at + suffix.size() ;
}
//------------------------------------------------------------------------------
/**
 * @brief 配布対象の完全Hardware IDに共通する文字と区切りを検査する
 * @param[in] id 既にHTML表示用の変換を終えた一件のID
 * @return 有限の列挙子付きIDまたは先頭アスタリスク付きの完全汎用IDであればtrue
 */
//------------------------------------------------------------------------------
bool validCatalogHardwareId( std::wstring_view id) noexcept
{
	// 先頭アスタリスクは汎用PnP IDの一部として保持し、文字列全体で比較する
	if( id.starts_with( L'*')) {
		return id.size() > 1U && id.size() <= 200U &&
			   id.find_first_not_of(
				   L"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz", 1U) ==
				   id.npos ;
	}

	const auto separator = id.find( L'\\') ;	// 列挙子とIDの境界
	return id.size() <= 200U && separator != id.npos && separator != 0U &&
		   separator + 1U < id.size() && id.find( L'\\', separator + 1U) == id.npos &&
		   std::ranges::all_of( id, []( wchar_t c) {
			   return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') ||
					  (c >= L'0' && c <= L'9') ||
					  std::wstring_view{L"\\&_.-"}.find( c) != std::wstring_view::npos ;
		   }) ;
}
//------------------------------------------------------------------------------
/**
 * @brief Catalogの配布対象表から同表の直接の行だけを読み取る
 * @param[in] html 元ページの借用本文
 * @param[in] lower 元本文に対応するASCII小文字の比較用本文
 * @param[in,out] at 表の本文開始位置、成功時は表の終端タグ直後
 * @param[out] hardwareIds 成功時は元順の完全Hardware ID、失敗時は利用不可
 * @return 一意な非空の完全IDを持つ表だけtrue
 * @throws std::bad_alloc 元IDまたは比較集合の割当て失敗
 */
//------------------------------------------------------------------------------
bool readCatalogHardwareRows( std::wstring_view html, std::wstring_view lower, std::size_t &at,
							 std::vector<std::wstring> &hardwareIds)
{
	std::set<std::wstring>		seen ;					// Caseだけを揃えた重複検査用の値
	constexpr std::wstring_view SPACE = L" \t\r\n\f" ;	// 表の表示空白
	// 空白を挟んだ直下行だけを順に読む
	while( (at = html.find_first_not_of( SPACE, at)) != html.npos) {
		// 行が一件もない表は対象の根拠にしない
		if( lower.substr( at).starts_with( L"</div>")) {
			at += 6U ;
			return !hardwareIds.empty() ;
		}

		const auto		 end = html.find( L'>', at) ;	// 固定の行タグにだけ使う有限終端
		CatalogDetailTag row ;							// サイトが出力した行の開始タグ
		// 非表示や別の所有欄を通常行として扱わない
		if( html[at] != L'<' || end == html.npos || end - at > 4096U ||
		   !readCatalogDetailTag( html.substr( at, end - at + 1U), row) || row.hidden ||
		   row.closing || row.selfClosing || row.name != L"div" || !row.id.empty() ||
		   hardwareIds.size() >= index_capacity::RECORD_IDS) {
			return false ;
		}

		const auto close = html.find( L'<', end + 1U) ;	// 子要素の追加は採用しない
		// IDの直後に同じ行の終端を要求する
		if( close == html.npos || !lower.substr( close).starts_with( L"</div>")) {
			return false ;
		}

		const auto text	 = html.substr( end + 1U, close - end - 1U) ;	// 元行のplain text
		const auto first = text.find_first_not_of( SPACE) ;				// IDの前の表示空白だけを除く
		// 空行を捨てて残りの行だけで成功にしない
		if( first == text.npos) {
			return false ;
		}

		// 表示空白を除いた元行のID部分を借りる
		const auto literal = text.substr( first, text.find_last_not_of( SPACE) - first + 1U) ;
		// 実体参照の最大長でも復号前に上限を適用する
		if( literal.size() > 200U * 5U) {
			return false ;
		}

		std::wstring id ;	// HTMLのamp表記を戻した元caseのID
		// 元文字を変換できる範囲だけに限る
		for( std::size_t i = 0U; i < literal.size(); ++i) {
			// 現在の元文字だけを検査する
			const auto character = literal[i] ;
			// 区切り以外の原文字を共通の完全ID検査へ渡す
			if( character != L'&') {
				id += character ;
				continue ;
			}

			// Catalogの区切り表記だけを一度復号する
			if( !literal.substr( i).starts_with( L"&amp;")) {
				return false ;
			}

			id += L'&' ;
			i += 4U ;
		}

		// 元表に載った完全IDを重複なく保持する
		if( !validCatalogHardwareId( id) || !seen.insert( catalogDetailLower( id)).second) {
			return false ;
		}

		hardwareIds.push_back( std::move( id)) ;
		at = close + 6U ;
	}

	return false ;
}

/** @brief 詳細HTML走査で元祖先と非表示の境界を保持する */
struct CatalogDetailAncestor {
	/// この階層の原タグ
	CatalogDetailTag tag ;
	/// 親も含む非表示状態
	bool			 hidden{} ;
	/// 同列のラベルと表を結ぶ本文中の元位置
	std::size_t		 offset{} ;
} ;
//------------------------------------------------------------------------------
/**
 * @brief 二つのCatalog spanをcomment/非表示要素/属性文字列から分離して読みます
 * @param[in] html NULなしの上限内原HTMLです
 * @param[in] expectedId 小文字化し文法確認した元GUIDです
 * @param[out] version 成功時の元版literalです。失敗時は利用できません
 * @param[out] products 非NULLなら可視productsDivの直下label後のplain textです。失敗時は利用できません
 * @param[out] architecture productsと同時に指定するarchDivのplain textです。NULL二件は従来版だけを読みます
 * @param[out] hardwareIds 非nullの場合は同更新の正規Package Details表から読む完全Hardware ID
 * @param[out] reportedSize 非nullなら同更新の可視サイズ欄。省略時は空、失敗時は利用できません
 * @return 同GUIDの可視span二件がそれぞれ一意ならtrueです
 */
//------------------------------------------------------------------------------
bool readCatalogDetailFields( std::wstring_view html, std::wstring_view expectedId,
							 std::wstring &version, std::wstring *products = nullptr,
							 std::wstring			   *architecture = nullptr,
							 std::vector<std::wstring> *hardwareIds	 = nullptr,
							 std::wstring			   *reportedSize = nullptr)
{
	const auto lower = catalogDetailLower( html) ;					// 原位置と対応する比較文字列です
	std::vector<CatalogDetailAncestor> parents ;					// 各祖先の原タグと継承済み非表示
	std::size_t						   hardwareLabel = html.npos ;	// 正規ラベルが属する元親の位置
	std::size_t						   hardwareTabs{} ;				// 表の外にある同名タブも重複拒否する
	std::size_t						   hardwarePanels{} ;			// 表の外にある同名パネルも重複拒否する
	std::size_t hardwareTabDepth{} ;								// タブ内の閉じタグは正規の構造で対応させる
	std::size_t at{} ;												// 最大8192tagの有限走査位置です
	std::size_t count{} ;											// commentを含む走査分母です
	std::size_t ids{} ;												// 可視なUpdateID spanの数です
	std::size_t versions{} ;										// 可視なversion spanの数です
	const bool	scoped =
		products != nullptr && architecture != nullptr ;	// 新しい二欄だけのopt-inです
	std::array<std::size_t, 2U> owners{} ;					// hidden/重複ownerも一つに丸めません
	std::size_t					activeOwner = 2U ;			// 0 products、1 arch、2は欄の外です
	std::size_t					ownerDepth{} ;				// labelが直下であることを要求します
	std::size_t					ownerContent{} ;			// owner直後の表示空白だけを許可します
	std::size_t					viewstateOwnerDepth{} ;		// 旧版readerでもowner内の例外を防ぎます
	// 原tagの引用符境界を維持し、有限本文全体を確認します
	while( (at = lower.find( L'<', at)) != std::wstring::npos) {
		// 上限後の未検査本文を残して成功にしません
		if( ++count > 8192U) {
			return false ;
		}

		// comment内の疑似spanは値の出所にしません
		if( lower.compare( at, 4U, L"<!--") == 0) {
			const auto close = lower.find( L"-->", at + 4U) ;	// 同commentの有限終端です
			// 未終端commentは後段の文字列探索へ渡しません
			if( close == std::wstring::npos) {
				return false ;
			}

			at = close + 3U ;
			continue ;
		}

		// 可視ownerの外にある正確なhidden入力だけを値として使わず飛ばします
		if( viewstateOwnerDepth == 0U) {
			const auto hiddenEnd = catalogHiddenViewstateEnd( html, at) ;	// 非割当ての元位置です
			// 一般tagや不正形は元4096走査へ戻します
			if( hiddenEnd != 0U) {
				at = hiddenEnd ;
				continue ;
			}
		}

		std::size_t end = at + 1U ;	// 原tag終端の走査です
		wchar_t		quote{} ;		// 0は属性値外です
		// 最大4096文字で引用符外の山括弧まで進みます
		for( ; end < html.size() && end - at <= 4096U; ++end) {
			// 開始した引用符だけが現在値を閉じます
			if( quote && html[end] == quote) {
				quote = 0 ;
			}
			// 属性値外でだけ引用符の開始を認めます
			else if( !quote && (html[end] == L'\'' || html[end] == L'"')) {
				quote = html[end] ;
			}
			// 引用符内の山括弧をtag終端にしません
			else if( !quote && html[end] == L'>') {
				break ;
			}
		}

		// 不完全tag又は過大tagを推測補正しません
		if( end >= html.size() || end - at > 4096U) {
			return false ;
		}

		const auto raw = html.substr( at, end - at + 1U) ;	// 原属性値を維持する借用tagです
		// HTML宣言はspanや可視性を作りません
		if( lower.compare( at, 9U, L"<!doctype") == 0) {
			at = end + 1U ;
			continue ;
		}

		CatalogDetailTag tag ;	// 一tagだけの所有観測です
		// 不正属性を別の値で救済しません
		if( !readCatalogDetailTag( raw, tag)) {
			return false ;
		}

		// 祖先終了までの非表示を維持し、未知の終了tagから親を生成しません
		if( tag.closing) {
			// 対象タブの閉じ方を確認する
			if( hardwareTabDepth != 0U) {
				// 閉じ忘れた親を黙って補わない
				if( parents.empty() || parents.back().tag.name != tag.name) {
					return false ;
				}

				// 同じタブが明示的に閉じたことを記録する
				if( parents.size() == hardwareTabDepth) {
					hardwareTabDepth = 0U ;
				}
			}

			// 同名の開始tagまでだけ祖先を戻します
			for( std::size_t n = parents.size(); n > 0U; --n) {
				// 対応する親より外の状態を変更しません
				if( parents[n - 1U].tag.name == tag.name) {
					parents.resize( n - 1U) ;
					break ;
				}
			}

			// owner終端まで既知hidden入力の例外を再開しません
			if( viewstateOwnerDepth && parents.size() < viewstateOwnerDepth) {
				viewstateOwnerDepth = 0U ;
			}

			at = end + 1U ;
			// label未観測でownerが閉じた場合、その欄は空のまま拒否へ残します
			if( scoped && activeOwner < 2U && parents.size() < ownerDepth) {
				activeOwner = 2U ;
			}

			continue ;
		}

		const auto empty =
			std::wstring_view{
				L" area base br col embed hr img input link meta param source track wbr "}
				.find( L" " + tag.name + L" ") != std::wstring_view::npos ;	// HTML void要素です
		// HTMLの非void自己終端を閉要素と誤認せず、外国要素の正当な空形だけを分離します
		if( tag.selfClosing && !empty && tag.name != L"svg" && tag.name != L"math") {
			return false ;
		}

		const auto suppressed =
			std::wstring_view{
				L" script style template noscript textarea iframe xmp title plaintext noembed noframes svg math "}
				.find( L" " + tag.name + L" ") !=
			std::wstring_view::npos ;	// 非表示本文の固定種別です
		// 非表示要素内をHTMLや数値版として再解釈しません
		if( suppressed && !tag.selfClosing) {
			// owned欄の直下はlabel/plainだけで、hidden子要素を飛ばして成功させません
			if( scoped && activeOwner < 2U) {
				return false ;
			}

			const auto close = lower.find( L"</" + tag.name + L">", end + 1U) ;	// 同要素の原終端です
			// 不完全又はnested templateを独自補正しません
			if( close == std::wstring::npos ||
			   ((tag.name == L"template" || tag.name == L"svg" || tag.name == L"math") &&
				lower.find( L"<" + tag.name, end + 1U) < close)) {
				return false ;
			}

			at = close + tag.name.size() + 3U ;
			continue ;
		}

		const bool hidden =
			tag.hidden || (!parents.empty() && parents.back().hidden) ;	// 明示非表示を継承します
		// 対象IDを要求した呼出しだけで表を読む
		if( hardwareIds != nullptr) {
			// 初期非表示タブの開始位置を記録する
			if( tag.id == L"packagebox") {
				// 別の位置にある同名タブも重複とする
				if( ++hardwareTabs != 1U || !tag.inactivePackageTab || tag.name != L"div") {
					return false ;
				}

				hardwareTabDepth = parents.size() + 1U ;
			}

			// 外側の同名パネルも曖昧とする
			if( tag.id == L"scopedviewhandler_driverpackage" && ++hardwarePanels != 1U) {
				return false ;
			}

			const bool label = tag.id == L"scopedviewhandler_labelsupportedhwids" ;	// 元タブの見出し
			// 元の見出しと表の開始タグだけを読む
			if( label || tag.id == L"driverhwids") {
				const auto depth = parents.size() ;	// タブ・パネル・表共通親の深さ
				// 正規タブ以外の非表示や別階層を拒否する
				if( depth < 3U || (depth > 3U && parents[depth - 4U].hidden) ||
				   !parents[depth - 3U].tag.inactivePackageTab ||
				   parents[depth - 3U].tag.name != L"div" ||
				   parents[depth - 2U].tag.id != L"scopedviewhandler_driverpackage" ||
				   parents[depth - 2U].tag.name != L"div" || parents[depth - 2U].tag.hidden ||
				   parents.back().tag.name != L"div" || parents.back().tag.hidden || tag.hidden ||
				   tag.selfClosing) {
					return false ;
				}

				at = end + 1U ;
				// 同じ親にある後続の表へ見出しを結ぶ
				if( label) {
					const auto close = html.find( L'<', at) ;	// 元のplain labelだけを読む
					// 別の見出しや追加markupを採用しない
					if( hardwareLabel != html.npos || tag.name != L"span" || close == html.npos ||
					   !lower.substr( close).starts_with( L"</span>") ||
					   lower.substr( at, close - at) != L"supported hardware ids") {
						return false ;
					}

					hardwareLabel = parents.back().offset ;
					at			  = close + 7U ;
				}
				// 元見出しに対応しない表は対象の根拠にしない
				else if( !hardwareIds->empty() || hardwareLabel != parents.back().offset ||
						tag.name != L"div" ||
						!readCatalogHardwareRows( html, lower, at, *hardwareIds)) {
					return false ;
				}

				continue ;
			}
		}

		// owner名の祖先は旧版readerでも記憶し、内側の過大入力を救済しません
		if( viewstateOwnerDepth == 0U && !tag.selfClosing &&
		   (tag.id == L"productsdiv" || tag.id == L"archdiv")) {
			viewstateOwnerDepth = parents.size() + 1U ;
		}

		// 新scopeのownerを既有限walkerの正確な属性/祖先可視性で固定します
		if( scoped && (tag.id == L"productsdiv" || tag.id == L"archdiv")) {
			const auto index = tag.id == L"productsdiv" ? 0U : 1U ;	// 正確なownerだけです
			// data-id/引用内idはtag.idへ入らず、重複/hidden/異型/入れ子は拒否します
			if( ++owners[index] != 1U || hidden || tag.name != L"div" || tag.selfClosing ||
			   activeOwner < 2U) {
				return false ;
			}

			activeOwner	 = index ;
			ownerDepth	 = parents.size() + 1U ;
			ownerContent = end + 1U ;
		}
		// ownerの次は正規label span一件とplain text/同div終端だけです
		else if( scoped && activeOwner < 2U) {
			const auto expected =
				activeOwner == 0U
					? L"scopedviewhandler_labelsupportedproducts_separator"
					: L"scopedviewhandler_labelarchitecture_separator" ;	// 原label idです
			// 可視性/直下/属性名を確認し、不正labelの内容を他欄へ借りません
			if( hidden || tag.id != expected || tag.name != L"span" || tag.selfClosing ||
			   parents.size() != ownerDepth ||
			   !std::ranges::all_of( html.substr( ownerContent, at - ownerContent),
									catalogDetailSpace)) {
				return false ;
			}

			const auto close = lower.find( L'<', end + 1U) ;	// label本文にmarkupを許しません
			// 完全なlabel終端以外は推測補正しません
			if( close == lower.npos || lower.compare( close, 7U, L"</span>") != 0) {
				return false ;
			}

			auto label =
				// 原可視labelだけです
				catalogDetailLower( html.substr( end + 1U, close - end - 1U)) ;
			const auto first = label.find_first_not_of( L" \t\r\n\f") ;	// 外側表示空白だけです
			// 空/別文言のlabelをowner名だけで採用しません
			if( first == label.npos ||
			   label.substr( first, label.find_last_not_of( L" \t\r\n\f") - first + 1U) !=
				   (activeOwner == 0U ? L"supported products:" : L"architecture:")) {
				return false ;
			}

			const auto beginning = close + 7U ;						// label直後の原plain textです
			const auto ending	 = lower.find( L'<', beginning) ;	// 最初の次tagだけです
			// 未知markup/追加span/hidden値をstrip-tagsで救済しません
			if( ending == lower.npos || lower.compare( ending, 6U, L"</div>") != 0) {
				return false ;
			}

			(activeOwner == 0U ? *products : *architecture)
				.assign( html.substr( beginning, ending - beginning)) ;
			activeOwner = 2U ;
			at			= ending ;
			continue ;
		}

		const bool idField		= tag.id == L"scopedviewhandler_updateid" ;	// ID専用の原spanです
		const bool versionField = tag.id == L"scopedviewhandler_version" ;	// 版専用の原spanです
		// サイズ欄の取得を要求された場合に、選択した可視HTML要素を他の欄から区別します
		const bool sizeField = reportedSize != nullptr && tag.id == L"scopedviewhandler_size" ;
		// 元のサイズを使う場合だけ対応する可視spanを読み、重複は補正しません
		// 他のmarkupや非表示値を正式な公開spanへ昇格させません
		if( !hidden && (idField || versionField || sizeField)) {
			const auto close = lower.find( L'<', end + 1U) ;	// 値に子markupを許しません
			// span以外や子markup・自己終端を値として採用しません
			if( tag.name != L"span" || tag.selfClosing || close == std::wstring::npos ||
			   lower.compare( close, 7U, L"</span>") != 0) {
				return false ;
			}

			auto value =
				// 同原spanだけのliteralです
				std::wstring( html.substr( end + 1U, close - end - 1U)) ;
			const auto first = value.find_first_not_of( L" \t\r\n\f") ;	// 表示空白だけ除きます
			// 空のspanを本文中の他数値で埋めません
			if( first == std::wstring::npos) {
				return false ;
			}

			value = value.substr( first, value.find_last_not_of( L" \t\r\n\f") - first + 1U) ;
			// GUIDと版の独立した一意性を保持します
			if( idField) {
				// 同値の重複も曖昧として拒否します
				if( ++ids != 1U || catalogDetailLower( value) != expectedId) {
					return false ;
				}
			}
			// 元の詳細版は一掲載につき一度だけ取得します
			else if( versionField) {
				// 版spanも別の同名欄から選別しません
				if( ++versions != 1U) {
					return false ;
				}

				version = std::move( value) ;
			} else {
				// 曖昧なサイズ欄のどれかを本体の長さへ流用しません
				if( !reportedSize->empty()) {
					return false ;
				}

				*reportedSize = std::move( value) ;
			}

			at = close + 7U ;
			continue ;
		}

		// Void以外の祖先だけを有限depthへ保存します
		if( !empty && !tag.selfClosing) {
			// 過大depthから可視性を推測しません
			if( parents.size() >= 128U) {
				return false ;
			}

			parents.push_back( {std::move( tag), hidden, at}) ;
		}

		at = end + 1U ;
	}

	return ids == 1U && versions == 1U &&
		   (hardwareIds == nullptr || (!hardwareIds->empty() && hardwareTabDepth == 0U)) &&
		   (!scoped ||
			(owners[0] == 1U && owners[1] == 1U && !products->empty() && !architecture->empty())) ;
}
} // namespace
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
bool catalogHasWindows10AndLater( std::wstring_view products)
{
	// 製品名と継承宣言の間は既知のリリース名だけとし、各区切りを空白16文字以内に制限する
	static const std::wregex label{
		LR"(\bwindows\s{1,16}10(?:,?\s{1,16}(?:(?:fall\s{1,16})?creators\s{1,16}update|)"
		LR"(anniversary\s{1,16}update|vibranium|version\s{1,16}(?:[0-9]{4}|[0-9]{2}h[12])))?)"
		LR"(\s{1,16}and\s{1,16}later\b)"} ;
	return std::regex_search( catalogDetailLower( products), label) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同GUIDの厳密Catalog walkerで可視の製品欄とアーキテクチャ欄を確認する
 * @param[in] html 最大2MiB文字/NULなしの原detailsです
 * @param[in] expectedUpdateId 同通常候補の正確な原GUIDです
 * @param[in] minimumBuild 同targetが宣言する26100又は26200です
 * @return 元GUID・版・可視欄と、通常Clientの二表記及び単独AMD64が成立する場合true
 * @throws std::bad_alloc 原比較textの割当て失敗です
 * @throws std::regex_error 固定比較式の処理失敗です
 * @note 同HTTPのraw/hash・配布tupleとcallerが結び、通信や成功DTOを生成しません
 */
//------------------------------------------------------------------------------
bool catalogHasClientMinimumBuild( std::wstring_view html, std::wstring_view expectedUpdateId,
								  const std::uint32_t minimumBuild)
{
	const auto id = catalogDetailLower( expectedUpdateId) ;	// 同要求の比較用だけです
	// 元有限HTML/GUID以外を新scopeへ推測しません
	if( !catalogDetailGuid( id) || html.empty() || html.size() > 2U * 1024U * 1024U ||
	   html.find( L'\0') != html.npos) {
		return false ;
	}

	std::wstring version ;		// 旧版/IDの原一意性も要求します
	std::wstring products ;		// 可視ownerだけの原plain textです
	std::wstring architecture ;	// 同updateの原architectureです
	return readCatalogDetailFields( html, id, version, &products, &architecture) &&
		   clientMinimumBuildFieldsMatch( products, architecture, minimumBuild) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同じCatalog更新の可視Architectureと製品欄から指定Server向け配布の版を読む
 * @param[in] html 2 Mi UTF-16 code unit以内の元詳細本文です
 * @param[in] expectedUpdateId 同じ詳細の要求に結び付いた更新GUIDです
 * @param[in] release 単独で宣言されたWindows Serverのリリース
 * @return 一意な元GUID・版、単独AMD64と正確な製品欄が成立した場合の正規四要素版です
 * @pre この表記を使う収集定義は同じWindows Serverの単独対象
 * @throws std::bad_alloc 比較用の文字列を確保できません
 * @throws std::regex_error 固定比較式を処理できません
 * @note 24H2のClient Sは同欄に共存できる。詳細のバージョンは端末適用性を表さない
 */
//------------------------------------------------------------------------------
std::optional<std::wstring> readCollectorCatalogServerProductVersion(
	std::wstring_view html, std::wstring_view expectedUpdateId, ServerIndexRelease release)
{
	const auto id = catalogDetailLower( expectedUpdateId) ;	// 元要求との比較用GUIDです
	// 正規表記を持つServerのリリースと同じ更新の有限な本文だけを読む
	if( (release != ServerIndexRelease::WINDOWS_SERVER_2022 &&
		release != ServerIndexRelease::WINDOWS_SERVER_2025) ||
	   !catalogDetailGuid( id) || html.empty() || html.size() > 2U * 1024U * 1024U ||
	   html.find( L'\0') != html.npos) {
		return std::nullopt ;
	}

	std::wstring version, products, architecture ;	// 同じ更新の可視欄だけを保持します
	std::wstring normalized ;						// 元版から取り出した正規四要素版です
	// 同一更新の可視欄を読み取ってから版を比較する
	if( !readCatalogDetailFields( html, id, version, &products, &architecture) ||
	   !normalizeCollectorCatalogDetailVersion( version, normalized)) {
		return std::nullopt ;
	}

	// Server 2022の製品欄は同じ対象の通常配布と更新配布を併記できる
	if( release == ServerIndexRelease::WINDOWS_SERVER_2022) {
		const std::wstring servicing =
			L"windows - server, version 21h2 and later, servicing drivers" ;	// 元明細の通常配布
		const std::wstring upgrade =
			L"windows - server, version 21h2 and later, upgrade & servicing drivers" ;	// 同じ対象の更新配布
		return catalogDetailProductFieldsMatch(
				   products, architecture,
				   {servicing, servicing + L", " + upgrade, upgrade + L", " + servicing})
				   ? std::optional<std::wstring>{std::move( normalized)}
				   : std::nullopt ;
	}

	// 既存のServer 2025の別名と同時期のClient Sだけの組合せ
	const std::wstring server2025 =
		L"windows - server, version 24h2 and later, upgrade & servicing drivers" ;
	// 既存の24H2明細でServer 2025の欄と共存できる唯一のClient製品
	const std::wstring clientS =
		L"windows 11 client s, version 24h2 and later, upgrade & servicing drivers" ;
	// 別のリリースへ24H2の表記を引き継がない
	if( release == ServerIndexRelease::WINDOWS_SERVER_2025 &&
	   catalogDetailProductFieldsMatch(
		   products, architecture,
		   {server2025, server2025 + L", " + clientS, clientS + L", " + server2025})) {
		return normalized ;
	}

	return std::nullopt ;
}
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
NativeError readCollectorCatalogSupportedHardwareIds(
	std::wstring_view html, std::wstring_view expectedUpdateId,
	std::vector<std::wstring> &hardwareIds) noexcept
{
	hardwareIds.clear() ;
	try {
		const auto id = catalogDetailLower( expectedUpdateId) ;	// 同じ更新だけを比較する
		// 同じ更新のGUIDと本文の上限を走査前に確認する
		if( !catalogDetailGuid( id) || html.empty() || html.size() > 2U * 1024U * 1024U ||
		   html.find( L'\0') != html.npos) {
			return E_INVALIDARG ;
		}

		std::wstring			  version ;		// 同更新の詳細版も既パーサーで確かめる
		std::wstring			  normalized ;	// 数値版の正規化確認専用
		std::vector<std::wstring> observed ;	// 比較がすべて成立してから出力する
		// 同更新の完全版と正規の対象表がそろった場合だけ返す
		if( !readCatalogDetailFields( html, id, version, nullptr, nullptr, &observed) ||
		   !normalizeCollectorCatalogDetailVersion( version, normalized)) {
			return E_INVALIDARG ;
		}

		hardwareIds = std::move( observed) ;
		return 0 ;
	} catch( const std::bad_alloc &) {
		return E_OUTOFMEMORY ;
	} catch( ...) {
		return E_INVALIDARG ;
	}
}
//------------------------------------------------------------------------------
/**
 * @brief 公式Catalog CABの一意なINF名を指定する定義を検証する
 * @param[in] target 読取り中だけ借用する元定義
 * @param[in] hasRequiredCatalogHardwareIds 元定義に検証済みの非空の公式対象集合がある場合true
 * @return 明示した名前選択方式が成立した場合true。指定のない従来型はfalse
 * @throws winrt::hresult_error 未知の指定又は選択方式と定義の条件が一致しない場合
 * @note 通信やCABの読取りは行わない
 */
//------------------------------------------------------------------------------
bool usesUniqueCollectorCabinetInfName( const winrt::Windows::Data::Json::JsonObject &target,
									   const bool hasRequiredCatalogHardwareIds)
{
	using winrt::Windows::Data::Json::JsonArray ;
	using winrt::Windows::Data::Json::JsonObject ;
	const auto content	 = target.GetNamedObject( L"content", JsonObject{}) ;	// 元の内容形式
	const auto selectors = content.GetNamedArray( L"selectors", JsonArray{}) ;	// 元の選択集合
	bool	   hasMatch	 = false ;												// 明示した方式を見つけた場合true
	// 明示した方式を一件見つけた時点で共通条件の検査へ進む
	for( const auto &selector : selectors) {
		// この選択を含む集合全体について、方式固有の入力条件を確認する
		if( selector.GetObject().HasKey( COLLECTOR_INF_SELECTOR_MATCH_KEY)) {
			hasMatch = true ;
			break ;
		}
	}

	// 既存の完全相対位置を名前による選択へ暗黙に変更しない
	if( !hasMatch) {
		return false ;
	}

	const auto discovery = target.GetNamedObject( L"discovery") ;	// 元の配布元と対象条件
	// 一つの外側CABと検証できる一つの公式対象集合に限定する
	if( selectors.Size() != 1U || content.GetNamedString( L"format") != L"CABINET" ||
	   content.HasKey( COLLECTOR_MODELS_ASSESSMENT_KEY) || discovery.HasKey( L"catalogRoles") ||
	   discovery.GetNamedString( L"kind") != L"CATALOG_SEARCH_V1" ||
	   discovery.GetNamedString( L"architecture") != L"X64" || !hasRequiredCatalogHardwareIds) {
		throw winrt::hresult_invalid_argument{} ;
	}

	const auto selector = selectors.GetObjectAt( 0U) ;					// 明示した唯一の選択
	const auto name		= selector.GetNamedString( L"infIdentity") ;	// 元のINF名
	// 未知の方式や別の内包位置を補完しない
	if( selector.Size() != 3U ||
	   selector.GetNamedString( COLLECTOR_INF_SELECTOR_MATCH_KEY) != L"UNIQUE_CAB_INF_NAME" ||
	   !selector.GetNamedString( L"nestedArchiveIdentity").empty() ||
	   !validCollectorCabinetInfName( {name.data(), name.size()})) {
		throw winrt::hresult_invalid_argument{} ;
	}

	return true ;
}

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
std::vector<std::wstring> readRequiredCollectorCatalogHardwareIds(
	const winrt::Windows::Data::Json::JsonObject &discovery)
{
	constexpr std::wstring_view KEY	   = L"requiredCatalogHardwareIds" ;			// 定義だけに置く対象集合
	const auto				queryValue = discovery.GetNamedString( L"query", L"") ;	// 元定義の検索語
	const std::wstring_view query{queryValue.data(),
								  // 元の文字数を保持する検索語
								  queryValue.size()} ;
	const bool pciQuery = query.find( L'\\') != query.npos ;	// 完全IDの専用規則が必要な検索語
	// 省略した既存定義では照合条件を追加しない
	if( !discovery.HasKey( KEY)) {
		// 公開対象の宣言がない検索語にはバックスラッシュを許可しない
		if( pciQuery) {
			throw winrt::hresult_invalid_argument{} ;
		}

		return {} ;
	}

	const auto values = discovery.GetNamedArray( KEY) ;	// 別型やnullを省略として扱わない
	// Catalog形式以外と明示した空集合では選択を始めない
	if( discovery.GetNamedString( L"kind") != L"CATALOG_SEARCH_V1" || values.Size() == 0U ||
	   values.Size() > index_capacity::RECORD_IDS) {
		throw winrt::hresult_invalid_argument{} ;
	}

	std::vector<std::wstring> ids ;	// 元JSONを書き換えない比較用の所有集合
	ids.reserve( values.Size()) ;
	// 配布表と同じ完全IDの文法を各行に適用する
	for( const auto &entry : values) {
		const auto id = entry.GetString() ;	// 型と元文字列をそのまま確認する
		// 部分IDや別型を除外して残りだけを受理しない
		if( !validCatalogHardwareId( id)) {
			throw winrt::hresult_invalid_argument{} ;
		}

		ids.push_back( catalogDetailLower( id)) ;
	}

	std::ranges::sort( ids) ;
	// 大小文字だけが異なる重複も定義の誤りとして拒否する
	if( std::ranges::adjacent_find( ids) != ids.end()) {
		throw winrt::hresult_invalid_argument{} ;
	}

	// 公開対象と完全一致する固定PCI ID一件だけを検索に使用する
	if( pciQuery) {
		// SUBSYSとREVの両方を持つ公式PCI Hardware IDの最大長です
		constexpr std::wstring_view longest = LR"(pci\ven_0000&dev_0000&subsys_00000000&rev_00)" ;
		// 上限外や別起点の検索を文法照合へ渡しません
		if( query.size() > longest.size() ||
		   discovery.GetNamedString( L"origin") != L"https://www.catalog.update.microsoft.com/") {
			throw winrt::hresult_invalid_argument{} ;
		}

		// REVは末尾の16進2桁だけを受理します
		static const std::wregex syntax{
			LR"(pci\\ven_[0-9a-f]{4}&dev_[0-9a-f]{4}(&subsys_[0-9a-f]{8})?(&rev_[0-9a-f]{2})?)"} ;
		const auto lowerQuery = catalogDetailLower( query) ;	// ASCIIの大小だけを揃えた比較用検索語
		// 完全形式と宣言対象の両方を照合し、元定義を変更しない
		if( !std::regex_match( lowerQuery, syntax) || !std::ranges::binary_search( ids, lowerQuery)) {
			throw winrt::hresult_invalid_argument{} ;
		}
	}

	return ids ;
}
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
NativeError verifyCollectorCatalogHardwareIds( std::wstring_view				   html,
											  std::wstring_view				   expectedUpdateId,
											  const std::vector<std::wstring> &requiredIds,
											  std::vector<std::wstring>		  *originalIds) noexcept
try {
	std::vector<std::wstring> observed ;	// 元詳細だけから生成する完全ID
	const auto				  error = readCollectorCatalogSupportedHardwareIds(
		   html, expectedUpdateId, observed) ;	// 元detailsを直接読んだ結果
	// 欠損・不正な表を別集合の正常な観測に変換しない
	if( error != 0) {
		return error ;
	}

	auto compared = originalIds == nullptr ? std::move( observed) : observed ;	// 集合比較専用のID
	std::ranges::transform( compared, compared.begin(), catalogDetailLower) ;
	std::ranges::sort( compared) ;
	// 元の順序と大小文字は検査成立時に返す
	if( compared != requiredIds) {
		return HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
	}

	// 元の表記は出力先を指定した取得だけに返す
	if( originalIds != nullptr) {
		*originalIds = std::move( observed) ;
	}

	return 0 ;
} catch( const std::bad_alloc &) {
	return E_OUTOFMEMORY ;
} catch( ...) {
	return E_INVALIDARG ;
}

//------------------------------------------------------------------------------
/**
 * @brief Catalog詳細の四要素ASCII版を補完せず数値字句だけ正規化します
 * @param[in] literal 借用する最大23文字の四要素版です。各要素は16bitで全ゼロを拒否します
 * @param[out] normalized 成功時の所有四要素版です。失敗時は空です
 * @return 完全な非ゼロ四要素版だけtrueです。取得や内容検査の権限は発行しません
 * @note 同期・非通信・再入可能で、例外を外へ出しません
 */
//------------------------------------------------------------------------------
bool normalizeCollectorCatalogDetailVersion( std::wstring_view literal,
											std::wstring	 &normalized) noexcept
{
	try {
		const std::wstring source( literal) ;	// 出力とのaliasでも原literalを保持します
		normalized.clear() ;
		// 完全四要素以外を上限検査前に切り詰めません
		if( source.empty() || source.size() > 23U) {
			return false ;
		}

		std::wstring result ;		// 全四要素の成立前は公開しません
		std::size_t	 at{} ;			// まだ消費していない原位置です
		bool		 nonzero{} ;	// 全ゼロは未知として拒否します
		// 四つの明示要素だけを最大五桁ずつ読みます
		for( unsigned index = 0U; index < 4U; ++index) {
			unsigned part{} ;	// 五桁の上限内だけで計算します
			unsigned digits{} ;	// 空要素と六桁を拒否します
			// ASCII十進数の最大五桁だけを消費します
			while( at < source.size() && source[at] >= L'0' && source[at] <= L'9') {
				// 計算前に桁数を抑え、overflowする入力を拒否します
				if( ++digits > 5U) {
					return false ;
				}

				part = part * 10U + static_cast<unsigned>( source[at++] - L'0') ;
			}

			// 各要素の原区切りと16bit上限を確定します
			if( digits == 0U || part > 65535U ||
			   (index < 3U ? at >= source.size() || source[at++] != L'.' : at != source.size())) {
				return false ;
			}

			nonzero = nonzero || part != 0U ;
			// 原要素数を変更せず四つの数値字句だけを連結します
			if( index != 0U) {
				result += L'.' ;
			}

			result += std::to_wstring( part) ;
		}

		// 完全版の全ゼロを正当なdriver版へしません
		if( !nonzero) {
			return false ;
		}

		normalized = std::move( result) ;
		return true ;
	} catch( ...) {
		normalized.clear() ;
		return false ;
	}
}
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
NativeError readCollectorCatalogDetailVersion( std::wstring_view html,
											  std::wstring_view expectedUpdateId,
											  std::wstring	   &normalizedVersion) noexcept
{
	normalizedVersion.clear() ;
	try {
		const auto id = catalogDetailLower( expectedUpdateId) ;	// 原要求との比較専用GUIDです
		// 不正GUID/過大/NUL本文を走査前に拒否します
		if( !catalogDetailGuid( id) || html.empty() || html.size() > 2U * 1024U * 1024U ||
		   html.find( L'\0') != std::wstring_view::npos) {
			return E_INVALIDARG ;
		}

		std::wstring literal ;	// 同じ一意spanからだけ書き込みます
		// 版literalが完全でない場合は出力へ成功値を残しません
		if( !readCatalogDetailFields( html, id, literal) ||
		   !normalizeCollectorCatalogDetailVersion( literal, normalizedVersion)) {
			return E_INVALIDARG ;
		}

		return 0 ;
	} catch( const std::bad_alloc &) {
		normalizedVersion.clear() ;
		return E_OUTOFMEMORY ;
	} catch( ...) {
		normalizedVersion.clear() ;
		return E_INVALIDARG ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 原PAGEの厳密末尾診断コメントだけを区別する比較SHA-256を計算します
 * @param[in] raw 1 byte以上2 MiB以下の原本文です。呼出し中に不変とします
 * @param[out] sha256 成功時は小文字64桁、失敗時は空です。原本文hashとは別の値です
 * @return 成功0、入力不正またはCNG失敗のHRESULTです
 * @note ADR0399の完全末尾書式と実HTML終端だけを除外し、その他は全rawをhashします。本文・原観測を変更せず、公式性や権限を発行しません
 */
//------------------------------------------------------------------------------
NativeError computeCollectorPageContentSha256( const std::string_view raw, std::wstring &sha256)
{
	sha256.clear() ;
	// 原PAGEの有限容量を越える入力から比較値を発行しません
	if( raw.empty() || raw.size() > 2U * 1024U * 1024U) {
		return E_INVALIDARG ;
	}

	constexpr std::string_view MARKER =
		"<!-- WP Fastest Cache file was created in " ;	// 唯一の除外候補です
	const auto start   = raw.find( MARKER) ;			// 一件以外は全rawを比較します
	auto	   content = raw ;							// 不明な形式では元byte全体を保持します
	// EOF直結・一件・固定桁の既知診断だけを詳しく確認します
	if( start != std::string_view::npos && raw.find( MARKER, start + 1U) == std::string_view::npos &&
	   raw.size() - start == MARKER.size() + 50U) {
		const auto value  = raw.substr( start + MARKER.size()) ;	// 固定50byteの診断値です
		bool	   digits = true ;									// 秒数の可変部はASCII数字14桁だけです
		// 全14桁を確認し、指数表記や任意文字列を除去しません
		for( std::size_t index = 2U; index < 16U; ++index) {
			digits = digits && value[index] >= '0' && value[index] <= '9' ;
		}

		const auto stamp = value.substr( 29U, 17U) ;	// 実観測とは独立した診断日時です
		// 日時の数字を全て確認し、書式不明は全rawへ戻します
		for( const auto index : {0U, 1U, 3U, 4U, 6U, 7U, 9U, 10U, 12U, 13U, 15U, 16U}) {
			digits = digits && stamp[index] >= '0' && stamp[index] <= '9' ;
		}

		// 生成日時は書式だけを検査し、実観測時刻や期限へ使用しません
		if( digits && value.starts_with( "0.") && value.substr( 16U, 13U) == " seconds, on " &&
		   value.ends_with( " -->") && stamp[2U] == '-' && stamp[5U] == '-' && stamp[8U] == ' ' &&
		   stamp[11U] == ':' && stamp[14U] == ':') {
			const auto number = [stamp]( const std::size_t at) {
				return static_cast<unsigned>( (stamp[at] - '0') * 10 + stamp[at + 1U] - '0') ;
			} ; // 検証済み二桁だけを読む短期借用です
			const std::chrono::year_month_day date{
				std::chrono::year{2000 + static_cast<int>( number( 6U))},
				std::chrono::month{number( 3U)},
				std::chrono::day{number( 0U)}} ;	// 診断書式だけの検査です
			std::wstring prefix ;					// ASCII tag走査用だけのbyte対応文字列です
			prefix.reserve( start) ;
			// 再encodeせず、ASCII tagの位置を原byteへ対応させます
			for( const unsigned char character : raw.substr( 0U, start)) {
				prefix.push_back( static_cast<wchar_t>( character)) ;
			}

			// 実HTML終端の外側にある既知書式だけを比較digestから除外します
			if( date.ok() && number( 9U) < 24U && number( 12U) < 60U && number( 15U) < 60U &&
			   inspectCollectorHtml( prefix, {})) {
				content = raw.substr( 0U, start) ;
			}
		}
	}

	return computeCollectorMetadataSha256( content, sha256) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Cacheなしの実HTTPを作る。構築だけでは通信しない
 */
//------------------------------------------------------------------------------
CollectorInspectionAcquisition::CollectorInspectionAcquisition() : http_( false)
{
}
//------------------------------------------------------------------------------
/**
 * @brief 非通信fixtureの低位HTTP表を所有する
 * @param[in] transport Native関数を使用しない完全な試験I/O表
 * @note 通常collector設定から指定しない
 */
//------------------------------------------------------------------------------
CollectorInspectionAcquisition::CollectorInspectionAcquisition( OfficialHttpTransport transport)
	: http_( std::move( transport))
{
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::readDefinitionMetadata(
	const std::wstring_view url, const std::wstring_view host, const bool collectorJson,
	std::vector<std::byte> &raw, std::wstring &text,
	CollectorInspectionPageObservation &observation, CollectorHttpTransferObservation &transfer,
	const HttpCancellationCallback &cancellation, const bool allowRedirects)
{
	std::wstring finalUrl ;	// 同じHTTPが確定した公開URLです
	return http_.getCollectorInspectionPage( url, host, cancellation, text, finalUrl, &observation,
											&transfer, &raw, collectorJson, allowRedirects) ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::readAsusModelDriverZipList(
	const std::wstring_view model, const AsusModelDriverZipOs os, std::vector<std::byte> &raw,
	std::wstring &text, CollectorInspectionPageObservation &observation,
	CollectorHttpTransferObservation &transfer, const HttpCancellationCallback &cancellation)
{
	std::wstring finalUrl ;	// 元URLと一致する同じ応答の値です。成功観測にも保持します
	return http_.getCollectorAsusModelDriverZipList( model, os, cancellation, text, finalUrl,
													&observation, &transfer, &raw) ;
}

#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
//------------------------------------------------------------------------------
/**
 * @brief 固定GooGet索引を一度取得し、その原応答から配布を一件選びます
 * @param[in] policy 固定取得元と対象パッケージの定義です
 * @param[out] selected 同じ原索引観測と配布値。失敗時は空です
 * @param[out] transfer 失敗時も実要求と本文長を保つ同じ転送観測です
 * @param[in] cancellation 同じworkerで照会する期限と協調停止です
 * @return 一意選択は0、取得、対象不明、形式、取消しの失敗はHRESULTです
 * @note 元JSONだけを解析し、配布本体の取得は後段で行います
 */
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::readDefinitionGooGetIndex(
	const CollectorGooGetPolicy &policy, CollectorGooGetSelection &selected,
	CollectorHttpTransferObservation &transfer, const HttpCancellationCallback &cancellation)
{
	selected = {} ;
	transfer = {} ;
	// 公式の固定リポジトリと対象だけにHTTPを許可する
	if( !isCollectorGooGetRepository( policy.repositoryUrl, policy.packageName, policy.poolName)) {
		return E_INVALIDARG ;
	}

	std::vector<std::byte>	 raw ;										// 解析と元ハッシュに使う同じ公式応答の原byteです
	std::wstring			 decoded ;									// 共通HTTPで検査したUTF-8の復号値です
	CollectorGooGetSelection observed ;									// 全選択成功時だけ渡す観測です
	const auto				 url = policy.repositoryUrl + L"/index" ;	// 固定リポジトリの元JSONです
	const auto				 error =
		readDefinitionMetadata( url, L"packages.cloud.google.com", true, raw, decoded, observed.page,
							   transfer, cancellation, false) ;	// 共通I/Oの原HRESULTです
	// 部分応答、追随や異なる要求から候補を組み立てない
	if( error != 0 || observed.page.finalUrl != url || observed.page.requestCount != 1U ||
	   observed.page.bodyBytes != raw.size() ||
	   transfer.completion() != CollectorHttpTransferCompletion::COMPLETE) {
		return error != 0 ? error : HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
	}

	// 元byteを変更せず、文字表現として同期JSON parserへ借用させる型境界です
	const auto parsed = selectCollectorGooGetPackage(
		{reinterpret_cast<const char *>( raw.data()), raw.size()}, policy.repositoryUrl,
		policy.packageName, policy.poolName, observed.package, cancellation) ;
	// 解析が完了した場合だけHTTP観測と配布tupleを一緒に返す
	if( parsed == 0) {
		selected = std::move( observed) ;
	}

	return parsed ;
}
#endif

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::acquire(
	ScanSessionId scanSessionId, const CollectorInspectionSource &source,
	OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
	IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
	OfficialAcquisitionResult &result, const std::uint64_t maximumBytes,
	const std::wstring_view publishedSha256, const std::wstring_view expectedPageContentSha256)
{
	return acquireCore( scanSessionId, source, session, workspace, costReader, cancellation, result,
					   maximumBytes, publishedSha256, expectedPageContentSha256, nullptr, nullptr) ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::acquireWithRunPage(
	ScanSessionId scanSessionId, const CollectorInspectionSource &source,
	OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
	IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
	OfficialAcquisitionResult &result, std::uint64_t maximumBytes,
	std::wstring_view publishedSha256, std::wstring_view expectedPageContentSha256,
	CollectorRunPageScope &scope, const CollectorRunPageProof *proof)
{
	// 元parentの生存照会を全HTTP hopと本文の取消しへ接続します
	const auto stop = [&scope, &cancellation]() {
		return !scope.checkpoint() || (cancellation && cancellation()) ;
	} ;
	return acquireCore( scanSessionId, source, session, workspace, costReader, stop, result,
					   maximumBytes, publishedSha256, expectedPageContentSha256, &scope, proof) ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::acquireCore(
	ScanSessionId scanSessionId, const CollectorInspectionSource &source,
	OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
	IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
	OfficialAcquisitionResult &result, std::uint64_t maximumBytes,
	std::wstring_view publishedSha256, std::wstring_view expectedPageContentSha256,
	CollectorRunPageScope *scope, const CollectorRunPageProof *proof)
{
	result			  = {} ;
	const bool reused = std::exchange( used_, true) ;	// 初回拒否も一回scopeを消費する
	// 再試行・別session・任意URL形は実起点GET前に止める
	if( reused || scanSessionId == 0U || scanSessionId != session.scanSessionId_ ||
	   !validateCollectorInspectionSource( source) || maximumBytes == 0U ||
	   maximumBytes > COLLECTOR_INSPECTION_MAXIMUM_BYTES ||
	   (scope == nullptr && proof != nullptr) || (scope != nullptr && !scope->checkpoint()) ||
	   (!publishedSha256.empty() &&
		(publishedSha256.size() != 64U ||
		 publishedSha256.find_first_not_of( L"0123456789abcdef") != std::wstring_view::npos)) ||
	   (!expectedPageContentSha256.empty() &&
		(expectedPageContentSha256.size() != 64U ||
		 expectedPageContentSha256.find_first_not_of( L"0123456789abcdef") !=
			 std::wstring_view::npos))) {
		result.state = OfficialAcquisitionState::REJECTED ;
		result.error = E_INVALIDARG ;
		return result.error ;
	}

	scanSessionId_	 = scanSessionId ;
	source_			 = source ;
	maximumBytes_	 = maximumBytes ;
	publishedSha256_ = publishedSha256 ;
	// 親が既存proofを渡さなかった場合も同PAGEを二度取得しません
	if( scope != nullptr && proof == nullptr && scope->find( source_)) {
		result.state = OfficialAcquisitionState::REJECTED ;
		result.error = E_ACCESSDENIED ;
		return result.error ;
	}

	result.networkCostError = costReader.read( result.networkCost) ;
	// 起点本文にも制限付き・不明回線の自動同意を適用しない
	if( result.networkCostError != 0 ||
	   result.networkCost != OfficialNetworkCostKind::UNRESTRICTED) {
		result.state = OfficialAcquisitionState::AWAITING_NETWORK_CONSENT ;
		result.error = E_ACCESSDENIED ;
		return result.error ;
	}

	std::wstring html ;				// 同scopeの実起点本文。結果JSONへ出さない
	std::wstring finalUrl ;			// 実最終responseの相対href base。永続化しない
	std::wstring contentSha256 ;	// 同HTTPの原SHAとは別の比較値です
	NativeError	 error{} ;			// 元HTTPと借用拒否を後段parserから分離します
	// 借用証拠の期限・元run・全bindingを再確認し、無効時は新GETへfallbackしません
	if( proof != nullptr) {
		// 別scope/終了済み証拠ではpayloadも起点も送信しません
		if( !scope->accepts( *proof, source_)) {
			result.state = OfficialAcquisitionState::REJECTED ;
			result.error = E_ACCESSDENIED ;
			return result.error ;
		}

		html			 = proof->html_ ;
		pageObservation_ = proof->observation_ ;
		pageTransfer_	 = proof->transfer_ ;
		finalUrl		 = proof->observation_.finalUrl ;
		pageReusedInRun_ = true ;
		// 同じ生存proofの原byteから毎jobの比較値を再確認します
		error = computeCollectorPageContentSha256(
			{reinterpret_cast<const char *>( proof->raw_.data()), proof->raw_.size()},
			contentSha256) ;
	} else {
		std::vector<std::byte> raw ;	// 同HTTP比較と私有runが原本文を所有します
		error =
			http_.getCollectorInspectionPage( source_.rootUrl, source_.rootHost, cancellation, html,
											 finalUrl, &pageObservation_, &pageTransfer_, &raw) ;
		std::shared_ptr<const CollectorRunPageProof>
			retained ;	// 比較失敗でも元完全PAGEをscopeへ残します
		// PAGE自体が完全なら、後続anchor/hash/CAT失敗と独立して他jobへ保持します
		if( error == 0 && scope != nullptr) {
			retained =
				scope->retain( source_, std::move( raw), html, pageObservation_, pageTransfer_) ;
			// 保持拒否を比較成功として扱いません
			if( !retained) {
				error = E_ACCESSDENIED ;
			}
		}

		// 同HTTPのbyteを文字aliasで借用し、再encodeせず比較します
		if( error == 0) {
			const auto &actual = retained ? retained->raw_ : raw ;	// 同じ完全PAGEの所有領域です
			error			   = computeCollectorPageContentSha256(
				 {reinterpret_cast<const char *>( actual.data()), actual.size()}, contentSha256) ;
		}
	}

	auto resolvedSource	   = source_ ;	// 台帳を変更せず、実最終URLでだけhrefを再解決する
	resolvedSource.rootUrl = finalUrl ;
	// 旧本文への手動確認を変更後pageへ移し替えません
	if( error == 0 && !expectedPageContentSha256.empty() &&
	   contentSha256 != expectedPageContentSha256) {
		error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
	}

	// 起点取得に成功しても、対象linkが有効anchorでなければ取得しない
	if( error == 0 && !verifyCollectorInspectionLink( html, resolvedSource)) {
		error = HRESULT_FROM_WIN32( ERROR_NOT_FOUND) ;
	}

	// 元HTTP／parser失敗をpackage不適合に変換しない
	if( error != 0) {
		result.state = OfficialAcquisitionState::REJECTED ;
		result.error = error ;
		return error ;
	}

	rootVerified_ = true ;
	const OfficialAcquisitionRequest request{
		.url			   = source_.payloadUrl,
		.providerId		   = COLLECTOR_INSPECTION_PROVIDER_ID,
		.resourceId		   = OFFICIAL_PAYLOAD_RESOURCE_ID,
		.workspaceFileName = L"inspection.zip",
		.maximumFileBytes  = maximumBytes_,
		.publishedSha256   = publishedSha256_} ;	// 公開hashは共通実byte検証でだけ使用する
	return session.acquireCore(
		request, workspace, *this, costReader, []( std::uint64_t, std::uint64_t) {}, cancellation,
		result, this) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じprivate scopeへ共通sessionの要求を完全一致させる
 * @param[in] scanSessionId 元取得sessionのID
 * @param[in] request adapter自身が生成した要求
 * @return 起点確認後・payload未取得の同じ要求の場合true
 */
//------------------------------------------------------------------------------
bool CollectorInspectionAcquisition::matches(
	ScanSessionId scanSessionId, const OfficialAcquisitionRequest &request) const noexcept
{
	return used_ && rootVerified_ && !payloadAttempted_ && scanSessionId == scanSessionId_ &&
		   request.url == source_.payloadUrl &&
		   request.providerId == COLLECTOR_INSPECTION_PROVIDER_ID &&
		   request.resourceId == OFFICIAL_PAYLOAD_RESOURCE_ID &&
		   request.workspaceFileName ==
			   ((!reviewedZipRedirectUrl_.empty() || payloadRedirectHost_.empty()) &&
						!reviewedPayloadBytes_
					? L"inspection.zip"
					: L"inspection.exe") &&
		   request.maximumFileBytes == maximumBytes_ &&
		   request.publishedSize == reviewedPayloadBytes_ &&
		   request.publishedSha256 == publishedSha256_ &&
		   request.publishedSha512 == publishedSha512_ && !request.restrictedNetworkApproved &&
		   request.delegatedGrant == nullptr && request.delegatedGrantId == 0U &&
		   !request.delegatedUtcNow ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::download(
	std::wstring_view url, std::wstring_view resourceId, std::uint64_t maximumBytes,
	HANDLE outputFile, const HttpDownloadProgressCallback &progressCallback,
	const HttpCancellationCallback &cancellationCallback)
{
	// 同じ実起点からの唯一payload以外は送信しない
	if( !rootVerified_ || payloadAttempted_ || url != source_.payloadUrl ||
	   resourceId != OFFICIAL_PAYLOAD_RESOURCE_ID || maximumBytes == 0U ||
	   maximumBytes > maximumBytes_) {
		return E_ACCESSDENIED ;
	}

	payloadAttempted_ = true ;
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
	// 費用と元取得条件を通過した共通取得の入出力だけを再利用します
	if( sharedMediaUse_ && sharedMediaUse_->key) {
		const HttpCancellationCallback stop = [&] {
			return (cancellationCallback && cancellationCallback()) ||
				   (sharedMediaUse_->blocked && sharedMediaUse_->blocked()) ;
		} ; // 同じ取得の停止とhost待機のうち先に成立した方で止めます
		sharedMediaUse_->claim.emplace(
			sharedMediaUse_->sharing.claim( *sharedMediaUse_->key, sharedMediaUse_->copyInf, stop)) ;
		const auto &claim = *sharedMediaUse_->claim ;	// 同じ認可を経た取得の選択です
		// 送信済みの失敗や現在の停止は、別系列の再送に変えません
		if( claim.kind() == CollectorSharedMedia::Kind::REJECTED) {
			return cancellationCallback && cancellationCallback()
					   ? HRESULT_FROM_WIN32( ERROR_CANCELLED)
					   : HRESULT_FROM_WIN32( ERROR_RETRY) ;
		}

		// 実転送とは別に、新規保護出力へ元の非可変バイトを複写します
		if( claim.kind() == CollectorSharedMedia::Kind::REUSED) {
			const auto error = CollectorSharedMedia::copyTo( *claim.media(), outputFile,
															stop) ;	// 実HTTP送信はありません
			payloadVerified_ = error == 0 ;
			return error ;
		}
	}
#endif
	const bool redirected  = !payloadRedirectHost_.empty() ;	// 同じ元アンカーに結ぶ転送の指定です
	const bool reviewedZip = !reviewedZipRedirectUrl_.empty() ;	// 同じ掲載を再確認したZIPです
	// 元の配布先と、その配布に結び付いた転送先の順に保持する
	const std::array<std::wstring_view, 2U> hosts{source_.payloadHost, payloadRedirectHost_} ;
	const auto								allowedHosts =
		std::span{hosts}.first( redirected ? 2U : 1U) ;	// 同recordだけの順序付きhost
	std::wstring redirectUrl =
		reviewedZipRedirectUrl_ ;	// 審査済みのZIPを指定し、Locationからは生成しません
	// 既存EXEでは初回入力で検証した元originを同じパスの前から除きます
	if( redirected && !reviewedZip) {
		constexpr std::wstring_view scheme = L"https://" ;	// 正規URLの固定scheme
		redirectUrl						   = std::wstring{scheme} + payloadRedirectHost_ ;
		redirectUrl.append( url.substr( scheme.size() + source_.payloadHost.size())) ;
	}

	std::vector<std::uint32_t> origins ;				// 許可した起点と実転送先のopaque列
	const bool resolved	  = !definitionCdn_.empty() ;	// 同一scopeだけが解決した秘密値です
	const bool amdProduct = !resolved && !redirected &&
							// 直接AMD配布です
							isAmdProductDownloadRoute( source_.rootUrl, url) ;
	// 転送後の別ページで見つけたリンクを、元ページにあったものとして送信しません
	if( amdProduct && pageObservation_.finalUrl != source_.rootUrl) {
		return E_ACCESSDENIED ;
	}

	const auto						   productPage = amdProduct ? std::wstring_view{source_.rootUrl}
																: std::wstring_view{} ;	// 掲載確認済みの元参照元
	const std::function<NativeError()> checkpoint  = [&]() {
		 return definitionCheckpoint( cancellationCallback) ;
	} ; // 同時計/取消しです
	const auto error = http_.downloadToFile(
		resolved ? definitionCdn_.view() : url, allowedHosts,
		resolved || !productPage.empty() ? 0U
		: redirected					 ? 1U
		: exactPayloadUrl_				 ? 0U
										 : 2U,
		maximumBytes, outputFile, progressCallback, cancellationCallback, origins, true,
		&payloadTransfer_, resolved ? &checkpoint : nullptr, redirectUrl,
		reviewedZip ? CollectorPayloadRedirectShape::FILE_ID_ZIP
					: CollectorPayloadRedirectShape::SAME_EXE_PATH,
		productPage) ;	// 同じ実保存観測です
	// 審査済みZIP・元二頁に結んだEXEはそれぞれ期待する実媒体型を要求します
	if( error == 0 && ((reviewedZip && !payloadTransfer_.payloadZipContentType()) ||
					  (reviewedPayloadBytes_ && payloadTransfer_.payloadOctetStream() !=
													CollectorPayloadOctetStream::APPLICATION))) {
		return HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
	}

	payloadVerified_ = error == 0 && !origins.empty() ;
	return error ;
}

//------------------------------------------------------------------------------
/**
 * @brief この収集adapterでは委譲grantによる取得を固定拒否します
 * @param[out] destinationEvidence 常に空へ初期化します
 * @return 常にE_ACCESSDENIEDです
 * @note HTTP・file書込み・grant消費を行いません。基底interfaceの実取得能力はこのoverrideでは提供しません
 * @note 第1引数（OfficialDelegatedGetRequest&、in）、第2引数（HANDLE、in）、第3引数（const
 *       HttpDownloadProgressCallback&、in）、第4引数（const HttpCancellationCallback&、in）は定義では無名です。要求・handle・関数を
 *       使用せず、呼出しも変更も行いません
 */
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::downloadDelegated(
	OfficialDelegatedGetRequest &, HANDLE, const HttpDownloadProgressCallback &,
	const HttpCancellationCallback &, OfficialPublicDestinationEvidence &destinationEvidence)
{
	destinationEvidence = {} ;
	return E_ACCESSDENIED ;
}

//------------------------------------------------------------------------------
/**
 * @brief 指定sessionとresourceに有効な公式取得根拠があるか確認する
 * @param[in] scanSessionId 照合するscan session ID
 * @param[in] providerId 照合する組み込みProvider ID
 * @param[in] resourceId 照合するpayload resource ID
 * @return 取得根拠ledger全体と指定resourceが有効な場合は`true`
 * @note 保存済みのused/root/payload状態と元session/provider/resourceの完全一致を読むだけで、追加取得や状態更新を行いません
 */
//------------------------------------------------------------------------------
bool CollectorInspectionAcquisition::hasSourceEvidence( ScanSessionId	 scanSessionId,
													   std::wstring_view providerId,
													   std::wstring_view resourceId) const noexcept
{
	return sourceVerified() && scanSessionId == scanSessionId_ &&
		   providerId == COLLECTOR_INSPECTION_PROVIDER_ID &&
		   resourceId == OFFICIAL_PAYLOAD_RESOURCE_ID ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ実HTTP二段のprivate完了を観測する
 * @return Private起点確認とpayload保存が両方成功した場合true
 * @note このboolで封印証拠の再照合を代替しない
 */
//------------------------------------------------------------------------------
bool CollectorInspectionAcquisition::sourceVerified() const noexcept
{
	return used_ && rootVerified_ && payloadAttempted_ && payloadVerified_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ実起点GETの成功観測を同期借用します
 * @return 次の破棄まで有効な原byte観測です。入力JSONから復元しません
 */
//------------------------------------------------------------------------------
const CollectorInspectionPageObservation &CollectorInspectionAcquisition::pageObservation()
	const noexcept
{
	return pageObservation_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ実PAGE転送を借用します
 * @return 共有時も元PAGEの原観測です
 */
//------------------------------------------------------------------------------
const CollectorHttpTransferObservation &CollectorInspectionAcquisition::pageTransfer()
	const noexcept
{
	return pageTransfer_ ;
}
//------------------------------------------------------------------------------
/**
 * @brief 今回の実payload転送を借用します
 * @return 未送信・失敗でも実数とUNKNOWNを保持します
 */
//------------------------------------------------------------------------------
const CollectorHttpTransferObservation &CollectorInspectionAcquisition::payloadTransfer()
	const noexcept
{
	return payloadTransfer_ ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同runのPAGEを借用した事実を返します
 * @return trueなら今回のPAGE増分は0要求/0byteです
 */
//------------------------------------------------------------------------------
bool CollectorInspectionAcquisition::pageReusedInRun() const noexcept
{
	return pageReusedInRun_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同CDN取得scopeのUTC秒を返します
 * @return 有効なUTC Unix秒。不正時計は0です
 */
//------------------------------------------------------------------------------
std::uint64_t CollectorInspectionAcquisition::definitionUtcNow() const
{
	// 試験用I/O表だけに偽時計を許し、欠損を実時計で補いません
	if( http_.testTransport_) {
		return http_.testTransport_->utcNow ? http_.testTransport_->utcNow() : 0U ;
	}

	const auto now = std::chrono::duration_cast<std::chrono::seconds>(
						 std::chrono::system_clock::now().time_since_epoch())
						 .count() ;	// 現実UTC秒です
	return now > 0 ? static_cast<std::uint64_t>( now) : 0U ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元scopeの時計と取消しを実send直前に再検査します
 * @param[in] cancellation 同じworkerの協調停止です
 * @return 開始可能0、時計後退・期限・取消しの元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::definitionCheckpoint(
	const HttpCancellationCallback &cancellation) const
{
	// 取消し関数の例外をネットワーク成功へ変換しません
	try {
		// 実送信直前にも同じworkerの協調停止を確認します
		if( cancellation && cancellation()) {
			return HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}
	} catch( ...) {
		return E_UNEXPECTED ;
	}

	const auto now = definitionUtcNow() ;	// Metadata開始と同じ時計です
	// 無効時計と後退を期限余裕だけで救済しません
	if( now == 0U || now < definitionIssuedUtc_) {
		return E_INVALIDARG ;
	}

	// 元token失効と30秒未満の余裕は送信前に止めます
	if( now >= definitionDeadlineUtc_ || definitionDeadlineUtc_ - now < 30U) {
		return HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::resolveDefinitionAsusCdn(
	const OfficialAnonymousCdnPlan &plan, const HttpCancellationCallback &cancellation,
	const std::function<NativeError()> &checkpoint, OfficialAuxiliaryHttpObservation &auxiliary)
{
	OfficialEmptyJsonQueryPost post ;						// 固定OriginとRefererを持つ二段符号化の要求
	auto error = makeAsusAnonymousCdnPost( plan, post) ;	// 元機種と配布パスを固定して要求を生成する
	// 公式の要求を構成できない場合は別の取得手順に進まない
	if( error != 0U) {
		return error ;
	}

	OfficialAnonymousCdnResolution resolved ;		// 秘密queryを同じ一回の取得中だけ所有する
	std::uint32_t				   addresses{} ;	// 補助宛先の公開DNS照合結果
	// 同期POSTの原応答だけを同じ元計画で解釈し、応答の秘密値を外部へ返さない
	error = http_.postEmptyJsonQuery(
		post, checkpoint, cancellation,
		[&]( std::wstring_view body) { return parseAsusAnonymousCdnResponse( body, plan, resolved) ; },
		auxiliary, addresses) ;
	// 元POSTの失敗を保持し、本体の取得先を生成しない
	if( error != 0U) {
		return error ;
	}

	// 解析済みのURLと期限を同じ元パス・元機種へ結合する
	if( !matchesAsusAnonymousCdnTarget( plan, resolved.target.view(), resolved.expiresUtcSeconds)) {
		return E_ACCESSDENIED ;
	}

	definitionDeadlineUtc_ = std::min( definitionDeadlineUtc_, resolved.expiresUtcSeconds) ;
	error				   = checkpoint() ;
	// 元期限に余裕がある同一配布先だけを本体取得に使う
	if( error == 0U) {
		definitionCdn_ = std::move( resolved.target) ;
	}

	return error ;
}

namespace {

constexpr std::uint64_t MAXIMUM_DEFINITION_PAYLOAD_BYTES =
	2ULL * 1024ULL * 1024ULL * 1024ULL ;	// 通常定義で認める一応答の有限上限

//------------------------------------------------------------------------------
/**
 * @brief 公開cache versionだけを旧相対href解決へ正確に結びます
 * @param[in] source 同一page/候補URLの未認証値です
 * @return 同じhrefを解決したURL。不正文法は空です
 */
//------------------------------------------------------------------------------
std::wstring definitionPublicHref( CollectorInspectionSource source)
{
	const auto query = source.href.find( L'?') ;	// 原hrefのquery開始位置です
	// Query無しの旧検査をそのまま再利用します
	if( query == std::wstring::npos) {
		return resolvedInspectionHref( source) ;
	}

	const auto suffix = source.href.substr( query) ;	// 公開cache keyだけを有限保存します
	// 任意queryやfragmentを取得能力へ広げません
	if( !suffix.starts_with( L"?v=") || suffix.size() <= 3U || suffix.size() > 131U ||
	   suffix.find_first_not_of( L"0123456789abcdefABCDEF", 3U) != std::wstring::npos ||
	   !source.payloadUrl.ends_with( suffix)) {
		return {} ;
	}

	source.href.resize( query) ;
	source.payloadUrl.resize( source.payloadUrl.size() - suffix.size()) ;
	const auto base = resolvedInspectionHref( source) ;	// 旧path検査結果です
	return base.empty() ? std::wstring{} : base + suffix ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公開model APIの同一model/path/hash一件を再確認します
 * @param[in] text 同じnative HTTPで全受信したJSONです
 * @param[in] plan 同じ公開model/pathです
 * @param[in] digest 原metadataへ比較する小文字SHA-256です
 * @return 同じfileの一意な公開行だけならtrueです
 */
//------------------------------------------------------------------------------
bool definitionModelMatches( std::wstring_view text, const OfficialAnonymousCdnPlan &plan,
							std::wstring_view digest)
{
	using namespace winrt::Windows::Data::Json ;
	JsonObject root ;	// 生JSONから同期解析した一文書だけです
	// Parser例外・欠損は外側acquireのHRESULTへ戻します
	if( !JsonObject::TryParse( text, root) || root.GetNamedString( L"Status", L"") != L"SUCCESS") {
		return false ;
	}

	const auto result = root.GetNamedObject( L"Result") ;	// 公開modelの結果です
	// 別modelの同pathだけを借用しません
	if( result.GetNamedString( L"Model", L"") != plan.model) {
		return false ;
	}

	const auto groups = result.GetNamedArray( L"Obj") ;	// 有限の分類一覧です
	// 公式JSONであっても任意に大きい集合は受理しません
	if( groups.Size() > 256U) {
		return false ;
	}

	std::size_t total{} ;	// 全分類共同のfile数です
	std::size_t matches{} ;	// 同pathの一意性をhashと別に確認します
	// 公開file以外のExeModule/command等は参照しません
	for( const auto &group : groups) {
		const auto files = group.GetObject().GetNamedArray( L"Files") ;	// 原の配布行です
		// 各分類と全分類に共同上限を課します
		if( files.Size() > 512U || total > 2048U - files.Size()) {
			return false ;
		}

		total += files.Size() ;
		// 同じpathの異なるhashや重複も成功にしません
		for( const auto &value : files) {
			const auto file = value.GetObject() ;	// 同じ配布objectです
			const auto path = file.GetNamedObject( L"DownloadUrl")
								  .GetNamedString( L"Global", L"") ;	// 原公開pathです
			// 対象外の配布行をdriver本体へ選びません
			if( path != plan.path) {
				continue ;
			}

			std::wstring published( file.GetNamedString( L"sha256", L"")) ;	// 原同fileのhashです
			std::ranges::transform( published, published.begin(), []( wchar_t c) {
				return c >= L'A' && c <= L'F' ? static_cast<wchar_t>( c + (L'a' - L'A')) : c ;
			}) ; // Hash文字だけをcase変換します
			// 原hashが欠損または相違する場合は取得しません
			if( published != digest || ++matches != 1U) {
				return false ;
			}
		}
	}

	return matches == 1U ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同一GUID一件だけの正規Catalog download queryをnativeで生成します
 * @param[in] id 小文字の公開update GUID
 * @return 正常時の固定endpoint URL。不正GUIDは空です
 */
//------------------------------------------------------------------------------
std::wstring definitionCatalogDownloadUrl( std::wstring_view id)
{
	// GUIDの区切り位置も検査し、任意JSONや追加updateを受け取りません
	if( id.size() != 36U) {
		return {} ;
	}

	// 公開GUIDの36文字を一度だけ検証します
	for( std::size_t index = 0U; index < id.size(); ++index) {
		const bool separator =
			// 固定位置です
			index == 8U || index == 13U || index == 18U || index == 23U ;
		// 区切り以外のhyphenや非hexを拒否します
		if( (separator && id[index] != L'-') ||
		   (!separator &&
			std::wstring_view{L"0123456789abcdef"}.find( id[index]) == std::wstring_view::npos)) {
			return {} ;
		}
	}

	const std::wstring body = L"[{\"size\":0,\"languages\":\"\",\"uidInfo\":\"" + std::wstring( id) +
							  L"\",\"updateID\":\"" + std::wstring( id) +
							  L"\"}]" ;	// 同じGUID一件だけです
	std::wstring url =
		L"https://www.catalog.update.microsoft.com/DownloadDialog.aspx?updateIDs=" ;	// 固定起点です
	// ASCII JSONのpercent encodingです
	constexpr std::wstring_view digits = L"0123456789ABCDEF" ;
	// 固定ASCII JSONだけをurllibのquote_plusと同じ一意表現へ変換します
	for( const wchar_t character : body) {
		// Unreservedだけをそのまま保持します
		if( (character >= L'a' && character <= L'z') || (character >= L'A' && character <= L'Z') ||
		   (character >= L'0' && character <= L'9') || character == L'-' || character == L'_' ||
		   character == L'.' || character == L'~') {
			url.push_back( character) ;
		} else {
			url.push_back( L'%') ;
			url.push_back( digits[static_cast<std::size_t>( (character >> 4U) & 15U)]) ;
			url.push_back( digits[static_cast<std::size_t>( character & 15U)]) ;
		}
	}

	return url ;
}
//------------------------------------------------------------------------------
/**
 * @brief 元Catalog要求の検索と掲載別endpointを固定の公開起点へ結びます
 * @param[in] definition 対象掲載の未認証定義です
 * @return GUID、検索、二つの掲載endpoint、公表SHA-256の形式が成立する場合true
 */
//------------------------------------------------------------------------------
bool validDefinitionCatalogEndpoints( const CollectorDefinitionRequest &definition)
{
	// 検索と個別掲載で共通に使う公式Catalogの起点
	constexpr std::wstring_view origin = L"https://www.catalog.update.microsoft.com/" ;
	// 固定Catalog起点です
	const auto				   &id = definition.catalogUpdateId ;	// 同じ検索が選んだ公開GUIDです
	return definition.source.rootHost == L"www.catalog.update.microsoft.com" &&
		   catalogDetailGuid( id) &&
		   definition.catalogSearchUrl.starts_with( std::wstring{origin} + L"Search.aspx?q=") &&
		   definition.catalogDetailsUrl ==
			   std::wstring{origin} + L"ScopedViewInline.aspx?updateid=" + id &&
		   definition.catalogDownloadUrl == definitionCatalogDownloadUrl( id) &&
		   definition.publishedSha256.size() == 64U && definition.publishedSha512.empty() ;
}
//------------------------------------------------------------------------------
/**
 * @brief 二つの独立掲載を一つのCAB取得へ結べる閉条件を検査します
 * @param[in] primary 共通取得条件を持つ第一掲載です
 * @param[in] companion 同じ元CABと別の詳細・配布票に結ぶ第二掲載です
 * @return 公開元、CAB、上限、公表SHA-256の一致と別の必須範囲が成立する場合true
 * @note 二掲載の原条件だけを借用し、他形式の規約や転送へ進みません
 */
//------------------------------------------------------------------------------
bool validDefinitionCatalogPair( const CollectorDefinitionRequest &primary,
								const CollectorDefinitionRequest &companion)
{
	const auto &source = primary.source ;	// 両掲載に共通する公式起点と取得先です
	const auto &other  = companion.source ;	// 同じ原配布を指すことを確認する第二定義です
	// 元CABと上限を共有し、掲載の検索・GUID・完全ID集合は独立に保持する
	if( source.rootUrl != other.rootUrl || source.rootHost != other.rootHost ||
	   source.payloadUrl != other.payloadUrl || source.payloadHost != other.payloadHost ||
	   source.href != other.href || (!source.href.empty() && source.href != source.payloadUrl) ||
	   !source.payloadUrl.ends_with( L".cab") ||
	   primary.catalogUpdateId == companion.catalogUpdateId ||
	   primary.publishedSha256 != companion.publishedSha256 ||
	   primary.maximumBytes != companion.maximumBytes ||
	   primary.requiredCatalogHardwareIds == companion.requiredCatalogHardwareIds) {
		return false ;
	}

	// 各掲載の原条件だけを受け、片方の取得policyに適用する別形式を拒否します
	for( const auto *role : {&primary, &companion}) {
		const auto	&ids   = role->requiredCatalogHardwareIds ;	// 正規化した役割別の全対象
		const auto	&terms = role->catalogRequiredTitleTerms ;	// 同検索行に要求する掲載別の語句
		const auto	&os	   = role->catalogTargetOs ;			// 独立して照合する単独client系列
		std::wstring normalized ;								// 版指定がある場合の構文確認用
		// 明記されたCABと原掲載の証拠だけで進める私有収集形式です
		if( role->protocol != CollectorDefinitionProtocol::CATALOG_SEARCH ||
		   !validDefinitionCatalogEndpoints( *role) || !role->requireScopedModelsPublication ||
		   ids.empty() || ids.size() > index_capacity::RECORD_IDS || !std::ranges::is_sorted( ids) ||
		   std::ranges::adjacent_find( ids) != ids.end() ||
		   !std::ranges::all_of( ids,
								[]( const auto &id) {
									return validCatalogHardwareId( id) &&
										   id.find_first_of( L"ABCDEFGHIJKLMNOPQRSTUVWXYZ") ==
											   id.npos ;
								}) ||
		   terms.empty() || terms.size() > 16U ||
		   !std::ranges::all_of(
			   terms, []( const auto &term) { return !term.empty() && term.size() <= 128U ; }) ||
		   os.size() != 1U || (os[0] != L"WINDOWS_10" && os[0] != L"WINDOWS_11") ||
		   (role->clientMinimumBuild &&
			(os[0] != L"WINDOWS_11" ||
			 !isSupportedClientMinimumBuild( *role->clientMinimumBuild))) ||
		   (!role->catalogDetailVersion.empty() &&
			(!normalizeCollectorCatalogDetailVersion( role->catalogDetailVersion, normalized) ||
			 role->catalogDetailVersion != normalized)) ||
		   !role->payloadRedirectHost.empty() || !role->expectedEulaRevision.empty() ||
		   !role->expectedEulaTextSha256.empty() || !role->staticTermsJson.empty() ||
		   role->archiveTermsReviewExpiry || role->publicZipDeviceReview || role->releaseIndex ||
		   role->publicVersionRow || role->staticDownload || role->reviewedSerialZip ||
		   role->reviewedDirectory || role->gooGet || role->wch ||
		   role->anonymousCdn != OfficialAnonymousCdnPlan{} || !role->nvidiaDownloadId.empty() ||
		   !role->nvidiaVersion.empty()) {
			return false ;
		}
	}

	return true ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同じ検索応答内の掲載行と登録済みタイトル条件を照合します
 * @param[in] html 借用する有限の元検索HTMLです
 * @param[in] definition 対象掲載のGUIDと必須タイトル条件です
 * @param[in] paired 二掲載の場合は一意なGUID行に限定します
 * @return 一致時0、行の欠落又は不正時の元エラーです
 */
//------------------------------------------------------------------------------
NativeError verifyDefinitionCatalogSearch( const std::wstring			   &html,
										  const CollectorDefinitionRequest &definition,
										  const bool						paired)
{
	const auto mark	 = L"id=\"" + definition.catalogUpdateId + L"_R" ;	// 掲載行の元ID
	const auto start = html.find( mark) ;								// 同GUIDの行へ結ぶ元位置
	// 元検索で見つからない掲載を配布票で補完しない
	if( start == html.npos) {
		return HRESULT_FROM_WIN32( ERROR_NOT_FOUND) ;
	}

	// 共有時は一意な元掲載の行だけを使う
	if( paired && html.find( mark, start + mark.size()) != html.npos) {
		return HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
	}

	// 旧定義にタイトル条件がない場合の従来の検索照合です
	if( definition.catalogRequiredTitleTerms.empty()) {
		return 0 ;
	}

	const auto end = html.find( L"</tr>", start) ;	// 別行からの条件の借用を防ぐ原終端
	// 不完全又は過大な行から選択根拠を作らない
	if( end == html.npos || end - start > 65536U ||
	   definition.catalogRequiredTitleTerms.size() > 16U) {
		return E_INVALIDARG ;
	}

	// 共有時は実tr開始タグの先頭IDと有限な同じ行の本文だけを掲載根拠にします
	if( paired) {
		const auto				opening = html.rfind( L'<', start) ;	// 直前の元タグ境界です
		const auto				number	= start + mark.size() ;			// 元IDの公開行番号の開始です
		const auto				quote	= html.find( L'"', number) ;	// 行ID値の正規終端です
		const auto				tagEnd	= html.find( L'>', number) ;	// 開始タグの同じ終端です
		const std::wstring_view original{html} ;						// 固定行だけを比較するときに借用します
		// 別タグや別属性のid文字列、未終端行に続く別掲載は使用しません
		if( opening == html.npos || start - opening <= 3U ||
		   !original.substr( opening).starts_with( L"<tr") ||
		   !std::ranges::all_of( original.substr( opening + 3U, start - opening - 3U),
								catalogDetailSpace) ||
		   quote == html.npos || quote == number || quote >= tagEnd || tagEnd >= end ||
		   original.substr( number, quote - number).find_first_not_of( L"0123456789") != html.npos ||
		   html.find( L"<tr", tagEnd + 1U) < end) {
			return E_INVALIDARG ;
		}
	}

	// 同じ検索結果の現在行を、タイトルの照合に使う大小文字規則へ整えた値
	const auto row = catalogDetailLower( std::wstring_view{html}.substr( start, end - start)) ;
	// 登録した公開文字列がすべて同じ原行に存在する場合だけ継続します
	for( const auto &term : definition.catalogRequiredTitleTerms) {
		const auto lower = catalogDetailLower( term) ;	// 大小文字の比較用だけです
		// 空条件や別掲載との取り違えを成功としません
		if( lower.empty() || lower.size() > 128U || row.find( lower) == row.npos) {
			return E_INVALIDARG ;
		}
	}

	return 0 ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同じURLを観測した成功の原Catalog応答を検査します
 * @param[in] page 原応答のHTTP観測です
 * @param[in] exactUrl 元の検索又は掲載へ固定したURLです
 * @return 元URL、応答、時刻、SHA-256と本文長が確認できる場合true
 */
//------------------------------------------------------------------------------
bool validDefinitionCatalogPage( const CollectorInspectionPageObservation &page,
								const std::wstring_view					  exactUrl) noexcept
{
	return page.finalUrl == exactUrl && page.httpStatus == 200U && page.bodyBytes != 0U &&
		   page.observedAtUtc > std::chrono::sys_seconds{} && page.bodySha256.size() == 64U &&
		   page.bodySha256.find_first_not_of( L"0123456789abcdef") == page.bodySha256.npos ;
}
//------------------------------------------------------------------------------
/**
 * @brief 単一掲載の旧Catalog条件を元詳細に再照合します
 * @param[in] html 借用する元詳細本文です
 * @param[in] page 元詳細本文と同じ転送の観測です
 * @param[in] definition 一掲載の元定義です
 * @param[out] observedVersion 必要な場合に読み取った元詳細版です
 * @param[in,out] confirmed 受理した詳細、対象、最低buildの原観測を保持します
 * @return 照合成功0、元詳細又は条件の拒否時のHRESULTです
 */
//------------------------------------------------------------------------------
NativeError observeDefinitionCatalogDetails( const std::wstring						 &html,
											const CollectorInspectionPageObservation &page,
											const CollectorDefinitionRequest		 &definition,
											std::wstring					  &observedVersion,
											CollectorDefinitionPublicMetadata &confirmed)
{
	const auto &id = definition.catalogUpdateId ;	// 今回の公式明細に固定したGUIDです
	NativeError error{} ;							// 原詳細又は非適用の結果です
	// 専用Modelsでは選択hintの有無にかかわらず原詳細版を読み取ります
	if( error == 0 &&
	   (definition.requireScopedModelsPublication || !definition.catalogDetailVersion.empty())) {
		error = readCollectorCatalogDetailVersion( html, id, observedVersion) ;
		// 同updateでも選択後の版変更はpayload取得前に拒否します
		if( error == 0 && !definition.catalogDetailVersion.empty() &&
		   observedVersion != definition.catalogDetailVersion) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		}
	}

	// 原detailsの明示x64だけをmetadata条件とし、OS装飾は通常INF検査へ残します
	if( error == 0 && html.find( L"AMD64") == std::wstring::npos &&
	   html.find( L"x64") == std::wstring::npos) {
		error = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
	}

	std::wstring visibleProducts ;	// 名前選択で使う同一明細の可視製品欄
	// 名前選択では本文の別の記述を製品・アーキテクチャの根拠に使わない
	if( error == 0 && definition.requireCatalogUniqueInfName) {
		std::wstring version ;		// 同じGUIDに属する原欄の版
		std::wstring architecture ;	// 可視の単独AMD64欄
		// 可視の欄かx64の明示を欠く元明細を取得へ進めない
		if( !readCatalogDetailFields( html, id, version, &visibleProducts, &architecture)) {
			error = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
		} else {
			const auto first = architecture.find_first_not_of( L" \t\r\n\f") ;	// 可視欄の値の開始位置
			const auto last	 = architecture.find_last_not_of( L" \t\r\n\f") ;	// 可視欄の値の終了位置
			// HTMLの外側表示空白を除いて単独のAMD64であることを確認する
			if( first == architecture.npos ||
			   std::wstring_view{architecture}.substr( first, last - first + 1U) != L"AMD64") {
				error = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
			}
		}
	}

	// 宣言OSは同detailsの明示値だけを使い、現在PC適用性と区別します
	bool catalogServerProductAlias{} ;	// 同じ原詳細の再読と版照合でだけ成立します
	// 同じ更新の詳細が取得できた場合だけ元定義のOSを再検証する
	if( error == 0 && !definition.catalogTargetOs.empty()) {
		const auto &products  = definition.requireCatalogUniqueInfName
									? visibleProducts
									: html ;											// 名前選択は可視の製品欄
		const bool	windows10 = products.find( L"Windows 10") != std::wstring::npos ;	// 原宣言です
		const bool	windows11 = products.find( L"Windows 11") != std::wstring::npos ;	// 原宣言です
		const bool	later	  = catalogHasWindows10AndLater( products) ;				// 同じ製品の継承宣言だけです
		bool		matches{} ;															// 未知を対応成功にしません
		bool		completeServer = true ;												// 一版の明記を同targetの他Server版へ流用しません
		// 元OS集合との共通部分だけをmetadata条件とします
		for( const auto &os : definition.catalogTargetOs) {
			matches = matches || (os == L"WINDOWS_10" && windows10) ||
					  (os == L"WINDOWS_11" && (windows11 || later)) ;
			const auto release =
				// 一つのexplicit Server版です
				serverIndexRelease( winrt::to_string( os)) ;
			// mixed client/Serverでも全宣言Server版の明記を要求します
			if( release) {
				const bool literal =
					// 元明細にある通常の年号表記
					catalogHasServerIndexRelease( products, *release) ;
				// 同じ詳細の正規版を確認済みの単独Serverだけ製品欄の別表記を再解析します
				if( !literal && definition.catalogTargetOs.size() == 1U &&
				   !observedVersion.empty()) {
					// 同じGUID・AMD64・製品欄から再取得した詳細バージョン
					const auto version =
						readCollectorCatalogServerProductVersion( html, id, *release) ;
					catalogServerProductAlias = version && *version == observedVersion ;
				}

				const bool serverMatches =
					literal || catalogServerProductAlias ;	// 取得前の元Server条件
				matches		   = matches || serverMatches ;
				completeServer = completeServer && serverMatches ;
			}
		}

		// OS装飾の最終判定はこの後の通常INF/Modelsへ残します
		if( !matches || !completeServer) {
			error = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
		}
	}

	// 対象条件の原観測を、同じ更新の取得前応答へ結ぶ
	if( error == 0 &&
	   (definition.clientMinimumBuild || !definition.requiredCatalogHardwareIds.empty() ||
		catalogServerProductAlias)) {
		// 同じ詳細URLと受信した原本文を確認する
		if( page.finalUrl != definition.catalogDetailsUrl || page.httpStatus != 200U ||
		   page.bodyBytes == 0U || page.observedAtUtc <= std::chrono::sys_seconds{} ||
		   page.bodySha256.size() != 64U ||
		   page.bodySha256.find_first_not_of( L"0123456789abcdef") != std::wstring::npos) {
			error = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
		}
	}

	// 最低buildは同update detailsの原可視ownerを確認する
	if( error == 0 && definition.clientMinimumBuild) {
		// 定義が期待する最低buildを同じ詳細本文と照合する
		if( !catalogHasClientMinimumBuild( html, id, *definition.clientMinimumBuild)) {
			error = HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
		} else {
			confirmed.clientMinimumBuild		   = *definition.clientMinimumBuild ;
			confirmed.clientMinimumBuildDetailPage = page ;
		}
	}

	// 同じGUIDの詳細を確定し、別の配布対象を持つ場合は配布票を照会しない
	if( error == 0 && !definition.requiredCatalogHardwareIds.empty()) {
		std::vector<std::wstring> originalIds ;	// 照合済みの公式表全体
		error = verifyCollectorCatalogHardwareIds( html, id, definition.requiredCatalogHardwareIds,
												  &originalIds) ;
		// 次の配布票応答で上書きされる前に詳細観測を保持する
		if( error == 0) {
			confirmed.catalogHardwareScope.emplace( page, std::move( originalIds)) ;
		}
	}

	return error ;
}
//------------------------------------------------------------------------------
/**
 * @brief 同掲載の元配布票に確認済みの本体URLと公表SHA-256を結びます
 * @param[in] html 借用する元配布票本文です
 * @param[in] page 同じ回答の元時刻、長さ、ハッシュです
 * @param[in] definition 公表SHA-256を検査済みの一掲載の定義です
 * @param[in] observedVersion 同じ元詳細で確認した正規四要素版です
 * @param[in,out] confirmed 専用Modelsの場合に原配布票と詳細版を保持します
 * @return 照合成功0、元応答又は公表値の拒否時のHRESULTです
 */
//------------------------------------------------------------------------------
NativeError observeDefinitionCatalogDownload( const std::wstring						  &html,
											 const CollectorInspectionPageObservation &page,
											 const CollectorDefinitionRequest		  &definition,
											 std::wstring						observedVersion,
											 CollectorDefinitionPublicMetadata &confirmed)
{
	NativeError			  error{} ;	// 公表ハッシュの符号化と照合の元結果
	std::array<BYTE, 32U> hash{} ;	// 比較hintを原base64文法へ一意に戻します
	// 同じ二桁のhexだけをbyteへ変換します
	for( std::size_t index = 0U; index < hash.size(); ++index) {
		const auto digit = []( wchar_t value) {
			return value <= L'9' ? value - L'0' : value - L'a' + 10 ;
		} ; // 検証済みhexです
		hash[index] = static_cast<BYTE>( digit( definition.publishedSha256[index * 2U]) * 16 +
										digit( definition.publishedSha256[index * 2U + 1U])) ;
	}

	std::array<wchar_t, 45U> encoded{} ;						// SHA-256のbase64とNULです
	DWORD encodedSize = static_cast<DWORD>( encoded.size()) ;	// Windows APIへの有限容量です
	// 失敗時のGetLastErrorを別の比較errorで上書きしません
	if( error == 0 && !CryptBinaryToStringW( hash.data(), static_cast<DWORD>( hash.size()),
										   CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
										   encoded.data(), &encodedSize)) {
		error = HRESULT_FROM_WIN32( GetLastError()) ;
	}

	// 一つの原fileへURL/hashを同時に結び、複数fileの曖昧選択は保留します
	if( error == 0 && (html.find( L"downloadInformation[0].files[0].url = '" +
								definition.source.payloadUrl + L"';") == std::wstring::npos ||
					  html.find( L"downloadInformation[0].files[0].sha256 = '" +
								std::wstring( encoded.data()) + L"';") == std::wstring::npos ||
					  html.find( L"downloadInformation[0].files[1].") != std::wstring::npos)) {
		error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
	}

	// 同じ配布URL・公表hashを照合した原応答を後続の規約取得で上書きする前に固定します
	if( error == 0 && definition.requireScopedModelsPublication) {
		constexpr std::wstring_view URL_FIELD =
			L"downloadInformation[0].files[0].url" ;	// 同配布fileのURL代入です
		constexpr std::wstring_view SHA_FIELD =
			L"downloadInformation[0].files[0].sha256" ;	// 同配布fileの公表SHA-256代入です
		// 別URLへの遷移、複数の原値または別更新を一件の配布根拠として保持しません
		if( page.finalUrl != definition.catalogDownloadUrl || page.httpStatus != 200U ||
		   page.bodyBytes == 0U || page.observedAtUtc <= std::chrono::sys_seconds{} ||
		   page.bodySha256.size() != 64U ||
		   page.bodySha256.find_first_not_of( L"0123456789abcdef") != std::wstring::npos ||
		   html.find( URL_FIELD) != html.rfind( URL_FIELD) ||
		   html.find( SHA_FIELD) != html.rfind( SHA_FIELD) ||
		   html.find( L"downloadInformation[1].") != std::wstring::npos) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		} else {
			confirmed.catalogDownload.emplace( page, std::move( observedVersion)) ;
		}
	}

	return error ;
}
//------------------------------------------------------------------------------
/**
 * @brief 共有CABの一掲載を元の可視欄と完全対象集合に結びます
 * @param[in] html 借用する有限の元詳細本文です
 * @param[in] page 元詳細本文と同じ転送の原時刻、長さ、ハッシュです
 * @param[in] definition 一掲載だけの版、OS、対象、最低build条件です
 * @param[out] observedVersion 同じ明細の正規四要素版です。失敗時は使用しません
 * @param[out] publishedBytes 原欄が整数のbytesを明示したときだけ設定します
 * @param[in,out] confirmed 照合済みの元詳細と対象表を保持します。失敗時は使用しません
 * @return 照合成功0、元欄、元対象、元サイズの不一致はHRESULTです
 */
//------------------------------------------------------------------------------
NativeError observePairedCatalogDetails( const std::wstring						 &html,
										const CollectorInspectionPageObservation &page,
										const CollectorDefinitionRequest		 &definition,
										std::wstring							 &observedVersion,
										std::optional<std::uint64_t>			 &publishedBytes,
										CollectorDefinitionPublicMetadata		 &confirmed)
{
	std::wstring			  literal ;			// 可視の元バージョン文字列です
	std::wstring			  products ;		// 可視の元製品欄です
	std::wstring			  architecture ;	// 可視の元アーキテクチャ欄です
	std::wstring			  reportedSize ;	// 可視の元サイズ欄です
	std::vector<std::wstring> originalIds ;		// 公式対象表の全行を元表記で保持します
	// 元URL、同じGUIDの可視欄と全対象表を一回の走査で結びます
	if( !validDefinitionCatalogPage( page, definition.catalogDetailsUrl) ||
	   !readCatalogDetailFields( html, definition.catalogUpdateId, literal, &products, &architecture,
								&originalIds, &reportedSize) ||
	   !normalizeCollectorCatalogDetailVersion( literal, observedVersion)) {
		return E_INVALIDARG ;
	}

	// 可視欄の要素を原文字列の寿命内だけ借用して外側の空白を除く
	const auto trimArchitecture = []( const std::wstring_view token) {
		constexpr std::wstring_view spaces = L" \t\r\n\f" ;						// 要素の外側に許す空白
		const auto					start  = token.find_first_not_of( spaces) ;	// 値の最初の位置
		return start == token.npos
				   ? std::wstring_view{}
				   : token.substr( start, token.find_last_not_of( spaces) - start + 1U) ;
	} ;

	const std::wstring_view declared{architecture} ;						// 同じ可視欄を参照する
	const auto				separator = declared.find( L',') ;				// 二要素を区切る元記号
	const auto first = trimArchitecture( declared.substr( 0U, separator)) ;	// 先頭の完全な要素
	const auto second =
		separator == declared.npos
			? std::wstring_view{}
			: trimArchitecture( declared.substr( separator + 1U)) ;	// 併記時の完全な要素
	const bool amd64 = separator == declared.npos
						   ? first == L"AMD64"
						   : (first == L"AMD64" && second == L"X86") ||
								 (first == L"X86" && second == L"AMD64") ;	// 認めるAMD64の明示条件
	// 元明細にAMD64を明示した対象のx64内容検査だけへ進む
	if( !amd64) {
		return HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
	}

	const auto product	 = catalogDetailLower( products) ;					// 可視製品欄の比較用です
	const bool windows10 = product.find( L"windows 10") != product.npos ;	// Windows 10の明示値
	const bool windows11 = product.find( L"windows 11") != product.npos ;	// Windows 11の明示値
	// 宣言したclient系列と、指定時だけ同更新の最低buildを照合します
	if( (definition.catalogTargetOs[0] == L"WINDOWS_10"
			? !windows10
			: !windows11 && !catalogHasWindows10AndLater( products)) ||
	   (definition.clientMinimumBuild &&
		!clientMinimumBuildFieldsMatch( products, architecture, *definition.clientMinimumBuild))) {
		return HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
	}

	auto compared = originalIds ;	// 元の大小文字と順序から独立した比較集合です
	std::ranges::transform( compared, compared.begin(), catalogDetailLower) ;
	std::ranges::sort( compared) ;
	// 同じCABでも相手方の対象集合や元版でこの掲載を補完しません
	if( compared != definition.requiredCatalogHardwareIds ||
	   (!definition.catalogDetailVersion.empty() &&
		observedVersion != definition.catalogDetailVersion)) {
		return HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
	}

	constexpr std::wstring_view suffix = L" bytes" ;		// 丸め値を展開しない原欄の単位
	const auto size = catalogDetailLower( reportedSize) ;	// 単位のASCII caseだけを揃えます
	// 整数のbytesが明記された場合だけ共通封印の長さにします
	if( size.ends_with( suffix)) {
		// サイズ欄から承認した単位を除いた十進数字の範囲
		const auto digits = std::wstring_view{size}.substr( 0U, size.size() - suffix.size()) ;
		// 正の10進整数で今回の有限上限に収まる場合だけ採用します
		if( digits.empty() || digits.size() > 10U ||
		   digits.find_first_not_of( L"0123456789") != digits.npos) {
			return E_INVALIDARG ;
		}

		std::uint64_t bytes{} ;	// 桁数を制限してoverflowなく復元します
		// 有界10桁の原整数を一桁ずつ復元します
		for( const auto digit : digits) {
			bytes = bytes * 10U + static_cast<std::uint64_t>( digit - L'0') ;
		}

		// 元宣言を今回の有限容量未満に切り詰めません
		if( bytes == 0U || bytes > definition.maximumBytes) {
			return E_INVALIDARG ;
		}

		publishedBytes = bytes ;
	}

	// 片方だけに明記された最低buildの証拠も対応する元応答に保持します
	if( definition.clientMinimumBuild) {
		confirmed.clientMinimumBuild		   = definition.clientMinimumBuild ;
		confirmed.clientMinimumBuildDetailPage = page ;
	}

	confirmed.catalogHardwareScope.emplace( page, std::move( originalIds)) ;
	return 0 ;
}
//------------------------------------------------------------------------------
/**
 * @brief 共有CABの配布票が対応掲載と一つの配布ファイルだけを宣言するか確認します
 * @param[in] html 借用する有限の元配布票本文です
 * @param[in] expectedId 同じ配布票のURLに固定した小文字GUIDです
 * @param[out] sha1 公表された元SHA-1のbase64です。なければ空です
 * @return 余分な配布ファイルや別掲載の宣言がなく、公表値の形式が成立する場合true
 */
//------------------------------------------------------------------------------
bool verifyPairedCatalogDownload( const std::wstring_view html, const std::wstring_view expectedId,
								 std::wstring &sha1)
{
	constexpr std::wstring_view update = L"downloadInformation[" ;	// 元票の個別配布宣言
	constexpr std::wstring_view file   = L".files[" ;				// 元票の個別ファイル宣言
	// 配布票の最初の項目で、元の掲載IDを宣言する代入先
	constexpr std::wstring_view updateId = L"downloadInformation[0].updateID" ;
	// 同じ配布票が明記する元掲載IDです
	constexpr std::wstring_view digest = L"downloadInformation[0].files[0].digest" ;
	// SHA-256と別に保持される任意の元SHA-1です
	bool						foundId{} ;	// 元掲載が一意に明記された場合だけtrue
	std::size_t					at{} ;		// 元本文中の配布宣言を確認する次の位置
	// 数値添字の元宣言だけを一つの更新・一つのCABへ限定します
	while( (at = html.find( update, at)) != html.npos) {
		const auto start = at ;	// 今回の元宣言が始まった位置
		at += update.size() ;
		const auto suffix = html.substr( at) ;	// 同じ本文内の残りを借用します
		// scriptが参照する動的変数は配布宣言の数に加えません
		if( suffix.empty() || suffix.front() < L'0' || suffix.front() > L'9') {
			continue ;
		}

		// 追加の元配布、又は追加の固定ファイルを拒否します
		if( !suffix.starts_with( L"0]") || (suffix.substr( 2U).starts_with( file) &&
										  !suffix.substr( 2U + file.size()).starts_with( L"0]"))) {
			return false ;
		}

		const auto entry   = html.substr( start) ;			// 役割IDと元SHA-1は同じ行の代入を読む
		const bool idField = entry.starts_with( updateId) ;	// 原掲載IDを読む箇所です
		// その他の原宣言は既存のURL/SHA-256照合又は固定添字だけを検査します
		if( !idField && !entry.starts_with( digest)) {
			continue ;
		}

		// 掲載IDまたはハッシュの代入先を除いた式の借用範囲
		const auto assignment = entry.substr( idField ? updateId.size() : digest.size()) ;
		const auto equal = assignment.find_first_not_of( L" \t") ;	// 等号直前の原空白を許容します
		// このフィールドの代入を後続行から補完しません
		if( equal == assignment.npos || assignment[equal] != L'=') {
			return false ;
		}

		// 空白を飛ばして値の開始引用符があるべき位置を取得します
		const auto quote = assignment.find_first_not_of( L" \t", equal + 1U) ;
		// 元の単一引用符で囲まれた値だけを読みます
		if( quote == assignment.npos || assignment[quote] != L'\'') {
			return false ;
		}

		// 同じ行で値を閉じる引用符の位置。改行に達した代入は拒否します
		const auto end = assignment.find_first_of( L"'\r\n", quote + 1U) ;
		// 同じ行の中で代入が終わる場合だけ読み取ります
		if( end == assignment.npos || !assignment.substr( end).starts_with( L"';")) {
			return false ;
		}

		const auto value = assignment.substr( quote + 1U, end - quote - 1U) ;	// 原値を借用します
		// 元GUIDが同じ一掲載だけを明示する場合に進みます
		if( idField) {
			// 同じGUIDの二重代入も権限の補完に使用しません
			if( foundId || value != expectedId) {
				return false ;
			}

			foundId = true ;
		} else {
			// 任意の元SHA-1は20バイトのbase64として明記された一つの値だけを保持します
			if( !sha1.empty() || value.size() != 28U || !value.ends_with( L'=') ||
			   value.substr( 0U, 27U).find_first_not_of(
				   L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/") !=
				   value.npos) {
				return false ;
			}

			sha1 = value ;
		}
	}

	return foundId ;
}
} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 単独クライアントまたは版付きServer向けの公開リンクZIPの元機器確認を読み取る
 * @param[in] target 元探索・形式宣言です。同期中だけ借用します
 * @param[in] templates 同一対象が保持する元レコードです。同期中だけ借用します
 * @param[in] payloadUrl 通常選択したURLです。空なら定義の検査だけを行います
 * @return 元機器確認を使わない形式は空、対象形式は同一配布の最新の元審査値です
 * @throws winrt::hresult_error 元条件・有効期間・URL・ハッシュに不一致があります
 * @throws std::runtime_error 元Server条件の形式又はINF根拠が不正です
 * @note 版付きServerでは三つのServer条件と機器確認一件を必須にします。元応答と期限は実取得で確認します
 */
//------------------------------------------------------------------------------
std::optional<CollectorPublicZipDeviceReview> readCollectorPublicZipDeviceReview(
	const winrt::Windows::Data::Json::JsonObject &target,
	const winrt::Windows::Data::Json::JsonArray &templates, std::wstring_view payloadUrl)
{
	const auto requireReview = []( bool valid) {
		// 元の不足を空条件や別配布の根拠へ補完しません
		if( !valid) {
			throw winrt::hresult_error( E_INVALIDARG) ;
		}
	} ; // 同期読み取り内で不一致を一つの診断へ結びます
	const auto discovery = target.GetNamedObject( L"discovery") ;		// 元探索宣言です
	const auto systems	 = discovery.GetNamedArray( L"targetOs") ;		// 元OS全体です
	const bool versioned = discovery.HasKey( L"publicVersionRows") ;	// 版付きServerだけの明示宣言です
	// 機器確認の元審査を公式リンクZIPだけに結びます
	const bool zip = discovery.GetNamedString( L"kind") == L"PUBLIC_LINKS_V1" &&
					 target.GetNamedObject( L"content").GetNamedString( L"format") == L"ZIP" ;
	// 単一OSだけを取得条件に使い、空と複数は補完しません
	const auto declaredOs	 = systems.Size() == 1U ? systems.GetStringAt( 0U) : winrt::hstring{} ;
	const auto serverRelease = versioned ? serverIndexRelease( winrt::to_string( declaredOs))
										 : std::nullopt ;	// 明示Server版を記録に照合します
	// 版付き行を別形式・複数OS・クライアントの元審査へ流用しません
	requireReview( !versioned || (zip && serverRelease.has_value())) ;
	// 既存の他形式と複数OSの対象は元の取得検査を使います
	if( !zip || (!versioned && declaredOs != L"WINDOWS_10" && declaredOs != L"WINDOWS_11")) {
		return std::nullopt ;
	}

	const auto validHash = []( std::wstring_view hash) {
		return hash.size() == 64U && hash != std::wstring( 64U, L'0') &&
			   hash.find_first_not_of( L"0123456789abcdef") == hash.npos ;
	} ; // 同じ原SHA-256の表記だけを受け入れます
	const auto				pageUrl = discovery.GetNamedString( L"pageUrl") ;	// 同対象の公式表です
	// Serverの明示版は元三条件が持ち、レコードのOS欄は共通Server値を使います
	const std::wstring_view wireOs =
		versioned ? std::wstring_view{L"WINDOWS_SERVER"} : std::wstring_view{declaredOs} ;
	std::optional<CollectorPublicZipDeviceReview> selected ;	// 同配布URLの元審査だけです
	std::optional<ServerIndexScope> reviewedScope ;				// 一系列の元審査が結ぶ同じServer条件です
	winrt::hstring					selectedDescription ;		// 審査同時刻の競合を比較します
	bool							hasReview{} ;				// 一件以上の機器確認がある系列です
	bool							hasOther{} ;				// 同系列に機器確認のない元条件がある場合trueです
	// 保持する全版を照合し、一件でも確認を持つ系列に条件なしの履歴を混ぜません
	for( const auto &entry : templates) {
		const auto record	  = entry.GetObject() ;									// 借用する元レコード一件です
		const auto descriptor = record.GetNamedObject( L"acquisitionDescriptor") ;	// 元取得の結合です
		const auto prerequisites = descriptor.GetNamedObject( L"prerequisites") ;	// 元導入条件です
		const auto items		= prerequisites.GetNamedArray( L"items") ;			// 全条件を元順に参照します
		const auto confirmation = std::ranges::find_if( items, []( const auto &item) {
			return item.GetObject().GetNamedString( L"kind") == L"USER_CONFIRMATION" ;
		}) ; // 元の確認は条件の並びに関わらず取得します
		// 機器確認を宣言しない既存系列は元の取得検査へ残します
		if( confirmation == items.end()) {
			hasOther = true ;
			continue ;
		}

		hasReview		  = true ;
		const auto schema = record.GetNamedString( L"schema") ;	// 元審査を保持するレコード形式です
		const bool archive =
			versioned && schema == L"driver-index-record-v7" ;	// 完全ID付きの元審査です
		requireReview( items.Size() == (versioned ? 4U : 1U) &&
					  prerequisites.GetNamedString( L"state") == L"KNOWN" &&
					  prerequisites.GetNamedString( L"reason").empty() &&
					  (schema == L"driver-index-record-v2" || archive) &&
					  record.HasKey( L"archiveHardwareScope") == archive &&
					  record.GetNamedObject( L"targetOs").GetNamedString( L"value") == wireOs &&
					  record.GetNamedObject( L"architecture").GetNamedString( L"value") == L"X64" &&
					  record.GetNamedObject( L"acquisition").GetNamedString( L"value") ==
						  L"STANDARD_INF_ARCHIVE" &&
					  record.GetNamedString( L"inspectionStage") == L"CONTENT_INSPECTED" &&
					  descriptor.GetNamedString( L"format") == L"ZIP") ;
		// 三つの正規条件と一件の確認を同じServer版とproductへ結びます
		if( versioned) {
			const auto scope = readServerIndexTemplateScope( record) ;	// INFへ結んだ三つの元条件です
			requireReview( scope.release == *serverRelease &&
						  (!reviewedScope || *reviewedScope == scope)) ;
			reviewedScope = scope ;
		}

		const auto condition   = (*confirmation).GetObject() ;					// 元の具体的な導入前確認です
		const auto description = condition.GetNamedString( L"description") ;	// 本人確認の元文言です
		const auto descriptionUtf8 = winrt::to_string( description) ;			// 署名索引と同じ長さの単位です
		const auto attestation =
			// 元審査の根拠と時刻です
			descriptor.GetNamedObject( L"attestation") ;
		const auto	 route	 = descriptor.GetNamedArray( L"route") ;		// 同ページからの取得導線です
		const auto	 package = record.GetNamedObject( L"packageEvidence") ;	// 同配布の本体証拠です
		const auto	 digest	 = package.GetNamedObject( L"calculatedHash") ;	// 元ZIPの実測ハッシュです
		const auto	 size	 = package.GetNamedObject( L"size") ;			// 元ZIPの実測サイズです
		const double bytes	 = size.GetNamedNumber( L"valueBytes") ;		// 確認前のJSON数値です
		// 値を変換する前に形式と整数範囲を確認します
		requireReview( condition.Size() == 4U && !descriptionUtf8.empty() &&
					  descriptionUtf8.size() <= 512U &&
					  std::ranges::all_of( descriptionUtf8,
										  []( unsigned char character) {
											  return character >= 32U && character != 127U ;
										  }) &&
					  route.Size() == 1U && size.GetNamedString( L"state") == L"KNOWN" &&
					  bytes >= 1.0 && bytes <= 2147483648.0) ;
		const auto hop = route.GetObjectAt( 0U) ;	// 元配布表からZIPへの一つの原導線です
		CollectorPublicZipDeviceReview review ;		// 全項目が成立してから選択します
		review.pageUrl		 = pageUrl.c_str() ;
		review.pageSha256	 = condition.GetNamedString( L"evidenceSha256").c_str() ;
		review.payloadUrl	 = descriptor.GetNamedString( L"payloadUrl").c_str() ;
		review.payloadSha256 = digest.GetNamedString( L"sha256").c_str() ;
		review.payloadBytes	 = static_cast<std::uint64_t>( bytes) ;
		review.reviewedAt	 = signed_index_json::utc(
			   winrt::to_string( attestation.GetNamedString( L"checkedAtUtc")), E_INVALIDARG) ;
		review.expiresAt = signed_index_json::utc(
			winrt::to_string( attestation.GetNamedString( L"validUntilUtc")), E_INVALIDARG) ;
		requireReview( condition.GetNamedString( L"evidenceUrl") == pageUrl &&
					  attestation.GetNamedString( L"authorityEvidenceUrl") == pageUrl &&
					  attestation.GetNamedString( L"authorityEvidenceSha256") == review.pageSha256 &&
					  hop.GetNamedString( L"evidenceUrl") == pageUrl &&
					  hop.GetNamedString( L"evidenceSha256") == review.pageSha256 &&
					  hop.GetNamedString( L"url") == review.payloadUrl &&
					  digest.GetNamedString( L"state") == L"KNOWN" && validHash( review.pageSha256) &&
					  validHash( review.payloadSha256) &&
					  bytes == static_cast<double>( review.payloadBytes) &&
					  review.reviewedAt > std::chrono::sys_seconds{} &&
					  review.expiresAt > review.reviewedAt &&
					  review.expiresAt - review.reviewedAt <= INDEX_ACQUISITION_MAX_VALIDITY) ;
		// 通常選択のURLに一致する審査だけを今回の取得に使います
		if( !payloadUrl.empty() && review.payloadUrl != payloadUrl) {
			continue ;
		}

		// 同時刻の同配布に二つの異なる確認条件を許しません
		if( selected && selected->reviewedAt == review.reviewedAt &&
		   selected->payloadUrl == review.payloadUrl) {
			requireReview( selected->pageSha256 == review.pageSha256 &&
						  selected->payloadSha256 == review.payloadSha256 &&
						  selected->payloadBytes == review.payloadBytes &&
						  selected->expiresAt == review.expiresAt &&
						  selectedDescription == description) ;
		}

		// 通常の手動条件選択と同じ原審査時刻の順に確定します
		if( !selected || selected->reviewedAt < review.reviewedAt) {
			selected			= std::move( review) ;
			selectedDescription = description ;
		}
	}

	requireReview( (!versioned && !hasReview) || (!hasOther && selected.has_value())) ;
	return selected ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::acquireAsusModelDriverZip(
	ScanSessionId scanSessionId, const CollectorAsusModelDriverZipList &live,
	std::chrono::sys_seconds latestObservedAtUtc, std::chrono::sys_seconds validUntilUtc,
	OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
	IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
	OfficialAcquisitionResult &result)
try {
	result		 = {} ;
	result.state = OfficialAcquisitionState::REJECTED ;
	// 一回の試行を元sessionと本人用保護領域に結び、元行を得ていない場合も通信しない
	if( std::exchange( used_, true) || scanSessionId == 0U ||
	   scanSessionId != session.scanSessionId_ || session.acquiring_ ||
	   workspace.protectionMode() != OfficialWorkspaceMode::CURRENT_USER_INSPECTION ||
	   live.hold != AsusModelDriverZipHold::NONE || !live.row || live.row->os != live.os) {
		result.error = E_INVALIDARG ;
		return result.error ;
	}

	const auto normalizedHash = []( const std::wstring_view hash) {
		return hash.size() == 64U && hash.find_first_not_of( L"0123456789abcdef") == hash.npos ;
	} ; // 応答観測と元行に共通の小文字SHA-256文法
	const auto &row = *live.row ;	// 同じ公式一覧で再照合された元行
	const auto	listUrl =
		// 固定公式一覧の型付きURL
		makeAsusModelDriverZipListUrl( row.model, row.os) ;
	const OfficialAnonymousCdnPlan plan{
		row.model, row.globalPath, L"asus",
		AsusAnonymousCdnPurpose::MODEL_DRIVER_ZIP} ;	// 元行の機種とパスだけで構成する取得計画
	// 応答観測・公開行・共有期限は、同じ元機種、OSと正規化した公表値に限定する
	if( listUrl.empty() || live.page.finalUrl != listUrl || live.page.httpStatus != 200U ||
	   live.page.requestCount != 1U || live.page.bodyBytes == 0U ||
	   live.page.bodyBytes > 2ULL * 1024ULL * 1024ULL || !normalizedHash( live.page.bodySha256) ||
	   live.page.observedAtUtc <= std::chrono::sys_seconds{} ||
	   latestObservedAtUtc < live.page.observedAtUtc || validUntilUtc <= latestObservedAtUtc ||
	   validUntilUtc - live.page.observedAtUtc > INDEX_ACQUISITION_MAX_VALIDITY ||
	   !validAsusAnonymousCdnPlan( plan) || !normalizedHash( row.sha256) ||
	   !std::ranges::equal( row.publishedSha256, row.sha256,
						   []( const wchar_t published, const wchar_t expected) {
							   return (published >= L'A' && published <= L'F'
										   ? static_cast<wchar_t>( published - L'A' + L'a')
										   : published) == expected ;
						   })) {
		result.error = E_INVALIDARG ;
		return result.error ;
	}

	definitionIssuedUtc_ = definitionUtcNow() ;
	// 公式一覧より前に戻った時計や、取得枠を安全に加算できない時計では送信しない
	if( definitionIssuedUtc_ <
		   static_cast<std::uint64_t>( latestObservedAtUtc.time_since_epoch().count()) ||
	   definitionIssuedUtc_ > UINT64_MAX - 900U) {
		result.error = E_INVALIDARG ;
		return result.error ;
	}

	definitionDeadlineUtc_ = definitionIssuedUtc_ + 900U ;
	// 元の共有選択が固定した早い方の排他的なUTC秒
	const auto originalDeadline =
		static_cast<std::uint64_t>( validUntilUtc.time_since_epoch().count()) ;
	std::uint64_t lastObserved = definitionIssuedUtc_ ;	// 一回の転送中に確認した最後のUTC秒
	// 共有選択の元期限を延長せず、送信前から封印後まで時計後退を拒否する
	const auto	  originalWindowError = [&]() noexcept -> NativeError {
		   try {
			   const auto now = definitionUtcNow() ;	// 同じ元取得のUTC時計
			   // 不正時計と処理中の後退を期限内に読み替えない
			   if( now < lastObserved) {
				   return E_INVALIDARG ;
			   }

			   lastObserved = now ;
			   return now < originalDeadline
						  ? NativeError{}
						  : static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_TIMEOUT)) ;
		   } catch( ...) {
			   return E_UNEXPECTED ;
		   }
	} ;
	// TokenHQでは既存の時計・期限枠と共有選択の元期限の両方を同じ同期呼出しで検証する
	const std::function<NativeError()> checkpoint = [&]() {
		const auto error = definitionCheckpoint( cancellation) ;	// 元tokenの送信余裕と協調停止
		return error == 0U ? originalWindowError() : error ;
	} ;
	result.error = checkpoint() ;
	// 不成立の時間窓や取消しでは回線確認後の送信へ進まない
	if( result.error != 0U) {
		// UTCの拒否と同じworkerの取消しを区別する
		if( result.error == HRESULT_FROM_WIN32( ERROR_CANCELLED)) {
			result.state = OfficialAcquisitionState::CANCELLED ;
		}

		return result.error ;
	}

	result.networkCostError = costReader.read( result.networkCost) ;
	// TokenHQの送信前にも従量制・不明回線を自動承認しない
	if( result.networkCostError != 0U ||
	   result.networkCost != OfficialNetworkCostKind::UNRESTRICTED) {
		result.state = OfficialAcquisitionState::AWAITING_NETWORK_CONSENT ;
		result.error = E_ACCESSDENIED ;
		return result.error ;
	}

	scanSessionId_		= scanSessionId ;
	source_.rootUrl		= listUrl ;
	source_.rootHost	= L"www.asus.com" ;
	source_.payloadUrl	= asusAnonymousCdnCanonicalUrl( plan) ;
	source_.payloadHost = L"dlcdnta.asus.com" ;
	pageObservation_	= live.page ;
	maximumBytes_		= MAXIMUM_DEFINITION_PAYLOAD_BYTES ;
	publishedSha256_	= row.sha256 ;
	const OfficialAcquisitionRequest request{
		.url			   = source_.payloadUrl,
		.providerId		   = COLLECTOR_INSPECTION_PROVIDER_ID,
		.resourceId		   = OFFICIAL_PAYLOAD_RESOURCE_ID,
		.workspaceFileName = L"inspection.zip",
		.maximumFileBytes  = maximumBytes_,
		.publishedSha256   = publishedSha256_} ;	// 本文上の表示容量を取得サイズに使わない
	result.error = resolveDefinitionAsusCdn( plan, cancellation, checkpoint, result.auxiliaryHttp) ;
	// 元一覧と同じ公式CDNを解決できなければ共通取得を開始しない
	if( result.error != 0U) {
		// TokenHQの待機中に協調停止した場合は取消しとして保持する
		if( result.error == HRESULT_FROM_WIN32( ERROR_CANCELLED)) {
			result.state = OfficialAcquisitionState::CANCELLED ;
		}

		return result.error ;
	}

	rootVerified_ = true ;
	NativeError windowError{} ;	// 本体を停止させた原期限または時計異常の最初の診断
	// 共通GETの受信とEOFの取消し照会でも、元選択の期限を検査する
	const HttpCancellationCallback payloadStop = [&]() {
		// 元の明示停止を先に保持し、期限由来の停止理由も上書きしない
		if( windowError != 0U || (cancellation && cancellation())) {
			return true ;
		}

		windowError = originalWindowError() ;
		return windowError != 0U ;
	} ;
	OfficialAcquisitionResult acquired ;	// 共通取得と実byte照合の結果
	const auto				  error = session.acquireCore(
		   request, workspace, *this, costReader, []( std::uint64_t, std::uint64_t) {}, payloadStop,
		   acquired, this) ;	// 本体の送信前に同じ共通回線確認を行う
	definitionCdn_.clear() ;
	acquired.auxiliaryHttp = result.auxiliaryHttp ;
	result				   = std::move( acquired) ;
	// 原選択の期限で取得を止めた場合は、共通の取消し結果へ元理由を復元する
	if( error != 0U) {
		// 外部取消しや他のHTTP・本体検証エラーは元結果を保持する
		if( error == HRESULT_FROM_WIN32( ERROR_CANCELLED) && windowError != 0U) {
			result.state = OfficialAcquisitionState::REJECTED ;
			result.error = windowError ;
		}

		return result.error ;
	}

	windowError = originalWindowError() ;
	// 全受信後の実ハッシュ計算中にも到来し得る元期限を、成功と封印の公開前に確かめる
	if( windowError != 0U) {
		payloadVerified_ = false ;
		session.lastAcquiredResult_.reset() ;
		result.state		 = OfficialAcquisitionState::REJECTED ;
		result.acquisitionId = 0U ;
		result.inspectionPath.clear() ;
		const auto discarded = workspace.discardFile(
			request.workspaceFileName) ;	// 同じ保護領域の追跡済みファイルだけを処分する
		result.error = discarded != 0U ? discarded : windowError ;
		return result.error ;
	}

	return 0U ;
} catch( const std::bad_alloc &) {
	definitionCdn_.clear() ;
	result.state = OfficialAcquisitionState::FAILURE ;
	result.error = E_OUTOFMEMORY ;
	return result.error ;
} catch( ...) {
	definitionCdn_.clear() ;
	result.state = OfficialAcquisitionState::FAILURE ;
	result.error = E_UNEXPECTED ;
	return result.error ;
}

//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
NativeError CollectorInspectionAcquisition::acquireDefinition(
	ScanSessionId scanSessionId, const CollectorDefinitionRequest &definition,
	OfficialAcquisitionSession &session, OfficialDownloadWorkspace &workspace,
	IOfficialNetworkCostReader &costReader, const HttpCancellationCallback &cancellation,
	OfficialAcquisitionResult &result, CollectorDefinitionMetadataObservation &metadata,
	CollectorDefinitionPublicMetadata *confirmed, const CollectorDefinitionRequest *companion,
	CollectorDefinitionPublicMetadata *companionConfirmed)
try {
	result	 = {} ;
	metadata = {} ;
	// 未認証hintを成功metadataとして返しません
	if( confirmed != nullptr) {
		*confirmed = {} ;
	}

	// 第二掲載にも別の出力を使い、前の成功観測は通信前に破棄します
	if( companionConfirmed != nullptr) {
		*companionConfirmed = {} ;
	}

	const auto &source = definition.source ;								// 外側callerの未認証候補です
	const std::array<std::wstring_view, 1U> roots{source.rootHost} ;		// 今回のexact起点hostです
	const std::array<std::wstring_view, 1U> payloads{source.payloadHost} ;	// 今回の明示配布hostです
	const auto							   &staticDownload =
		definition.staticDownload ;								// 初回の原本文と確認済み版に結ぶ静的配布
	const auto &reviewedZip = definition.reviewedSerialZip ;	// 同じ元掲載から取得する審査済みZIPです
	// 不正/再使用/session不一致はmetadata要求前に拒否します
	if( std::exchange( used_, true) || scanSessionId == 0U ||
	   scanSessionId != session.scanSessionId_ || definition.maximumBytes == 0U ||
	   definition.maximumBytes > MAXIMUM_DEFINITION_PAYLOAD_BYTES ||
	   !exactInspectionHost( source.rootHost) || !exactInspectionHost( source.payloadHost) ||
	   validateOfficialHttpsUrl( source.rootUrl, roots) != 0 ||
	   validateOfficialHttpsUrl( source.payloadUrl, payloads) != 0) {
		return E_INVALIDARG ;
	}

	const bool paired = companion != nullptr ;	// 同じ元CABに二掲載の根拠を要求する取得です
	// 第二掲載と別出力が揃い、共通の取得policyを満たす場合だけ通信します
	if( paired != (companionConfirmed != nullptr) ||
	   (paired && (confirmed == nullptr || confirmed == companionConfirmed ||
				   !validDefinitionCatalogPair( definition, *companion)))) {
		return E_INVALIDARG ;
	}

	// 明示転送を別protocol・規約ZIPへ流用せず、同じ公式リンクでだけ使う
	if( !definition.payloadRedirectHost.empty() &&
	   (definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK ||
		!exactInspectionHost( definition.payloadRedirectHost) ||
		definition.payloadRedirectHost == source.payloadHost || definition.publicVersionRow ||
		definition.publicZipDeviceReview || !definition.staticTermsJson.empty() ||
		!source.payloadUrl.starts_with( L"https://" + source.payloadHost + L"/") ||
		!source.payloadUrl.ends_with( L".exe"))) {
		return E_INVALIDARG ;
	}

	std::wstring detailVersion ;	// 同protocolの完全版literalだけを非通信で検査します
	// 新scopeを別protocol/他OS/不正値から落として取得しません
	if( definition.clientMinimumBuild &&
	   (!isSupportedClientMinimumBuild( *definition.clientMinimumBuild) ||
		definition.protocol != CollectorDefinitionProtocol::CATALOG_SEARCH ||
		definition.catalogTargetOs != std::vector<std::wstring>{L"WINDOWS_11"})) {
		return E_INVALIDARG ;
	}

	// Catalog以外の期待値や不正な四要素をmetadata前に拒否します
	if( !definition.catalogDetailVersion.empty() &&
	   (definition.protocol != CollectorDefinitionProtocol::CATALOG_SEARCH ||
		!normalizeCollectorCatalogDetailVersion( definition.catalogDetailVersion, detailVersion) ||
		detailVersion != definition.catalogDetailVersion)) {
		return E_INVALIDARG ;
	}

	const bool requiresCatalogHardwareScope =
		!definition.requiredCatalogHardwareIds.empty() ;	// 配布対象の原観測を必要とする定義
	// 明示対象付き定義は専用protocolと原観測を渡せる取得に限る
	if( requiresCatalogHardwareScope &&
	   (definition.protocol != CollectorDefinitionProtocol::CATALOG_SEARCH ||
		confirmed == nullptr)) {
		return E_INVALIDARG ;
	}

	const auto &deviceReview =
		definition.publicZipDeviceReview ;	// 今回の公開リンクZIPだけの元審査です
	const auto deviceReviewActive = [&]() {
		const auto seconds = definitionUtcNow() ;	// 待機と期限に使う同じUTC時計です
		// 未確認時計を元審査の有効期間へ補完しません
		if( seconds == 0U || seconds > static_cast<std::uint64_t>( INT64_MAX)) {
			return false ;
		}

		const std::chrono::sys_seconds now{
			std::chrono::seconds{static_cast<std::int64_t>( seconds)}} ;
		return deviceReview->reviewedAt <= now && now < deviceReview->expiresAt ;
	} ; // 元審査の存在を先に確認した同期処理だけが呼び出します
	// 期限外や別の配布へ機器確認の元審査を使い回しません
	if( deviceReview &&
	   (definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK || confirmed == nullptr ||
		deviceReview->pageUrl != source.rootUrl || deviceReview->payloadUrl != source.payloadUrl ||
		deviceReview->payloadBytes == 0U || deviceReview->payloadBytes > definition.maximumBytes ||
		!deviceReviewActive())) {
		return E_ACCESSDENIED ;
	}

	// 専用Modelsの配布根拠は同更新の公式対象を確認する取得でだけ読み取ります
	if( definition.requireScopedModelsPublication && !requiresCatalogHardwareScope) {
		return E_INVALIDARG ;
	}

	const bool releaseIndex =
		definition.protocol ==
		CollectorDefinitionProtocol::PUBLIC_RELEASE_INDEX ;	// 三頁形式のHTTPだけへ適用します
	// 未認証の条件不足や別protocolへ三頁の信頼境界を持ち込みません
	if( releaseIndex != static_cast<bool>( definition.releaseIndex) ||
	   (releaseIndex && source.payloadHost != source.rootHost)) {
		return E_INVALIDARG ;
	}

	std::chrono::sys_seconds zipFirstObserved ;		// 元の掲載を選択したUTC秒です
	std::chrono::sys_seconds zipLatestObserved ;	// 時計後退を検出する再確認時のUTC下限です
	// 元時刻と再確認後の時計下限を、同期取得の終了まで借用します
	const auto				 zipActive = [&] {
		  // 取得前に元承認と審査時刻の期限を照合する現在時刻。単位はUTC秒
		  const auto now = std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now()) ;
		  // ページ受信の元時刻を確定するものと同じUTC時計です
		  return now >= zipLatestObserved && now - zipFirstObserved < INDEX_ACQUISITION_MAX_VALIDITY ;
	  } ;
	// 同じ私有取得の閉じた条件だけを、公開リンクの通常経路に混ぜず適用します
	if( reviewedZip) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		const auto &first = reviewedZip->firstPage ;	// 初回の未認証観測と配布の組です
		// 審査済みZIPから到達を許可する唯一の転送先host
		const std::array<std::wstring_view, 1U> destinations{reviewedZip->redirectHost} ;
		// 審査した第三のhostを含まない最終ZIPの起点です
		// 元公表ハッシュと私有審査を混同せず、競合する取得形式を拒否します
		if( definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK ||
		   confirmed == nullptr || staticDownload || definition.publicVersionRow ||
		   definition.reviewedDirectory || deviceReview ||
		   !definition.payloadRedirectHost.empty() || !definition.publishedSha256.empty() ||
		   !definition.publishedSha512.empty() || !definition.staticTermsJson.empty() ||
		   definition.archiveTermsReviewExpiry || !definition.expectedEulaRevision.empty() ||
		   !definition.expectedEulaTextSha256.empty() ||
		   !validCollectorTitledDownloadPolicy( reviewedZip->policy) ||
		   source.href != source.payloadUrl || source.payloadUrl != reviewedZip->selection.href ||
		   !source.payloadUrl.starts_with( reviewedZip->policy.hrefPrefix) ||
		   source.rootUrl == source.payloadUrl || source.rootUrl == reviewedZip->redirectUrl ||
		   !exactInspectionHost( reviewedZip->redirectHost) ||
		   reviewedZip->redirectHost == source.payloadHost ||
		   validateOfficialHttpsUrl( reviewedZip->redirectUrl, destinations) != 0 ||
		   reviewedZip->reviewedBytes != definition.maximumBytes ||
		   reviewedZip->reviewedSha256.size() != 64U ||
		   reviewedZip->reviewedSha256.find_first_not_of( L"0123456789abcdef") !=
			   std::wstring::npos ||
		   first.finalUrl != source.rootUrl || first.requestCount != 1U ||
		   first.httpStatus != HTTP_STATUS_OK || first.bodyBytes == 0U ||
		   first.bodyBytes > 2U * 1024U * 1024U || first.bodySha256.size() != 64U ||
		   first.bodySha256.find_first_not_of( L"0123456789abcdef") != std::wstring::npos ||
		   first.observedAtUtc <= std::chrono::sys_seconds{}) {
			return E_INVALIDARG ;
		}

		zipFirstObserved  = first.observedAtUtc ;
		zipLatestObserved = zipFirstObserved ;
		// 元期限が無効な選択を通信で延長しません
		if( !zipActive()) {
			return HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
		}
#else
		return E_NOTIMPL ;
#endif
	}

	// 版付き行を元審査のない取得や他protocol、相対リンクへ流用しません
	if( definition.publicVersionRow &&
	   (definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK ||
		source.href != source.payloadUrl || !deviceReview)) {
		return E_INVALIDARG ;
	}

	// 静的表の再確認をほかの選択条件や別の配布先と混ぜない
	if( staticDownload &&
	   (definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK || confirmed == nullptr ||
		definition.publicVersionRow || definition.reviewedDirectory || definition.gooGet ||
		!definition.payloadRedirectHost.empty() || source.href != source.payloadUrl ||
		source.payloadUrl != staticDownload->reviewedUrl ||
		staticDownload->reviewedBytes != definition.maximumBytes ||
		staticDownload->reviewedSha256.size() != 64U ||
		staticDownload->selectionPageSha256.size() != 64U)) {
		return E_INVALIDARG ;
	}

	const auto &reviewedDirectory =
		definition.reviewedDirectory ;	// 同じ元二頁を実際に再照合する私有条件
	// 私有版別EXEを従来選択、転送、別規約又は公開候補の根拠に流用しない
	if( reviewedDirectory &&
	   (definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK || confirmed == nullptr ||
		definition.publicVersionRow || deviceReview || !definition.payloadRedirectHost.empty() ||
		!definition.publishedSha256.empty() || !definition.publishedSha512.empty() ||
		!definition.staticTermsJson.empty() || definition.archiveTermsReviewExpiry ||
		!definition.expectedEulaRevision.empty() || !definition.expectedEulaTextSha256.empty() ||
		source.rootUrl != reviewedDirectory->policy.productUrl ||
		source.rootHost != source.payloadHost || source.href != source.payloadUrl ||
		source.payloadUrl != reviewedDirectory->expected.payloadUrl ||
		reviewedDirectory->expected.publishedBytes == 0U ||
		reviewedDirectory->expected.publishedBytes > definition.maximumBytes ||
		reviewedDirectory->expected.publishedBytes > COLLECTOR_REVIEWED_DIRECTORY_MAXIMUM_BYTES)) {
		return E_INVALIDARG ;
	}

	const auto &gooGet = definition.gooGet ;	// 元の選択と固定パッケージ定義です
	const bool	gooGetProtocol =
		// 専用取得の区分です
		definition.protocol == CollectorDefinitionProtocol::GOOGET_INDEX ;
	// GooGetの取得文脈や確認結果を、別protocolまたは旧配布条件へ流用させない
	if( gooGetProtocol != static_cast<bool>( gooGet) ||
	   (gooGet &&
		(confirmed == nullptr || definition.publicVersionRow || reviewedDirectory || deviceReview ||
		 !definition.payloadRedirectHost.empty() || !definition.staticTermsJson.empty() ||
		 definition.archiveTermsReviewExpiry || !definition.expectedEulaRevision.empty() ||
		 !definition.expectedEulaTextSha256.empty() || !definition.publishedSha256.empty() ||
		 !definition.publishedSha512.empty() || source.rootHost != L"packages.cloud.google.com" ||
		 source.payloadHost != source.rootHost ||
		 source.rootUrl != gooGet->policy.repositoryUrl + L"/index" ||
		 source.rootUrl != gooGet->expected.page.finalUrl || source.href != source.payloadUrl ||
		 source.payloadUrl != gooGet->expected.package.payloadUrl ||
		 definition.maximumBytes > COLLECTOR_GOOGET_MAXIMUM_BYTES))) {
		return E_INVALIDARG ;
	}

	const auto &wch = definition.wch ;	// 固定WCH照会と最初の配布選択
	const bool	wchProtocol =
		// 同形式の取得だけ
		definition.protocol == CollectorDefinitionProtocol::WCH_PUBLIC_DOWNLOAD ;
	// 数値配布を別の取得文脈や、公表hash・転送の既存手順と共用しない
	if( wchProtocol != static_cast<bool>( wch) ||
	   (wch &&
		(confirmed == nullptr || definition.publicVersionRow || reviewedDirectory || deviceReview ||
		 staticDownload || !definition.payloadRedirectHost.empty() ||
		 !definition.staticTermsJson.empty() || definition.archiveTermsReviewExpiry ||
		 !definition.expectedEulaRevision.empty() || !definition.expectedEulaTextSha256.empty() ||
		 !definition.publishedSha256.empty() || !definition.publishedSha512.empty()))) {
		return E_INVALIDARG ;
	}

	std::chrono::sys_seconds wchFirstObserved ;		// 同配布の期限を決める最初の元時刻
	std::chrono::sys_seconds wchLatestObserved ;	// 時計の後退を検出する同配布の観測下限
	// 公式応答の受領時刻と同じUTC時計だけを使い、取得中も初回の期限を維持する
	const auto				 wchActive = [&wchFirstObserved, &wchLatestObserved] {
		  const auto now =
			  std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now()) ;	// 現UTC
		  return now >= wchLatestObserved && now - wchFirstObserved < INDEX_ACQUISITION_MAX_VALIDITY ;
	} ;
	// 期待値の閉形式と原期限の成立前は、公式照会も始めない
	if( wch) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		// 確認する完全URL以外に数値配布の取得を許可しない
		if( !isCollectorWchSelection( wch->policy, wch->expected) ||
		   source.rootHost != WCH_PUBLIC_METADATA_HOST ||
		   source.rootUrl != wch->policy.metadataUrl || source.payloadHost != L"file.wch.cn" ||
		   source.href != source.payloadUrl ||
		   source.payloadUrl != wch->expected.download.downloadUrl) {
			return E_INVALIDARG ;
		}

		wchFirstObserved  = wch->expected.page.observedAtUtc ;
		wchLatestObserved = wchFirstObserved ;
		// 後退や原期限切れを再照会で更新しない
		if( !wchActive()) {
			return HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
		}
#else
		return E_NOTIMPL ;
#endif
	}

	// 元観測は取得側で更新せず、時計後退と期限超過を同じ条件で止める
	const auto gooGetActive = [&]() {
		const auto oldest = gooGet->expected.page.observedAtUtc.time_since_epoch()
								.count() ;		// 最初の索引選択UTC秒です
		const auto now = definitionUtcNow() ;	// 同取得の時計です
		const auto lifetime =
			std::chrono::duration_cast<std::chrono::seconds>( INDEX_ACQUISITION_MAX_VALIDITY)
				.count() ;	// 原観測に加算できる既存の最大有効期間です
		return oldest > 0 && now >= static_cast<std::uint64_t>( oldest) &&
			   now - static_cast<std::uint64_t>( oldest) < static_cast<std::uint64_t>( lifetime) ;
	} ;
	// 取得前に選択の版・経路を検査し、過去の応答からダウンロードを再開しない
	if( gooGet) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		// 元索引を取得する前に宣言と未認証配布の一致を求める
		if( !isCollectorGooGetRepository( gooGet->policy.repositoryUrl, gooGet->policy.packageName,
										gooGet->policy.poolName) ||
		   !isCollectorGooGetPackage( gooGet->expected.package, gooGet->policy.packageName,
									 gooGet->policy.poolName)) {
			return E_INVALIDARG ;
		}

		// 期限が成立しない旧選択は再取得で救済しない
		if( !gooGetActive()) {
			return HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
		}
#else
		return E_NOTIMPL ;
#endif
	}

	scanSessionId_		 = scanSessionId ;
	source_				 = source ;
	payloadRedirectHost_ = definition.payloadRedirectHost ;
	maximumBytes_		 = definition.maximumBytes ;
	publishedSha256_	 = definition.publishedSha256 ;
	publishedSha512_	 = definition.publishedSha512 ;
	// 公表hash hintの文法自体をHTTP前に固定します
	if( !publishedSha256_.empty() &&
	   (publishedSha256_.size() != 64U ||
		publishedSha256_.find_first_not_of( L"0123456789abcdef") != std::wstring::npos)) {
		return E_INVALIDARG ;
	}

	// 公表SHA-512にも算法固有の有限文法を課します
	if( !publishedSha512_.empty() &&
	   (publishedSha512_.size() != 128U ||
		publishedSha512_.find_first_not_of( L"0123456789abcdef") != std::wstring::npos)) {
		return E_INVALIDARG ;
	}

	const auto archiveReviewActive = [&]() {
		// 元審査期限がある場合に限り、同じ時計で各通信前の有効期間を照合します
		if( !definition.archiveTermsReviewExpiry) {
			return true ;
		}

		const auto end =
			// 元期限のUTC秒です
			definition.archiveTermsReviewExpiry->time_since_epoch().count() ;
		const auto now = definitionUtcNow() ;	// この取得と同じ有限時計です
		return end > 0 && now != 0U && now < static_cast<std::uint64_t>( end) ;
	} ; // 一回の取得中だけ元定義と時計を借用します
	std::optional<IndexAcquisitionTerms> archiveTerms ;	// 審査済みの配布にだけある原規約証拠です
	// ZIP規約を別形式や期限外の配布、確認結果を受け取れない取得へ渡しません
	if( definition.archiveTermsReviewExpiry) {
		// 規約の対応経路と有効期限、確認結果の出力先が揃った場合だけ進む
		if( definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK ||
		   confirmed == nullptr || !archiveReviewActive()) {
			return E_ACCESSDENIED ;
		}

		archiveTerms =
			signed_index_acquisition::readCollectorArchiveTermsValue( definition.staticTermsJson) ;
		const auto &notice	= *archiveTerms->archiveNotice ;				// 共通文法で検査した外側ZIPの固定値です
		const auto &binding = *archiveTerms->textDocument->htmlExtraction ;	// 元配布ページの根拠です
		// 定義で選んだ公式起点と元証拠の不一致を取得前に拒否します
		if( binding.bindingEvidenceUrl != winrt::to_string( source.rootUrl) ||
		   notice.archiveSizeBytes > maximumBytes_) {
			return E_ACCESSDENIED ;
		}

		maximumBytes_ = notice.archiveSizeBytes ;
	}

	std::optional<IndexAcquisitionTerms> staticDefinition ;	// ZIPに依存しない型付き元規約
	// 不正な定義を本文取得後まで保留せず、その配布ページを開く前に受理形を確認する
	if( !archiveTerms && !definition.staticTermsJson.empty()) {
		staticDefinition = signed_index_acquisition::readTermsValue( definition.staticTermsJson) ;
	}

	const bool linkedTerms = staticDefinition && staticDefinition->textDocument &&
							 staticDefinition->textDocument->htmlExtraction &&
							 staticDefinition->textDocument->htmlExtraction->profile ==
								 LINKED_STATIC_TERMS_PROFILE ;	// 二段の公式規約
	// 二段規約は元アンカーを読む公開配布と同じ製品ページにだけ結合する
	if( linkedTerms &&
	   (definition.protocol != CollectorDefinitionProtocol::PUBLIC_LINK || confirmed == nullptr ||
		staticDefinition->textDocument->htmlExtraction->bindingEvidenceUrl !=
			winrt::to_string( source.rootUrl))) {
		return E_ACCESSDENIED ;
	}

	// 初回条件を別形式や任意転送先への取得許可に使いません
	if( definition.linkedTermsFirstCollection &&
	   (!linkedTerms || !definition.payloadRedirectHost.empty() ||
		source.href != source.payloadUrl)) {
		return E_ACCESSDENIED ;
	}

	// 元審査済みZIPのバイト数で本体応答を制限します
	if( deviceReview) {
		maximumBytes_ = std::min( maximumBytes_, deviceReview->payloadBytes) ;
	}

	result.networkCostError = costReader.read( result.networkCost) ;
	// 未知/従量制回線へ定義のcopyだけで同意を発行しません
	if( result.networkCostError != 0 ||
	   result.networkCost != OfficialNetworkCostKind::UNRESTRICTED) {
		result.state = OfficialAcquisitionState::AWAITING_NETWORK_CONSENT ;
		result.error = E_ACCESSDENIED ;
		return result.error ;
	}

	std::wstring html ;				// 同native I/Oが所有する現在本文です
	std::wstring eulaRevision ;		// 同取得parserだけが確認する現在の必須revisionです
	std::wstring eulaTextSha256 ;	// 同parser全文からだけ計算します
	std::wstring finalUrl ;			// 相対anchorの同一origin baseです
	std::optional<CollectorDefinitionStaticTermsObservation>
									   staticTerms ;	// 成功時だけcommitする独立観測です
	CollectorInspectionPageObservation apiPage ;		// NVIDIAの原API観測をdetailsで上書きしません
	CollectorDefinitionPublicMetadata  catalog ;		// 第一掲載だけの詳細、対象と配布票の原観測です
	CollectorDefinitionPublicMetadata
		companionCatalog ;	// 第二掲載だけの詳細、対象と配布票の原観測です
	std::optional<std::uint64_t>
		catalogPublishedSize ;	// 元掲載が整数のbytesを明示した場合だけ渡します
	std::shared_ptr<const PublicReleaseIndexSelection>
		checkedReleaseIndex ;	// 照合した三頁だけを同runで保持します
	std::shared_ptr<const CollectorReviewedDirectorySelection>
											checkedReviewedDirectory ;	// 同じ取得の元二頁と元長
	std::optional<CollectorGooGetSelection> checkedGooGet ;				// 同配布を再確認した実索引の観測です
	std::shared_ptr<const CollectorWchMetadataSelection> checkedWch ;	// 同じ元応答を確認した実観測
	// 個々のmetadata失敗も実数を保持し、成功JSONから観測を復元しません
	const auto											 fetch = [&]( std::wstring_view url) {
		  // 同じ元I/OのHRESULTを他のmetadata分類で上書きしません
		  const NativeError error = http_.getCollectorInspectionPage(
			  url, source.rootHost, cancellation, html, finalUrl, &pageObservation_, &pageTransfer_,
			  nullptr, false, !staticDownload && !reviewedZip && !paired && !linkedTerms) ;
		  metadata.requests += pageTransfer_.attemptedRequests() ;
		  metadata.bodyBytes += pageTransfer_.bodyBytesRead() ;
		  metadata.httpStatus = pageTransfer_.terminalStatus() ;
		  return error ;
	  } ;
	NativeError error{} ;	// 元HTTPと内容拒否を混同しない結果です
	// 同じ元JSON・長さ・配布値を実照会で確認し、変更があれば本体要求を作らない
	if( wch) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		CollectorWchMetadataSelection  renewed ;	// 今回の公式JSONだけの配布情報と観測
		// 同期中だけ取消しと元期限を借用し、再照会も期限切れ後には送らない
		const HttpCancellationCallback recheckStop = [&] {
			return (cancellation && cancellation()) || !wchActive() ;
		} ;
		error = readCollectorWchMetadata( *this, wch->policy, renewed, pageTransfer_, recheckStop) ;
		metadata.requests	 = pageTransfer_.attemptedRequests() ;
		metadata.bodyBytes	 = pageTransfer_.bodyBytesRead() ;
		metadata.httpStatus	 = pageTransfer_.terminalStatus() ;
		const auto &expected = wch->expected ;	// 最初の配布選択の未認証期待値
		// 同じ番号・版であっても本文が変わった場合は元選択への再確認とみなさない
		if( error == 0 && (renewed.download.releaseKey != expected.download.releaseKey ||
						  renewed.download.packageVersion != expected.download.packageVersion ||
						  renewed.download.downloadUrl != expected.download.downloadUrl ||
						  renewed.page.bodySha256 != expected.page.bodySha256 ||
						  renewed.page.bodyBytes != expected.page.bodyBytes ||
						  renewed.page.observedAtUtc < wchFirstObserved)) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		}

		// 最新の観測時刻は時計後退の下限にだけ使い、期限を再計算しない
		if( error == 0) {
			wchLatestObserved = renewed.page.observedAtUtc ;
			// 本文取得前の期限切れは、本体アクセスより先に返す
			if( !wchActive()) {
				error = HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
			} else {
				pageObservation_ = renewed.page ;
				exactPayloadUrl_ = true ;
				checkedWch =
					std::make_shared<const CollectorWchMetadataSelection>( std::move( renewed)) ;
			}
		}
#else
		error = E_NOTIMPL ;
#endif
	}
	// 本体取得前に同じ公式索引を実際に読み、配布tupleを再確認する
	else if( gooGet) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		CollectorGooGetSelection renewed ;	// 同じ取得の最新索引で確認した原値です
		error = readDefinitionGooGetIndex( gooGet->policy, renewed, pageTransfer_, cancellation) ;
		metadata.requests	= pageTransfer_.attemptedRequests() ;
		metadata.bodyBytes	= pageTransfer_.bodyBytesRead() ;
		metadata.httpStatus = pageTransfer_.terminalStatus() ;
		// 配布名・版・SHA-256または観測時系列が変わった場合は本体を要求しない
		if( error == 0 && (renewed.package != gooGet->expected.package ||
						  renewed.page.observedAtUtc < gooGet->expected.page.observedAtUtc)) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		}

		// 元の索引から決まる期限の中で検証済みの原配布だけを封印へ渡す
		if( error == 0 && !gooGetActive()) {
			error = HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
		}

		// 取得sessionに渡すSHA-256は読み直した原索引からだけ設定する
		if( error == 0) {
			pageObservation_ = renewed.page ;
			publishedSha256_ = renewed.package.sha256 ;
			exactPayloadUrl_ = true ;
			checkedGooGet	 = std::move( renewed) ;
		}
#else
		error = E_NOTIMPL ;
#endif
	}
	// 私有版別の元二頁と元配布行が成立した場合だけ、完全URLと掲載長を本体要求へ結ぶ
	else if( reviewedDirectory) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		// 同じ期限・元hostと実転送観測を二頁とも借用する
		const auto read = [&]( const std::wstring_view url, std::wstring &text,
							  CollectorInspectionPageObservation &observation) {
			std::vector<std::byte> raw ;	// 当該頁の元応答だけを一時保持する
			const auto fetched = readDefinitionMetadata( url, source.rootHost, false, raw, text,
														observation, pageTransfer_, cancellation,
														false) ;	// 元頁で転送を許可しない実I/O
			metadata.requests += pageTransfer_.attemptedRequests() ;
			metadata.bodyBytes += pageTransfer_.bodyBytesRead() ;
			metadata.httpStatus = pageTransfer_.terminalStatus() ;
			pageObservation_	= observation ;
			return fetched ;
		} ;
		CollectorReviewedDirectorySelection renewed ;	// 実二頁と初回の観測下限を保持する結果
		error = selectCollectorReviewedDirectoryRoute( reviewedDirectory->policy, read, renewed,
													  &reviewedDirectory->expected) ;
		// 同じ掲載長が確定するまで本体取得状態を作らない
		if( error == 0) {
			source_.rootUrl		  = renewed.pages.back().finalUrl ;
			exactPayloadUrl_	  = true ;
			maximumBytes_		  = renewed.publishedBytes ;
			reviewedPayloadBytes_ = renewed.publishedBytes ;
			checkedReviewedDirectory =
				std::make_shared<const CollectorReviewedDirectorySelection>( std::move( renewed)) ;
		}
#else
		error = E_NOTIMPL ;
#endif
	}
	// 三頁を同じselectorへ再入力し、候補hash・実URL・原行が変われば取得前に止めます
	else if( releaseIndex) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
		error = verifyDefinitionReleaseIndex( definition, cancellation, metadata, html,
											 checkedReleaseIndex) ;
#else
		error = E_NOTIMPL ;
#endif
	}
	// 公開page形式は同じ実anchorを再確認してからpayloadへ進みます
	else if( definition.protocol == CollectorDefinitionProtocol::PUBLIC_LINK) {
		// 汎用anchorには公表hash parserがないため、hintを公表根拠へ昇格させません
		if( !publishedSha256_.empty() || !publishedSha512_.empty()) {
			return E_INVALIDARG ;
		}

		error = fetch( source.rootUrl) ;
		// 元ページから配布を再選択し、画面全体の可変部分は版やリンクの根拠にしません
		if( error == 0 && reviewedZip) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
			CollectorTitledDownload current ;				// 同じ公式ページが今表示する版・配布名・元リンクです
			const auto &expected = reviewedZip->selection ;	// 元審査と一致した最初の選択です
			// URLの出典、時系列と配布の全原値が一致してから本体取得へ進みます
			if( finalUrl != source.rootUrl || pageObservation_.requestCount != 1U ||
			   pageObservation_.observedAtUtc < reviewedZip->firstPage.observedAtUtc ||
			   !selectCollectorTitledDownload( html, reviewedZip->policy, current) ||
			   current.href != expected.href || current.title != expected.title ||
			   current.version != expected.version) {
				error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
			} else {
				zipLatestObserved = pageObservation_.observedAtUtc ;
				// 取得前に初回選択からの元期限を再確認します
				if( !zipActive()) {
					error = HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
				} else {
					exactPayloadUrl_		= true ;
					payloadRedirectHost_	= reviewedZip->redirectHost ;
					reviewedZipRedirectUrl_ = reviewedZip->redirectUrl ;
				}
			}
#else
			error = E_NOTIMPL ;
#endif
		}
		// 初回と同じ本文から同じ版を再選択できた場合だけ原配布URLを解放します
		else if( error == 0 && staticDownload) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
			CollectorPublicVersionRow current ;	// 同じ製品・配布区分・対象欄の再選択
			// 元本文・最終URL・版が変われば本体へ進めない
			if( finalUrl != source.rootUrl ||
			   pageObservation_.bodySha256 != staticDownload->selectionPageSha256 ||
			   !selectCollectorStaticDownload( html, staticDownload->policy, current) ||
			   current.href != source.payloadUrl ||
			   current.version != staticDownload->reviewedVersion) {
				error = HRESULT_FROM_WIN32( ERROR_NOT_FOUND) ;
			} else {
				exactPayloadUrl_ = true ;
			}
#else
			error = E_NOTIMPL ;
#endif
		}
		// 行を再選択し、変更・競合・選択済み版にないhrefへの本体要求を止めます
		else if( error == 0 && definition.publicVersionRow) {
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
			const auto &expected = *definition.publicVersionRow ;	// 取得前に再確認する同じ元行です
			CollectorPublicVersionRow current ;						// 同じ公式頁から再選択します
			// 最終起点、元hrefと原版が揃う場合だけ同じURLへ送信します
			if( finalUrl != source.rootUrl ||
			   !selectCollectorPublicVersionRow( html, expected.policy, current) ||
			   current.href != source.href || current.version != expected.version) {
				error = HRESULT_FROM_WIN32( ERROR_NOT_FOUND) ;
			} else {
				exactPayloadUrl_ = true ;
			}
#else
			error = E_NOTIMPL ;
#endif
		}
		// 従来形式は実最終URLに相対hrefを結び、同一の再掲を一配布として扱います
		else if( error == 0) {
			auto resolved	 = source ;	// 実最終URLで解決します
			resolved.rootUrl = finalUrl ;
			// 元アンカーが消えた場合は別のリンクから本体を取得しません
			if( source.href.empty() || source.href.size() > 480U ||
			   definitionPublicHref( resolved) != source.payloadUrl ||
			   !inspectCollectorHtml( html, source.href, true)) {
				error = HRESULT_FROM_WIN32( ERROR_NOT_FOUND) ;
			}
		}
	}
	// 各掲載の検索を再確認し、対応する詳細と配布票を同じ取得へ結ぶ
	else if( definition.protocol == CollectorDefinitionProtocol::CATALOG_SEARCH) {
		// 固定endpointと公表SHA-256の成立前には検索にも進みません
		if( !validDefinitionCatalogEndpoints( definition)) {
			return E_INVALIDARG ;
		}

		// 元検索の転送と掲載行の確認中だけ同じ応答と取得状態を借用する
		const auto observeSearch = [&]( const CollectorDefinitionRequest &role) -> NativeError {
			const auto fetched = fetch( role.catalogSearchUrl) ;	// 当該掲載の元検索応答
			// 転送に失敗した場合は当該掲載の元エラーを返す
			if( fetched != 0U) {
				return fetched ;
			}

			// 共有CABでは検索本文と同じ公式URLへの直接応答を照合する
			if( paired && !validDefinitionCatalogPage( pageObservation_, role.catalogSearchUrl)) {
				return HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
			}

			return verifyDefinitionCatalogSearch( html, role, paired) ;
		} ;

		error = observeSearch( definition) ;
		// 検索URLが同じ場合だけ、第一掲載と同じ元本文で第二掲載を確認する
		if( error == 0 && paired) {
			error = definition.catalogSearchUrl == companion->catalogSearchUrl
						? verifyDefinitionCatalogSearch( html, *companion, true)
						: observeSearch( *companion) ;
		}

		// 同期中だけ同じHTTP、元応答、原結果の回数・量、取消し状態を借用します
		const auto observeRole = [&]( const CollectorDefinitionRequest  &role,
									 CollectorDefinitionPublicMetadata &proof,
									 std::optional<std::uint64_t> &size, std::wstring &sha1) {
			std::wstring version ;								// この元掲載の正規四要素版です
			auto roleError = fetch( role.catalogDetailsUrl) ;	// 同じ元GUIDの詳細だけを読取ります
			// 応答不成立時は掲載情報を補完せず原エラーを保持します
			if( roleError != 0) {
				return roleError ;
			}

			roleError = paired ? observePairedCatalogDetails( html, pageObservation_, role, version,
															 size, proof)
							   : observeDefinitionCatalogDetails( html, pageObservation_, role,
																 version, proof) ;
			// 同じ掲載の原詳細が成立した場合だけ対応する元配布票へ進みます
			if( roleError == 0) {
				roleError = fetch( role.catalogDownloadUrl) ;
			}

			// 共有CABでも配布票の掲載IDとその一配布を別々に確定させます
			if( roleError == 0 && paired &&
			   !verifyPairedCatalogDownload( html, role.catalogUpdateId, sha1)) {
				return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH)) ;
			}

			// HTTPの失敗は後段の配布値で置換しません
			return roleError != 0 ? roleError
								  : observeDefinitionCatalogDownload( html, pageObservation_, role,
																	 std::move( version), proof) ;
		} ;
		std::wstring sha1 ;	// 第一掲載の任意の公表SHA-1です
		// 元検索が全対象掲載を示した場合だけ第一掲載の詳細と配布票へ進みます
		if( error == 0) {
			error = observeRole( definition, catalog, catalogPublishedSize, sha1) ;
		}

		// 第一掲載に不成立があれば第二掲載も本体も開始しません
		if( error == 0 && paired) {
			std::wstring				 otherSha1 ;	// 第二掲載の任意の公表SHA-1です
			std::optional<std::uint64_t> otherSize ;	// 第二掲載だけにある元の正確なbytesです
			error = observeRole( *companion, companionCatalog, otherSize, otherSha1) ;
			// 任意の公表SHA-1の不一致と、両掲載が明記したサイズの矛盾も保留します
			if( error == 0 && (sha1 != otherSha1 || (catalogPublishedSize && otherSize &&
													catalogPublishedSize != otherSize))) {
				error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
			}

			// 両掲載の確認後にだけ共通封印用の根拠を用意し、転送後は所有権を移すだけです
			if( error == 0) {
				catalogPublishedSize	= catalogPublishedSize ? catalogPublishedSize : otherSize ;
				catalog.source			= source_ ;
				catalog.publishedSha256 = publishedSha256_ ;
				companionCatalog.source = companion->source ;
				companionCatalog.publishedSha256 = publishedSha256_ ;
				exactPayloadUrl_				 = true ;
			}
		}
	}
	// Intel形式は既存の同Ethernet parserを同run本文へ適用します
	else if( definition.protocol == CollectorDefinitionProtocol::INTEL_RELEASE) {
		// 別vendor/product parserへの代用や任意配布hostを許しません
		if( source.rootHost != L"www.intel.com" ||
		   source.payloadHost != L"downloadmirror.intel.com") {
			return E_INVALIDARG ;
		}

		error = fetch( source.rootUrl) ;
		OfficialReleaseRecord release ;	// 原同pageが明示した配布行だけです
		// Page解析失敗と候補URL/hash変更は未知/HOLDへ戻します
		if( error == 0 && !parseOfficialReleaseRecord(
							 OfficialReleaseFamily::INTEL_ETHERNET_WINDOWS11, html, release)) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		}

		// 原digestの算法と値を維持し、hexのcaseだけを共通形へ合わせます
		if( error == 0) {
			const auto lowerHash = []( std::wstring &value) {
				std::ranges::transform( value, value.begin(), []( wchar_t c) {
					return c >= L'A' && c <= L'F' ? static_cast<wchar_t>( c + (L'a' - L'A')) : c ;
				}) ; // 有限のhex case変換です
			} ; // 元公開値以外は作りません
			lowerHash( release.publishedSha256) ;
			lowerHash( release.publishedSha512) ;
			// 未認証hintが存在する場合も同じ実pageへ完全照合します
			if( release.downloadUrl != source.payloadUrl ||
			   (!publishedSha256_.empty() && publishedSha256_ != release.publishedSha256) ||
			   (!publishedSha512_.empty() && publishedSha512_ != release.publishedSha512)) {
				error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
			}
		}

		// 未公表の算法は空のまま保持し、実測hashを代入しません
		if( error == 0) {
			publishedSha256_ = std::move( release.publishedSha256) ;
			publishedSha512_ = std::move( release.publishedSha512) ;
			// 明示した必須EULAは、現在parserの原revision/全文をpayload前に再確認します
			if( !definition.expectedEulaRevision.empty()) {
				eulaRevision = release.eulaRevision ;
				// 本文不在を旧同意で救済しません
				if( eulaRevision.empty() || release.eulaText.empty() ||
				   definition.expectedEulaTextSha256.size() != 64U) {
					error = E_ACCESSDENIED ;
				} else {
					error = computeDriverContainerSha256( winrt::to_string( release.eulaText),
														 eulaTextSha256) ;
					// 同じrevision名でも全文の変更を自動承認しません
					if( error == 0 && (eulaRevision != definition.expectedEulaRevision ||
									  eulaTextSha256 != definition.expectedEulaTextSha256)) {
						error = E_ACCESSDENIED ;
					}
				}
			}
		}
	}
	// NVIDIAの同API・原releaseを再確認し、未対応規約ではpayloadを開始しません
	else if( definition.protocol == CollectorDefinitionProtocol::NVIDIA_DRIVER_JSON) {
		NvidiaCollectorLookup lookup ;	// 端末情報を含まない登録公開queryだけです
		// 公表のないhashや別起点をNVIDIAの公式metadataへ混ぜません
		if( source.rootHost != L"gfwsl.geforce.com" ||
		   !parseNvidiaCollectorLookupUrl( source.rootUrl, lookup) || !publishedSha256_.empty() ||
		   !publishedSha512_.empty() || definition.nvidiaDownloadId.empty() ||
		   definition.nvidiaVersion.empty()) {
			return E_INVALIDARG ;
		}

		error = fetch( source.rootUrl) ;
		NvidiaDriverEntry release ;	// 同run原APIの現在releaseです
		// 変更後metadataから旧payloadへのfallbackを行いません
		if( error == 0 && (selectNvidiaCollectorRelease( html, source.rootUrl, release) !=
							  NvidiaCollectorMetadataStatus::SELECTED ||
						  release.id != definition.nvidiaDownloadId ||
						  release.version != definition.nvidiaVersion ||
						  release.downloadUrl != source.payloadUrl)) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		}

		// 規約宣言なしの旧入力は従来どおり未対応HOLDへ残します
		if( error == 0) {
			// 必須規約のない入力から配布page/文書取得へ進みません
			if( definition.staticTermsJson.empty()) {
				error = E_NOTIMPL ;
			} else {
				apiPage = pageObservation_ ;
				error	= http_.getCollectorInspectionPage( release.detailsUrl, L"www.nvidia.com",
														   cancellation, html, finalUrl,
														   &pageObservation_, &pageTransfer_) ;
				metadata.requests += pageTransfer_.attemptedRequests() ;
				metadata.bodyBytes += pageTransfer_.bodyBytesRead() ;
				metadata.httpStatus = pageTransfer_.terminalStatus() ;
				// 同APIが発行した完全details URLだけを公開sourceへ再結合します
				if( error == 0 && finalUrl != release.detailsUrl) {
					error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
				}

				// APIで確認したpayloadを保持し、公開配布pageとAPI観測を分離します
				if( error == 0) {
					source_.rootUrl	 = release.detailsUrl ;
					source_.rootHost = L"www.nvidia.com" ;
				}
			}
		}
	}
	// Model形式は公開行を再確認してからsession内だけで匿名CDNを解決します
	else if( definition.protocol == CollectorDefinitionProtocol::MODEL_CDN) {
		const auto &plan = definition.anonymousCdn ;	// 任意HTTP workflowではない公開文脈です
		// Canonical URL/host/hashを固定し、秘密query付き入力や別modelを拒否します
		if( plan.purpose != AsusAnonymousCdnPurpose::PE_RESOURCE_CONTAINER ||
		   !validAsusAnonymousCdnPlan( plan) || source.rootHost != L"www.asus.com" ||
		   source.payloadHost != L"dlcdnta.asus.com" ||
		   source.payloadUrl != asusAnonymousCdnCanonicalUrl( plan) || publishedSha256_.empty() ||
		   !publishedSha512_.empty()) {
			return E_INVALIDARG ;
		}

		std::wstring model = plan.model ;	// URLの公開modelだけをASCII lowercaseへ変換します
		std::ranges::transform( model, model.begin(), []( wchar_t c) {
			return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>( c + (L'a' - L'A')) : c ;
		}) ; // 原modelの意味は変更しません
		// 公開pageの同modelをAPI queryへ結びます
		if( source.rootUrl !=
		   L"https://www.asus.com/supportonly/" + model + L"/helpdesk_download/") {
			return E_INVALIDARG ;
		}

		definitionIssuedUtc_ = definitionUtcNow() ;
		// 不正時計や期限加算overflowを接続前に拒否します
		if( definitionIssuedUtc_ == 0U || definitionIssuedUtc_ > UINT64_MAX - 900U) {
			return E_INVALIDARG ;
		}

		definitionDeadlineUtc_ = definitionIssuedUtc_ + 900U ;
		const std::wstring api =
			L"https://www.asus.com/support/webapi/ProductV2/GetPDBIOS?website=global&model=" +
			model + L"&pdhashedid=&pdid=99999&cpu=&siteID=www&sitelang=" ;	// 固定query builderです
		error = http_.getCollectorInspectionPage( api, source.rootHost, cancellation, html, finalUrl,
												 &pageObservation_, &pageTransfer_, nullptr, true) ;
		metadata.requests += pageTransfer_.attemptedRequests() ;
		metadata.bodyBytes += pageTransfer_.bodyBytesRead() ;
		metadata.httpStatus = pageTransfer_.terminalStatus() ;
		// 同一modelの原path/hashがなければTokenHQへ進みません
		if( error == 0 && !definitionModelMatches( html, plan, publishedSha256_)) {
			error = HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		}

		// 公開metadata成功時だけ元機種のCDNを解決し、TokenHQの実観測を加算します
		if( error == 0) {
			OfficialAuxiliaryHttpObservation auxiliary{
				.httpStatus =
					metadata.httpStatus} ;	// 要求の構成に失敗した場合は元GETの状態を保持します
			const std::function<NativeError()> checkpoint = [&]() {
				return definitionCheckpoint( cancellation) ;
			} ; // 同時計/停止です
			error = resolveDefinitionAsusCdn( plan, cancellation, checkpoint, auxiliary) ;
			metadata.requests += auxiliary.requests ;
			metadata.bodyBytes += auxiliary.bodyBytes ;
			metadata.httpStatus = auxiliary.httpStatus ;
		}
	}
	// 未知protocolは旧static取得へfallbackしません
	else {
		error = E_NOTIMPL ;
	}

	// 同期呼出し中だけ借用した規約宣言と同取得の観測を、共通の文書検査へ結びます
	const auto observeTerms = [&]( const IndexAcquisitionTerms &terms, const bool archiveBound) {
		// 不明規約や別profileを独立文書として扱いません
		if( terms.state != IndexTermsState::ACCEPTANCE_REQUIRED ||
		   terms.revisionKind != (linkedTerms ? IndexTermsRevisionKind::COMPUTED_UTF8_SHA256
											  : IndexTermsRevisionKind::VENDOR_LITERAL) ||
		   !terms.textDocument || !terms.textDocument->htmlExtraction ||
		   terms.textDocument->htmlExtraction->profile !=
			   (linkedTerms ? LINKED_STATIC_TERMS_PROFILE
							: std::string_view{"STATIC_HTML_SECTION_V1"}) ||
		   pageObservation_.finalUrl != source_.rootUrl) {
			error = E_ACCESSDENIED ;
			return ;
		}

		// NVIDIA driver APIからApp用や任意規約への転用を許可しません
		if( error == 0 && definition.protocol == CollectorDefinitionProtocol::NVIDIA_DRIVER_JSON &&
		   terms.textDocument->url != "https://www.nvidia.com/en-us/drivers/nvidia-license/") {
			error = E_ACCESSDENIED ;
		}

		// ZIPで規約を証明しない既存経路では、実配布ページの規約リンクを必須にします
		if( error == 0 && !archiveBound && !linkedTerms &&
		   !hasStaticHtmlDocumentLink( html, terms.textDocument->url)) {
			error = E_ACCESSDENIED ;
		}

		const auto &binding = *terms.textDocument->htmlExtraction ;	// 同配布の検証済み元宣言
		auto		checkedAt =
			pageObservation_.observedAtUtc ;	// 公式製品ページの実観測を時系列の下限にする
		const auto verifyNext = [&]() -> NativeError {
			const auto seconds = definitionUtcNow() ;	// 送信前の元UTC秒
			// 読取り不能な時計や前段より前の時刻を次のHTTP送信許可へ使わない
			if( checkedAt <= std::chrono::sys_seconds{} || seconds == 0U ||
			   seconds > static_cast<std::uint64_t>( INT64_MAX) ||
			   std::chrono::sys_seconds{std::chrono::seconds{static_cast<std::int64_t>( seconds)}} <
				   checkedAt) {
				return HRESULT_FROM_WIN32( ERROR_TIMEOUT) ;
			}

			return cancellation && cancellation() ? HRESULT_FROM_WIN32( ERROR_CANCELLED) : 0U ;
		} ; // 同同期処理の元時刻と取消しだけを借用する
		const auto readTermsPage =
			[&]( const std::string &url, CollectorInspectionPageObservation &page,
				CollectorHttpTransferObservation &transfer, std::wstring &text, std::wstring &final,
				const bool allowRedirects) {
				const auto slash = url.find( '/', 8U) ;	// codecが固定した元HTTPSホストの終端
				// 正式な起点が得られない場合に領域外からホストを作らない
				if( slash == url.npos || slash == 8U) {
					return static_cast<NativeError>( E_ACCESSDENIED) ;
				}

				const std::wstring host( url.begin() + 8,
										// 同じ有限HTTPSホスト
										url.begin() + static_cast<std::ptrdiff_t>( slash)) ;
				const auto		   status = http_.getCollectorInspectionPage(
					winrt::to_hstring( url), host, cancellation, text, final, &page, &transfer,
					nullptr, false, allowRedirects) ;	// 同じ有限I/O
				metadata.requests += transfer.attemptedRequests() ;
				metadata.bodyBytes += transfer.bodyBytesRead() ;
				metadata.httpStatus = transfer.terminalStatus() ;
				// 実送信した独立規約の未完了を、起点だけの完了で補いません
				if( transfer.attemptedRequests() != 0U) {
					metadata.staticTermsTransfersComplete =
						metadata.staticTermsTransfersComplete &&
						transfer.completion() == CollectorHttpTransferCompletion::COMPLETE ;
				}

				return status ;
			} ; // 取得中だけ元回線・取消しと今回の実数集計を借用

		CollectorInspectionPageObservation directoryPage ;	// 二段方式の観測。失敗は公開根拠にしない
		// 製品ページに元配布と元一覧の双方が掲載された場合だけ二段目へ進む
		if( error == 0U && linkedTerms) {
			const auto payload = winrt::to_string( source_.payloadUrl) ;	// 元配布の固定HTTPS URL
			// 配布と一覧が見つからないページから任意の全文を取得しない
			if( !hasStaticHtmlDocumentLink( html, payload) ||
			   !hasSameOriginStaticHtmlDocumentLink( html, binding.bindingEvidenceUrl,
													binding.bindingDirectoryUrl)) {
				error = E_ACCESSDENIED ;
				return ;
			}

			error = verifyNext() ;
			CollectorHttpTransferObservation directoryTransfer ;	// このページで試行した転送の元観測
			std::wstring					 directoryHtml ;		// 元一覧本文はworker内だけで確認
			std::wstring					 directoryFinal ;		// 署名済みの一覧位置と照合する最終URL
			// 一覧は時刻が有効な場合に正規URLからだけ取得する
			if( error == 0U) {
				error = readTermsPage( binding.bindingDirectoryUrl, directoryPage, directoryTransfer,
									  directoryHtml, directoryFinal, false) ;
			}

			// 一覧の正式な取得と元全文へのアンカーが揃わない場合は次に進まない
			if( error != 0U || directoryFinal != winrt::to_hstring( binding.bindingDirectoryUrl) ||
			   directoryPage.observedAtUtc < checkedAt ||
			   !hasSameOriginStaticHtmlDocumentLink( directoryHtml, binding.bindingDirectoryUrl,
													terms.textDocument->url)) {
				error = error != 0U ? error : static_cast<NativeError>( E_ACCESSDENIED) ;
				return ;
			}

			checkedAt = directoryPage.observedAtUtc ;
			error	  = verifyNext() ;
		}

		CollectorInspectionPageObservation documentPage ;		// 原規約だけの同I/O観測です
		CollectorHttpTransferObservation   documentTransfer ;	// 元配布pageの転送観測を上書きしません
		std::wstring					   documentHtml ;		// 通常logへ渡さない完全原文書です
		std::wstring					   documentFinal ;		// 別origin redirectの成功へ読み替えません
		std::wstring					   fullText ;			// 元snapshotへ完全一致した場合だけ使用します
		// 元API/公式リンクの成立後だけ、同取消し・応答上限の規約GETへ進みます
		if( error == 0) {
			const auto &url = terms.textDocument->url ;	// codec確認済みのASCII HTTPSです
			error = readTermsPage( url, documentPage, documentTransfer, documentHtml, documentFinal,
								  !releaseIndex && !archiveBound && !linkedTerms) ;
			// ZIP取得完了と、その後の規約応答の終端を別々に計上します
			if( archiveBound) {
				metadata.archiveTermsTransferComplete =
					documentTransfer.completion() == CollectorHttpTransferCompletion::COMPLETE ;
			}

			// 最終URLも同じ文書へ一致させ、別文書を同意へ流用しません
			if( error == 0 && (documentFinal != winrt::to_hstring( url) ||
							  (linkedTerms && documentPage.observedAtUtc < checkedAt))) {
				error = E_ACCESSDENIED ;
			}
		}

		// ZIPの指定に結ぶ独立文書は抽出部分だけでなく、審査済みの原応答にも一致させます
		if( error == 0 && archiveBound &&
		   (documentPage.bodyBytes != terms.textDocument->sizeBytes ||
			signed_index_json::decodeHash( winrt::to_string( documentPage.bodySha256),
										  E_INVALIDARG) != terms.textDocument->sha256 ||
			!archiveReviewActive())) {
			error = E_ACCESSDENIED ;
		}

		// 旧原section/全文hashと公開revisionに一致しない改変を自動同意しません
		if( error == 0) {
			error = verifyStaticHtmlTerms( documentHtml, *terms.textDocument->htmlExtraction,
										  winrt::to_string( source_.payloadUrl),
										  winrt::to_hstring( terms.revision), fullText) ;
		}

		// 完全照合後だけ現在のprovenanceを別JSONへ写し、元templateは不変に保ちます
		if( error == 0) {
			using Value	 = winrt::Windows::Data::Json::JsonValue ;	// 同期私有宣言の文字列だけです
			auto current = winrt::Windows::Data::Json::JsonObject::Parse(
				// 元宣言の独立値です
				winrt::to_hstring( definition.staticTermsJson)) ;
			current.Insert( L"evidenceUrl", Value::CreateStringValue( documentFinal)) ;
			current.Insert( L"evidenceSha256", Value::CreateStringValue( documentPage.bodySha256)) ;
			auto document =
				// 現在の規約原byteの観測だけです
				current.GetNamedObject( L"textDocument") ;
			document.Insert( L"sha256", Value::CreateStringValue( documentPage.bodySha256)) ;
			document.Insert( L"sizeBytes",
							Value::CreateNumberValue( static_cast<double>( documentPage.bodyBytes))) ;
			auto extraction =
				// 同じ元section/全文hashを維持します
				document.GetNamedObject( L"htmlExtraction") ;
			extraction.Insert( L"bindingEvidenceUrl", Value::CreateStringValue( source_.rootUrl)) ;
			extraction.Insert( L"bindingEvidenceSha256",
							  Value::CreateStringValue( pageObservation_.bodySha256)) ;
			extraction.Insert(
				L"bindingEvidenceSizeBytes",
				Value::CreateNumberValue( static_cast<double>( pageObservation_.bodyBytes))) ;
			eulaRevision = winrt::to_hstring( terms.revision) ;
			// 一覧の再観測を元リンクと同じ公開申告へ結び、公開版が無い場合は全文から版を算出する
			if( linkedTerms) {
				extraction.Insert( L"bindingDirectorySha256",
								  Value::CreateStringValue( directoryPage.bodySha256)) ;
				extraction.Insert(
					L"bindingDirectorySizeBytes",
					Value::CreateNumberValue( static_cast<double>( directoryPage.bodyBytes))) ;
				error = makeComputedEulaRevision( fullText, eulaRevision) ;
			}

			// 同じ原全文だけの識別を成功候補へ移す
			if( error == 0U) {
				error = computeDriverContainerSha256( winrt::to_string( fullText), eulaTextSha256) ;
			}

			// 版とハッシュの確認が失敗した場合は公開候補用の観測を作らない
			if( error == 0U) {
				staticTerms = CollectorDefinitionStaticTermsObservation{
					winrt::to_string( current.Stringify()), apiPage, documentPage} ;
			}
		}
	} ;

	// 従来の公式リンクで確認する規約は、引き続き配布物の取得前に確認します
	if( error == 0 && staticDefinition) {
		observeTerms( *staticDefinition, false) ;
	}

	// ZIPは公式配布ページの再照合後にも審査時刻と元ページの一致を要求します
	if( error == 0 && archiveTerms &&
	   (pageObservation_.finalUrl != source_.rootUrl || !archiveReviewActive())) {
		error = E_ACCESSDENIED ;
	}

	// 同じ配布表の実応答と元期限が一致した場合だけ本体へ進みます
	if( error == 0 && deviceReview &&
	   (pageObservation_.finalUrl != deviceReview->pageUrl ||
		pageObservation_.bodySha256 != deviceReview->pageSha256 ||
		pageObservation_.httpStatus != 200U || pageObservation_.bodyBytes == 0U ||
		!deviceReviewActive())) {
		error = E_ACCESSDENIED ;
	}

	// 実metadataが不成立ならpayload取得の権限状態を作りません
	if( error != 0) {
		result.state = OfficialAcquisitionState::REJECTED ;
		result.error = error ;
		return error ;
	}

	rootVerified_ = true ;
#ifdef DRIVERCRATE_COLLECTION_ENGINE_ENABLED
	// 同じNVIDIA元配布の詳細と規約を確認したSFXだけを、同一条件で待てるようにします
	if( sharedMediaUse_ && definition.protocol == CollectorDefinitionProtocol::NVIDIA_DRIVER_JSON &&
	   staticTerms && source_.payloadHost == L"us.download.nvidia.com" &&
	   payloadRedirectHost_.empty() && publishedSha256_.empty() && publishedSha512_.empty() &&
	   !reviewedPayloadBytes_) {
		sharedMediaUse_->key = CollectorSharedMedia::Key{source_.payloadUrl, source_.payloadHost,
														 definition.nvidiaDownloadId,
														 definition.nvidiaVersion, maximumBytes_} ;
	}
#endif
	// 初回は元ページが公開した固定URLと同じ本体に限り、同じhost内の転送も許可しない
	if( definition.linkedTermsFirstCollection) {
		exactPayloadUrl_ = true ;
	}

	// 元形式は保存名から推測せず、共通取得で照合する内部名へ原byteを固定する
	const OfficialAcquisitionRequest request{
		.url			   = source_.payloadUrl,
		.providerId		   = COLLECTOR_INSPECTION_PROVIDER_ID,
		.resourceId		   = OFFICIAL_PAYLOAD_RESOURCE_ID,
		.workspaceFileName = ((!reviewedZipRedirectUrl_.empty() || payloadRedirectHost_.empty()) &&
							  !reviewedPayloadBytes_)
								 ? L"inspection.zip"
								 : L"inspection.exe",
		.maximumFileBytes  = maximumBytes_,
		.publishedSize	   = paired ? catalogPublishedSize : reviewedPayloadBytes_,
		.publishedSha256   = publishedSha256_,
		.publishedSha512   = publishedSha512_} ;	// 同実metadataにだけ結んだ共通要求です
	// 先に公式JSONを選んだ形式は、その元期限を完全受信まで維持する
	const HttpCancellationCallback payloadStop =
		(gooGet || wch || reviewedZip) ? HttpCancellationCallback{[&]() {
			return (cancellation && cancellation()) || (gooGet && !gooGetActive()) ||
				   (wch && !wchActive()) || (reviewedZip && !zipActive()) ;
		}}
									   : cancellation ;
	// 同じ封印issuerが実byte/hashを検証した結果だけです
	const auto acquired = session.acquireCore(
		request, workspace, *this, costReader, []( std::uint64_t, std::uint64_t) {}, payloadStop,
		result, this) ;
	// 秘密値は失敗でも同一取得の終了とともに消去します
	definitionCdn_.clear() ;
	// 元配布の期限と公表SHA-256照合が成立した封印結果だけを私有内容検査へ渡す
	const bool gooGetExpired =
		// 封印時点まで維持する原期限です
		acquired == 0 && gooGet && !gooGetActive() ;
	const bool wchExpired = acquired == 0 && wch && !wchActive() ;			// 封印を終えたときの元期限
	const bool zipExpired = acquired == 0 && reviewedZip && !zipActive() ;	// 同じ元掲載の期限です
	// 通信成功後に審査時のサイズとハッシュへ対応しないZIPを区別します
	const bool zipMismatch = acquired == 0 && reviewedZip &&
							 (result.byteCount != reviewedZip->reviewedBytes ||
							  result.sha256 != reviewedZip->reviewedSha256) ;
	// 私有審査値を、共通封印で計算した長さと実ハッシュに照合します
	// 取得成功後でも原期限や公表ハッシュの照合が成立しなければ封印を破棄する
	if( wchExpired || zipExpired || zipMismatch ||
	   (acquired == 0 && gooGet &&
		(gooGetExpired || !result.publishedSha256Verified || result.sha256 != publishedSha256_))) {
		const auto discarded = workspace.discardFile(
			request.workspaceFileName) ;	// 元結果を失効させる同じ保護領域の破棄結果です
		result.state		 = OfficialAcquisitionState::REJECTED ;
		result.acquisitionId = 0U ;
		result.inspectionPath.clear() ;
		result.error = discarded != 0 ? discarded
					   : gooGetExpired || wchExpired || zipExpired
						   ? HRESULT_FROM_WIN32( ERROR_TIMEOUT)
					   : zipMismatch ? static_cast<NativeError>( TRUST_E_BAD_DIGEST)
									 : HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
		return result.error ;
	}

	// 公式URLと版が同じでも、原審査後に置き換わったZIPは内容検査へ進めない
	if( acquired == 0 && staticDownload &&
	   (result.sha256 != staticDownload->reviewedSha256 ||
		result.byteCount != staticDownload->reviewedBytes)) {
		result.state = OfficialAcquisitionState::REJECTED ;
		result.error = static_cast<NativeError>( TRUST_E_BAD_DIGEST) ;
		return result.error ;
	}

	// 正規署名の検査へ渡す前にも、同じ審査済みZIPと元期限を照合します
	if( acquired == 0 && deviceReview &&
	   (result.sha256 != deviceReview->payloadSha256 ||
		result.byteCount != deviceReview->payloadBytes || !deviceReviewActive())) {
		result.state = OfficialAcquisitionState::REJECTED ;
		result.error = E_ACCESSDENIED ;
		return result.error ;
	}

	// 固定規約文書へ送信できるのは、同じ取得で封印したZIPの指定文を確認した場合だけです
	if( acquired == 0 && archiveTerms) {
		const auto &notice = *archiveTerms->archiveNotice ;	// 元配布と規約メンバーの審査値です
		// 取得セッションが確定した実サイズと実ハッシュを、その場の審査値に照合します
		if( result.byteCount != notice.archiveSizeBytes ||
		   signed_index_json::decodeHash( winrt::to_string( result.sha256), E_INVALIDARG) !=
			   notice.archiveSha256 ||
		   !archiveReviewActive()) {
			error = E_ACCESSDENIED ;
		}

		// 取消し後はファイルを開かず規約にも送信しません
		if( error == 0 && cancellation && cancellation()) {
			error = HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		// 元ファイルを読み取り専用で固定したまま、発行元の証拠と規約指定を照合します
		if( error == 0) {
			OfficialMappedFile archive ;	// 規約検査の終了まで同じファイルを固定します
			error = archive.open( result.inspectionPath, notice.archiveSizeBytes) ;
			OfficialAcquiredFileEvidence evidence ;	// 同セッションから発行された取得の原証拠です
			// 同じ保護領域のハッシュ照合まで成立したファイルだけを展開します
			if( error == 0) {
				error = session.bindAcquiredFile( workspace, result.acquisitionId, evidence) ;
			}

			// 規約の相対パス、原ハッシュと指定文を共通ZIP検査に渡します
			if( error == 0) {
				constexpr std::wstring_view HEX =
					L"0123456789abcdef" ;	// 既存ZIP検査の小文字ハッシュ表現です
				const auto relativePath =
					// 選択する正規相対名です
					winrt::to_hstring( notice.memberPath) ;
				std::wstring memberHash ;	// メンバー全体の元SHA-256です
				memberHash.reserve( notice.memberSha256.size() * 2U) ;
				// 固定長の各バイトを高位と低位の16進数へ変換します
				for( const auto byte : notice.memberSha256) {
					memberHash.push_back( HEX[byte >> 4U]) ;
					memberHash.push_back( HEX[byte & 15U]) ;
				}

				error = verifyOfficialZipNotice( archive.bytes(), OFFICIAL_INF_ARCHIVE_POLICY,
												{relativePath, notice.memberSizeBytes, memberHash,
												 notice.statementOffset, notice.statement}) ;
			}
		}

		// 本体取得後の回線状態と元審査期限を再確認してから規約送信へ進みます
		if( error == 0) {
			result.networkCostError = costReader.read( result.networkCost) ;
			// 送信直前の回線が不明・従量制または審査期限外なら保留します
			if( result.networkCostError != 0 ||
			   result.networkCost != OfficialNetworkCostKind::UNRESTRICTED ||
			   !archiveReviewActive()) {
				error = E_ACCESSDENIED ;
			}
		}

		// 所有済みZIPの確認に成功した場合だけ、元HTTPS文書を取得します
		if( error == 0) {
			observeTerms( *archiveTerms, true) ;
		}

		// 規約の検査に失敗した結果を候補や同意の証拠として返しません
		if( error != 0) {
			result.state = OfficialAcquisitionState::REJECTED ;
			result.error = error ;
			return error ;
		}
	}

	// 非秘密metadataも同取得成功後だけcommitします。取得証拠は別途sessionへ結びます
	if( acquired == 0 && paired) {
		static_assert( std::is_nothrow_move_assignable_v<CollectorDefinitionPublicMetadata>) ;
		*confirmed			= std::move( catalog) ;
		*companionConfirmed = std::move( companionCatalog) ;
	}
	// 単一掲載の呼出しは既存の観測の組を返します
	else if( acquired == 0 && confirmed != nullptr) {
		*confirmed = {source_,
					  publishedSha256_,
					  publishedSha512_,
					  eulaRevision,
					  eulaTextSha256,
					  std::move( staticTerms),
					  catalog.clientMinimumBuild,
					  std::move( catalog.clientMinimumBuildDetailPage),
					  std::move( checkedReleaseIndex),
					  std::move( catalog.catalogHardwareScope),
					  std::move( catalog.catalogDownload),
					  std::move( checkedReviewedDirectory),
					  std::move( checkedGooGet),
					  std::move( checkedWch),
					  reviewedZip ? std::optional{pageObservation_} : std::nullopt} ;
	}

	return acquired ;
} catch( const std::bad_alloc &) {
	definitionCdn_.clear() ;
	result.error = E_OUTOFMEMORY ;
	return result.error ;
} catch( ...) {
	definitionCdn_.clear() ;
	result.error = E_FAIL ;
	return result.error ;
}
} // namespace drivercrate
