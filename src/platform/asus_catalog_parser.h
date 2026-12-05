//------------------------------------------------------------------------------
/**
 * @file asus_catalog_parser.h
 * @brief ASUS公式support pageとOS別配布一覧のparser定義
 * @version 01.07.00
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
 * Ver.0.1.0    Shunji Ogawa  2026/09/04  新規作成
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  承認済みコーディング書式へ統一
 * </pre>
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/09/11  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/09/20  LAN／Wireless限定解析を明示引数として追加
 * Ver.01.02.00 Shunji Ogawa  2026/09/20  汎用categoryと個別拒否の観測modeを追加
 * Ver.01.03.00 Shunji Ogawa  2026/09/28  収集専用の同一store製品識別と行診断を追加
 * Ver.01.04.00 Shunji Ogawa  2026/09/28  収集専用model比較keyを公開target照合へ共有
 * Ver.01.05.00 Shunji Ogawa  2026/09/28  収集専用の必須制御付き入口を追加
 * Ver.01.05.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.05.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.06.00 Shunji Ogawa  2026/11/29  OS別一覧の機種別ドライバーZIP選択と再照合を追加
 * Ver.01.07.00 Shunji Ogawa  2026/11/30  元パッケージ版の表記形式と順位の読取りを追加
 * </pre>
 *
 * @note ASUS公式製品page内のNuxt JSONとGetPDDriversのJSONを有限に解析します。PnP適用性および取得・導入許可は呼出し側で扱います
 */
//------------------------------------------------------------------------------

#pragma once

#include "platform/collector_parser_control.h"

#include <cstdint>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace drivercrate {

