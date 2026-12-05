//------------------------------------------------------------------------------
/**
 * @file collector_definition_request.h
 * @brief ローカル定義から渡す未認証の収集選択を定義します
 * @version 01.35.00
 * @date 2026/11/04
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
 * Ver.01.00.00 Shunji Ogawa  2026/11/04  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/04  通常runの公開family/OSと必須EULAの再照合を同取得へ追加
 * Ver.01.02.00 Shunji Ogawa  2026/11/05  NVIDIA同release再確認の未認証hintを追加
 * Ver.01.03.00 Shunji Ogawa  2026/11/05  独立静的規約の原文書・公式リンクと既存同意を共通接続
 * Ver.01.03.01 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.04.00 Shunji Ogawa  2026/11/17  同Catalog詳細版の非権限期待値を追加
 * Ver.01.04.01 Shunji Ogawa  2026/11/17  Catalogのexact Server四版と非適用性の契約を明示
 * Ver.01.05.00 Shunji Ogawa  2026/11/18  最低client buildの期待値と同detail原URL・SHA観測を分離
 * Ver.01.06.00 Shunji Ogawa  2026/11/19  詳細原応答のURL・hash・UTCを同run所有copyで保持
 * Ver.01.07.00 Shunji Ogawa  2026/11/19  三頁の実URL・原hash・行を再確認条件に追加
 * Ver.01.08.00 Shunji Ogawa  2026/11/20  同Catalog更新の必須対象ID集合を再確認に渡す
 * Ver.01.09.00 Shunji Ogawa  2026/11/20  取得直前の同Catalog詳細と配布対象の原表を保持
 * Ver.01.10.00 Shunji Ogawa  2026/11/22  公式対象の元Models検査を選ぶ定義欄を追加
 * Ver.01.11.00 Shunji Ogawa  2026/11/22  専用Modelsレコードに使う詳細版と原配布票の同取得観測を追加
 * Ver.01.12.00 Shunji Ogawa  2026/11/22  ZIP規約の元審査期限と後続転送の終端を区別
 * Ver.01.13.00 Shunji Ogawa  2026/11/22  公式ZIPの対象機器確認を元審査と配布へ結合
 * Ver.01.14.00 Shunji Ogawa  2026/11/22  公式配布行の元版と選択条件を取得前の再照合へ追加
 * Ver.01.15.00 Shunji Ogawa  2026/11/22  版付きServer ZIPに必須の機器確認と元審査条件を明記
 * Ver.01.16.00 Shunji Ogawa  2026/11/23  公式アンカーと同じEXEパスへの転送先を追加
 * Ver.01.17.00 Shunji Ogawa  2026/11/23  確認済みServer版の私有配布条件を型付きで保持
 * Ver.01.18.00 Shunji Ogawa  2026/11/23  版選択を原二頁の観測と公開サイズへ結合
 * Ver.01.19.00 Shunji Ogawa  2026/11/23  GooGetの固定配布元と私有の単一INF条件を定義
 * Ver.01.20.00 Shunji Ogawa  2026/11/23  GooGetの初回選択と取得直前の元索引観測を区別
 * Ver.01.21.00 Shunji Ogawa  2026/11/23  初回・再照合観測の選択構文を履歴検査と共用
 * Ver.01.22.00 Shunji Ogawa  2026/11/23  版別定義に同じZIP内の必須System補助INFを追加
 * Ver.01.23.00 Shunji Ogawa  2026/11/23  静的配布表の元選択と審査済みZIPを取得要求に結合
 * Ver.01.24.00 Shunji Ogawa  2026/11/24  WCHの初回選択と再照合を専用の取得要求へ追加
 * Ver.01.25.00 Shunji Ogawa  2026/11/24  私有収集ZIPの元掲載・一段転送・封印条件を定義
 * Ver.01.26.00 Shunji Ogawa  2026/11/24  外部定義の審査版ごとの元ZIPと内側メンバーを型付け
 * Ver.01.27.00 Shunji Ogawa  2026/11/24  元選択の読取りを私有履歴の検証と共用
 * Ver.01.28.00 Shunji Ogawa  2026/11/24  版別審査で必須の空サービス補助INFを区別
 * Ver.01.29.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの外部定義を型付け
 * Ver.01.30.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの元観測と選択行を取得前の照合条件へ戻す
 * Ver.01.31.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの保存証拠を読戻す検証を宣言
 * Ver.01.32.00 Shunji Ogawa  2026/11/29  機種別ZIP証拠の宣言を共通headerへ移動
 * Ver.01.33.00 Shunji Ogawa  2026/11/29  二段規約付き配布の初回条件と補助取得の終端を保持
 * Ver.01.34.00 Shunji Ogawa  2026/12/02  独立規約の送信済み転送へ共通の完了観測を適用
 * Ver.01.35.00 Shunji Ogawa  2026/12/03  公式CABの一意なINF名を許可する定義の条件を宣言
 * </pre>
 * @note 本DTOはHTTP結果・公式性・取得権限・導入権限を持ちません
 * @see docs/adr/0435-definition-folder-collector-engine.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "platform/asus_model_driver_zip_evidence.h"
#include "platform/collector_inspection_acquisition.h"
#include "platform/collector_googet_index.h"
#include "platform/collector_public_version_rows.h"
#include "platform/collector_static_download_table.h"
#include "platform/official_cdn_token.h"
#include "platform/official_http_client.h"
#include <array>
#include <cstdint>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <winrt/Windows.Data.Json.h>

namespace drivercrate {

struct CollectorDefinitionReleaseIndex ;

/// 内容欄で公式Catalog対象の元Models検査を指定します
inline constexpr std::wstring_view COLLECTOR_MODELS_ASSESSMENT_KEY = L"modelsAssessment" ;
/// 同更新で確認した公式Hardware IDの全件を元Modelsに照合する方式です
inline constexpr std::wstring_view COLLECTOR_MODELS_ASSESSMENT_CATALOG =
	L"CATALOG_HARDWARE_SCOPE_V1" ;

// 選択方式を明示するselectorの任意キー
inline constexpr std::wstring_view COLLECTOR_INF_SELECTOR_MATCH_KEY = L"match" ;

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
[[nodiscard]] bool				   usesUniqueCollectorCabinetInfName(
					const winrt::Windows::Data::Json::JsonObject &target, bool hasRequiredCatalogHardwareIds) ;

/** @brief 定義に記述できる閉じたmetadata形式です */
enum class CollectorDefinitionProtocol {
	/// 実公開HTMLのanchorを再確認します
	PUBLIC_LINK,
	/// 登録済みCatalog検索とdetails/downloadを再確認します
	CATALOG_SEARCH,
	/// 既存Intel release parserを使用します
	INTEL_RELEASE,
	/// 公開model情報とsession限定CDN解決を使用します
	MODEL_CDN,
	/// NVIDIAの公開API query・同releaseと明示した独立規約を再確認します
	NVIDIA_DRIVER_JSON,
	/// 固定起点・年月索引・同Server配布表を再確認します
	PUBLIC_RELEASE_INDEX,
	/// 固定GooGet索引と公表SHA-256を再確認します
	GOOGET_INDEX,
	/// WCHの固定公式JSONから選んだ数値配布を再確認する
	WCH_PUBLIC_DOWNLOAD,
} ;

