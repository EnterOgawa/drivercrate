//------------------------------------------------------------------------------
/**
 * @file collector_public_version_rows.h
 * @brief 公式配布パネルと版ディレクトリの選択契約を宣言する
 * @version 01.04.00
 * @date 2026/11/22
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
 * Ver.01.00.00 Shunji Ogawa   2026/11/22  新規作成
 * Ver.01.01.00 Shunji Ogawa   2026/11/23  確認済み版ディレクトリと元EXEの選択を追加
 * Ver.01.01.01 Shunji Ogawa   2026/11/23  定義と元ページで配布先の字句検査を共用
 * Ver.01.02.00 Shunji Ogawa   2026/11/23  私有取得で元一覧が静的表示であることを確認
 * Ver.01.03.00 Shunji Ogawa   2026/11/24  製品別の配布名・表示版・識別子リンクを同じ掲載行から選択
 * Ver.01.04.00 Shunji Ogawa   2026/11/24  元配布の字句を外部定義の版審査と共用
 * </pre>
 *
 * @note 公式性と取得許可の判断は呼出し元が行い、本契約で検査した原リンクと正規版を使用します
 * @see docs/adr/0568-versioned-archive-download-rows.md
 */
//------------------------------------------------------------------------------
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace drivercrate {

/** @brief 外部定義から検証する配布パネルと行の一致条件です */
struct CollectorPublicVersionRowsPolicy {
	/// 配布パネルの原idです
	std::wstring panelId ;
	/// パネルを指すナビゲーションアンカーの表示です
	std::wstring panelLinkText ;
	/// パネル直下の配布リストを導く製品見出しです
	std::wstring productHeading ;
	/// アンカーの後にある版の直前までの表示です。末尾の一空白を含みます
	std::wstring rowPrefix ;
	/// 版の直後から行末までの対象OSを含む表示です。先頭の一空白を含みます
	std::wstring rowSuffix ;
	/// payloadの一識別子を続ける正規HTTPSディレクトリです。末尾のslashを含みます
	std::wstring payloadPrefix ;
} ;

/** @brief 構造と版が一致した一件の配布行です */
struct CollectorPublicVersionRow {
	/// 行から読み取った完全HTTPSリンクです
	std::wstring href ;
	/// 行の四要素数値版を正規化した値です
	std::wstring version ;
} ;

/** @brief 取得直前の再照合に渡す配布行の元条件と版です */
struct CollectorDefinitionVersionRow {
	/// 元の配布ページと対象行の外部定義です
	CollectorPublicVersionRowsPolicy policy ;
	/// 初回の選択時に得た正規四要素版です
	std::wstring					 version ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 配布パネルと行の外部定義の字句を検査します
 * @param[in] policy 呼出し中だけ借用する所有条件です
 * @return 有限な表示条件と正規HTTPSディレクトリが成立する場合trueです
 * @note 通信、配布元の認証、実配布物検査は行いません。動的メモリを確保しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validCollectorPublicVersionRowsPolicy(
	const CollectorPublicVersionRowsPolicy &policy) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 一意な対象パネルと製品リストから最大の四要素版を選びます
 * @param[in] html 呼出し中に借用する最大2Mi文字の元HTMLです
 * @param[in] policy 呼出し中だけ借用する外部定義です
 * @param[out] out 選択成立時の原hrefと正規版です。失敗時は空です
 * @return 対象行と版が一意に結び付く場合trueです
 * @throws std::bad_alloc 字句、階層、行、結果の所有領域を確保できない場合です
 * @pre htmlの借用領域はoutが所有する文字列の領域と重ならないこと
 * @note 同期・非通信です。scriptとCSSを実行せず、取得権限を発行しません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool selectCollectorPublicVersionRow( std::wstring_view					   html,
												   const CollectorPublicVersionRowsPolicy &policy,
												   CollectorPublicVersionRow			  &out) ;

/** @brief 表示版と配布アンカーを同じ配布欄に結ぶ外部定義です */
struct CollectorTitledDownloadPolicy {
	/// 製品の配布一覧を一意に特定するdivの元classです
	std::wstring containerClass ;
	/// 版ごとの掲載を区切るulの元classです
	std::wstring releaseClass ;
	/// 版を表示する見出しの固定接頭辞です。末尾の空白一つを含みます
	std::wstring headingPrefix ;
	/// 配布名を表示する見出しの元classです
	std::wstring titleClass ;
	/// 最後に一つの公開ファイル識別子を続ける固定HTTPSリンクです
	std::wstring hrefPrefix ;
} ;

/** @brief 一つの配布欄から得た元表示と元アンカーです */
struct CollectorTitledDownload {
	/// 配布欄の見出しにある製品固有の三要素表示版です
	std::wstring version ;
	/// 同じ欄のアンカー中にある配布名です
	std::wstring title ;
	/// 同じアンカーに明示された原HTTPSリンクです
	std::wstring href ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 製品別の表示と公開ファイル識別子リンクの外部定義を検査します
 * @param[in] policy 呼出し中だけ借用する所有条件です
 * @return 固定表示、独立したclass、単一の末尾query識別子を持つHTTPS起点が成立する場合trueです
 * @note 同期・非通信です。公式性と配布物の審査は別に確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validCollectorTitledDownloadPolicy(
	const CollectorTitledDownloadPolicy &policy) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 審査定義の配布名・表示版・リンクを同じページ選択の字句で検査します
 * @param[in] selection 呼出し中だけ借用する配布値です
 * @param[in] policy 呼出し中だけ借用する検証済みの固定リンク条件です
 * @return 各項目が同じ選択の正規形式に合う場合trueです
 * @note 同期・非通信です。元ページに存在するかは再選択で確認します
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validCollectorTitledDownloadSelection(
	const CollectorTitledDownload &selection, const CollectorTitledDownloadPolicy &policy) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 最大の三要素表示版を同じ配布欄の元配布名と元リンクへ結びます
 * @param[in] html 呼出し中だけ借用する最大2Mi文字の復号済み元HTMLです
 * @param[in] policy 元の製品別配布欄と固定リンクの外部定義です
 * @param[out] out 成功時の表示版・配布名・原HTTPSリンクです。失敗時は空です
 * @return 各版の配布欄と原リンクを一意に照合できた場合trueです
 * @throws std::bad_alloc 解析と結果の所有領域を確保できない場合です
 * @pre 入力の借用範囲はoutの所有領域と重ならないこと
 * @note 同期・非通信です。表示版をDriverVerや取得許可として扱いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool selectCollectorTitledDownload( std::wstring_view					  html,
												 const CollectorTitledDownloadPolicy &policy,
												 CollectorTitledDownload			 &out) ;

/** @brief 公式製品別一覧の確認済み版と未確認版の表示 */
struct CollectorReviewedDirectoryListing {
	/// 選んだ版の元HTTPSディレクトリ。確認済み版が見つからなければ空
	std::wstring			  detailUrl ;
	/// 原hrefと完全一致した選択版。選択がなければ空
	std::wstring			  version ;
	/// 元一覧に掲載された確認対象外の版。元一覧順で保持する
	std::vector<std::wstring> unreviewedVersions ;
} ;

/** @brief 公式版別ページで確認した一つの元EXEと掲載長 */
struct CollectorReviewedDirectoryPayload {
	/// 同じ元版ディレクトリにあるEXEの完全HTTPSリンク
	std::wstring  href ;
	/// 元EXE名と同じ表示行から読んだ正のbyte数
	std::uint64_t bytes{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 私有取得に使う一覧に、可視の配布行以外の操作や同意要求がないことを確認する
 * @param[in] html 呼出し中だけ借用する最大2Mi文字の復号済み元HTML
 * @return 静的なディレクトリ構造と表示行を確認した場合true
 * @throws std::bad_alloc 字句、階層または表示の所有領域を確保できない場合
 * @note 同期・非通信。選択する版、原href、掲載長と取得許可は別の検証を必要とする
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isCollectorReviewedDirectoryAcquisitionPage( std::wstring_view html) ;

//------------------------------------------------------------------------------
/**
 * @brief 選択できる版と同じ製品直下のEXE名を外部定義の読取り時に確認する
 * @param[in] productUrl 末尾slash付きの正規HTTPS製品ディレクトリ
 * @param[in] version 元の数値二要素による包材版名
 * @param[in] fileName 元EXEの一つのbasename
 * @return 版順の比較値。製品階層、版またはEXE名が不正なら空
 * @note 通信せずURLも生成しない。取得許可は別の公式メタデータ検査で確認する
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<std::uint64_t> collectorReviewedDirectoryRouteOrder(
	std::wstring_view productUrl, std::wstring_view version, std::wstring_view fileName) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 製品別一覧の可視行から確認済みの最大包材版と未確認版を読む
 * @param[in] html 呼出中だけ借用する有限な公式HTML
 * @param[in] productUrl 末尾slash付きの正規HTTPS製品ディレクトリ
 * @param[in] reviewedVersions 対象OSを公式資料で確認済みの元包材版名群
 * @param[out] out 解析に成功した選択と未確認版。構造不正時は空
 * @return 元一覧と各版hrefが一意ならtrue。確認済み版がない場合も空選択を返す
 * @throws std::bad_alloc 解析結果の所有領域を確保できない場合
 * @pre 入力viewは出力が所有する文字列を借用しない
 * @note 同期・非通信。確認済み版名を選択するだけで、公式性、署名、取得許可を発行しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool selectCollectorReviewedDirectory(
	std::wstring_view html, std::wstring_view productUrl,
	std::span<const std::wstring_view> reviewedVersions, CollectorReviewedDirectoryListing &out) ;

//------------------------------------------------------------------------------
/**
 * @brief 公式版別ページの可視行から同じディレクトリ直下のEXEと掲載長を選ぶ
 * @param[in] html 呼出中だけ借用する有限な公式HTML
 * @param[in] detailUrl 確認済み包材版の末尾slash付き正規HTTPSディレクトリ
 * @param[in] fileName 完全一致を要求する元EXE名。相対階層を含まない
 * @param[in] maximumPayloadBytes 配布取得方針で許可する正の元byte数上限
 * @param[out] out 一意な同じ名前・href・掲載長。失敗時は空
 * @return 元EXEの可視行一件と同じ行の十進長が成立する場合true
 * @throws std::bad_alloc 解析結果の所有領域を確保できない場合
 * @pre 入力viewは出力が所有する文字列を借用しない
 * @note 同期・非通信。掲載長は元取得の照合に使い、取得の許可と署名は別に検証する
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool selectCollectorReviewedDirectoryPayload( std::wstring_view html,
														   std::wstring_view detailUrl,
														   std::wstring_view fileName,
														   std::uint64_t	 maximumPayloadBytes,
														   CollectorReviewedDirectoryPayload &out) ;

} // namespace drivercrate