/** @brief 明示catalog modeの対象行と個別拒否を区別する集計です */
struct AsusDriverCatalogObservation {
	/// 全体構造・model・OSと対象category走査が成立した場合true
	bool		structurallyValid{} ;
	/// 対象categoryで本文を検査した行数
	std::size_t seen{} ;
	/// Metadata検証に合格しentriesへ返した行数
	std::size_t accepted{} ;
	/// Hash欠落・別OS・対象外形式等で候補にしない行数
	std::size_t ignored{} ;
	/// 本文schema・hash・path・size等の不正を隔離した行数
	std::size_t rejected{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 既存の非boot-critical driver分類か判定します
 * @param[in] category 公式pageが表示する分類名
 * @return Driver分類の場合true。BIOS・firmware・utility・SATA等はfalse
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isAsusDriverCatalogCategory( std::wstring_view category) noexcept ;

//------------------------------------------------------------------------------
// ASUS公式page値型定義
//------------------------------------------------------------------------------

/**
 * @brief ASUS製品別support pageに含まれる一つの検査可能なdriver archiveである
 *
 * @note `downloadUrl`はG11取得前の公式metadataであり、候補、適用可能またはinstall可能を
 * 意味しない
 */
struct AsusDriverPageEntry {
	/// ASUS page上のdriver分類
	std::wstring  category ;
	/// Page schemaとOSを照合するASUS内部ID
	std::wstring  opaqueId ;
	/// ASUSが表示するdriver package名称
	std::wstring  title ;
	/// ASUSが表示するpackage version
	std::wstring  version ;
	/// `YYYY/MM/DD`形式の公開日
	std::wstring  releaseDate ;
	/// `dlcdnets.asus.com`上のZIPまたはCAB URL
	std::wstring  downloadUrl ;
	/// ASUS pageが公開する小文字64桁SHA-256
	std::wstring  sha256 ;
	/// 丸められた表示sizeへ余裕を加えた、検査用downloadの上限byte数
	std::uint64_t maximumDownloadBytes{} ;
} ;

/** @brief 収集専用の一行が最初に確定した分類です */
enum class AsusCollectorRowReason {
	/// 公式recordとして採用した行です
	ACCEPTED,
	/// 同じ公式page内の別OSに対応する行です
	OTHER_OS,
	/// 初期収集profileが扱わない配布形式です
	UNSUPPORTED_FORMAT,
	/// 公開SHA-256の掲載がありません
	HASH_NOT_PUBLISHED,
	/// 検証済み取得上限が明示予算を超えました
	BUDGET_EXCEEDED,
	/// 行のschema、参照、pathまたは公開値が不正です
	REJECTED_ROW,
} ;

/** @brief 収集専用sliceのparser時点の状態です。減少判定は親が行います */
enum class AsusCollectorSliceStatus {
	/// 同一storeの対象分類が掲載されていません
	NOT_LISTED,
	/// 対象分類が掲載され、行数が0です
	EMPTY,
	/// 同一storeの要求OS選択肢がありません
	OS_NOT_LISTED,
	/// 対象行はありますが採用できる行はありません
	NO_ELIGIBLE_RECORD,
	/// 有効行と個別不採用行が混在します
	PARTIAL_REJECTED,
	/// 必須の所属または一覧schemaが不正です
	SCHEMA_REJECTED,
	/// 17件目の有効recordを検出しました
	RECORD_LIMIT,
	/// 対象分類の全行を採用しました
	ACCEPTED,
} ;

/** @brief 同一storeの公開identityと行別診断を所有するworker内の結果です */
struct AsusCollectorPageResult {
	/// Nuxt routeと同一storeの基本構造が有効な場合trueです
	bool							 structurallyValid{} ;
	/// 要求modelとpage／driverの公開modelが一致した場合trueです
	bool							 targetModelMatches{} ;
	/// 公式pageの元model名です
	std::wstring					 pageModel ;
	/// ASUS_ASCII_SPACE_V1による比較keyです
	std::wstring					 modelComparisonKey ;
	/// 同一storeの公開数値productIdを十進表記した値です
	std::wstring					 productId ;
	/// 対象OSの元表示名です
	std::wstring					 osName ;
	/// 同一storeから確認したOS ID。未掲載時は空です
	std::wstring					 osId ;
	/// 明示した対象分類です
	std::wstring					 category ;
	/// 同一storeから確認した分類のparser時点状態です
	AsusCollectorSliceStatus		 sliceStatus{AsusCollectorSliceStatus::SCHEMA_REJECTED} ;
	/// 対象分類で検査した行数です
	std::size_t						 seen{} ;
	/// 行別の第一理由だけを数えます。enumの順序と同じ添字です
	std::size_t						 reasonCounts[6]{} ;
	/// URLを含むためworker外へ渡さない採用済み行です
	std::vector<AsusDriverPageEntry> entries ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 収集専用parserと同じASUS_ASCII_SPACE_V1比較keyを構築します
 * @param[in] publicModel 公式pageまたは公開targetの有限製品名
 * @return 有効な公開製品名なら所有key、不正または空なら空文字列
 * @note 公式出典や端末の適合性は証明しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring asusCollectorModelComparisonKey( std::wstring_view publicModel) ;

//------------------------------------------------------------------------------
/**
 * @brief 同じNuxt本文内のASUS公開identity・対象分類・行理由を収集専用に解析します
 * @param[in] html 制御付きGETから借用した公式HTML。本文の出典はcallerが別に確認します
 * @param[in] expectedModel 固定planで要求した公開製品名
 * @param[in] expectedOsName 初期scopeのWindows 11 64-bit表記
 * @param[in] expectedCategory 初期scopeのLAN分類
 * @param[in] maximumBytes 一配布物の明示受信予算
 * @param[out] result 成功時だけ同一storeの所有値を返します。失敗時は既定値です
 * @return Nuxtと同一storeの構造が成立した場合true。対象model違いと空sliceは結果の状態で区別します
 * @pre 呼出しthreadでCOM apartmentが初期化されていること
 * @note 出典・公式URL・取得許可を発行しません。通常のparseAsusDriverPageHtmlの受理条件は変更しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		   parseAsusCollectorDriverPageHtml( std::wstring_view		 html,
															std::wstring_view		 expectedModel,
															std::wstring_view		 expectedOsName,
															std::wstring_view		 expectedCategory,
															std::uint64_t			 maximumBytes,
															AsusCollectorPageResult &result) ;

//------------------------------------------------------------------------------
// ASUS公式page parser定義
//------------------------------------------------------------------------------
/**
 * @brief ASUS製品別support pageから公式driver archive metadataを取得する。Nuxt flattened参照を有限に解決し、公式CDNのSHA-256付
 *        きZIP／CABだけをG11取得前metadataとして返す
 * @param[in] html ASUS公式起点から取得したUTF-16 HTML。 ASUS公式起点pageのUTF-16 HTML
 * @param[in] expectedModel 端末内SMBIOSから得たsystemまたはbaseboard product名。 Local SMBIOSのsystem／board
 *                   model
 * @param[in] expectedOsName ASUS page上の対象OS名。例は`Windows 11 64-bit`
 * @param[out] entries 成功時のSHA-256付きZIP／CAB一覧。該当なしの場合は空にする。 全検証成功時の検査可能archive一覧
 * @param[in] expectedCategory 空の場合は従来の全record、LANまたはWirelessの場合は当該category本文だけを検証する
 * @param[out] catalogObservation 非nullなら明示catalog mode。既存driver分類一つを要求し、個別不正は拒否件数として隔離する
 * @return 全体構造・model・OSの検証成功時true。従来modeでは対象内の個別不正もfalse
 * @pre 呼出しthreadでCOM apartmentが初期化されていること
 * @note Category限定時も全categoryの型・Count・Files参照と全体model／OSを検証する。対象外本文の有効性は保証せず、未知category引数は拒否する
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool		   parseAsusDriverPageHtml(
			std::wstring_view html, std::wstring_view expectedModel, std::wstring_view expectedOsName,
			std::vector<AsusDriverPageEntry> &entries, std::wstring_view expectedCategory = {},
			AsusDriverCatalogObservation *catalogObservation = nullptr) ;

//------------------------------------------------------------------------------
/**
 * @brief 同一Nuxt coreの構造・上限・停止・障害を分離します
 * @param[in] html 同一GET本文
 * @param[in] expectedModel 固定planの公開model
 * @param[in] expectedOsName 固定OS表示
 * @param[in] expectedCategory 固定LAN分類
 * @param[in] maximumBytes 明示配布予算
 * @param[in,out] control 元GETの必須制御
 * @param[out] result 完了時だけ公開する所有結果
 * @return 候補採用とは独立した型付き終了
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorParserResult parseAsusCollectorDriverPageHtmlControlled(
	std::wstring_view html, std::wstring_view expectedModel, std::wstring_view expectedOsName,
	std::wstring_view expectedCategory, std::uint64_t maximumBytes,
	OfficialCollectorHttpControl &control, AsusCollectorPageResult &result) ;

//------------------------------------------------------------------------------
// ASUS公式OS別配布一覧の値型定義
//------------------------------------------------------------------------------

/** @brief GetPDDriversで確認したWindowsクライアントx64の選択肢です */
enum class AsusModelDriverZipOs {
	/// Windows 10 x64に対応する選択値45です
	WINDOWS_10_X64,
	/// Windows 11 x64に対応する選択値52です
	WINDOWS_11_X64,
} ;

/** @brief 外部定義で固定する元機種・OS・配布系列を同期呼出し中だけ借用します */
struct AsusModelDriverZipSelector {
	/// 公式要求に使うASCII空白を含む元機種名。応答と完全一致させます
	std::wstring_view	 model ;
	/// 公式要求と元行の両方に結ぶ選択肢
	AsusModelDriverZipOs os{AsusModelDriverZipOs::WINDOWS_11_X64} ;
	/// 公式一覧で選ぶ非boot-critical driver分類の元表示名
	std::wstring_view	 category ;
	/// 版や日付より前にある系列固有の公式タイトル接頭辞。大文字と小文字を区別します
	std::wstring_view	 titlePrefix ;
	/// 版や日付より前にある系列固有の公式ZIP basename接頭辞。大文字と小文字を区別します
	std::wstring_view	 basenamePrefix ;
	/// 非空なら選択行へ要求する大文字小文字を保持した元SHA-256。再照合に使用できます
	std::wstring_view	 expectedPublishedSha256{} ;
} ;

/** @brief 一意の公式一覧行が所有する公開値です。本体取得・検査の許可は含みません */
struct AsusModelDriverZipRow {
	/// 応答に記載された元機種名
	std::wstring				model ;
	/// 公式要求と一致した元OSの選択肢
	AsusModelDriverZipOs		os{AsusModelDriverZipOs::WINDOWS_11_X64} ;
	/// 元行が属する分類名
	std::wstring				category ;
	/// OS選択値とbasenameを含む元の七要素Id
	std::wstring				id ;
	/// 元の公式表示名
	std::wstring				title ;
	/// 十進四要素又は暦日形式を保持した一覧の元パッケージ版
	std::wstring				version ;
	/// 実在するYYYY/MM/DDの元公開日
	std::wstring				releaseDate ;
	/// 元のDownloadUrl.Global相対path。queryや認証値は含みません
	std::wstring				globalPath ;
	/// 応答に公表された大小文字を保持した64桁SHA-256
	std::wstring				publishedSha256 ;
	/// 本体のhash照合に渡せる小文字64桁SHA-256
	std::wstring				sha256 ;
	/// 有効な元容量表示。取得できない表示はnulloptで、実バイト数と取得上限は別に決定します
	std::optional<std::wstring> displaySize ;

	/**
	 * @brief 再確認した行と元の公開証拠の完全一致を判定します
	 * @param[in] other 比較する元一覧行
	 * @return 全公開値が元表記まで等しい場合true
	 */
	[[nodiscard]] bool			operator==( const AsusModelDriverZipRow &other) const = default ;
} ;

/**
 * @brief 同じ表記形式の中だけで順位に使う公式パッケージ版です
 */
struct AsusModelDriverZipPackageVersion {
	/// 四要素版のpacked値又は暦日のYYYYMMDDです
	std::uint64_t order{} ;
	/// 暦日形式の版が成立した場合にtrueです
	bool		  calendar{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIPの公式パッケージ版を表記形式と順位へ読み取ります
 * @param[in] version 公式一覧または元行から借りたパッケージ版です
 * @return 十進四要素又は実在するASCII YYYY.MM.DDの順位です。不正値は空です
 * @note 端末の更新判定には元INFのドライバー版を使います
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<AsusModelDriverZipPackageVersion> parseAsusModelDriverZipPackageVersion(
	std::wstring_view version) ;

/** @brief 選択判定の固定終了理由です。本文や機種の自由文を診断に含めません */
enum class AsusModelDriverZipHold {
	/// 制御による中止、有限上限または基盤障害で判定が完了しませんでした
	NOT_EVALUATED,
	/// 確認した一行を返しました
	NONE,
	/// 要求した機種・OS・系列または元hashの設定が不正です
	INVALID_SELECTOR,
	/// JSON本文、成功状態または選択対象の一覧構造が不正です
	INVALID_RESPONSE,
	/// 応答の元機種が要求と異なります
	MODEL_MISMATCH,
	/// 要求した分類が見つかりません
	CATEGORY_NOT_FOUND,
	/// 分類内に対応する系列の行がありません
	FAMILY_NOT_FOUND,
	/// 同名分類または系列内で同値の最高版が複数あります
	AMBIGUOUS,
	/// 系列識別、ID、版、公開日または付随公開値が不正です
	INVALID_ROW,
	/// 系列行の元OSが要求と異なります
	OS_MISMATCH,
	/// 元ZIPのpathが範囲外、またはId末尾と一致しません
	INVALID_PATH,
	/// 公開SHA-256が未掲載です
	HASH_NOT_PUBLISHED,
	/// 掲載済みのSHA-256が不正です
	INVALID_HASH,
	/// 選択行の元値または元hashが再照合の期待値と異なります
	ROW_CHANGED,
} ;

/** @brief 一覧選択の所有結果です。選択できないときの行は空です */
struct AsusModelDriverZipSelection {
	/// 元行を採用できない第一理由。採用時はNONEです
	AsusModelDriverZipHold				 hold{AsusModelDriverZipHold::NOT_EVALUATED} ;
	/// 有効で一意な最高版の元公開行
	std::optional<AsusModelDriverZipRow> row ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 既知のWindowsクライアントx64の選択肢を公式GetPDDriversのIDへ変換します
 * @param[in] os 公式要求と行の検証に共通する選択肢
 * @return 元の十進選択値。未知値の場合は空
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring_view		asusModelDriverZipOsId( AsusModelDriverZipOs os) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief GetPDDrivers公式JSONから指定系列の元ZIP一行を有限に選択し、指定時は元行を再照合します
 * @param[in] json 同じ元要求へ返ったUTF-16 JSON。公式出典は呼出し側で確認します
 * @param[in] selector 機種・OS・分類・系列を固定する借用設定
 * @param[in,out] control 元要求の必須制御
 * @param[out] result 選択行または固定保留理由。停止・上限・基盤障害では既定値
 * @param[in] expectedRow 再照合で一致が必要な元行。初回の選択ではnullptr
 * @return 解析手順の型付き終了。完了時の元行の有無はresultが示します
 * @pre 呼出しthreadでCOM apartmentが初期化されていること
 * @note タイトル・ID・配布pathのいずれかが系列を示す行を確認し、不正行から旧版へ戻しません。通信や本体取得許可を発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorParserResult parseAsusModelDriverZipListControlled(
	std::wstring_view json, const AsusModelDriverZipSelector &selector,
	OfficialCollectorHttpControl &control, AsusModelDriverZipSelection &result,
	const AsusModelDriverZipRow *expectedRow = nullptr) ;
} // namespace drivercrate