struct CollectorDefinitionWch ;
struct CollectorWchMetadataSelection ;

/** @brief 公式ZIPの対象機器確認に結ぶ元審査値です。通信・確認済みの権限を持ちません */
struct CollectorPublicZipDeviceReview {
	/// 機器の確認を要求する元配布表のURLです
	std::wstring			 pageUrl ;
	/// 元配布表の実応答SHA-256です
	std::wstring			 pageSha256 ;
	/// 元配布表で選んだ審査済みZIPのURLです
	std::wstring			 payloadUrl ;
	/// 審査済みZIPの実測SHA-256です
	std::wstring			 payloadSha256 ;
	/// 同ZIPの正の実測バイト数です
	std::uint64_t			 payloadBytes{} ;
	/// 同配布表とZIPを審査した元UTC秒です
	std::chrono::sys_seconds reviewedAt ;
	/// 日次再確認で延長しない元審査の有効期限UTC秒です
	std::chrono::sys_seconds expiresAt ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 単独クライアントまたは版付きServer向けの公開リンクZIPの元機器確認を読み取る
 * @param[in] target 元探索・形式宣言です。同期中だけ借用します
 * @param[in] templates 同一対象が保持する元レコードです。同期中だけ借用します
 * @param[in] payloadUrl 通常選択したURLです。空なら定義の検査だけを行います
 * @return 元機器確認を使わない形式は空、対象形式は同一配布の最新の元審査値です
 * @throws winrt::hresult_error 元の確認・根拠・対象が不正又は混在しています
 * @throws std::runtime_error 元Server条件の形式又はINF根拠が不正です
 * @note 版付きServerでは三つのServer条件と機器確認一件を必須にします。元応答と期限は実取得で確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<CollectorPublicZipDeviceReview> readCollectorPublicZipDeviceReview(
	const winrt::Windows::Data::Json::JsonObject &target,
	const winrt::Windows::Data::Json::JsonArray &templates, std::wstring_view payloadUrl = {}) ;

struct CollectorPublicVersionRowsPolicy ;
struct CollectorDefinitionVersionRow ;

//------------------------------------------------------------------------------
/**
 * @brief 公式配布行の選択条件を定義の配布元・形式・対象OSと照合します
 * @param[in] target 収集対象の元JSONです。呼出し中だけ借用します
 * @return 明示された閉じた選択条件です。未指定なら空です
 * @throws winrt::hresult_error 条件の形式、配布元又は対象の結び付きが不正です
 * @note 通信やHTML選択を行わず、取得権限を発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::shared_ptr<const CollectorPublicVersionRowsPolicy>
readCollectorPublicVersionRowsPolicy( const winrt::Windows::Data::Json::JsonObject &target) ;

/** @brief 静的配布表の選択条件と同じ版の審査済みZIPを所有する */
struct CollectorDefinitionStaticDownload {
	/// 公式本文の対象製品・配布区分・対象行を選ぶ外部定義
	CollectorStaticDownloadTablePolicy policy ;
	/// 元ファイルから審査した正規四要素版
	std::wstring					   reviewedVersion ;
	/// 元配布の原SHA-256。メーカー公表値へ転用しない
	std::wstring					   reviewedSha256 ;
	/// 元配布の発行時に確認した正のバイト数
	std::uint64_t					   reviewedBytes{} ;
	/// 同じ版から組み立てた審査対象の完全HTTPS URL
	std::wstring					   reviewedUrl ;
	/// 初回に取得した元本文のSHA-256。定義の読取段階では空
	std::wstring					   selectionPageSha256 ;
} ;

/** @brief 一段転送で取得する審査済みシリアルZIPの私有収集条件です */
struct CollectorDefinitionReviewedSerialZip {
	/// 同じ公式ページで元配布行を再選択する条件です
	CollectorTitledDownloadPolicy	   policy ;
	/// 初回に選択し、内容検査の審査と照合した表示版・配布名・元リンクです
	CollectorTitledDownload			   selection ;
	/// 同じ選択を観測した最初の元ページです。原期限の基準です
	CollectorInspectionPageObservation firstPage ;
	/// 一回の元301に完全一致を要求する審査済みZIPのHTTPS URLです
	std::wstring					   redirectUrl ;
	/// ZIP転送を許可する独立した一つの完全hostです
	std::wstring					   redirectHost ;
	/// SHA-256を確認した元ZIPの長さです。公表サイズの根拠ではありません
	std::uint64_t					   reviewedBytes{} ;
	/// 審査した元ZIPの小文字SHA-256です。公表ハッシュの根拠ではありません
	std::wstring					   reviewedSha256 ;
} ;

/// 審査済みの元ZIPから選択したNSISメンバーを私有検査する形式です
inline constexpr std::wstring_view COLLECTOR_REVIEWED_SERIAL_ZIP = L"REVIEWED_SERIAL_NSIS_ZIP" ;

/** @brief 外部定義が所有する一つのNSIS原メンバーの審査値です */
struct CollectorReviewedSerialZipMember {
	/// 大小文字を保持する、backslash区切りの元相対名です
	std::wstring  relativePath ;
	/// 元命令表から読んだディレクトリの記録番号です
	std::uint32_t directoryIndex{} ;
	/// 同じ元命令表のファイル記録番号です
	std::uint32_t fileIndex{} ;
	/// 元データ領域にある長さタグの位置です
	std::uint32_t dataOffset{} ;
	/// 展開後の正の原バイト数です
	std::uint32_t expandedBytes{} ;
	/// 展開後の小文字SHA-256です
	std::wstring  sha256 ;
} ;

/** @brief 元掲載の一バージョンに結ぶ配布物と内側の原審査値です */
struct CollectorReviewedSerialZipVersion {
	/// 対応する配布欄の表示版・配布名・元リンクです
	CollectorTitledDownload							 selection ;
	/// 元301に完全一致を要求する最終ZIPです
	std::wstring									 redirectUrl ;
	/// 審査した外側の元ZIPの長さです
	std::uint64_t									 archiveBytes{} ;
	/// 審査した外側の元ZIPの小文字SHA-256です
	std::wstring									 archiveSha256 ;
	/// 外側ZIP直下にある唯一のEXEの元ファイル名です
	std::wstring									 executableName ;
	/// 同じ元EXEの展開後の長さです
	std::uint64_t									 executableBytes{} ;
	/// 同じ元EXEの小文字SHA-256です
	std::wstring									 executableSha256 ;
	/// 検査する元INFのメンバー名です
	std::wstring									 infIdentity ;
	/// 元INFで確認した四要素のDriverVerです
	std::wstring									 expectedInfVersion ;
	/// 元INF、CAT、AMD64のSYSとDLLの元記録を保持します
	std::array<CollectorReviewedSerialZipMember, 4U> members ;
} ;

/** @brief 製品別一覧と審査した元ZIPの版集合を所有する外部定義です */
struct CollectorReviewedSerialZipPolicy {
	/// 元ページから最新版を選ぶ固定欄と元リンク条件です
	CollectorTitledDownloadPolicy				   page ;
	/// 元掲載の固定HTTPSページです
	std::wstring								   pageUrl ;
	/// 元リンクを受け持つ完全originのhostです
	std::wstring								   payloadHost ;
	/// 最終ZIPを受け持つ完全originのhostです
	std::wstring								   redirectHost ;
	/// 同一系列へ追記できる審査済み版を定義順に保持します
	std::vector<CollectorReviewedSerialZipVersion> versions ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 私有シリアルZIPの外部定義と、版ごとに結合した元配布値を検査します
 * @param[in] target 呼出し中だけ借用する収集定義の元JSONです
 * @return 検査済みの所有条件です。他の形式では空を返します
 * @throws winrt::hresult_error 対応形式、必須項目、取得先、元メンバーが閉条件に合わない場合です
 * @throws std::bad_alloc 定義の所有領域を確保できない場合です
 * @note 同期・非通信です。観測・内容検査・公開の資格は発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<CollectorReviewedSerialZipPolicy> readCollectorReviewedSerialZipPolicy(
	const winrt::Windows::Data::Json::JsonObject &target) ;

//------------------------------------------------------------------------------
/**
 * @brief 未認証の元選択を同じ審査済み版と再照合条件に戻します
 * @param[in] policy 同期中だけ借用する検証済みの元定義です
 * @param[in] value 未認証の内部選択JSONです
 * @return 元の選択と審査済みの転送・ZIP条件を所有する値です
 * @throws winrt::hresult_error 元定義と異なる候補や閉形式にない条件を含む場合です
 * @note 元選択の形式を照合します。通信や実取得の証拠は生成しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorDefinitionReviewedSerialZip readCollectorReviewedSerialZipSelection(
	const CollectorReviewedSerialZipPolicy		 &policy,
	const winrt::Windows::Data::Json::JsonObject &value) ;

//------------------------------------------------------------------------------
/**
 * @brief 静的配布表の条件を宣言元、同一ZIPの対象と審査済み版へ結ぶ
 * @param[in] target 読取中だけ借用する収集対象の元JSON
 * @return 定義がある場合は検査済みの所有条件。対象が従来形式の場合は空
 * @throws winrt::hresult_error 形式、選択条件、配布先又は元内容条件が不正
 * @note 通信や認証を行わず、配布物を取得する権限は発行しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<CollectorDefinitionStaticDownload>
readCollectorStaticDownloadDefinition( const winrt::Windows::Data::Json::JsonObject &target) ;

/** @brief 確認済み包材版と元配布・元INF・対象Server資料の照合条件 */
struct CollectorReviewedDirectoryVersion {
	/// 公式一覧の元包材版名
	std::wstring			  version ;
	/// 同じ版別ページで要求する一つの元EXE名
	std::wstring			  payloadFileName ;
	/// 元EXE内で照合する内側ZIPのslash区切り原相対名
	std::wstring			  nestedArchiveIdentity ;
	/// 内側ZIPから選ぶINFのslash区切り原相対名
	std::wstring			  infIdentity ;
	/// 審査済み必須System補助INFのslash区切り原相対名。単一INFの版では空
	std::wstring			  requiredInfIdentity ;
	/// 必須補助が空サービス形式の場合はtrue。レジストリ専用または補助が無い版ではfalse
	bool					  requiredNullService{} ;
	/// 元資料で確認した四要素のINF版。表記を維持する
	std::wstring			  expectedInfVersion ;
	/// 対象Serverと版を確認した公式資料の原URL
	std::wstring			  evidenceUrl ;
	/// 確認に使った同じ公式資料の小文字SHA-256
	std::wstring			  evidenceSha256 ;
	/// 元EXEの主署名で許可する正規の表示名群
	std::vector<std::wstring> acceptedPublishers ;
} ;

/** @brief 同一製品別一覧から私有収集できる対象Serverと確認済み版の閉集合 */
struct CollectorReviewedDirectoryPolicy {
	/// 同じHTTPS origin内の製品別一覧URL。末尾にslashを持つ
	std::wstring								   productUrl ;
	/// exact Windows Server版の定義表記
	std::wstring								   serverRelease ;
	/// DC=2またはServer=3のModels観測点。現在端末の条件に使わない
	std::uint8_t								   productType{} ;
	/// 元定義の順序を維持した、数値も重複しない版の条件群
	std::vector<CollectorReviewedDirectoryVersion> versions ;
} ;

// 内側ZIPを扱う既存私有検査と同じ元EXEの有限長
inline constexpr std::uint64_t COLLECTOR_REVIEWED_DIRECTORY_MAXIMUM_BYTES =
	128ULL * 1024ULL * 1024ULL ;

/** @brief 私有元配布の選択または取得前再照合の元値 */
struct CollectorReviewedDirectorySelection {
	/// 定義と同じ完全な包材版名
	std::wstring									   version ;
	/// 同じ版別ページの元アンカーから解決した完全HTTPS URL
	std::wstring									   payloadUrl ;
	/// 同じ配布行で確認した公開の元byte数
	std::uint64_t									   publishedBytes{} ;
	/// 製品別一覧、版別ページの順の原HTTP観測
	std::array<CollectorInspectionPageObservation, 2U> pages ;
	/// 初回選択の原時刻。再照合で更新しない
	std::chrono::sys_seconds						   earliestObservation{} ;
} ;

/** @brief 取得直前に実HTTPで確認し直す私有定義と未認証選択 */
struct CollectorDefinitionReviewedDirectory {
	/// 通常loaderで検査した同製品・対象Serverの閉条件
	CollectorReviewedDirectoryPolicy	policy ;
	/// 取得権限を持たず、元二頁を実際に再読して照合する期待値
	CollectorReviewedDirectorySelection expected ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 私有の署名付きEXE定義を、同一製品・Serverの元版ごとの照合条件として読む
 * @param[in] target 呼出し中だけ借用する元定義JSON
 * @return 構造が成立した独立所有値。通常形式で専用定義がない場合は空
 * @throws winrt::hresult_error 形式の不一致、未知field、原配布や対象Serverの条件が不正な場合
 * @throws std::bad_alloc 所有値を確保できない場合
 * @note 同期・非通信。対象OSの公式確認や取得、署名、導入を実施した証拠を発行しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<CollectorReviewedDirectoryPolicy> readCollectorReviewedDirectoryPolicy(
	const winrt::Windows::Data::Json::JsonObject &target) ;

// 公式索引から固定パッケージを読む私有収集の探索形式です
inline constexpr std::wstring_view COLLECTOR_GOOGET_DISCOVERY = L"GOOGET_INDEX_V1" ;
// 公式配布のgzip USTARを非実行で検査する私有形式です
inline constexpr std::wstring_view COLLECTOR_GOOGET_CONTENT = L"GOOGET_GZIP_USTAR" ;
// 一件のGooGet元圧縮物に適用する入力上限です
inline constexpr std::uint64_t	   COLLECTOR_GOOGET_MAXIMUM_BYTES = 64ULL * 1024ULL * 1024ULL ;

/** @brief 公式GooGet配布から元INFを検査する固定条件です */
struct CollectorGooGetPolicy {
	/// 末尾のindexを含まない公式リポジトリのHTTPS URLです
	std::wstring repositoryUrl ;
	/// 公式索引とアーカイブ内で完全一致させるパッケージ名です
	std::wstring packageName ;
	/// 選択するSourceが正規化される配布poolの単一区分名です
	std::wstring poolName ;
	/// アーカイブから選択する一件のINFのslash区切り元相対名です
	std::wstring infIdentity ;
	/// 選択したINFのModelsを読み取る一つのWindows Serverの版です
	std::wstring serverRelease ;
	/// 指定ServerのModels観測点です。DCは2、通常Serverは3です
	std::uint8_t productType{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief GooGetの固定取得元と私有の単一INF・対象OSの条件を照合します
 * @param[in] target 同期呼出し中だけ借用する収集定義です
 * @return 選択・内容検査へ渡す独立の所有条件です
 * @throws winrt::hresult_error 型、形式、配布元または単一INF・Serverの条件が不正です
 * @throws std::bad_alloc 定義の所有値を確保できません
 * @note 通信、公式索引の取得、Windowsの適用性評価、取得権限の発行は行いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorGooGetPolicy readCollectorGooGetPolicy(
	const winrt::Windows::Data::Json::JsonObject &target) ;

/** @brief 一つのGooGet索引の元観測と配布値です */
struct CollectorGooGetSelection {
	/// パッケージの名前とx86_64へ照合した元配布tupleです
	CollectorGooGetPackage			   package ;
	/// このtupleを選んだ索引のURL・ハッシュ・時刻・長さです
	CollectorInspectionPageObservation page ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief GooGetの選択と元観測を取得と履歴に共通する閉形式として読みます
 * @param[in] policy 固定リポジトリ・パッケージ・配布poolの元定義です
 * @param[in] value 取得前の選択又は取得直前の再観測を保存したJSONです
 * @return 字句と元定義の組合せを検査した所有値です
 * @throws winrt::hresult_error 型、原識別、ハッシュ、長さが不正です
 * @note 保存値の読取りに限り、実HTTPの成功や取得許可は復元しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] CollectorGooGetSelection readCollectorGooGetSelection(
	const CollectorGooGetPolicy &policy, const winrt::Windows::Data::Json::JsonObject &value) ;

/** @brief 固定定義と最初の索引選択から得た取得前の未認証期待値です */
struct CollectorDefinitionGooGet {
	/// 通常ローダーの配布先と対象INFの閉条件です
	CollectorGooGetPolicy	 policy ;
	/// 取得直前に同じ索引を読んで照合する原条件です
	CollectorGooGetSelection expected ;
} ;

/** @brief Python等が選んだ未認証候補であり、nativeが実metadataを再取得します */
struct CollectorDefinitionRequest {
	/// 未定義の整数値は拒否する閉形式です
	CollectorDefinitionProtocol	 protocol{CollectorDefinitionProtocol::PUBLIC_LINK} ;
	/// 同じ公開起点と候補URLの未認証文字列です
	CollectorInspectionSource	 source ;
	/// 公式アンカーから同じEXEパスへの301を許可するexact別hostです。空は既定の同一origin取得です
	std::wstring				 payloadRedirectHost ;
	/// Catalogの同じ公開検索で選択したupdate GUIDです
	std::wstring				 catalogUpdateId ;
	/// 同じ検索語から生成した公開検索URLです
	std::wstring				 catalogSearchUrl ;
	/// 同じupdate GUIDのdetails URLです
	std::wstring				 catalogDetailsUrl ;
	/// 同じupdate GUIDのdownload dialog URLです
	std::wstring				 catalogDownloadUrl ;
	/// 同updateの詳細版を再照合する非権限期待値です。空は旧hint経路です
	std::wstring				 catalogDetailVersion ;
	/// Catalog定義が明示した小文字昇順の必須対象IDです。空は旧定義です
	std::vector<std::wstring>	 requiredCatalogHardwareIds ;
	/// 通常定義runが固定する同じ検索行の公開family条件です。空は従来APIのままです
	std::vector<std::wstring>	 catalogRequiredTitleTerms ;
	/// 同detailsのclient系列またはexact Server四版です。generic/and laterをServerへ継承せず適用性はINFへ残します
	std::vector<std::wstring>	 catalogTargetOs ;
	/// 非権限の最低client build期待値です。初期26200だけ、未指定は既経路です
	std::optional<std::uint32_t> clientMinimumBuild ;
	/// 現定義snapshotへ明示同意した必須EULAの原revision。空は同要件なしです
	std::wstring				 expectedEulaRevision ;
	/// 同じ既存parserが返す原全文UTF-8のSHA-256。必須EULAでは空を許しません
	std::wstring				 expectedEulaTextSha256 ;
	/// 公表hashの未認証hint。nativeの原本文と再比較します
	std::wstring				 publishedSha256 ;
	/// Intel等が明示した公表SHA-512の未認証hintです
	std::wstring				 publishedSha512 ;
	/// 公開model/pathだけを持つsession解決の入力です
	OfficialAnonymousCdnPlan	 anonymousCdn ;
	/// 同queryで選択したNVIDIA公開download IDです。取得権限ではありません
	std::wstring				 nvidiaDownloadId ;
	/// NVIDIA原marketing版です。INF四要素版へ転用しません
	std::wstring				 nvidiaVersion ;
	/// 三頁形式だけが持つ閉じた再確認条件です
	std::shared_ptr<const CollectorDefinitionReleaseIndex>		releaseIndex ;
	/// 本文から版を読む明示形式の再確認条件です。未指定は従来のリンク選択です
	std::shared_ptr<const CollectorDefinitionVersionRow>		publicVersionRow ;
	/// 公開静的配布表と同一元本文・審査済みZIPの条件。従来の取得方式では空
	std::optional<CollectorDefinitionStaticDownload>			staticDownload ;
	/// 私有シリアル収集でだけ許可する元選択・転送・ZIPの条件です
	std::optional<CollectorDefinitionReviewedSerialZip>			reviewedSerialZip ;
	/// 私有版別配布の条件と元二頁の期待値。未指定は従来の取得方式
	std::shared_ptr<const CollectorDefinitionReviewedDirectory> reviewedDirectory ;
	/// GooGetでだけ使う最初の元索引選択です
	std::shared_ptr<const CollectorDefinitionGooGet>			gooGet ;
	/// WCHの固定照会と最初に選んだ数値配布の条件
	std::shared_ptr<const CollectorDefinitionWch>				wch ;
	/// strict共通codecで再検査する独立規約宣言JSONです。本文や同意証明ではありません
	std::string													staticTermsJson ;
	/// ZIP規約でのみ使う同配布の審査期限です。秒単位UTCで、未指定は従来の規約処理です
	std::optional<std::chrono::sys_seconds>						archiveTermsReviewExpiry ;
	/// 元配布表とZIPに結ぶ機器確認の審査です。未指定は旧取得です
	std::optional<CollectorPublicZipDeviceReview>				publicZipDeviceReview ;
	/// 今回の正のpayload上限。最大2GiBです
	std::uint64_t												maximumBytes{} ;
	/// 専用Modelsの取得だけに、元詳細版と原配布票を追加要求します
	bool														requireScopedModelsPublication{} ;
	/// CABのINF名を解決する場合に、公式明細の可視製品欄と単独AMD64を再確認する
	bool														requireCatalogUniqueInfName{} ;
	/// 元定義で検査した初回収集は、同じ絶対本体URLへの直接取得だけを許可します
	bool														linkedTermsFirstCollection{} ;
} ;

/** @brief API観測と独立規約の原HTTPを配布pageから分離します */
struct CollectorDefinitionStaticTermsObservation {
	/// 現在の規約原byte/リンク根拠へ更新した宣言です。元bootstrapを変更しません
	std::string						   termsJson ;
	/// API形式だけの原metadata観測です。通常の静的pageでは空です
	CollectorInspectionPageObservation apiPage ;
	/// 同runの規約原byte/hash/UTC/sizeです
	CollectorInspectionPageObservation documentPage ;
} ;

/** @brief 取得直前に同更新の明示対象を再確認した元詳細の観測 */
struct CollectorCatalogHardwareObservation {
	/// 同Catalog詳細のURL・原SHA-256・UTC・原byte数
	CollectorInspectionPageObservation details ;
	/// 公式表の完全なHardware IDを元の大小文字と順序で保持
	std::vector<std::wstring>		   packageHardwareIds ;
} ;

/** @brief 専用Models向けに同取得で照合した配布票の原観測と詳細版です */
struct CollectorCatalogDownloadObservation {
	/// 同更新の配布URLと公表SHA-256を確認した配布票の原応答です
	CollectorInspectionPageObservation page ;
	/// 配布票へ進む前に同更新の原詳細から読み取った正規四要素版です
	std::wstring					   catalogVersion ;
} ;

/** @brief 同native取得で確認した非秘密metadata。取得証拠や通常logではありません */
struct CollectorDefinitionPublicMetadata {
	/// 認証queryを含まない元の公開URL集合です
	CollectorInspectionSource								   source ;
	/// 実metadataと照合した公表SHA-256。未公表は空です
	std::wstring											   publishedSha256 ;
	/// 実metadataと照合した公表SHA-512。未公表は空です
	std::wstring											   publishedSha512 ;
	/// 同取得APIの既存parserで確認した必須EULA revisionです
	std::wstring											   eulaRevision ;
	/// 同parserが返した原全文のUTF-8 SHA-256です
	std::wstring											   eulaTextSha256 ;
	/// 独立規約profileだけの現在観測です。旧Intelでは空です
	std::optional<CollectorDefinitionStaticTermsObservation>   staticTerms ;
	/// 同nativeの可視owner/同update照合後だけ値を持つ最低client build観測です
	std::optional<std::uint32_t>							   clientMinimumBuild ;
	/// 同detail照合直後のURL/hash/原UTC/量の所有copyです。別応答やtemplateから補完しません
	std::optional<CollectorInspectionPageObservation>		   clientMinimumBuildDetailPage ;
	/// 三頁形式の同取得前に再確認した元観測です
	std::shared_ptr<const PublicReleaseIndexSelection>		   releaseIndex ;
	/// 対象集合付きCatalog更新を取得直前に照合した元詳細の観測
	std::optional<CollectorCatalogHardwareObservation>		   catalogHardwareScope ;
	/// 専用Modelsで元詳細版と原配布票を同取得へ照合した場合だけ保持します
	std::optional<CollectorCatalogDownloadObservation>		   catalogDownload ;
	/// 私有版別EXEで取得前に再照合した二頁と掲載長。通常形式は空
	std::shared_ptr<const CollectorReviewedDirectorySelection> reviewedDirectory ;
	/// GooGetで取得前に読み直した原索引の選択です
	std::optional<CollectorGooGetSelection>					   gooGet ;
	/// WCHで取得前に読み直して一致した元JSONの観測
	std::shared_ptr<const CollectorWchMetadataSelection>	   wch ;
	/// 私有シリアルZIPの取得前に読み直して一致した実ページです。原観測は要求側が保持します
	std::optional<CollectorInspectionPageObservation>		   reviewedSerialZipPage ;
} ;

/** @brief 同じnative I/Oのmetadata実数。本文やURLを通常logへ渡しません */
struct CollectorDefinitionMetadataObservation {
	/// 実send直前まで到達したmetadata要求数です
	std::uint32_t		requests{} ;
	/// 同じmetadata I/Oが読んだ本文byte数です
	std::uint64_t		bodyBytes{} ;
	/// 最後のmetadata HTTP状態。未受信は0です
	std::uint32_t		httpStatus{} ;
	/// ZIP照合後の規約転送だけの終端です。規約要求前に止まった場合は空です
	std::optional<bool> archiveTermsTransferComplete ;
	/// 独立規約の一覧・全文で実送信した転送が全て完了、又は未送信ならtrueです
	bool				staticTermsTransfersComplete{true} ;
} ;

} // namespace drivercrate
