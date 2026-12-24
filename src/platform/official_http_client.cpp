//------------------------------------------------------------------------------
/**
 * @file official_http_client.cpp
 * @brief 公式配布元限定HTTP client実装
 * @version 01.48.00
 * @date 2026/09/23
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
 * Ver.0.1.0    Shunji Ogawa  2026/09/09  明示的なcatalog非cache検証modeを追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/01  新規作成
 * Ver.0.1.0    Shunji Ogawa  2026/09/02  URL policyと受信上限検証強化
 * Ver.0.1.0    Shunji Ogawa  2026/09/02  Catalog cacheとETag再検証追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/02  UTF-8 BOM除去追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/04  Scan session取得根拠記録追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/04  有限redirect経路検証追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/04  Payload取消し境界追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/06  固定form POSTのmetadata取得を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/08  拒否HTTP statusの診断値を保持
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  承認済みコーディング書式へ統一
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  実HTTP／cache取得経路の根拠を追加
 * </pre>
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/09/11  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/09/12  情報検索の専用契約と通常経路の互換性を追加
 * Ver.01.01.00 Shunji Ogawa  2026/09/15  Record限定のpublic宛先GET境界を追加
 * Ver.01.02.00 Shunji Ogawa  2026/09/15  Dynamic同一originと固定payload redirect境界を追加
 * Ver.01.03.00 Shunji Ogawa  2026/09/15  各HTTP hop開始直前のgrant期限検証を追加
 * Ver.01.03.01 Shunji Ogawa  2026/09/15  Delegated本文受信へ同じ低位I/O表を引き継ぐよう修正
 * Ver.01.04.00 Shunji Ogawa  2026/09/15  公式HTTPの透明な製品識別User-Agentへ統一
 * Ver.01.05.00 Shunji Ogawa  2026/09/22  Live HTMLの公開宛先・MIME・取消しGETを追加
 * Ver.01.05.01 Shunji Ogawa  2026/09/22  成功したHTMLのraw受信byte数を公開する
 * Ver.01.05.02 Shunji Ogawa  2026/09/22  Live探索開始前のsource session照合を追加
 * Ver.01.05.03 Shunji Ogawa  2026/09/22  Live HTMLのContent-Length改ざんを拒否
 * Ver.01.06.00 Shunji Ogawa  2026/09/23  全区間取得接続と公式module根拠付き許諾境界を追加
 * Ver.01.07.00 Shunji Ogawa  2026/09/25  取得grantを発行しない収集用304応答を追加
 * Ver.01.08.00 Shunji Ogawa  2026/09/25  429／503の有限Retry-After観測を追加
 * Ver.01.09.00 Shunji Ogawa  2026/09/27  有限DNS・収集GET制御と厳密本文終端を追加
 * Ver.01.10.00 Shunji Ogawa  2026/10/06  収集検査のprivate共通HTTP経路を追加
 * Ver.01.11.00 Shunji Ogawa  2026/10/12  署名索引の共通取得境界と既存経路の区別を追加
 * Ver.01.12.00 Shunji Ogawa  2026/10/12  元署名索引の同意・追加形式の安全境界を接続
 * Ver.01.12.01 Shunji Ogawa  2026/10/12  default/delete宣言の所有権と非実行契約を補足
 * Ver.01.13.00 Shunji Ogawa  2026/10/14  明示収集だけへ検証済み200原byteを返す
 * Ver.01.14.00 Shunji Ogawa  2026/10/14  共通HTML許諾と監視側の一意な非実行script参照を追加
 * Ver.01.15.00 Shunji Ogawa  2026/10/15  期待媒体型と単一UTF-8 charsetを本文非変換で照合
 * Ver.01.16.00 Shunji Ogawa  2026/10/16  固定署名索引の用途限定HTTPと共有期限を追加
 * Ver.01.17.00 Shunji Ogawa  2026/10/20  監視専用manifest媒体型と私有九send上限を追加
 * Ver.01.18.00 Shunji Ogawa  2026/10/23  収集HTML原byteのhashと同取得UTC観測を任意返却
 * Ver.01.19.00 Shunji Ogawa  2026/10/23  同じ収集send/readと全保存終端の私有観測を追加
 * Ver.01.19.01 Shunji Ogawa  2026/10/23  収集専用の超過検出読取りを残上限と1byteへ制限
 * Ver.01.19.02 Shunji Ogawa  2026/10/24  必須解析の型・有限所有buffer・失敗制御を明示
 * Ver.01.20.00 Shunji Ogawa  2026/11/03  匿名CDNの同record二要求と有限予約を接続
 * Ver.01.21.00 Shunji Ogawa  2026/11/04  閉model JSONと収集CDNの同session送信期限を追加
 * Ver.01.22.00 Shunji Ogawa  2026/11/05  独立静的規約の原文書・公式リンクと既存同意を共通接続
 * Ver.01.22.01 Shunji Ogawa  2026/11/09  取消code比較の明示型を揃え元終端区分と数値を保持
 * Ver.01.23.00 Shunji Ogawa  2026/11/11  App専用の通知付き更新とInno引継ぎを接続
 * Ver.01.23.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.23.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.24.00 Shunji Ogawa  2026/11/19  三頁形式の指定時は収集頁のredirectを拒否
 * Ver.01.25.00 Shunji Ogawa  2026/11/21  最終保存応答の汎用バイナリ媒体型を観測
 * Ver.01.26.00 Shunji Ogawa  2026/11/22  保存応答の二つのバイナリ媒体型を区別
 * Ver.01.27.00 Shunji Ogawa  2026/11/22  ZIP媒体型の保存観測を元バイナリ媒体型と分離
 * Ver.01.28.00 Shunji Ogawa  2026/11/23  収集配布の元パスを保つ一回の301を検証
 * Ver.01.29.00 Shunji Ogawa  2026/11/23  収集配布の元301で残る待機と要確認を判定
 * Ver.01.30.00 Shunji Ogawa  2026/11/23  署名索引のWiX配布を単独Locationの元301へ結合
 * Ver.01.31.00 Shunji Ogawa  2026/11/23  WiXの元301・429・503の待機を結果まで保持
 * Ver.01.32.00 Shunji Ogawa  2026/11/23  固定GooGet索引だけを転送なしの収集用JSON取得へ追加
 * Ver.01.33.00 Shunji Ogawa  2026/11/24  WCHの固定公開APIを転送なしの収集用JSON取得へ追加
 * Ver.01.34.00 Shunji Ogawa  2026/11/24  公開ファイル識別子と指定ZIPの一段転送を照合
 * Ver.01.35.00 Shunji Ogawa  2026/11/27  AMD検索の受信待ちと期限付き公式起点の失効判定を修正
 * Ver.01.36.00 Shunji Ogawa  2026/11/27  同元AMD配布への初回要求に公式参照元を送信
 * Ver.01.37.00 Shunji Ogawa  2026/11/28  固定した旧索引と個別期限索引の入口を区別
 * Ver.01.38.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの公式一覧を固定URLと転送なしの収集へ接続
 * Ver.01.39.00 Shunji Ogawa  2026/11/29  公式一覧の固定URL構成を原観測の読戻しと共用
 * Ver.01.40.00 Shunji Ogawa  2026/11/29  ASUS機種別ZIP署名索引の固定匿名取得を追加
 * Ver.01.41.00 Shunji Ogawa  2026/11/29  二段リンク規約署名索引の固定匿名取得を追加
 * Ver.01.42.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引の固定匿名取得を追加
 * Ver.01.43.00 Shunji Ogawa  2026/11/29  Catalog追加配布索引の固定署名ファイル読戻しを追加
 * Ver.01.44.00 Shunji Ogawa  2026/12/02  配置付きSFX専用索引の固定匿名取得を追加
 * Ver.01.45.00 Shunji Ogawa  2026/12/02  配置付きSFX索引の不変署名ファイルを匿名で読み戻す
 * Ver.01.45.01 Shunji Ogawa  2026/12/22  収集HTMLの媒体型を優先し受信待ちを90秒に調整
 * Ver.01.46.00 Shunji Ogawa  2026/12/23  収集HTMLの受信上限を短縮して他の系列へ進める
 * Ver.01.47.00 Shunji Ogawa  2026/12/23  収集ページとJSONの名前解決から受信までの各待機を短縮
 * Ver.01.48.00 Shunji Ogawa  2026/12/24  正式版APIの利用枠消費時に公式配布の更新情報を照合
 * </pre>
 *
 * @note WinHTTP handleは本file内のRAII wrapperが所有します。Catalog cacheが破損した場合は破棄し、stale fallbackを行わず公式
 *       originへ再接続します。Metadata専用modeでは破損cacheから自動再取得せず拒否します
 */
//------------------------------------------------------------------------------

#include "platform/official_http_client.h"
#include "platform/app_update_service_internal.h"
#include "platform/asus_catalog_parser.h"
#include "platform/official_cdn_token.h"
#include "platform/official_html_terms.h"
#include "platform/official_collector_dns.h"
#include "platform/signed_index_manifest.h"

#include "core/metadata_search_budget.h"
#include "core/official_source_policy.h"
#include "core/provider_registry.h"
#include "platform/official_catalog_cache.h"
#include "platform/official_file_verifier.h"
#include "platform/wch_catalog_parser.h"

#include <Windows.h>
#include <winhttp.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace drivercrate {

/** @brief この翻訳単位の実HTTPだけが転送観測を更新します
 * @note 外部headerに定義せず、JSONや成功boolからの完了生成を認めません
 */
class CollectorHttpTransferRecorder final {
public:
	/**
	 * @brief 同段階を未完了へ初期化します
	 * @param[out] observation 同期呼出しより長生きする出力です
	 * @param[in] stage PAGEまたはPAYLOADです
	 */
	CollectorHttpTransferRecorder( CollectorHttpTransferObservation &observation,
								  CollectorHttpTransferStage		stage) noexcept
		: observation_( observation)
	{
		observation_		= {} ;
		observation_.stage_ = stage ;
	}
	/**
	 * @brief 実send呼出しの直前に一回だけ記録します
	 */
	void attempting() noexcept
	{
		++observation_.attemptedRequests_ ;
	}
	/**
	 * @brief 成功したreadData直後の本文量を保存します
	 * @param[in] bytes 同じAPIが返した実byteです
	 */
	void read( std::uint32_t bytes) noexcept
	{
		observation_.bodyBytesRead_ += bytes ;
	}
	/**
	 * @brief 同じ実responseの数値statusを保存します
	 * @param[in] status 未受信0またはHTTP statusです
	 */
	void status( std::uint32_t status) noexcept
	{
		observation_.terminalStatus_ = status ;
	}
	/**
	 * @brief 全受信・宣言長・保存・取消し確認後だけ完了を確定します
	 * @param[in] payloadOctetStream 同じ最終PAYLOAD応答で確認した固定媒体型。PAGEではNONEです
	 * @param[in] payloadZipContentType 同じ応答が単一のZIP媒体型を明示した場合だけtrueです
	 */
	void complete(
		const CollectorPayloadOctetStream payloadOctetStream	= CollectorPayloadOctetStream::NONE,
		const bool						  payloadZipContentType = false) noexcept
	{
		observation_.completion_			= CollectorHttpTransferCompletion::COMPLETE ;
		observation_.payloadOctetStream_	= payloadOctetStream ;
		observation_.payloadZipContentType_ = payloadZipContentType ;
	}

private:
	/// 同期HTTPの呼出し元が所有する出力です
	CollectorHttpTransferObservation &observation_ ;
} ;

#ifdef DRIVERCRATE_REGISTRY_JOB_TESTING
// 完全fakeの専用targetだけに存在し、通常HTTPのOS I/Oを変更しません
thread_local decltype( &FlushFileBuffers) OfficialHttpClient::collectorFlushProbe_{} ;
#endif
namespace {
constexpr std::wstring_view ASUS_DRIVER_LIST_HOST = L"www.asus.com" ;	// 公式一覧の固定起点です
constexpr std::wstring_view ASUS_DRIVER_LIST_PATH =
	L"/support/webapi/ProductV2/GetPDDrivers" ;	// 型付き収集専用の公式一覧です

//------------------------------------------------------------------------------
// 定数定義
//------------------------------------------------------------------------------

// 本番の不変I/O表。Test用依存がない経路だけが参照する
const OfficialHttpTransport NATIVE_HTTP_TRANSPORT{} ;

constexpr DWORD RESOLVE_TIMEOUT_MILLISECONDS = 15'000 ;	// DNS名前解決timeout（millisecond）
constexpr DWORD CONNECT_TIMEOUT_MILLISECONDS = 30'000 ;	// TCP/TLS接続timeout（millisecond）
constexpr DWORD SEND_TIMEOUT_MILLISECONDS	 = 30'000 ;	// Request送信timeout（millisecond）
constexpr DWORD RECEIVE_TIMEOUT_MILLISECONDS = 60'000 ;	// Response受信timeout（millisecond）
constexpr int	AMD_METADATA_RECEIVE_MILLISECONDS =
	20'000 ;																		// AMD通常検索の一応答受信上限（millisecond）
constexpr DWORD			READ_BUFFER_BYTES = 64U * 1024U ;							// 一回のWinHTTP読取りbuffer byte数
constexpr std::uint64_t CATALOG_MAXIMUM_AGE_SECONDS		= 6ULL * 60ULL * 60ULL ;	// Fresh期限6時間
constexpr std::size_t	MAXIMUM_SOURCE_EVIDENCE_ENTRIES = 4096U ;					// 一Provider sessionの取得上限
constexpr std::size_t	MAXIMUM_ETAG_CHARACTERS			= 512U ;					// 条件付きrequestへ許可するETag上限
constexpr std::size_t	MAXIMUM_REDIRECT_URL_CHARACTERS = 8192U ;					// Location URL文字数上限
constexpr std::uint32_t MAXIMUM_REDIRECTS				= 5U ;						// Application全体のredirect回数上限
constexpr DWORD			PERMANENT_REDIRECT_STATUS		= 308U ;					// RFC 7538の永続redirect status
constexpr std::size_t	MAXIMUM_FORM_BODY_BYTES			= 2U * 1024U ;				// 固定form POST bodyの上限
constexpr std::size_t	MAXIMUM_FORM_FIELDS				= 8U ;						// 一つのformで許可するfield数上限
constexpr std::uint64_t FILE_TIME_UNITS_PER_SECOND		= 10'000'000ULL ;			// FILETIMEの一秒当たり単位
constexpr std::uint64_t UNIX_EPOCH_FILE_TIME =
	116'444'736'000'000'000ULL ;	// 1601年から1970年までのFILETIME単位差
constexpr wchar_t HTTP_USER_AGENT[] =
	L"Mozilla/5.0 (compatible; DriverCrate/0.1.0; "
	L"+https://github.com/EnterOgawa/drivercrate)" ;	// 端末情報を含まない共通製品識別子

//------------------------------------------------------------------------------
// 内部型定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 現在UTCをUnix秒へ変換する
 *
 * @return 1970年起点のUTC秒。System時刻がepoch前の場合は0
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::uint64_t currentUtcSeconds() noexcept
{
	FILETIME value{} ;	// Windowsが設定する現在UTC
	GetSystemTimeAsFileTime( &value) ;
	ULARGE_INTEGER combined{} ;	// FILETIMEの上下DWORDを結合する値
	combined.LowPart  = value.dwLowDateTime ;
	combined.HighPart = value.dwHighDateTime ;
	return combined.QuadPart >= UNIX_EPOCH_FILE_TIME
			   ? (combined.QuadPart - UNIX_EPOCH_FILE_TIME) / FILE_TIME_UNITS_PER_SECOND
			   : 0U ;
}

//------------------------------------------------------------------------------
/**
 * @brief 成功したnetwork本文取得の非機密な時刻根拠を作る
 *
 * @param[in] cachePermitted 当該catalog APIでcacheを許可した場合だけtrue
 * @return 本文取得とorigin検証を同じ確定時刻へ結び付けた根拠
 */
//------------------------------------------------------------------------------
[[nodiscard]] OfficialHttpAcquisitionObservation networkObservation(
	const bool cachePermitted) noexcept
{
	const std::uint64_t now = currentUtcSeconds() ;	// 応答本文の処理完了後に確定するUTC
	return {.acquisition			   = MeasurementAcquisition::NETWORK_BODY,
			.bodyAcquiredUtcSeconds	   = now,
			.originValidatedUtcSeconds = now,
			.cachePermitted			   = cachePermitted} ;
}

/**
 * @brief HINTERNETを生成したbackendのclose関数で解放するRAII wrapperである
 */
class InternetHandle final {
public:
	//------------------------------------------------------------------------------
	/**
     * @brief HINTERNET ownershipを取得する
     *
     * @param[in] value WinHTTP APIが返したhandle
     * @param[in] transport 生成元I/O表。Close関数をcopyし、表の寿命へ依存しない
     */
	//------------------------------------------------------------------------------
	explicit InternetHandle( const HINTERNET				 value,
							const OfficialHttpTransport &transport = NATIVE_HTTP_TRANSPORT) noexcept
		: value_( value), close_( transport.closeHandle)
	{
	}

	//------------------------------------------------------------------------------
	/**
     * @brief 所有するHINTERNETを解放する
     */
	//------------------------------------------------------------------------------
	~InternetHandle()
	{
		// 無効な値を解放APIへ渡さず、保持している有効なresourceの後始末を行う
		if( value_ != nullptr) {
			close_( value_) ;
		}
	}

	// 同一WinHTTP handleを重複解放しないようcopyを禁止する
	/**
	 * @brief 所有状態の複製をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	InternetHandle( const InternetHandle &) = delete ;
	/**
	 * @brief 所有状態の複製をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	InternetHandle &operator=( const InternetHandle &) = delete ;

	//------------------------------------------------------------------------------
	/**
     * @brief HINTERNET ownershipを移動する
     *
     * @param[in,out] other 移動元。呼出し後は空になる
     */
	//------------------------------------------------------------------------------
	InternetHandle( InternetHandle &&other) noexcept
		: value_( std::exchange( other.value_, nullptr)), close_( other.close_)
	{
	}

	//------------------------------------------------------------------------------
	/**
     * @brief 既存handleを解放してHINTERNET ownershipを移動する
     *
     * self moveを許容し、現在のhandleを重複解放しない
     *
     * @param[in,out] other 移動元。呼出し後は空になる
     * @return 移動先object自身
     */
	//------------------------------------------------------------------------------
	InternetHandle &operator=( InternetHandle &&other) noexcept
	{
		// 自己 move では所有 handle を解放せず、異なる object 間だけ所有権を移す
		if( this != &other) {
			// 無効な値を解放APIへ渡さず、保持している有効なresourceの後始末を行う
			if( value_ != nullptr) {
				close_( value_) ;
			}

			value_ = std::exchange( other.value_, nullptr) ;
			close_ = other.close_ ;
		}

		return *this ;
	}

	//------------------------------------------------------------------------------
	/**
     * @brief 所有handleを返す
     * @return ownershipを移さないHINTERNET
     */
	//------------------------------------------------------------------------------
	[[nodiscard]] HINTERNET get() const noexcept
	{
		return value_ ;
	}

	//------------------------------------------------------------------------------
	/**
     * @brief handleが有効かを判定する
     * @return handleがnullでない場合は`true`
     */
	//------------------------------------------------------------------------------
	[[nodiscard]] bool valid() const noexcept
	{
		return value_ != nullptr ;
	}

private:
	/// 生成元backendのclose関数で解放する所有handle
	HINTERNET					  value_{} ;
	/// Handleを生成したbackendの解放関数。生成元表の寿命へ依存しない
	decltype( &WinHttpCloseHandle) close_{WinHttpCloseHandle} ;
} ;

/**
 * @brief 検証済みURLをWinHttpConnect/OpenRequestへ渡すcomponentへ分解した値である
 */
struct ParsedUrl {
	/// 小文字へ正規化した接続先host
	std::wstring  host ;
	/// pathとqueryを連結したrequest target
	std::wstring  pathQuery ;
	/// 検証済みHTTPS port
	INTERNET_PORT port{} ;
	/// 一意に一致したallowlist entry index
	std::uint32_t originPolicyIndex{} ;
} ;

/**
 * @brief Dynamic targetのhost・path・query一時領域をscope終了時に消去します
 */
class SecretParsedUrlScope final {
public:
	/**
	 * @brief 消去対象componentを借用します
	 * @param[in,out] parsed Scopeより長生きするdynamic URL component
	 */
	explicit SecretParsedUrlScope( ParsedUrl &parsed) noexcept : parsed_( parsed)
	{
	}

	/**
	 * @brief Hostとpath／queryの使用済みbuffersをzero clearします
	 */
	~SecretParsedUrlScope() noexcept
	{
		// 確保済みhost bufferだけをWindowsの消去primitiveへ渡す
		if( !parsed_.host.empty()) {
			SecureZeroMemory( parsed_.host.data(), parsed_.host.size() * sizeof( wchar_t)) ;
		}

		// Tokenを含み得るpath／query bufferも同じscopeで消去する
		if( !parsed_.pathQuery.empty()) {
			SecureZeroMemory( parsed_.pathQuery.data(), parsed_.pathQuery.size() * sizeof( wchar_t)) ;
		}

		parsed_.host.clear() ;
		parsed_.pathQuery.clear() ;
		parsed_.port			  = 0U ;
		parsed_.originPolicyIndex = 0U ;
	}

	/**
	 * @brief 所有状態の複製をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	SecretParsedUrlScope( const SecretParsedUrlScope &) = delete ;
	/**
	 * @brief 所有状態の複製をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	SecretParsedUrlScope &operator=( const SecretParsedUrlScope &) = delete ;
	/**
	 * @brief 所有状態の移動をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	SecretParsedUrlScope( SecretParsedUrlScope &&) = delete ;
	/**
	 * @brief 所有状態の移動をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	SecretParsedUrlScope &operator=( SecretParsedUrlScope &&) = delete ;

private:
	/// Scope終了時に文字bufferを消去する所有外component
	ParsedUrl &parsed_ ;
} ;

//------------------------------------------------------------------------------
// 内部関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief Win32 errorをHRESULT bit patternへ変換する
 *
 * @param[in] error GetLastErrorが返したWin32 error
 * @return NativeErrorで保持できるHRESULT bit pattern
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError nativeErrorFromWin32( const DWORD error) noexcept
{
	return static_cast<NativeError>( HRESULT_FROM_WIN32( error)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 新modeだけ残deadlineを同期APIの有限timeoutへ反映する
 * @param[in] handle Sessionまたはrequestの非所有handle
 * @param[in,out] execution 専用context。Nullは通常経路
 * @param[in] initial trueなら通常経路にも従来timeoutを初期設定する
 * @param[in] transport Handleを生成したI/O表。本呼出し中だけ借用する
 * @param[in,out] indexControl 非null時だけ固定索引の残期限も適用します
 * @param[in] receiveTimeoutMilliseconds 当該用途の最大受信待ち。正のmillisecond
 * @param[in] limitAllPhases 収集の短い受信上限を名前解決・接続・送信にも適用する場合true
 * @return 設定成功0、取消し・期限・API失敗は元診断
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError setRequestTimeouts(
	HINTERNET handle, MetadataSearchExecutionContext *execution, const bool initial = false,
	const OfficialHttpTransport &transport	  = NATIVE_HTTP_TRANSPORT,
	SignedIndexHttpControl		*indexControl = nullptr,
	const int  receiveTimeoutMilliseconds	  = static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS),
	const bool limitAllPhases				  = false) noexcept
{
	// 従来経路へchunkごとの追加APIを持ち込まない
	if( execution == nullptr && !initial && indexControl == nullptr) {
		return 0 ;
	}

	// 収集だけは応答前の待ちも短縮し、通常検索の受信設定を他の段階に流用しない
	int remaining = limitAllPhases ? receiveTimeoutMilliseconds
								   : std::max( static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS),
											  receiveTimeoutMilliseconds) ;
	// 索引だけ同一90秒期限を毎同期APIへ反映します
	if( indexControl != nullptr) {
		remaining = indexControl->timeoutMilliseconds( remaining) ;
		// 0を無限timeoutとしてOSへ渡しません
		if( remaining <= 0) {
			return indexControl->stopped ;
		}
	}

	// 新modeは毎回同じcontextの期限・取消しを再確認する
	if( execution != nullptr) {
		const auto error = execution->checkpoint() ;	// 最初の停止診断
		// 既に停止した操作へtimeout設定や通信を追加しない
		if( error != 0) {
			return error ;
		}

		remaining = execution->timeoutMilliseconds( remaining) ;
		// 0 timeoutをWinHTTPへ渡すと無限になるため、呼出し自体を拒否する
		if( remaining <= 0) {
			const auto stopped = execution->checkpoint() ;	// 期限または取消しを保持
			return stopped != 0 ? stopped : nativeErrorFromWin32( ERROR_TIMEOUT) ;
		}
	}

	// 四つのphaseを各従来値と残期限の小さい方へ制限する
	if( transport.setTimeouts( handle,
							 std::min( remaining, static_cast<int>( RESOLVE_TIMEOUT_MILLISECONDS)),
							 std::min( remaining, static_cast<int>( CONNECT_TIMEOUT_MILLISECONDS)),
							 std::min( remaining, static_cast<int>( SEND_TIMEOUT_MILLISECONDS)),
							 std::min( remaining, receiveTimeoutMilliseconds)) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	return 0 ;
}

/** @brief 同期text取得が例外で終了してもresource予約を終了する */
class MetadataResourceScope final {
public:
	/**
     * @brief 新modeのlogical resourceを一つだけ開始する
     * @param[in,out] execution 借用context。Nullは通常経路
     * @param[in] maximumBytes Providerが指定した本文上限
     */
	MetadataResourceScope( MetadataSearchExecutionContext *execution,
						  const std::uint64_t			  maximumBytes)
		: execution_( execution),
		  error_( execution != nullptr ? execution->beginResource( maximumBytes) : 0)
	{
	}
	/**
	 * @brief 成功して開始した予約だけを終了する。消費を返却しない
	 */
	~MetadataResourceScope()
	{
		// Begin失敗時に外側の有効resourceを閉じない
		if( execution_ != nullptr && error_ == 0) {
			execution_->finishResource() ;
		}
	}
	/**
	 * @brief 予約開始時に固定した診断値を返します
	 * @return 予約成功時は0、開始拒否時は元NativeErrorです
	 * @note 借用contextへ再照会せず、resource予約の開始・終了は行いません
	 */
	[[nodiscard]] NativeError error() const noexcept
	{
		return error_ ;
	}

private:
	/// 同期取得中だけ借用するcontext
	MetadataSearchExecutionContext *execution_{} ;
	/// 開始時に固定した診断
	NativeError						error_{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief Cache本文も新modeの実処理byteとして一回だけ計数する
 * @param[in,out] execution Nullは通常経路
 * @param[in] bytes Cacheの有限本文byte数
 * @return 計数成功0、取消し・予算超過は診断値
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError chargeCachedMetadata( MetadataSearchExecutionContext *execution,
											   std::uint64_t				   bytes)
{
	// 通常cacheの従来動作を変更しない
	if( execution == nullptr) {
		return 0 ;
	}

	// 本文をtransportと同じ有界chunkとして予算へ渡す
	while( bytes != 0U) {
		const auto allowance = execution->readAllowance( static_cast<std::uint32_t>(
			std::min<std::uint64_t>( bytes, READ_BUFFER_BYTES))) ;	// 今回の処理上限
		// 許容量がない場合はcache本文を成功として再利用しない
		if( allowance == 0U) {
			const auto error = execution->checkpoint() ;	// 最初の停止原因
			return error != 0 ? error : static_cast<NativeError>( E_UNEXPECTED) ;
		}

		const auto error = execution->consumeBytes( allowance) ;	// Cache利用も返却しない
		// 予算超過probeをparserへ渡さず、そのresourceを拒否する
		if( error != 0) {
			return error ;
		}

		bytes -= allowance ;
	}

	return execution->checkpoint() ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASCII hostを大文字小文字を区別しない表現へ正規化する
 *
 * 国際化domainを許可しないallowlist照合用hostを作成する
 *
 * @param[in] host WinHttpCrackUrlが返したhost
 * @return ASCII大文字を小文字へ変換したhost
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring normalizeHost( const std::wstring_view host)
{
	std::wstring normalized( host) ;	// Allowlist照合用のmutable host
	// DNS hostのASCII大文字だけを小文字へ変換する
	std::transform( normalized.begin(), normalized.end(), normalized.begin(),
				   []( const wchar_t character) {
					   return character >= L'A' && character <= L'Z'
								  ? static_cast<wchar_t>( character - L'A' + L'a')
								  : character ;
				   }) ;
	return normalized ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASCII DNS名が公式host policyに使用できるか検証する
 *
 * 空label、label端hyphen、Unicode類似文字を拒否する
 *
 * @param[in] host 先頭dotを含まないDNS host名
 * @return DNS label長とASCII文字条件を満たす場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isValidDnsName( const std::wstring_view host) noexcept
{
	// 空名、DNS 全長超過、先頭または末尾の dot を持つ host は拒否する
	if( host.empty() || host.size() > 253 || host.front() == L'.' || host.back() == L'.') {
		return false ;
	}

	std::size_t labelLength{} ;				// 現在DNS labelのASCII文字数
	bool		labelStartsWithHyphen{} ;	// 現在label先頭がhyphenの場合true
	wchar_t		previous{} ;				// Label終端hyphen検出用の直前文字
	// DNS 名を label 単位で検査し、許可文字と長さ・hyphen 境界を確認する
	for( const wchar_t character : host) {
		// Dot ごとに直前 label を確定し、次の label の状態へ移る
		if( character == L'.') {
			// 空 label、長さ超過、先頭または末尾 hyphen を拒否する
			if( labelLength == 0 || labelLength > 63 || labelStartsWithHyphen || previous == L'-') {
				return false ;
			}

			labelLength			  = 0 ;
			labelStartsWithHyphen = false ;
			previous			  = character ;
			continue ;
		}

		// 許可hostの構成文字として受理するASCII英数字かを示す
		const bool asciiAlphanumeric = (character >= L'a' && character <= L'z') ||
									   (character >= L'A' && character <= L'Z') ||
									   (character >= L'0' && character <= L'9') ;
		// ASCII 英数字と hyphen 以外は公式 host policy に受理しない
		if( !asciiAlphanumeric && character != L'-') {
			return false ;
		}

		// Label の最初の文字だけで先頭 hyphen の有無を記録する
		if( labelLength == 0) {
			labelStartsWithHyphen = character == L'-' ;
		}

		++labelLength ;
		previous = character ;
	}

	return labelLength != 0 && labelLength <= 63 && !labelStartsWithHyphen && previous != L'-' ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式host allowlist全体を検証する
 *
 * 空entry、wildcard、Unicode、重複policyをfail-closedで拒否する
 *
 * @param[in] allowedHosts 完全一致hostまたはdot付きsuffix群
 * @return 全entryが正しく重複しない場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validateHostAllowlist( const std::span<const std::wstring_view> allowedHosts)
{
	// 空 allowlist を全 host 許可として解釈せず拒否する
	if( allowedHosts.empty()) {
		return false ;
	}

	std::unordered_set<std::wstring> normalizedEntries ;	// 重複検出用policy entry集合
	normalizedEntries.reserve( allowedHosts.size()) ;
	// 各 allowlist 項目の DNS 形式と正規化後の重複を調べる
	for( const std::wstring_view allowed : allowedHosts) {
		const bool suffix = !allowed.empty() && allowed.front() == L'.' ;		// Domain suffix指定
		const std::wstring_view host = suffix ? allowed.substr( 1) : allowed ;	// 検証対象DNS名
		// Suffix 指定を除いた host 部分が有効な DNS 名でなければ拒否する
		if( !isValidDnsName( host)) {
			return false ;
		}

		std::wstring normalized = normalizeHost( host) ;	// 重複比較用小文字host
		// Suffix 指定を正規化後にも残し、完全一致 policy と区別する
		if( suffix) {
			normalized.insert( normalized.begin(), L'.') ;
		}

		// 同じ正規化済み項目が重複する曖昧な policy は拒否する
		if( !normalizedEntries.insert( std::move( normalized)).second) {
			return false ;
		}
	}

	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief hostに一意に一致するorigin policy indexを取得する
 *
 * 0件と重複一致を拒否し、opaque経路を一意に記録する
 *
 * @param[in] host 小文字へ正規化済みの接続先host
 * @param[in] allowedHosts 完全一致hostまたは先頭`.`付きsuffix
 * @param[out] originPolicyIndex 一意に一致したentry index
 * @return 一件だけ一致した場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool findAllowedHostIndex( const std::wstring_view					 host,
										const std::span<const std::wstring_view> allowedHosts,
										std::uint32_t							&originPolicyIndex)
{
	bool found{} ;	// 一件のentryが一致した場合true
	// indexは検査中entryと、成功時に記録するopaque origin位置を示す
	for( std::size_t index = 0U; index < allowedHosts.size(); ++index) {
		const std::wstring_view allowed			  = allowedHosts[index] ;		// 現在検査するpolicy entry
		const std::wstring		normalizedAllowed = normalizeHost( allowed) ;	// Policy比較値
		bool					matches{} ;										// 現在entryにhostが一致する場合true
		// Suffix 記号のない policy は host 全体の完全一致で照合する
		if( normalizedAllowed.front() != L'.') {
			matches = host == normalizedAllowed ;
		} else {
			const std::wstring_view base =	// Dotを除いた公式base domain
				std::wstring_view( normalizedAllowed).substr( 1) ;
			matches = host == base ||
					  (host.size() > normalizedAllowed.size() && host.ends_with( normalizedAllowed)) ;
		}

		// 一致しない policy は origin の候補数へ加えない
		if( !matches) {
			continue ;
		}

		// 複数entryへ一致する曖昧なpolicyは通信前に拒否する
		if( found || index > std::numeric_limits<std::uint32_t>::max()) {
			return false ;
		}

		originPolicyIndex = static_cast<std::uint32_t>( index) ;
		found			  = true ;
	}

	return found ;
}

//------------------------------------------------------------------------------
/**
 * @brief HTTPS exact URLをallowlistと無関係なWinHTTP componentへ分解する
 * @param[in] url 検証する絶対URL
 * @param[out] parsed 成功時のhost、path／query、443番port
 * @return HTTPS、443番、ASCII DNS host、credential・fragmentなしなら0、それ以外はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError parseHttpsUrlComponents( const std::wstring_view url, ParsedUrl &parsed)
{
	// 空 URL、長さ上限超過、fragment 付き URL を拒否する
	if( url.empty() || url.size() > MAXIMUM_REDIRECT_URL_CHARACTERS ||
	   url.find( L'#') != std::wstring_view::npos) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	// 制御文字を含む URL は解釈の相違を避けるため拒否する
	if( std::any_of( url.begin(), url.end(), []( const wchar_t character) {
		   return character <= 0x1f || character == 0x7f ;
	   })) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	URL_COMPONENTS components{} ;	// WinHttpCrackUrlが設定するURL component位置
	components.dwStructSize		 = sizeof( components) ;
	components.dwHostNameLength	 = static_cast<DWORD>( -1) ;
	components.dwUrlPathLength	 = static_cast<DWORD>( -1) ;
	components.dwExtraInfoLength = static_cast<DWORD>( -1) ;
	components.dwUserNameLength	 = static_cast<DWORD>( -1) ;
	components.dwPasswordLength	 = static_cast<DWORD>( -1) ;
	// URL を構造へ分解できなければ request を作成しない
	if( WinHttpCrackUrl( url.data(), static_cast<DWORD>( url.size()), 0, &components) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// HTTPS 標準 port と host を必須にし、URL 内 credential を拒否する
	if( components.nScheme != INTERNET_SCHEME_HTTPS ||
	   components.nPort != INTERNET_DEFAULT_HTTPS_PORT || components.dwHostNameLength == 0 ||
	   components.dwUserNameLength != 0 || components.dwPasswordLength != 0) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	const std::wstring host =	// CrackUrl入力buffer内のhost範囲を所有文字列へ複写する
		normalizeHost( std::wstring_view( components.lpszHostName, components.dwHostNameLength)) ;
	// Unicode、IP literal、不正labelをnetwork requestへ渡さない
	if( !isValidDnsName( host)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::wstring pathQuery ;	// Requestへ渡すpathとqueryの所有文字列
	// Path のない URL は origin の root への request とする
	if( components.dwUrlPathLength == 0) {
		pathQuery = L"/" ;
	} else {
		pathQuery.assign( components.lpszUrlPath, components.dwUrlPathLength) ;
	}

	// Query 等の追加部分がある場合は検証済み path に保持する
	if( components.dwExtraInfoLength != 0) {
		pathQuery.append( components.lpszExtraInfo, components.dwExtraInfoLength) ;
	}

	parsed.host				 = host ;
	parsed.pathQuery		 = std::move( pathQuery) ;
	parsed.port				 = components.nPort ;
	parsed.originPolicyIndex = 0U ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief HTTPS URLを検証してWinHTTP用componentへ分解する
 * @param[in] url 検証する絶対URL
 * @param[in] allowedHosts 許可する公式host
 * @param[out] parsed 成功時の接続component
 * @return 成功時は0、検証失敗時はE_ACCESSDENIEDまたはE_INVALIDARG
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError parseHttpsUrl( const std::wstring_view					 url,
										const std::span<const std::wstring_view> allowedHosts,
										ParsedUrl								&parsed)
{
	// 不正allowlistの場合はURLの一部だけを採用しない
	if( !validateHostAllowlist( allowedHosts)) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	ParsedUrl		  validated ;												// Allowlist一致後にだけ出力へ移すcomponent
	const NativeError parseError = parseHttpsUrlComponents( url, validated) ;	// 共通HTTPS検証結果
	// 基本URL検証失敗時はallowlist照合を行わない
	if( parseError != 0) {
		return parseError ;
	}

	std::uint32_t originPolicyIndex{} ;	// 一意に一致したorigin entry index
	// 一意の許可originに一致するhostだけを受理する
	if( !findAllowedHostIndex( validated.host, allowedHosts, originPolicyIndex)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	validated.originPolicyIndex = originPolicyIndex ;
	parsed						= std::move( validated) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 一つのURLを検証しopaque redirect経路へ追加する
 *
 * Hostとrequest targetの同一経路を再度通る循環を拒否する
 *
 * @param[in] url 起点またはLocationの絶対URL
 * @param[in] allowedHosts resourceの組み込みhost群
 * @param[in,out] visitedRequests 循環検出用の正規化済み経路
 * @param[in,out] originPolicyIndices 検証済みorigin index群
 * @param[out] parsed 成功時のWinHTTP接続component
 * @return URL検証と経路追加成功時は0、失敗時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError appendValidatedRouteUrl(
	const std::wstring_view url, const std::span<const std::wstring_view> allowedHosts,
	std::unordered_set<std::wstring> &visitedRequests,
	std::vector<std::uint32_t> &originPolicyIndices, ParsedUrl &parsed)
{
	const NativeError parseError = parseHttpsUrl( url, allowedHosts, parsed) ;	// URL検証結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( parseError != 0) {
		return parseError ;
	}

	const std::wstring requestKey =
		parsed.host + L"\n" + parsed.pathQuery ;	// Host大小文字差を除いた循環検出key
	// 訪問済み request への redirect は循環として拒否する
	if( !visitedRequests.insert( requestKey).second) {
		return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
	}

	originPolicyIndices.push_back( parsed.originPolicyIndex) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief HTTP statusが追跡対象redirectか判定する
 *
 * 300と305は追跡せず、301、302、303、307、308だけを扱う
 *
 * @param[in] status HTTP response status code
 * @return GETの手動追跡を許可するstatusなら`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isRedirectStatus( const DWORD status) noexcept
{
	return status == HTTP_STATUS_MOVED || status == HTTP_STATUS_REDIRECT ||
		   status == HTTP_STATUS_REDIRECT_METHOD || status == HTTP_STATUS_REDIRECT_KEEP_VERB ||
		   status == PERMANENT_REDIRECT_STATUS ;
}

//------------------------------------------------------------------------------
/**
 * @brief Redirect responseのLocation URLを取得する
 *
 * 空、過大、制御文字を拒否する。HTTPSとhostは後段で検証する
 *
 * @param[in] request 受信済みredirect response handle
 * @param[out] location 成功時の絶対Location URL
 * @param[in] transport Handleを生成したI/O表。本呼出し中だけ借用する
 * @return 有限のLocation取得成功時は0、失敗時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError queryRedirectLocation(
	const HINTERNET request, std::wstring &location,
	const OfficialHttpTransport &transport = NATIVE_HTTP_TRANSPORT)
{
	location.clear() ;
	DWORD bytes{} ;	// Location文字列に必要なUTF-16 byte数
	transport.queryHeaders( request, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
						   WINHTTP_NO_OUTPUT_BUFFER, &bytes, WINHTTP_NO_HEADER_INDEX) ;
	// Location 長を取得できない応答と許可上限を超える redirect 先を拒否する
	if( GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof( wchar_t) ||
	   bytes > (MAXIMUM_REDIRECT_URL_CHARACTERS + 1U) * sizeof( wchar_t)) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
	}

	std::wstring value( bytes / sizeof( wchar_t), L'\0') ;	// Location受信buffer
	// Location 本体の取得失敗を Windows の診断値で返す
	if( transport.queryHeaders( request, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
							  value.data(), &bytes, WINHTTP_NO_HEADER_INDEX) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	value.resize( bytes / sizeof( wchar_t)) ;
	// Header API が付加した末尾 NUL を文字列比較の対象から除く
	while( !value.empty() && value.back() == L'\0') {
		value.pop_back() ;
	}

	// 空、長すぎる、または制御文字を含む Location は追跡しない
	if( value.empty() || value.size() > MAXIMUM_REDIRECT_URL_CHARACTERS ||
	   std::any_of( value.begin(), value.end(), []( const wchar_t character) {
		   return character <= 0x1f || character == 0x7f ;
	   })) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
	}

	location = std::move( value) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定form POST bodyの構造を検証する
 *
 * CR/LF、非ASCII、不完全percent escape、空fieldを拒否し、request bodyをheaderや別protocolへ解釈させない
 *
 * @param[in] body ASCIIでpercent encode済みのform body
 * @return 有限なkey=value列だけで構成される場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isValidFormBody( const std::string_view body) noexcept
{
	// 空、上限外または空fieldを拒否する
	if( body.empty() || body.size() > MAXIMUM_FORM_BODY_BYTES || body.front() == '&' ||
	   body.back() == '&') {
		return false ;
	}

	std::size_t fieldCount{1U} ;	// 現在までに確認したform field数
	bool		hasAssignment{} ;	// 現在fieldで一つの'='を確認した場合true
	// 全byteを有限回確認し、ASCII formの最小構造以外を拒否する
	for( std::size_t index = 0U; index < body.size(); ++index) {
		const char character = body[index] ;	// 現在検証するASCII byte
		// Field 区切りでは直前の assignment を検証し、件数上限を確認する
		if( character == '&') {
			// 値のないfieldまたはfield数上限超過を拒否する
			if( !hasAssignment || ++fieldCount > MAXIMUM_FORM_FIELDS) {
				return false ;
			}

			hasAssignment = false ;
			continue ;
		}

		// Assignment 記号では key/value の欠落と重複を検査する
		if( character == '=') {
			// 空key、空valueまたは複数assignmentを拒否する
			if( hasAssignment || index == 0U || body[index - 1U] == '&' ||
			   index + 1U == body.size() || body[index + 1U] == '&') {
				return false ;
			}

			hasAssignment = true ;
			continue ;
		}

		// Percent encodeせずform componentへ置けるASCII文字の場合true
		const bool unreserved =
			(character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
			(character >= '0' && character <= '9') || character == '-' || character == '.' ||
			character == '_' || character == '~' || character == '+' ;
		// Form で許可する非予約文字は escape 検証を必要としない
		if( unreserved) {
			continue ;
		}

		// Form component外文字または不完全escapeを拒否する
		if( character != '%' || index + 2U >= body.size()) {
			return false ;
		}

		const auto isHex = []( const char value) {
			return (value >= '0' && value <= '9') || (value >= 'A' && value <= 'F') ||
				   (value >= 'a' && value <= 'f') ;
		} ; // Percent escapeを構成できるASCII hex判定
		// 不正percent escapeを拒否する
		if( !isHex( body[index + 1U]) || !isHex( body[index + 2U])) {
			return false ;
		}

		index += 2U ;
	}

	return hasAssignment ;
}

/** @brief 任意header/bodyを持たない一種類のPOST制御 */
struct EmptyJsonPostContext {
	/// factory生成済みの固定公開文脈
	const OfficialEmptyJsonQueryPost   *post{} ;
	/// 同grantの停止/期限検査
	const std::function<NativeError()> *checkpoint{} ;
	/// 実送受信だけで更新する閉観測
	OfficialAuxiliaryHttpObservation   *observation{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 検証済みURLへ自動redirect禁止GETまたは閉じた匿名POSTを作成する
 * system proxyを使用し、redirectはLocation検証前に追跡しない。資格情報はWinHTTP既定のIntranet限定MEDIUM policyを明示する
 * @param[in] parsed 検証済みURL component
 * @param[out] session 作成したWinHTTP session
 * @param[out] connection 作成した接続handle
 * @param[out] request 応答受信開始済みrequest handle
 * @param[in] ifNoneMatch 空または検証済みETag
 * @param[out] status HTTP 200、条件付き304または追跡対象3xx
 * @param[in,out] execution 専用予算。Nullは従来の通常GET
 * @param[in] transport 生成元I/O表。所有handleは同表のclose関数を保持する
 * @param[in] autoLogonPolicy Serverへの既定credential利用policy。Dynamic targetはHIGHを必須とする
 * @param[in] collectorMetadata Cookieを無効にする収集専用要求
 * @param[in,out] indexControl 索引用途だけの共有期限と送信上限です
 * @param[in,out] collectorTransfer 収集専用の実send/status記録先です
 * @param[in] collectorCancellation 収集専用の送信直前取消しです
 * @param[in] jsonPost 非null時だけfactory生成済みの空JSON/query文脈を使います
 * @param[in] delegatedCheckpoint 非null時はDNS後・実send直前にも同grantを検査します
 * @param[in] responseObserver HTTP拒否前に元待機を観測する同期関数です。未指定ならnullです
 * @param[in] receiveTimeoutMilliseconds 当該用途の最大受信待ち。正のmillisecond
 * @param[in] productReferer 公式製品起点に結合済みの同一配布用参照元。nullは送信しない
 * @param[in] collectorHtml 収集ページのHTML応答を優先するGETだけtrue
 * @return 検査対象status受信時は0、失敗時はHRESULT bit pattern
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError openGetRequest(
	const ParsedUrl &parsed, InternetHandle &session, InternetHandle &connection,
	InternetHandle &request, const std::wstring_view ifNoneMatch, DWORD &status,
	MetadataSearchExecutionContext *execution		= nullptr,
	const OfficialHttpTransport	   &transport		= NATIVE_HTTP_TRANSPORT,
	const DWORD						autoLogonPolicy = WINHTTP_AUTOLOGON_SECURITY_LEVEL_MEDIUM,
	const bool collectorMetadata = false, SignedIndexHttpControl *indexControl = nullptr,
	CollectorHttpTransferRecorder				*collectorTransfer	   = nullptr,
	const HttpCancellationCallback				*collectorCancellation = nullptr,
	const EmptyJsonPostContext					*jsonPost			   = nullptr,
	const std::function<NativeError()>			*delegatedCheckpoint   = nullptr,
	const std::function<void( HINTERNET, DWORD)> *responseObserver	   = nullptr,
	const int	   receiveTimeoutMilliseconds = static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS),
	const wchar_t *productReferer = nullptr, const bool collectorHtml = false)
{
	status = 0 ;
	// 新POSTは完全なfactory文脈と同grant制御が揃う場合だけ許す
	if( jsonPost && (!jsonPost->post || !jsonPost->post->valid() || !jsonPost->checkpoint ||
					!*jsonPost->checkpoint || !jsonPost->observation)) {
		return E_INVALIDARG ;
	}

	// Handle作成前の元期限/取消しを確認する
	if( jsonPost) {
		const auto stopped = (*jsonPost->checkpoint)() ;	// 元grantの診断
		// 不許可操作を接続へ進めない
		if( stopped != 0) {
			return stopped ;
		}
	}

	// 長さ超過または印字可能 ASCII 以外を含む ETag は header に使用しない
	if( ifNoneMatch.size() > MAXIMUM_ETAG_CHARACTERS ||
	   std::any_of( ifNoneMatch.begin(), ifNoneMatch.end(),
				   []( const wchar_t character) { return character < 0x20 || character > 0x7e ; })) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	InternetHandle createdSession(	// System proxyを利用するWinHTTP session
		transport.open( HTTP_USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
					   WINHTTP_NO_PROXY_BYPASS, 0),
		transport) ;
	// WinHTTP session を確保できなければ request 作成を中止する
	if( !createdSession.valid()) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 有限 timeout を設定できなければ通信を開始しない
	const NativeError timeoutError =
		setRequestTimeouts( createdSession.get(), execution, true, transport, indexControl,
						   receiveTimeoutMilliseconds, collectorMetadata) ;
	// 有限timeoutを設定できないhandleから通信を始めない
	if( timeoutError != 0) {
		return timeoutError ;
	}

	InternetHandle createdConnection(	// 検証済みhostへのconnection handle
		transport.connect( createdSession.get(), parsed.host.c_str(), parsed.port, 0), transport) ;
	// 許可 host への connection を作成できなければ中止する
	if( !createdConnection.valid()) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	InternetHandle createdRequest(	// HTTPS GET request handle
		transport.openRequest( createdConnection.get(), jsonPost ? L"POST" : L"GET",
							  parsed.pathQuery.c_str(), nullptr,
							  jsonPost ? jsonPost->post->referer().data() : productReferer,
							  WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE),
		transport) ;
	// GET request handle を作成できなければ送信しない
	if( !createdRequest.valid()) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	DWORD redirectPolicy =	// 30xをapplicationで検証するため自動追跡しない
		WINHTTP_OPTION_REDIRECT_POLICY_NEVER ;
	// 自動 redirect 禁止を設定できなければ手動検証境界を保てないため中止する
	if( transport.setOption( createdRequest.get(), WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy,
						   sizeof( redirectPolicy)) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	DWORD appliedAutoLogonPolicy = autoLogonPolicy ;	// WinHTTPが借りるmutable option buffer
	// 自動 logon の制限を設定できなければ通信を開始しない
	if( transport.setOption( createdRequest.get(), WINHTTP_OPTION_AUTOLOGON_POLICY,
						   &appliedAutoLogonPolicy, sizeof( autoLogonPolicy)) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 継続収集は個人化cookieと中間cacheの未検証な鮮度を使用しない
	if( collectorMetadata) {
		DWORD disabled = WINHTTP_DISABLE_COOKIES ;								// Cookie保存・送信を無効にする
		constexpr std::wstring_view header = L"Cache-Control: no-cache\r\n" ;	// 再検証要求
		// 設定できなければ条件を弱めて送信しない
		if( !transport.setOption( createdRequest.get(), WINHTTP_OPTION_DISABLE_FEATURE, &disabled,
								sizeof( disabled)) ||
		   !transport.addHeaders( createdRequest.get(), header.data(),
								 static_cast<DWORD>( header.size()),
								 WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
			return nativeErrorFromWin32( GetLastError()) ;
		}
	}

	constexpr std::wstring_view ACCEPT_HEADER =	// 公式metadataとbinaryの両方を許可するAccept header
		L"Accept: application/json, application/xml, text/xml, application/octet-stream, */*\r\n" ;
	// 収集ページのHTMLを優先し、共通入口を通る他の媒体型も交渉対象に残す
	const std::wstring_view acceptValue =
		collectorHtml ? L"Accept: text/html, */*;q=0.5\r\n" : ACCEPT_HEADER ;
	// 固定 Accept header の設定失敗は request 全体の失敗とする
	if( transport.addHeaders( createdRequest.get(), acceptValue.data(),
							static_cast<DWORD>( acceptValue.size()),
							WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 検証済み ETag が指定された場合だけ条件付き取得 header を加える
	if( !ifNoneMatch.empty()) {
		const std::wstring conditionalHeader =	// 検証済みETagの条件付きrequest header
			L"If-None-Match: " + std::wstring( ifNoneMatch) + L"\r\n" ;
		// 条件付き取得 header を設定できなければ別条件で送信しない
		if( transport.addHeaders( createdRequest.get(), conditionalHeader.c_str(),
								static_cast<DWORD>( conditionalHeader.size()),
								WINHTTP_ADDREQ_FLAG_ADD_IF_NEW) == FALSE) {
			return nativeErrorFromWin32( GetLastError()) ;
		}
	}

	// 閉じたsource文脈だけを追加し、旧GETのheader集合を変更しない
	if( jsonPost) {
		const std::wstring headers = L"Content-Type: application/json\r\nOrigin: " +
									 std::wstring( jsonPost->post->origin()) +
									 L"\r\n" ;	// factory固定値だけのheader
		DWORD disabled = WINHTTP_DISABLE_COOKIES |
						 WINHTTP_DISABLE_AUTHENTICATION ;	// 匿名protocolに資格情報を混ぜない
		// 新POSTだけの固定header/匿名境界が成立しなければ送信しない
		if( !transport.addHeaders( createdRequest.get(), headers.data(),
								 static_cast<DWORD>( headers.size()),
								 WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE) ||
		   !transport.setOption( createdRequest.get(), WINHTTP_OPTION_DISABLE_FEATURE, &disabled,
								sizeof( disabled))) {
			return nativeErrorFromWin32( GetLastError()) ;
		}
	}

	// 送信直前の残期限に拘束したtimeout設定結果
	const NativeError sendTimeoutError =
		setRequestTimeouts( createdRequest.get(), execution, false, transport, indexControl) ;
	// 送信前の期限切れやtimeout設定失敗を隠さない
	if( sendTimeoutError != 0) {
		return sendTimeoutError ;
	}

	// Timeout設定失敗を送信数へ加えず、最後の同期設定後にcost・取消し・予算を照合する
	if( execution != nullptr) {
		const NativeError permissionError = execution->beforeHttpAttempt() ;	// 直後の実送信の許可
		// 未同意・停止・予算上限を送信後の警告へ弱めない
		if( permissionError != 0) {
			return permissionError ;
		}
	}

	// 用途が私有固定した索引send上限を実送信の直前だけに課金します
	if( indexControl != nullptr) {
		const auto stopped = indexControl->checkpoint() ;	// 実送信前の同一停止です
		// 不許可sendを通信成功へ数えません
		if( stopped != 0 || indexControl->sends >= indexControl->sendLimit()) {
			return stopped != 0 ? stopped : static_cast<NativeError>( E_ACCESSDENIED) ;
		}

		++indexControl->sends ;
	}

	// DNSやhandle設定後にも同じ期限を確認し、未送信を試行数へ加えません
	if( delegatedCheckpoint != nullptr) {
		const NativeError stopped = (*delegatedCheckpoint)() ;	// 元sessionの診断です
		// 失効した解決URLへ送信しません
		if( stopped != 0) {
			return stopped ;
		}
	}

	// 収集は最後の設定後にも取消しを確認し、実sendに入る試行だけを数えます
	if( collectorTransfer != nullptr) {
		// Callback障害も未送信のUNKNOWNへ残します
		if( collectorCancellation != nullptr) {
			try {
				// 実送信前の取消しを試行済みへ数えません
				if( *collectorCancellation && (*collectorCancellation)()) {
					return nativeErrorFromWin32( ERROR_CANCELLED) ;
				}
			} catch( ...) {
				return E_UNEXPECTED ;
			}
		}

		collectorTransfer->attempting() ;
	}

	// POSTの期限/lease/取消しは実send直前にも検査する
	if( jsonPost) {
		const auto stopped = (*jsonPost->checkpoint)() ;	// 元同一claimの診断
		// 未送信の拒否を要求数へ加えない
		if( stopped != 0) {
			return stopped ;
		}

		++jsonPost->observation->requests ;
	}

	// 送信に失敗した場合は通信の診断値を返す
	if( transport.sendRequest( createdRequest.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0,
							 WINHTTP_NO_REQUEST_DATA, 0, 0, 0) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 送信完了後に再確認した応答待機の設定結果
	const NativeError receiveTimeoutError =
		setRequestTimeouts( createdRequest.get(), execution, false, transport, indexControl) ;
	// 送信待機中に生じた取消しや期限を応答待機前に検査する
	if( receiveTimeoutError != 0) {
		return receiveTimeoutError ;
	}

	// 応答開始の元診断を保持する
	if( transport.receiveResponse( createdRequest.get(), nullptr) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 索引の同期応答待機中の停止もstatusより先に確定します
	if( indexControl != nullptr && indexControl->checkpoint() != 0) {
		return indexControl->stopped ;
	}

	// 同期応答待機中の停止をstatusや本文の成功より先に確定する
	if( execution != nullptr) {
		const auto stopped = execution->checkpoint() ;	// 応答開始後の協調停止
		// 停止後はheader・bodyへ進まない
		if( stopped != 0) {
			return stopped ;
		}
	}

	DWORD statusBytes = sizeof( status) ;	// Status code受信buffer byte数
	// HTTP status を取得できない応答は成功として扱わない
	if( transport.queryHeaders(
		   createdRequest.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		   WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusBytes, WINHTTP_NO_HEADER_INDEX) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 観測を指定した用途だけ、HTTP失敗より先に同じ応答の元待機を保持します
	if( responseObserver != nullptr) {
		(*responseObserver)( createdRequest.get(), status) ;
	}

	const NativeError statusError =	// 拒否statusを本文取得前に元の数値付きで返す
		validateOfficialHttpResponseStatus( status, !ifNoneMatch.empty(), true) ;
	// 拒否statusも同じ実HTTP観測へ残します
	if( collectorTransfer != nullptr) {
		collectorTransfer->status( status) ;
	}

	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( statusError != 0) {
		// 収集専用429／503のheader観測だけに所有handleを引き渡す。本文は受理しない
		if( collectorMetadata && (status == 429U || status == 503U)) {
			session	   = std::move( createdSession) ;
			connection = std::move( createdConnection) ;
			request	   = std::move( createdRequest) ;
		}

		return statusError ;
	}

	session	   = std::move( createdSession) ;
	connection = std::move( createdConnection) ;
	request	   = std::move( createdRequest) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 検証済みURLへredirect禁止form POST requestを作成する
 *
 * system proxyを使用し、redirect、cache、cookie処理を追加せず固定metadata formだけを同期送信する
 *
 * @param[in] parsed 検証済みURL component
 * @param[in] formBody 有限なASCII form body
 * @param[out] session 作成したWinHTTP session
 * @param[out] connection 作成した接続handle
 * @param[out] request HTTP 200を受信済みのrequest handle
 * @return HTTP 200受信時は0、検証またはWinHTTP失敗時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError openPostFormRequest( const ParsedUrl		&parsed,
											  const std::string_view formBody,
											  InternetHandle &session, InternetHandle &connection,
											  InternetHandle &request)
{
	// 不正bodyでは接続しない
	if( !isValidFormBody( formBody)) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	InternetHandle createdSession(	// System proxyを利用するWinHTTP session
		WinHttpOpen( HTTP_USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
					WINHTTP_NO_PROXY_BYPASS, 0)) ;
	// POST 用 WinHTTP session の作成失敗時は通信を開始しない
	if( !createdSession.valid()) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// POST の有限 timeout 設定に失敗した場合は中止する
	if( WinHttpSetTimeouts( createdSession.get(), RESOLVE_TIMEOUT_MILLISECONDS,
						  CONNECT_TIMEOUT_MILLISECONDS, SEND_TIMEOUT_MILLISECONDS,
						  RECEIVE_TIMEOUT_MILLISECONDS) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	InternetHandle createdConnection(	// 検証済みhostへのconnection handle
		WinHttpConnect( createdSession.get(), parsed.host.c_str(), parsed.port, 0)) ;
	// POST の接続 handle を作成できなければ送信しない
	if( !createdConnection.valid()) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	InternetHandle createdRequest(	// HTTPS POST request handle
		WinHttpOpenRequest( createdConnection.get(), L"POST", parsed.pathQuery.c_str(), nullptr,
						   WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)) ;
	// POST request handle の作成失敗を呼出し元へ返す
	if( !createdRequest.valid()) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	DWORD redirectPolicy =	// POST先変更を許可しない自動redirect policy
		WINHTTP_OPTION_REDIRECT_POLICY_NEVER ;
	// POST の自動 redirect を禁止できなければ送信を許可しない
	if( WinHttpSetOption( createdRequest.get(), WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy,
						sizeof( redirectPolicy)) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	DWORD autoLogonPolicy =	// Default資格情報をIntranet requestだけへ許可する安全level
		WINHTTP_AUTOLOGON_SECURITY_LEVEL_MEDIUM ;
	// POST の自動 logon 制限が成立しなければ通信を中止する
	if( WinHttpSetOption( createdRequest.get(), WINHTTP_OPTION_AUTOLOGON_POLICY, &autoLogonPolicy,
						sizeof( autoLogonPolicy)) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	constexpr std::wstring_view HEADERS =
		L"Accept: application/json\r\n"
		L"Content-Type: application/x-www-form-urlencoded; charset=UTF-8\r\n" ;	// 固定header
	// 固定 POST header を設定できなければ不完全な request を送信しない
	if( WinHttpAddRequestHeaders( createdRequest.get(), HEADERS.data(),
								static_cast<DWORD>( HEADERS.size()),
								WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 同期WinHttpSendRequestは呼出し中だけbodyを読み、内容を書き換えないためconstを外す
	void *const requestBody = const_cast<char *>( formBody.data()) ;	// 所有外の送信buffer
	const DWORD bodyBytes	= static_cast<DWORD>( formBody.size()) ;	// 2 KiB以下の送信byte数
	// POST の送信または応答開始に失敗したら診断値を保持する
	if( WinHttpSendRequest( createdRequest.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, requestBody,
						  bodyBytes, bodyBytes, 0) == FALSE ||
	   WinHttpReceiveResponse( createdRequest.get(), nullptr) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	DWORD status{} ;						// ResponseのHTTP status code
	DWORD statusBytes = sizeof( status) ;	// Status code受信buffer byte数
	// POST 応答の status を確認できなければ正常応答と仮定しない
	if( WinHttpQueryHeaders(
		   createdRequest.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		   WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusBytes, WINHTTP_NO_HEADER_INDEX) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	const NativeError statusError =	// POSTは200だけを許可し、redirectもHTTP errorとして返す
		validateOfficialHttpResponseStatus( status, false, false) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( statusError != 0) {
		return statusError ;
	}

	session	   = std::move( createdSession) ;
	connection = std::move( createdConnection) ;
	request	   = std::move( createdRequest) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief Payload取得時のredirect hop間でも共通の取消し境界を適用する。Payload取得の取消し要求を安全に確認する。Callback例外をHTTP処理境界から漏らさず
 *        fail-closedにする
 * @param[in] cancellationCallback 空または取消し状態の確認先
 * @return 継続時は0、取消し時はERROR_CANCELLED由来HRESULT、callback例外時はE_UNEXPECTED
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError checkCancellation(
	const HttpCancellationCallback &cancellationCallback) noexcept ;

//------------------------------------------------------------------------------
/**
 * @brief 公式配布の301と単独の元Locationを指定先に照合する
 * @param[in] request 元配布先の応答を保持する借用handle
 * @param[in] status 同じ応答のHTTP status
 * @param[in] destination 元配布と照合済みの正規HTTPS別originにある完全転送先
 * @param[in] transport 同じhandleの完全なI/O表
 * @param[in] observedWait 同じ応答で観測済みの待機です。nullの場合だけ応答から読み取ります
 * @return 単独の一致したLocationがあり未到来の待機や要確認がなければ0、それ以外はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError verifyExactPayloadRedirect(
	HINTERNET request, DWORD status, std::wstring_view destination,
	const OfficialHttpTransport &transport, const CollectorRedirectWait *observedWait = nullptr) ;

//------------------------------------------------------------------------------
/**
 * @brief 公式origin間の有限redirectを手動追跡する
 *
 * WinHTTPの自動redirectを使用せず、全Locationを通信前にHTTPS、port、credential、host、回数、循環で検証する
 *
 * @param[in] url 起点の絶対HTTPS URL
 * @param[in] allowedHosts resourceに許可するorigin群
 * @param[in] maximumRedirects 追跡可能な30x回数
 * @param[in] ifNoneMatch 起点にだけ送る検証済みETag
 * @param[in] cancellationCallback 空または取消し状態の確認先
 * @param[out] session 最終responseのWinHTTP session
 * @param[out] connection 最終responseのconnection
 * @param[out] request 受信済み最終response request
 * @param[out] status 許可済み最終HTTP status
 * @param[out] originPolicyIndices 起点から最終originのindex列
 * @param[in,out] execution 新modeの送信予算・cost・期限。Nullは従来の通常GET
 * @param[in] transport 各hopに共通のI/O表。生成したhandleへclose関数をcopyする
 * @param[in] requirePublicSameOrigin trueなら各hopの全DNS宛先と起点originを検証する。明示配布の一回の転送は例外
 * @param[out] finalUrl 非nullなら成功した最終response URL。失敗時は空
 * @param[in] collectorMetadata 収集専用のcookie無効化と失敗status観測
 * @param[in,out] collectorTransfer 収集専用の実send/status記録先です
 * @param[in] checkpoint 非null時は各hopの元session期限を再検査します
 * @param[in] collectorRedirectUrl 空または元配布と照合済みの別originにある一転送先
 * @param[in] receiveTimeoutMilliseconds 各hopの最大受信待ち。正のmillisecond
 * @param[in] productReferer 最初の元配布だけに結合した公式ページ。nullは送信しない
 * @param[in] collectorHtml 収集ページのHTML応答を優先するGETだけtrue
 * @return 最終response確定時は0、不正遷移または失敗時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError openGetRequestFollowingRedirects(
	const std::wstring_view url, const std::span<const std::wstring_view> allowedHosts,
	const std::uint32_t maximumRedirects, const std::wstring_view ifNoneMatch,
	const HttpCancellationCallback &cancellationCallback, InternetHandle &session,
	InternetHandle &connection, InternetHandle &request, DWORD &status,
	std::vector<std::uint32_t>	   &originPolicyIndices,
	MetadataSearchExecutionContext *execution = nullptr,
	const OfficialHttpTransport	   &transport = NATIVE_HTTP_TRANSPORT,
	const bool requirePublicSameOrigin = false, std::wstring *finalUrl = nullptr,
	const bool							collectorMetadata	 = false,
	CollectorHttpTransferRecorder	   *collectorTransfer	 = nullptr,
	const std::function<NativeError()> *checkpoint			 = nullptr,
	const std::wstring_view				collectorRedirectUrl = {},
	const int	   receiveTimeoutMilliseconds = static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS),
	const wchar_t *productReferer = nullptr, const bool collectorHtml = false)
{
	status = 0U ;
	originPolicyIndices.clear() ;
	// 失敗時に古い最終URLを次page解決へ再利用させない
	if( finalUrl != nullptr) {
		finalUrl->clear() ;
	}

	// Redirect 回数の要求が共通上限を超える場合は受理しない
	if( maximumRedirects > MAXIMUM_REDIRECTS) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	std::wstring					 currentUrl( url) ;	// 現在requestする起点またはLocation URL
	std::wstring					 firstHost ;		// Live HTMLだけの起点host
	INTERNET_PORT					 firstPort{} ;		// Live HTMLだけの起点HTTPS port
	std::unordered_set<std::wstring> visitedRequests ;	// 正規化済み循環検出key集合
	visitedRequests.reserve( static_cast<std::size_t>( maximumRedirects) + 1U) ;
	originPolicyIndices.reserve( static_cast<std::size_t>( maximumRedirects) + 1U) ;
	// 起点と最大5回のLocationを順に検証し、最終responseで終了する
	while( true) {
		const NativeError cancellationError =
			// 次hop接続前の取消し確認結果
			checkCancellation( cancellationCallback) ;
		// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
		if( cancellationError != 0) {
			return cancellationError ;
		}

		ParsedUrl		  parsed ;	// 現在URLの検証済みcomponent
		const NativeError routeError =
			appendValidatedRouteUrl( currentUrl, allowedHosts, visitedRequests, originPolicyIndices,
									parsed) ;	// 経路追加結果
		// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
		if( routeError != 0) {
			return routeError ;
		}

		// Live HTMLの起点originを最初の検証済みURLから固定する
		if( requirePublicSameOrigin && firstHost.empty()) {
			firstHost = parsed.host ;
			firstPort = parsed.port ;
		}

		// 明示配布の一回の指定先だけを同一origin制約の例外にする
		if( requirePublicSameOrigin && (parsed.host != firstHost || parsed.port != firstPort) &&
		   (collectorRedirectUrl.empty() || currentUrl != collectorRedirectUrl ||
			originPolicyIndices.size() != 2U)) {
			return static_cast<NativeError>( E_ACCESSDENIED) ;
		}

		// Host名だけではpublicを保証しないため、各hopの全DNS addressを確認する
		if( requirePublicSameOrigin) {
			OfficialPublicDestinationEvidence destination ;	// URLを持たない検証結果
			// 全DNS addressの判定結果。元診断のまま返す
			const NativeError				  destinationError = validatePublicOfficialDestination(
				parsed.host, transport.resolveDestination, destination) ;
			// Private／loopbackまたは解決失敗時は一byteも送信しない
			if( destinationError != 0) {
				return destinationError ;
			}
		}

		// DNS後、handle生成前の取消し結果
		const NativeError postResolveCancellation = checkCancellation( cancellationCallback) ;
		// DNS確認後に取消されたhopへWinHTTP handleを作成しない
		if( postResolveCancellation != 0) {
			return postResolveCancellation ;
		}

		InternetHandle			currentSession( nullptr) ;		// 現在hopのsession handle
		InternetHandle			currentConnection( nullptr) ;	// 現在hopのconnection handle
		InternetHandle			currentRequest( nullptr) ;		// 現在hopのresponse handle
		DWORD					currentStatus{} ;				// 現在hopのHTTP status
		const std::wstring_view requestEtag =
			// 起点専用ETag
			originPolicyIndices.size() == 1U ? ifNoneMatch : std::wstring_view{} ;
		const NativeError requestError = openGetRequest(
			parsed, currentSession, currentConnection, currentRequest, requestEtag, currentStatus,
			execution, transport,
			requirePublicSameOrigin ? WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH
									: WINHTTP_AUTOLOGON_SECURITY_LEVEL_MEDIUM,
			collectorMetadata, nullptr, collectorTransfer, &cancellationCallback, nullptr,
			checkpoint, nullptr, receiveTimeoutMilliseconds,
			// 現在hop受信結果
			originPolicyIndices.size() == 1U ? productReferer : nullptr, collectorHtml) ;
		// 元のHTTP失敗と未通信を収集台帳で区別する
		if( collectorMetadata) {
			status = currentStatus ;
		}

		// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
		if( requestError != 0) {
			// 収集専用の失敗headerを読む場合だけhandleを親へ引き継ぐ
			if( collectorMetadata && currentRequest.valid()) {
				session	   = std::move( currentSession) ;
				connection = std::move( currentConnection) ;
				request	   = std::move( currentRequest) ;
			}

			return requestError ;
		}

		// 応答待機から復帰した時点の取消し結果
		const NativeError postResponseCancellation = checkCancellation( cancellationCallback) ;
		// 同期応答待ち中に取消された場合はstatusやredirectを公開しない
		if( postResponseCancellation != 0) {
			return postResponseCancellation ;
		}

		// 元配布の指定された301以外では別originへ進まない
		if( !collectorRedirectUrl.empty() && originPolicyIndices.size() == 1U) {
			// 指定301の形式と転送先の検査結果を保持する
			const auto redirectError = verifyExactPayloadRedirect(
				currentRequest.get(), currentStatus, collectorRedirectUrl, transport) ;
			// 元200への変更や待機付き転送も同じ配布証拠として保存しない
			if( redirectError != 0) {
				return redirectError ;
			}

			currentUrl = collectorRedirectUrl ;
			continue ;
		}

		// Redirect 以外の応答に到達したら handle 群と status の所有権を返す
		if( !isRedirectStatus( currentStatus)) {
			session	   = std::move( currentSession) ;
			connection = std::move( currentConnection) ;
			request	   = std::move( currentRequest) ;
			status	   = currentStatus ;
			// 本文の基準URLを成功responseと同じhopへ固定する
			if( finalUrl != nullptr) {
				*finalUrl = currentUrl ;
			}

			return 0 ;
		}

		const std::size_t redirectCount = originPolicyIndices.size() - 1U ;	// 完了hop数
		// 許可回数を使い切った redirect は追加 request を作らず中止する
		if( redirectCount >= maximumRedirects) {
			return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
		}

		std::wstring	  location ;	// 次hopとして未検証のLocation URL
		const NativeError locationError =
			// Location取得結果
			queryRedirectLocation( currentRequest.get(), location, transport) ;
		// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
		if( locationError != 0) {
			return locationError ;
		}

		currentUrl = std::move( location) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief Live textのContent-Typeを用途別のUTF-8へ厳密に限定します
 * @param[in] request 最終HTTP 200 response handle
 * @param[in] transport Handleと同じ低位I/O表
 * @param[in] script 非実行script用MIMEとcharset省略を認める場合true
 * @param[in] collectorHtml 収集検査HTMLだけでcharset省略を認める場合true。既定はfalse
 * @param[in] collectorJson 許可された収集専用のJSON用途だけを厳密に区別します
 * @return HTMLは明示UTF-8または明示収集の省略、scriptは既知MIMEと省略またはUTF-8宣言なら0
 * @note 不明charset、重複charset、MIME欠損、制御文字、過大headerを拒否します
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError validateLiveHtmlContentType( const HINTERNET			   request,
													  const OfficialHttpTransport &transport,
													  const bool				   script,
													  const bool collectorHtml = false,
													  const bool collectorJson = false)
{
	DWORD bytes{} ;	// WinHTTPが返すUTF-16 header長
	transport.queryHeaders( request, WINHTTP_QUERY_CONTENT_TYPE, WINHTTP_HEADER_NAME_BY_INDEX,
						   WINHTTP_NO_OUTPUT_BUFFER, &bytes, WINHTTP_NO_HEADER_INDEX) ;
	// 欠損、取得失敗、不正長、過大headerを本文読取り前に拒否する
	if( GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof( wchar_t) ||
	   bytes > 257U * sizeof( wchar_t) || bytes % sizeof( wchar_t) != 0U) {
		return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
	}

	std::wstring value( bytes / sizeof( wchar_t), L'\0') ;	// Header本体の有限buffer
	// 一回目と同じサイズまでのheaderだけを受理する
	if( transport.queryHeaders( request, WINHTTP_QUERY_CONTENT_TYPE, WINHTTP_HEADER_NAME_BY_INDEX,
							  value.data(), &bytes, WINHTTP_NO_HEADER_INDEX) == FALSE ||
	   bytes > value.size() * sizeof( wchar_t) || bytes % sizeof( wchar_t) != 0U) {
		return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
	}

	value.resize( bytes / sizeof( wchar_t)) ;
	// WinHTTPの終端NULを一つだけ除去する
	if( !value.empty() && value.back() == L'\0') {
		value.pop_back() ;
	}

	// NULや非ASCII controlを含むheaderは曖昧な解釈になるため拒否する
	if( value.empty() || value.size() > 256U ||
	   std::any_of( value.begin(), value.end(),
				   []( const wchar_t character) { return character < 0x20 || character > 0x7e ; })) {
		return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
	}

	// Media typeとparameterを大文字小文字に依存せず比較する
	std::transform( value.begin(), value.end(), value.begin(), []( const wchar_t character) {
		return character >= L'A' && character <= L'Z'
				   ? static_cast<wchar_t>( character + (L'a' - L'A'))
				   : character ;
	}) ;
	const auto trim = []( const std::wstring_view part) {
		std::size_t begin = 0U ;			// Parameter先頭の空白除去位置
		std::size_t end	  = part.size() ;	// Parameter末尾の空白除去位置
		// HTTPのspaceとtabだけを両端から除く
		while( begin < end && (part[begin] == L' ' || part[begin] == L'\t')) {
			++begin ;
		}

		// Header末尾のspaceとtabだけを除く
		while( end > begin && (part[end - 1U] == L' ' || part[end - 1U] == L'\t')) {
			--end ;
		}

		return part.substr( begin, end - begin) ;
	} ; // 呼出し中だけ元headerを借用する空白除去
	const std::size_t firstSemicolon = value.find( L';') ;								// MIMEとparameterの境界
	const auto mime = trim( std::wstring_view( value).substr( 0U, firstSemicolon)) ;	// 用途別MIME
	// 通常HTMLのcharset必須を維持し、MIME自体は用途別の厳密集合へ限定する
	if( collectorJson ? mime != L"application/json"
					 : (script ? (mime != L"application/javascript" && mime != L"text/javascript")
							   : mime != L"text/html")) {
		return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
	}

	// Scriptと明示収集HTMLの宣言省略時も原byteをstrict UTF-8検証する
	if( firstSemicolon == std::wstring::npos) {
		return script || collectorHtml || collectorJson ? 0
														: nativeErrorFromWin32( ERROR_INVALID_DATA) ;
	}

	// 空parameterや末尾区切りを暗黙のcharset指定へ変換しない
	if( firstSemicolon + 1U == value.size() || value.back() == L';') {
		return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
	}

	bool		charsetSeen = false ;				// UTF-8 charsetを一度だけ確認した場合true
	std::size_t begin		= firstSemicolon + 1U ;	// 次parameter先頭
	// セミコロンで区切られた全parameterを検査する
	while( begin < value.size()) {
		const std::size_t end = value.find( L';', begin) ;	// 現parameter末尾
		// 空白を除いた現在のContent-Type parameter
		const auto		  part	= trim( std::wstring_view( value).substr( begin, end - begin)) ;
		const std::size_t equal = part.find( L'=') ;	// Name/value境界
		// 空または等号なしparameterはContent-Typeの曖昧さとして拒否する
		if( part.empty() || equal == std::wstring_view::npos || equal == 0U) {
			return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		const auto name			  = trim( part.substr( 0U, equal)) ;	// Parameter名
		const auto parameterValue = trim( part.substr( equal + 1U)) ;	// Parameter値
		// 最初のvertical sliceでは唯一のcharset parameterだけを許可する
		if( name != L"charset" || charsetSeen ||
		   (parameterValue != L"utf-8" && parameterValue != L"\"utf-8\"")) {
			return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		charsetSeen = true ;

		// 最後のparameterまで消費したら終了する
		if( end == std::wstring::npos) {
			break ;
		}

		begin = end + 1U ;
	}

	return charsetSeen ? 0 : nativeErrorFromWin32( ERROR_INVALID_DATA) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Content-Lengthを64-bit値として取得する
 *
 * DWORD上限を超えるpayloadも扱えるようheader文字列を解析する
 *
 * @param[in] request 応答受信開始済みrequest handle
 * @param[in] transport Handleを生成したI/O表。本呼出し中だけ借用する
 * @param[out] error Null以外では不正headerと元API失敗を返す。欠損は成功とする
 * @param[out] declared Null以外では明示0も含む正常な宣言長を取得した場合true
 * @return 取得できたbyte数。不明または不正な場合は0。Error指定時は診断と合わせて判定する
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::uint64_t queryContentLength(
	const HINTERNET request, const OfficialHttpTransport &transport = NATIVE_HTTP_TRANSPORT,
	NativeError *error = nullptr, bool *declared = nullptr) noexcept
{
	// 任意の診断先を初期化し、欠損と明示0を区別する
	if( error != nullptr) {
		*error = 0 ;
	}

	// 長さを正常解析するまで、明示された値として扱わない
	if( declared != nullptr) {
		*declared = false ;
	}

	DWORD characters{} ;	// Headerの必要byte数。数値用固定bufferより大きければ拒否する
	transport.queryHeaders( request, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX,
						   WINHTTP_NO_OUTPUT_BUFFER, &characters, WINHTTP_NO_HEADER_INDEX) ;
	const auto queryError = GetLastError() ;	// 最初のAPI診断を保持する
	// Header欠損だけを長さ不明として許す。他の異常は新modeで拒否する
	if( queryError != ERROR_INSUFFICIENT_BUFFER) {
		// 欠損以外のAPI失敗を、診断を要求した呼出し側へ返す
		if( error != nullptr && queryError != ERROR_WINHTTP_HEADER_NOT_FOUND) {
			*error =
				nativeErrorFromWin32( queryError == ERROR_SUCCESS ? ERROR_INVALID_DATA : queryError) ;
		}

		return 0U ;
	}

	std::array<wchar_t, 21> buffer{} ;	// uint64十進20桁と終端。応答長でheapを確保しない
	// 巨大・奇数byte・空のheaderを固定bufferへ渡さない
	if( characters < sizeof( wchar_t) || characters > sizeof( buffer) ||
	   characters % sizeof( wchar_t) != 0U) {
		// 不正な確保要求を新modeの明示的な拒否として残す
		if( error != nullptr) {
			*error = nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		return 0U ;
	}

	DWORD available = static_cast<DWORD>( sizeof( buffer)) ;	// 入力時は確保済みbyte数
	// Header本体の失敗と不正な返却長を通常の長さへ変換しない
	if( transport.queryHeaders( request, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX,
							  buffer.data(), &available, WINHTTP_NO_HEADER_INDEX) == FALSE) {
		const auto bodyError = GetLastError() ;	// 本文照会APIが返した診断を失わない
		// 診断を求めた新modeだけを元のAPI失敗で停止する
		if( error != nullptr) {
			*error =
				nativeErrorFromWin32( bodyError == ERROR_SUCCESS ? ERROR_INVALID_DATA : bodyError) ;
		}

		return 0U ;
	}

	// 成功応答でも確保容量外またはUTF-16として不正なbyte長を使用しない
	if( available > sizeof( buffer) || available % sizeof( wchar_t) != 0U) {
		// 確保済みbuffer外の読取りを防いだ診断を返す
		if( error != nullptr) {
			*error = nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		return 0U ;
	}

	std::wstring_view value( buffer.data(),
							available / sizeof( wchar_t)) ;	// APIがcopyした範囲だけを解析する
	// APIが含めた終端NULだけを末尾から除く
	while( !value.empty() && value.back() == L'\0') {
		value.remove_suffix( 1U) ;
	}

	// 空headerは正しい明示0ではない
	if( value.empty()) {
		// 数字のないheaderを不明長へ弱めない
		if( error != nullptr) {
			*error = nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		return 0U ;
	}

	std::uint64_t length{} ;	// 検証済み桁だけを加える十進値
	// 各ASCII数字をoverflow検査付きで加算する
	for( const auto character : value) {
		// 数字以外と次の十進加算でoverflowする値を拒否する
		if( character < L'0' || character > L'9' ||
		   length > (std::numeric_limits<std::uint64_t>::max() -
					 static_cast<std::uint64_t>( character - L'0')) /
						10U) {
			// 数値として扱えない元headerを新modeで診断可能にする
			if( error != nullptr) {
				*error = nativeErrorFromWin32( ERROR_INVALID_DATA) ;
			}

			return 0U ;
		}

		length = length * 10U + static_cast<std::uint64_t>( character - L'0') ;
	}

	// 正しい十進値を確認した後にだけ明示0も既知長として扱う
	if( declared != nullptr) {
		*declared = true ;
	}

	return length ;
}

//------------------------------------------------------------------------------
/**
 * @brief Payload取得時のredirect hop間でも共通の取消し境界を適用する。Payload取得の取消し要求を安全に確認する。Callback例外をHTTP処理境界から漏らさず
 *        fail-closedにする
 * @param[in] cancellationCallback 空または取消し状態の確認先
 * @return 継続時は0、取消し時はERROR_CANCELLED由来HRESULT、callback例外時はE_UNEXPECTED
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError checkCancellation(
	const HttpCancellationCallback &cancellationCallback) noexcept
{
	// 取消し callback がない場合は取消し要求なしとして継続する
	if( !cancellationCallback) {
		return 0 ;
	}

	try {
		return cancellationCallback() ? nativeErrorFromWin32( ERROR_CANCELLED)
									  : static_cast<NativeError>( 0) ;
	} catch( ...) {
		return static_cast<NativeError>( E_UNEXPECTED) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief WinHTTP response bodyを上限付きで反復取得する
 * Content-Lengthと実受信量を別々に上限検証し、chunkを順序通りconsumerへ渡す
 * @tparam Consumer 受信した有限byte spanを同期処理しNativeErrorを返す呼出し先型です
 * @param[in] request 応答受信開始済みrequest handle
 * @param[in] maximumBytes 許可する総受信byte数
 * @param[in] consumer 各受信chunkを処理する呼出し先
 * @param[in] progressCallback 受信進捗通知先
 * @param[in] cancellationCallback 空または取消し状態の確認先
 * @param[in,out] execution 新modeの予算と協調停止。Nullは従来の受信契約
 * @param[in] transport Handleを生成したI/O表。本呼出し中だけ借用する
 * @param[in] strictContentLength trueなら宣言0と不正な長さも拒否する
 * @param[in,out] indexControl 索引用途だけの共有期限と原byte課金です
 * @param[in,out] collectorTransfer 収集専用の同readData実byte記録先です
 * @param[in,out] auxiliary 非null時は厳密な補助read上限と実受信量を使います
 * @param[in] delegatedCheckpoint 非null時は同grantの補助応答停止を各readで確認します
 * @return 全chunk処理成功時は0、失敗時はHRESULT bit pattern
 */
//------------------------------------------------------------------------------
template <typename Consumer>
[[nodiscard]] NativeError consumeResponse(
	const HINTERNET request, const std::uint64_t maximumBytes, Consumer &&consumer,
	const HttpDownloadProgressCallback &progressCallback,
	const HttpCancellationCallback	   &cancellationCallback,
	MetadataSearchExecutionContext	   *execution = nullptr,
	const OfficialHttpTransport		   &transport = NATIVE_HTTP_TRANSPORT,
	const bool strictContentLength = false, SignedIndexHttpControl *indexControl = nullptr,
	CollectorHttpTransferRecorder	   *collectorTransfer	= nullptr,
	OfficialAuxiliaryHttpObservation   *auxiliary			= nullptr,
	const std::function<NativeError()> *delegatedCheckpoint = nullptr)
{
	// ゼロの受信上限は有効な取得要求として受理しない
	if( maximumBytes == 0) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	NativeError			lengthError{} ;		// 厳密modeで不正headerを拒否する診断
	bool				declaredLength{} ;	// 明示0と長さ欠損を区別する
	const std::uint64_t expected = queryContentLength(
		request, transport, execution != nullptr || strictContentLength ? &lengthError : nullptr,
		&declaredLength) ;	// 判明した総受信byte数
	// 不正な宣言長を長さ不明へ変換して受信を続けない
	if( lengthError != 0) {
		return lengthError ;
	}

	// 新modeでは宣言長も残予算へ照合し、未受信byteを消費へ加算しない
	if( execution != nullptr) {
		const auto budgetError = execution->validateDeclaredBodyLength( expected) ;	// 早期拒否結果
		// 申告本文長が残予算を超えた場合は受信を開始しない
		if( budgetError != 0) {
			return budgetError ;
		}
	}

	// 宣言長が受信上限を超える応答は本文の取得前に拒否する
	if( expected > maximumBytes) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_FILE_TOO_LARGE)) ;
	}

	std::vector<std::byte> buffer( READ_BUFFER_BYTES) ;	// Heap上のWinHTTP受信buffer
	std::uint64_t		   receivedTotal{} ;			// 現在までの実受信byte数
	progressCallback( 0, expected) ;
	NativeError cancellationError =
		// Response取得前の取消し確認結果
		checkCancellation( cancellationCallback) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( cancellationError != 0) {
		return cancellationError ;
	}

	// ResponseがEOFへ到達するまで利用可能chunkを有限sizeで処理する
	while( true) {
		// 補助応答の同期待機も元grantの期限と取消しへ拘束する
		if( delegatedCheckpoint != nullptr) {
			const NativeError stopped = (*delegatedCheckpoint)() ;	// 元操作の診断
			// 失効後に追加のreadへ入らない
			if( stopped != 0) {
				return stopped ;
			}
		}

		// Data照会前の取消し確認結果
		cancellationError = checkCancellation( cancellationCallback) ;
		// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
		if( cancellationError != 0) {
			return cancellationError ;
		}

		DWORD			  available{} ;	// WinHTTPが現在読み取れると報告したbyte数
		const NativeError queryTimeoutError =
			// 次APIの残期限
			setRequestTimeouts( request, execution, false, transport, indexControl) ;
		// 同期照会へ入る前に最新の残期限を反映する
		if( queryTimeoutError != 0) {
			return queryTimeoutError ;
		}

		// 受信可能量を照会できなければ通信失敗として中止する
		if( transport.queryAvailable( request, &available) == FALSE) {
			return nativeErrorFromWin32( GetLastError()) ;
		}

		// 収集の同期待機中取消しをEOF完了へ変換しません
		if( collectorTransfer != nullptr) {
			cancellationError = checkCancellation( cancellationCallback) ;
			// 未完段階の予約はUNKNOWNのままにします
			if( cancellationError != 0) {
				return cancellationError ;
			}
		}

		// 同期待機中の取消し・期限をEOF成功やcache保存へ読み替えない
		if( execution != nullptr) {
			const auto stopped = execution->checkpoint() ;	// API復帰直後の停止確認
			// 次の読取りや正常終端より停止を優先する
			if( stopped != 0) {
				return stopped ;
			}
		}

		// 索引の待機後取消し・期限をEOF成功へ変換しません
		if( indexControl != nullptr && indexControl->checkpoint() != 0) {
			return indexControl->stopped ;
		}

		// 受信可能な data がなくなった時点で応答本文の終端とする
		if( available == 0) {
			break ;
		}

		DWORD remaining = available ;	// 現在available範囲で未取得のbyte数
		// 一回のDataAvailable範囲を64 KiB以下のchunkへ分割して処理する
		while( remaining != 0) {
			// 補助本文は超過probeも読まず、報告済みavailableで上限を判定する
			if( auxiliary != nullptr && receivedTotal == maximumBytes) {
				return HRESULT_FROM_WIN32( ERROR_FILE_TOO_LARGE) ;
			}

			cancellationError =
				// Chunk読取り前の取消し確認結果
				checkCancellation( cancellationCallback) ;
			// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
			if( cancellationError != 0) {
				return cancellationError ;
			}

			const DWORD requested =
				execution != nullptr
					? execution->readAllowance( std::min<DWORD>( remaining, READ_BUFFER_BYTES))
				: indexControl != nullptr ? static_cast<DWORD>( std::min<std::uint64_t>(
												std::min<DWORD>( remaining, READ_BUFFER_BYTES),
												maximumBytes - receivedTotal + 1U))
				: collectorTransfer != nullptr
					? static_cast<DWORD>( std::min<std::uint64_t>(
						  std::min<DWORD>( remaining, READ_BUFFER_BYTES),
						  std::min<std::uint64_t>( maximumBytes - receivedTotal, READ_BUFFER_BYTES) +
							  1U))
				: auxiliary != nullptr
					? static_cast<DWORD>(
						  std::min<std::uint64_t>( std::min<DWORD>( remaining, READ_BUFFER_BYTES),
												  maximumBytes - receivedTotal))
					: std::min<DWORD>( remaining,
									  READ_BUFFER_BYTES) ;	// 残予算とprobeに制限した要求量
			// 取消し・期限後の0 byte要求を正常終端へ読み替えない
			if( requested == 0U) {
				return execution != nullptr ? execution->checkpoint()
											: static_cast<NativeError>( E_UNEXPECTED) ;
			}

			DWORD			  received{} ;	// 今回WinHttpReadDataが返したbyte数
			const NativeError readTimeoutError =
				// 本文待機の残期限
				setRequestTimeouts( request, execution, false, transport, indexControl) ;
			// Chunkごとに期限・取消しを再確認する
			if( readTimeoutError != 0) {
				return readTimeoutError ;
			}

			// 本文の読取りが失敗した場合は Windows の診断値を返す
			if( transport.readData( request, buffer.data(), requested, &received) == FALSE) {
				return nativeErrorFromWin32( GetLastError()) ;
			}

			// Consumer拒否や上限判定より先に実readだけを閉じた数値へ残す
			if( auxiliary != nullptr) {
				auxiliary->bodyBytes += received ;
			}

			// 同期待機中の失効をtoken解析へ進めない
			if( delegatedCheckpoint != nullptr) {
				const NativeError stopped = (*delegatedCheckpoint)() ;	// 元grantの停止結果
				// 読取り済みbyte数を保持し、本文をconsumerへ渡さない
				if( stopped != 0) {
					return stopped ;
				}
			}

			// 保存拒否・取消し・cap超過でも、APIが返した本文実数を失いません
			if( collectorTransfer != nullptr) {
				collectorTransfer->read( received) ;
			}

			// 索引の実受信probeも課金し、停止後はconsumerへ渡しません
			if( indexControl != nullptr) {
				indexControl->receivedBytes += received ;
				// API待機中の取消しや期限を原byte発行へ変えません
				if( indexControl->checkpoint() != 0) {
					return indexControl->stopped ;
				}
			}

			// Backendが要求量を超えたと報告した場合はspanや残量計算へ使用しない
			if( received > requested) {
				return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
			}

			// 保存前に失敗分も含めて消費し、超過probeをconsumerへ渡さない
			if( execution != nullptr) {
				const NativeError budgetError = execution->consumeBytes( received) ;	// 実読取り消費
				// 失敗byteも消費へ残し、本文とprobeをconsumerへ渡さない
				if( budgetError != 0) {
					return budgetError ;
				}
			}

			// 受信可能とされた data を読み取れない応答は不正として拒否する
			if( received == 0) {
				return static_cast<NativeError>(
					HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
			}

			// 加算の overflow を避けつつ、累積受信量が上限内に収まることを確認する
			if( received > maximumBytes || receivedTotal > maximumBytes - received) {
				return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_FILE_TOO_LARGE)) ;
			}

			cancellationError =
				// Chunk保存前の取消し確認結果
				checkCancellation( cancellationCallback) ;
			// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
			if( cancellationError != 0) {
				return cancellationError ;
			}

			const NativeError consumeError =	// Consumerによる保存または蓄積結果
				consumer( std::span<const std::byte>( buffer.data(), received)) ;
			// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
			if( consumeError != 0) {
				return consumeError ;
			}

			receivedTotal += received ;
			remaining -= received ;
			progressCallback( receivedTotal, expected) ;
		}
	}

	// 有効な宣言長がある場合は累積受信量との完全一致を必須とする
	if( (expected != 0 || ((execution != nullptr || strictContentLength) && declaredLength)) &&
	   receivedTotal != expected) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_HANDLE_EOF)) ;
	}

	// 空の応答本文は有効な取得結果として返さない
	if( receivedTotal == 0) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_INVALID_DATA)) ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief ResponseのETagを条件付きrequest用に取得する
 *
 * Cache最適化専用の任意値として扱い、取得失敗はrequest失敗にしない。CR/LF等は保存せずheader injectionを防止する
 *
 * @param[in] request 応答受信開始済みrequest handle
 * @param[in] transport Handleを生成したI/O表。本呼出し中だけ借用する
 * @return 512文字以内のvisible ASCII ETag。欠落または不正時は空
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring queryEtag( const HINTERNET			  request,
									 const OfficialHttpTransport &transport = NATIVE_HTTP_TRANSPORT)
{
	DWORD bytes{} ;	// ETag文字列に必要なUTF-16 byte数
	transport.queryHeaders( request, WINHTTP_QUERY_ETAG, WINHTTP_HEADER_NAME_BY_INDEX,
						   WINHTTP_NO_OUTPUT_BUFFER, &bytes, WINHTTP_NO_HEADER_INDEX) ;
	// ETag の長さ照会失敗と上限超過では条件付き取得情報を返さない
	if( GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes < sizeof( wchar_t) ||
	   bytes > (MAXIMUM_ETAG_CHARACTERS + 1U) * sizeof( wchar_t)) {
		return {} ;
	}

	std::wstring etag( bytes / sizeof( wchar_t), L'\0') ;	// Header受信buffer
	// ETag 本体を取得できなければ空値を返して再利用しない
	if( transport.queryHeaders( request, WINHTTP_QUERY_ETAG, WINHTTP_HEADER_NAME_BY_INDEX,
							  etag.data(), &bytes, WINHTTP_NO_HEADER_INDEX) == FALSE) {
		return {} ;
	}

	etag.resize( bytes / sizeof( wchar_t)) ;
	// ETag の末尾から API が付加した終端 NUL だけを除く
	while( !etag.empty() && etag.back() == L'\0') {
		etag.pop_back() ;
	}

	const bool safe =	// 条件付きrequestへ再利用できるvisible ASCIIだけならtrue
		etag.size() <= MAXIMUM_ETAG_CHARACTERS &&
		std::all_of( etag.begin(), etag.end(),
					[]( const wchar_t character) { return character >= 0x20 && character <= 0x7e ; }) ;
	return safe ? etag : std::wstring{} ;
}

//------------------------------------------------------------------------------
/**
 * @brief UTF-8 bodyをNULなしUTF-16へ変換する
 *
 * GETとPOSTで同じBOM、encoding、NUL拒否境界を使用する
 *
 * @param[in] bytes 上限確認済みのresponse body
 * @param[out] text 成功時のUTF-16 text。失敗時は空
 * @return 厳密なUTF-8変換成功時は0、空または不正時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError decodeUtf8Body( const std::span<const std::byte> bytes, std::wstring &text)
{
	text.clear() ;
	std::size_t offset{} ;	// 任意UTF-8 BOMを除いた本文先頭byte位置
	// UTF-8 BOM がある本文では BOM を除いた内容を変換する
	if( bytes.size() >= 3U && bytes[0] == static_cast<std::byte>( 0xefU) &&
	   bytes[1] == static_cast<std::byte>( 0xbbU) && bytes[2] == static_cast<std::byte>( 0xbfU)) {
		offset = 3U ;
	}

	const std::size_t inputBytes = bytes.size() - offset ;	// UTF-8変換対象byte数
	// 空の本文と文字列変換 API の長さ上限を超える入力は拒否する
	if( inputBytes == 0U || inputBytes > static_cast<std::size_t>( std::numeric_limits<int>::max())) {
		return static_cast<NativeError>(
			HRESULT_FROM_WIN32( inputBytes == 0U ? ERROR_INVALID_DATA : ERROR_FILE_TOO_LARGE)) ;
	}

	// Win32 APIがbyte列をchar pointerとして要求する境界に限り型を読み替える
	const auto *const utf8 =
		reinterpret_cast<const char *>( bytes.data() + offset) ;	// 読み取り専用変換入力
	const int required =											// 厳密なUTF-8からUTF-16への変換に必要な文字数
		MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, utf8, static_cast<int>( inputBytes),
							nullptr, 0) ;
	// UTF-8 検証または出力文字数の照会に失敗した場合は中止する
	if( required <= 0) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	std::wstring decoded( static_cast<std::size_t>( required), L'\0') ;	// UTF-16変換先
	// 照会した文字数どおりに UTF-16 へ変換できなければ受理しない
	if( MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, utf8, static_cast<int>( inputBytes),
						   decoded.data(), required) != required) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 埋込み NUL を含む本文は後続 parser での切詰めを避けるため拒否する
	if( decoded.find( L'\0') != std::wstring::npos) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_INVALID_DATA)) ;
	}

	text = std::move( decoded) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式catalog本文をcacheとETag再検証付きで取得する
 * Fresh cacheはhash検証後に返す。Stale cacheはETagがある場合だけ条件付きrequestを行い、network失敗時は再利用しない。非cache modeでも全URL・
 * TLS・応答上限を同じ経路で検証する
 * @param[in] useCatalogCache falseならcacheを読み書きしない
 * @param[in] url 公式catalogの絶対HTTPS URL
 * @param[in] allowedHosts 公式host allowlist
 * @param[in] maximumRedirects 許可するredirect回数
 * @param[in] maximumBytes 応答body上限byte数
 * @param[in] progressCallback 受信進捗通知先
 * @param[out] content 成功時の空ではない本文
 * @param[out] originPolicyIndices 成功時のopaque origin経路
 * @param[out] observation 成功時に実利用したnetwork／cache経路とUTC
 * @param[in,out] execution 新modeの返却しない本文・送信予算。Nullは従来経路
 * @param[in] transport 同期HTTP処理中に借用する生成元I/O表
 * @param[in] cacheAccess Null以外ではcache処理を全て注入先へ委譲し、既定cacheと混用しない
 * @param[in] receiveTimeoutMilliseconds 通信が必要な場合に設定する最大受信待ち。正のmillisecond
 * @return 取得成功時は0、URL、HTTP、size失敗時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError fetchCatalogResource(
	const bool useCatalogCache, const std::wstring_view url,
	const std::span<const std::wstring_view> allowedHosts, const std::uint32_t maximumRedirects,
	const std::uint64_t maximumBytes, const HttpDownloadProgressCallback &progressCallback,
	std::vector<std::byte> &content, std::vector<std::uint32_t> &originPolicyIndices,
	OfficialHttpAcquisitionObservation &observation,
	MetadataSearchExecutionContext	   *execution	= nullptr,
	const OfficialHttpTransport		   &transport	= NATIVE_HTTP_TRANSPORT,
	const OfficialHttpCacheAccess	   *cacheAccess = nullptr,
	const int receiveTimeoutMilliseconds = static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS))
{
	content.clear() ;
	originPolicyIndices.clear() ;
	observation = {} ;
	// Redirect 上限、取得上限、必須進捗 callback が不正なら取得を開始しない
	if( maximumRedirects > MAXIMUM_REDIRECTS || maximumBytes == 0 || !progressCallback) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	ParsedUrl		  parsed ;													// Networkまたはcache使用前に検証するURL component
	const NativeError parseError = parseHttpsUrl( url, allowedHosts, parsed) ;	// URL検証結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( parseError != 0) {
		return parseError ;
	}

	originPolicyIndices.push_back( parsed.originPolicyIndex) ;

	OfficialCatalogCache cache ;		// ProgramData内の管理者保護catalog cache
	CatalogCacheEntry	 cached ;		// Cache照会結果
	const NativeError	 cacheError =	// Cacheは可用性最適化でありnetworkの代替正本ではない
		   useCatalogCache
			   ? (cacheAccess != nullptr
					  ? cacheAccess->load( url, maximumBytes, CATALOG_MAXIMUM_AGE_SECONDS, cached)
					  : cache.load( url, maximumBytes, CATALOG_MAXIMUM_AGE_SECONDS, cached))
			   : 0 ;
	// 新modeは破損cacheから自動でnetworkを再取得しない
	if( execution != nullptr &&
	   (cacheError != 0 || cached.state == CatalogCacheState::INVALIDATED)) {
		return cacheError != 0 ? cacheError
							   : static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_INVALID_DATA)) ;
	}

	// 有効期間内の cache が正常に読めた場合だけ、その本文を取得結果に使う
	if( cacheError == 0 && cached.state == CatalogCacheState::FRESH) {
		const auto budgetError =
			// Cache本文の消費
			chargeCachedMetadata( execution, cached.content.size()) ;
		// 取消しや予算停止したcache本文を成功として公開しない
		if( budgetError != 0) {
			return budgetError ;
		}

		progressCallback( cached.content.size(), cached.content.size()) ;
		content		= std::move( cached.content) ;
		observation = {.acquisition				  = MeasurementAcquisition::FRESH_CACHE,
					   .originValidatedUtcSeconds = cached.validatedUtcSeconds,
					   .cachePermitted			  = true} ;
		return 0 ;
	}

	const std::wstring conditionalEtag =	// Staleで検証済みETagがある場合だけ送信する値
		cacheError == 0 && cached.state == CatalogCacheState::STALE ? cached.etag : std::wstring{} ;

	InternetHandle	  session( nullptr) ;		// Requestと同じ期間保持するsession handle
	InternetHandle	  connection( nullptr) ;	// Requestと同じ期間保持するconnection handle
	InternetHandle	  request( nullptr) ;		// Response bodyを読み取るrequest handle
	DWORD			  status{} ;				// 許可済みHTTP response status
	const NativeError requestError =			// 条件付きまたは通常GETとredirect追跡結果
		openGetRequestFollowingRedirects( url, allowedHosts, maximumRedirects, conditionalEtag, {},
										 session, connection, request, status, originPolicyIndices,
										 execution, transport, false, nullptr, false, nullptr,
										 nullptr, {}, receiveTimeoutMilliseconds) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( requestError != 0) {
		return requestError ;
	}

	// Not Modified 応答では再検証対象の cache 本文を確認して再利用する
	if( status == HTTP_STATUS_NOT_MODIFIED) {
		// 対応する stale 本文がない 304 応答は正常な再検証として受理しない
		if( cached.state != CatalogCacheState::STALE || cached.content.empty()) {
			// Cache 使用が有効な場合だけ不整合な保存済み項目を破棄する
			if( useCatalogCache) {
				// 非cache試験では既存cacheを変更しない
				// 注入cacheと既定cacheを同じrunで混用しない
				if( cacheAccess != nullptr) {
					cacheAccess->discard( url) ;
				} else {
					cache.discard( url) ;
				}
			}

			return static_cast<NativeError>(
				HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
		}

		const auto budgetError =
			// 304でも本文は一回だけ
			chargeCachedMetadata( execution, cached.content.size()) ;
		// 304でも今回の本文予算に入らないcacheを成功へ変換しない
		if( budgetError != 0) {
			return budgetError ;
		}

		progressCallback( cached.content.size(), cached.content.size()) ;
		// 304はoriginによる再検証成功なので時刻を更新する。保存失敗でも今回本文は検証済みである
		static_cast<void>( cacheAccess != nullptr
							  ? cacheAccess->store( url, cached.content, conditionalEtag)
							  : cache.store( url, cached.content, conditionalEtag)) ;
		content		= std::move( cached.content) ;
		observation = {.acquisition				  = MeasurementAcquisition::REVALIDATED_CACHE,
					   .originValidatedUtcSeconds = currentUtcSeconds(),
					   .cachePermitted			  = true} ;
		return 0 ;
	}

	const std::wstring responseEtag = queryEtag( request.get(), transport) ;	// 任意のresponse ETag
	std::vector<std::byte> received ;											// 上限内で蓄積するnetwork response body
	const std::uint64_t	   expected =
		// Reserve用Content-Length
		queryContentLength( request.get(), transport) ;
	// 宣言長が取得上限と address 空間内に収まる場合だけ先行確保する
	if( expected <= maximumBytes && expected <= std::numeric_limits<std::size_t>::max()) {
		received.reserve( static_cast<std::size_t>( expected)) ;
	}

	// 応答bodyの有限受信結果。蓄積先参照は同期callback中だけ借用する
	const NativeError receiveError = consumeResponse(
		request.get(), maximumBytes,
		[&received]( const std::span<const std::byte> chunk) {
			received.insert( received.end(), chunk.begin(), chunk.end()) ;
			return static_cast<NativeError>( 0) ;
		},
		progressCallback, {}, execution, transport) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( receiveError != 0) {
		return receiveError ;
	}

	// 現行cache形式は最終origin経路を保持しないため、redirect済み本文は再利用しない
	if( useCatalogCache && originPolicyIndices.size() == 1U) {
		// Cache保存失敗は検証済みnetwork応答を失敗へ変えず、次回再取得で回復させる
		static_cast<void>( cacheAccess != nullptr ? cacheAccess->store( url, received, responseEtag)
												 : cache.store( url, received, responseEtag)) ;
	}

	content		= std::move( received) ;
	observation = networkObservation( useCatalogCache) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定form POSTで公式metadataを取得する
 *
 * POST応答をcacheせず、一つの検証済みoriginだけを記録する
 *
 * @param[in] url 固定metadata endpointの絶対HTTPS URL
 * @param[in] allowedHosts 完全一致の公式委譲host群
 * @param[in] formBody 検証するASCII form body
 * @param[in] maximumBytes 応答body上限byte数
 * @param[out] content 成功時の空でないresponse body
 * @param[out] originPolicyIndices 成功時のopaque origin経路
 * @param[out] observation 成功時のnetwork本文取得経路とUTC
 * @return HTTP 200の有限body取得時は0、失敗時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError fetchPostFormResource(
	const std::wstring_view url, const std::span<const std::wstring_view> allowedHosts,
	const std::string_view formBody, const std::uint64_t maximumBytes,
	std::vector<std::byte> &content, std::vector<std::uint32_t> &originPolicyIndices,
	OfficialHttpAcquisitionObservation &observation)
{
	content.clear() ;
	originPolicyIndices.clear() ;
	observation = {} ;
	// 不正上限またはbodyでは接続しない
	if( maximumBytes == 0U || !isValidFormBody( formBody)) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	ParsedUrl		  parsed ;													// 接続前に検証する固定POST endpoint component
	const NativeError parseError = parseHttpsUrl( url, allowedHosts, parsed) ;	// URL検証結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( parseError != 0) {
		return parseError ;
	}

	originPolicyIndices.push_back( parsed.originPolicyIndex) ;
	InternetHandle	  session( nullptr) ;		// Requestと同じ期間保持するsession handle
	InternetHandle	  connection( nullptr) ;	// Requestと同じ期間保持するconnection handle
	InternetHandle	  request( nullptr) ;		// Response bodyを読み取るrequest handle
	const NativeError requestError =
		// POST受信結果
		openPostFormRequest( parsed, formBody, session, connection, request) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( requestError != 0) {
		return requestError ;
	}

	std::vector<std::byte> received ;										// 上限内で蓄積するPOST response body
	const std::uint64_t	   expected = queryContentLength( request.get()) ;	// Reserve用Content-Length
	// POST 応答の宣言長が許可範囲内の場合だけ buffer を先行確保する
	if( expected <= maximumBytes && expected <= std::numeric_limits<std::size_t>::max()) {
		received.reserve( static_cast<std::size_t>( expected)) ;
	}

	const NativeError receiveError = consumeResponse(
		request.get(), maximumBytes,
		[&received]( const std::span<const std::byte> chunk) {
			received.insert( received.end(), chunk.begin(), chunk.end()) ;
			return static_cast<NativeError>( 0) ;
		},
		[]( const std::uint64_t, const std::uint64_t) {}, {}) ;	// 有限body取得結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( receiveError != 0) {
		return receiveError ;
	}

	content		= std::move( received) ;
	observation = networkObservation( false) ;
	return 0 ;
}

/** @brief 新modeだけの所有handleとAPI前後の制御です。旧RAIIは変更しません */
class ControlledCollectorRequest final {
public:
	/**
	 * @brief 同期worker内で依存を借用します
	 * @param[in] api 完全なWinHTTP依存表
	 * @param[in,out] control 同じworkerの制御
	 */
	ControlledCollectorRequest( const OfficialHttpTransport	&api,
							   OfficialCollectorHttpControl &control)
		: api_( api), control_( control)
	{
	}
	/**
	 * @brief 例外時も所有者threadで残handleを解放します
	 */
	~ControlledCollectorRequest()
	{
		close() ;
	}
	/**
	 * @brief 所有状態の複製をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	ControlledCollectorRequest( const ControlledCollectorRequest &) = delete ;
	/**
	 * @brief 所有状態の複製をコンパイル時に禁止します
	 * @note 引数の参照先を借用・変更せず、実行可能な関数本体はありません
	 */
	ControlledCollectorRequest &operator=( const ControlledCollectorRequest &) = delete ;
	/**
	 * @brief 公式検証済みcomponentへ一度だけGETを送ります
	 * @param[in] parsed 共通parserで検証済みURL
	 * @param[in] tag 検証済み条件付きETag
	 * @return 応答受信開始に成功した場合true
	 */
	bool						open( const ParsedUrl &parsed, std::wstring_view tag)
	{
		// Handleを作る前にも停止と期限を検査する
		if( !checkpoint( CollectorIoStage::OPEN)) {
			return false ;
		}

		session_			  = api_.open( HTTP_USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
										  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0) ;
		const DWORD openError = session_ == nullptr ? GetLastError() : 0U ;	// API直後の原値
		// Session失敗ではconnectionを作らない
		if( session_ == nullptr) {
			nativeFailure( openError, CollectorIoStage::OPEN) ;
			return false ;
		}

		control_.setNativeReleased( false) ;
		// 接続前にsessionの全phaseを有限化する
		if( !ready( session_, CollectorIoStage::OPEN)) {
			return false ;
		}

		connection_				 = api_.connect( session_, parsed.host.c_str(), parsed.port, 0) ;
		const DWORD connectError = connection_ == nullptr ? GetLastError() : 0U ;	// 原接続error
		// 取得したsessionだけを後始末する
		if( connection_ == nullptr) {
			nativeFailure( connectError, CollectorIoStage::OPEN) ;
			return false ;
		}

		// Request作成前に同期API復帰中の停止を確認する
		if( !ready( session_, CollectorIoStage::OPEN)) {
			return false ;
		}

		request_ =
			api_.openRequest( connection_, L"GET", parsed.pathQuery.c_str(), nullptr,
							 WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) ;
		const DWORD requestError = request_ == nullptr ? GetLastError() : 0U ;	// 原生成error
		// Null handleでoption設定しない
		if( request_ == nullptr) {
			nativeFailure( requestError, CollectorIoStage::OPEN) ;
			return false ;
		}

		DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_NEVER ;		// 自動追跡0
		DWORD logon	   = WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH ;	// 自動資格情報禁止
		DWORD disabled = WINHTTP_DISABLE_COOKIES ;					// Cookieの送受信禁止
		// 設定失敗を条件緩和へ読み替えない。各呼出しに期限確認を行う
		if( !option( WINHTTP_OPTION_REDIRECT_POLICY, redirect) ||
		   !option( WINHTTP_OPTION_AUTOLOGON_POLICY, logon) ||
		   !option( WINHTTP_OPTION_DISABLE_FEATURE, disabled) ||
		   !header( L"Cache-Control: no-cache\r\n") ||
		   !header(
			   L"Accept: application/json, application/xml, text/xml, application/octet-stream, */*\r\n")) {
			return false ;
		}

		// 条件付きheaderは共通validatorに合格した場合だけ設定する
		if( !tag.empty() && !header( L"If-None-Match: " + std::wstring( tag) + L"\r\n",
								   WINHTTP_ADDREQ_FLAG_ADD_IF_NEW)) {
			return false ;
		}

		// Timeout設定はSEND確定より先に行う。SEND開始を二度宣言しない
		if( !ready( request_, CollectorIoStage::OPEN) ||
		   control_.begin( CollectorIoStage::SEND, SEND_TIMEOUT_MILLISECONDS) == 0U ||
		   !control_.noteSendCall()) {
			return false ;
		}

		const BOOL sent =
			api_.sendRequest( request_, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0,
							 0, 0) ;							// 明示送信はこの一箇所・最大一回
		const DWORD sendError = sent ? 0U : GetLastError() ;	// 直後の原値
		// ERROR_WINHTTP_RESEND_REQUEST等も再送しない
		if( !sent) {
			nativeFailure( sendError, CollectorIoStage::SEND, true) ;
			return false ;
		}

		// 送信復帰後の停止を応答待機へ進む前に受理する
		if( !ready( request_, CollectorIoStage::RECEIVE)) {
			return false ;
		}

		const BOOL	received	 = api_.receiveResponse( request_, nullptr) ;	// 同期応答待機
		const DWORD receiveError = received ? 0U : GetLastError() ;				// 他API前の原値
		// 応答待機失敗時は本文全量を未知として扱う
		if( !received) {
			nativeFailure( receiveError, CollectorIoStage::RECEIVE, true) ;
			return false ;
		}

		return checkpoint( CollectorIoStage::HEADERS) ;
	}
	/**
	 * @brief Statusまたは有限文字列headerを同じ制御で照会します
	 * @param[in] query WinHTTPの固定query値
	 * @param[out] buffer 借用buffer。長さprobeではnull
	 * @param[in,out] bytes Buffer容量と実長
	 * @param[in,out] index 同名header位置。Statusではnull
	 * @return API成否。期待される欠損・容量照会は終端にしません
	 */
	BOOL queryHeader( DWORD query, void *buffer, DWORD *bytes, DWORD *index)
	{
		// Header APIにも正数の残期限を設定する
		if( !ready( request_, CollectorIoStage::HEADERS)) {
			SetLastError( ERROR_OPERATION_ABORTED) ;
			return FALSE ;
		}

		const BOOL	success = api_.queryHeaders( request_, query, WINHTTP_HEADER_NAME_BY_INDEX,
												buffer, bytes, index) ;	// Header照会
		const DWORD error	= success ? 0U : GetLastError() ;			// 期待errorも先に保存
		// 長さprobeだけに二種類の非終端errorを許す。Status・実値読取りの失敗は原値を残す
		const bool	expectedProbe =
			buffer == nullptr && (query & WINHTTP_QUERY_FLAG_NUMBER) == 0U &&
			(error == ERROR_INSUFFICIENT_BUFFER || error == ERROR_WINHTTP_HEADER_NOT_FOUND) ;
		// 本照会失敗をheader欠損へ変えて成功させない
		if( !success && !expectedProbe) {
			nativeFailure( error, CollectorIoStage::HEADERS) ;
		}

		// 途中取消しで読み取れたheaderを有効根拠にしない
		const bool running = checkpoint( CollectorIoStage::HEADERS) ;	// 同期復帰後の再確認
		SetLastError( error) ;
		return running ? success : FALSE ;
	}
	/**
	 * @brief 残予算を超えない要求で本文を厳密に受信します
	 * @param[in] maximum 予約に結合した本文上限
	 * @param[in] expected 厳密Content-Length。ない場合はnull
	 * @param[out] bytes 成功readだけのraw byte列
	 * @return 完全な本文の場合true。上限外probeはしません
	 */
	bool body( std::uint64_t maximum, std::optional<std::uint64_t> expected,
			  std::vector<std::byte> &bytes)
	{
		std::vector<std::byte> buffer(
			READ_BUFFER_BYTES) ;	// 同じ有限容量をゼロ初期化し、呼出し中だけ所有する
		// 全体期限を毎回確認し、EOFまたは厳密長まで反復する
		for( ;;) {
			// 正当な長さによる区切りが成立すれば追加probeは不要
			if( expected && bytes.size() == *expected) {
				return true ;
			}

			// Queryは残0でも超過／未確認を区別するため一度だけ行う
			if( !ready( request_, CollectorIoStage::QUERY)) {
				return false ;
			}

			DWORD		available{} ;												// APIが返す現在の本文可用量
			const BOOL	queried	   = api_.queryAvailable( request_, &available) ;	// 同期query
			const DWORD queryError = queried ? 0U : GetLastError() ;				// 原値を先に保存
			// Query失敗は既知下限を残して全量を未知へ変更する
			if( !queried) {
				nativeFailure( queryError, CollectorIoStage::QUERY, true) ;
				return false ;
			}

			// Query0をここでEOF扱いにしない
			if( !checkpoint( CollectorIoStage::QUERY)) {
				return false ;
			}

			const auto remaining = maximum - bytes.size() ;	// 計数済み受信を引いた上限
			// 上限外の一byte読取りを行わず、超過と未確認を区別する
			if( remaining == 0U) {
				reject( available != 0U ? CollectorIoCause::BODY_LIMIT
									   : CollectorIoCause::BODY_INCOMPLETE,
					   available != 0U ? ERROR_FILE_TOO_LARGE : ERROR_HANDLE_EOF,
					   CollectorIoStage::QUERY) ;
				return false ;
			}

			// WinHTTPの本文区切りと異なる可用量は曖昧な長さとして拒否する
			if( expected && available > *expected - bytes.size()) {
				reject( CollectorIoCause::BODY_INCOMPLETE, ERROR_INVALID_DATA,
					   CollectorIoStage::QUERY) ;
				return false ;
			}

			const DWORD requested = static_cast<DWORD>( std::min<std::uint64_t>(
				std::min<DWORD>( available == 0U ? READ_BUFFER_BYTES : available, READ_BUFFER_BYTES),
				remaining)) ;	// 正数かつ残予算以下
			// 読取り直前にも残期限を反映する
			if( !ready( request_, CollectorIoStage::READ)) {
				return false ;
			}

			DWORD		count{} ;	// 成功APIの実受信量
			// 成功readの計数より前に保持するAPI成否
			const BOOL	read	  = api_.readData( request_, buffer.data(), requested, &count) ;
			const DWORD readError = read ? 0U : GetLastError() ;	// 他APIより先の保存
			// 失敗readの出力countを成功受信量へ合算しない
			if( !read) {
				nativeFailure( readError, CollectorIoStage::READ, true) ;
				return false ;
			}

			// 成功readは取消し・consumerより先に計数する
			if( !control_.noteRead( requested, count) || !checkpoint( CollectorIoStage::READ)) {
				return false ;
			}

			// 正数要求に対する成功0だけをEOFとする
			if( expected && count > *expected - bytes.size()) {
				reject( CollectorIoCause::BODY_INCOMPLETE, ERROR_INVALID_DATA,
					   CollectorIoStage::READ) ;
				return false ;
			}

			// 正数要求の成功0だけを本文の終端根拠にする
			if( count == 0U) {
				// 明示長より短い本文を正常終端にしない
				if( expected && bytes.size() != *expected) {
					reject( CollectorIoCause::BODY_INCOMPLETE, ERROR_HANDLE_EOF,
						   CollectorIoStage::READ) ;
					return false ;
				}

				return true ;
			}

			bytes.insert( bytes.end(), buffer.begin(), buffer.begin() + count) ;
		}
	}
	/**
	 * @brief 全handleを一回ずつ所有者が解放します。繰返し呼出しは何もしません
	 */
	void close()
	{
		bool released = control_.snapshot().nativeReleased ;	// DNS解放失敗を覆さない
		// 所有handleがあれば全解放の結果をここで観測する
		if( request_ != nullptr || connection_ != nullptr || session_ != nullptr) {
			released = true ;
		}

		// Requestからsessionへ親子順に一度だけ閉じる
		for( auto *slot : {&request_, &connection_, &session_}) {
			HINTERNET handle = std::exchange( *slot, nullptr) ;	// 再解放を禁止する所有権移動
			// 未生成handleをAPIへ渡さない
			if( handle == nullptr) {
				continue ;
			}

			const BOOL	closed = api_.closeHandle( handle) ;	// 同じ生成元APIで所有者解放
			const DWORD error  = closed ? 0U : GetLastError() ;	// Close後の原値
			// 解放失敗を正常完了へ変換しない。追加retryもしない
			if( !closed) {
				released = false ;
				control_.fail(
					CollectorIoCause::SETUP,
					{CollectorIoErrorDomain::WIN32_ERROR, error, CollectorIoStage::CLEANUP}, false) ;
			}
		}

		control_.setNativeReleased( released) ;
	}
	/**
	 * @brief Native errorでない有限拒否理由を設定します
	 * @param[in] cause 終端原因
	 * @param[in] code 固定分類code
	 * @param[in] stage 検出段階
	 */
	void reject( CollectorIoCause cause, DWORD code, CollectorIoStage stage)
	{
		control_.fail( cause, {CollectorIoErrorDomain::PARSER, code, stage}, false) ;
	}

private:
	/**
	 * @brief 停止・二clockを確認します
	 * @param[in] stage API境界
	 * @return 続行可能ならtrue
	 */
	bool checkpoint( CollectorIoStage stage)
	{
		return control_.begin( stage, RECEIVE_TIMEOUT_MILLISECONDS) != 0U ;
	}
	/**
	 * @brief 残時間を全phaseへclampします
	 * @param[in] handle Sessionまたはrequest
	 * @param[in] stage 次API段階
	 * @return 正数timeout設定・後検査が成功した場合true
	 */
	bool ready( HINTERNET handle, CollectorIoStage stage)
	{
		const auto remaining = control_.begin( stage, RECEIVE_TIMEOUT_MILLISECONDS) ;	// 残ms
		// 0 timeoutをOSへ渡さない
		if( remaining == 0U) {
			return false ;
		}

		// 後続APIで元errorを失わないための成否
		const BOOL success = api_.setTimeouts(
			handle, static_cast<int>( std::min<DWORD>( remaining, RESOLVE_TIMEOUT_MILLISECONDS)),
			static_cast<int>( std::min<DWORD>( remaining, CONNECT_TIMEOUT_MILLISECONDS)),
			static_cast<int>( std::min<DWORD>( remaining, SEND_TIMEOUT_MILLISECONDS)),
			static_cast<int>( std::min<DWORD>( remaining, RECEIVE_TIMEOUT_MILLISECONDS))) ;
		const DWORD error = success ? 0U : GetLastError() ;	// 設定失敗の原値
		// Timeout設定失敗では対象APIを呼ばない
		if( !success) {
			nativeFailure( error, stage) ;
			return false ;
		}

		return checkpoint( stage) ;
	}
	/**
	 * @brief 固定DWORD optionを設定します
	 * @param[in] optionId 固定option番号
	 * @param[in] value 設定する値
	 * @return 設定できた場合true
	 */
	bool option( DWORD optionId, DWORD value)
	{
		// Option設定も前後で停止を確認する
		if( !ready( request_, CollectorIoStage::OPEN)) {
			return false ;
		}

		// 後続APIで元errorを失わないための成否
		const BOOL	success = api_.setOption( request_, optionId, &value, sizeof( value)) ;
		const DWORD error	= success ? 0U : GetLastError() ;	// 設定の原値
		// 失敗したoptionを省略して通信を続けない
		if( !success) {
			nativeFailure( error, CollectorIoStage::OPEN) ;
			return false ;
		}

		return checkpoint( CollectorIoStage::OPEN) ;
	}
	/**
	 * @brief 固定headerを設定します
	 * @param[in] value 検証済みASCII header
	 * @param[in] flags 固定追加方式
	 * @return 設定成功ならtrue
	 */
	bool header( std::wstring_view value,
				DWORD			  flags = WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)
	{
		// Header追加前の有限待機と停止確認
		if( !ready( request_, CollectorIoStage::OPEN)) {
			return false ;
		}

		// 後続APIで元errorを失わないための成否
		const BOOL success =
			api_.addHeaders( request_, value.data(), static_cast<DWORD>( value.size()), flags) ;
		const DWORD error = success ? 0U : GetLastError() ;	// 元code
		// 設定失敗で異なるrequestを送らない
		if( !success) {
			nativeFailure( error, CollectorIoStage::OPEN) ;
			return false ;
		}

		return checkpoint( CollectorIoStage::OPEN) ;
	}
	/**
	 * @brief API原値を分類と副診断に保持します
	 * @param[in] error 直後のGetLastError
	 * @param[in] stage 失敗API段階
	 * @param[in] unknown 本文全量が未知ならtrue
	 */
	void nativeFailure( DWORD error, CollectorIoStage stage, bool unknown = false)
	{
		control_.fail( CollectorIoCause::HTTP, {CollectorIoErrorDomain::WIN32_ERROR, error, stage},
					  unknown) ;
	}
	/// 同scope中だけ借用する完全API表
	const OfficialHttpTransport	 &api_ ;
	/// 同scope中だけ借用する台帳非依存interface
	OfficialCollectorHttpControl &control_ ;
	/// 所有session。Nullは未生成または解放済み
	HINTERNET					  session_{} ;
	/// 所有connection
	HINTERNET					  connection_{} ;
	/// 所有request
	HINTERNET					  request_{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 重複を含む有限headerを結合し、欠損と読取り失敗を区別します
 * @param[in] request 旧callerの所有外handle。Controlled使用時はnullを許します
 * @param[in] query 固定WinHTTP query値
 * @param[in] transport Handleを生成した完全I/O表
 * @param[out] present 非nullならheader存在を返します
 * @param[in,out] controlled 新modeの制御。Nullは旧callerと同じ照会です
 * @param[in] requireSingle 同名headerの複数行を拒否する場合trueです
 * @return 正常な有限文字列、欠損は空文字、不正または失敗はnullopt
 * @note 単独指定では同名headerが2件以上あればnulloptです
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<std::wstring> collectorHeader(
	const HINTERNET request, const DWORD query, const OfficialHttpTransport &transport,
	bool *present = nullptr, ControlledCollectorRequest *controlled = nullptr,
	const bool requireSingle = false)
{
	// 欠損と存在する空headerを呼出し元が区別できるようにする
	if( present != nullptr) {
		*present = false ;
	}

	std::wstring combined ;	// 最大2048文字のheader群
	DWORD		 index{} ;	// WinHTTPが更新する同名header位置
	// 重複headerも有限件数ですべて検証する
	for( unsigned count = 0U; count < 8U; ++count) {
		DWORD probeIndex = index ;	// 長さ照会で元位置を消費しない
		DWORD bytes{} ;				// 終端を含むbyte長
		// 新modeだけ各APIへ期限と原errorの制御を通す。旧callerの照会は不変
		if( controlled != nullptr) {
			controlled->queryHeader( query, nullptr, &bytes, &probeIndex) ;
		} else {
			transport.queryHeaders( request, query, WINHTTP_HEADER_NAME_BY_INDEX, nullptr, &bytes,
								   &probeIndex) ;
		}

		const DWORD error = GetLastError() ;	// 長さ照会の元診断
		// 欠損は空、または全同名header読取り完了を意味する
		if( error == ERROR_WINHTTP_HEADER_NOT_FOUND) {
			return combined ;
		}

		// 単独値の用途では複数行を連結して一つの値を合成しません
		if( requireSingle && count != 0U) {
			return std::nullopt ;
		}

		// 不正長や不明な応答を再検証へ使用しない
		if( error != ERROR_INSUFFICIENT_BUFFER || bytes < 2U || bytes > 4098U || bytes % 2U != 0U) {
			return std::nullopt ;
		}

		std::wstring value( bytes / sizeof( wchar_t), L'\0') ;	// 有限受信buffer
		const DWORD	 before = index ;							// 前進しないI/Oを拒否する
		// 本照会は次の同名header位置へ進める
		if( !(controlled != nullptr
				 ? controlled->queryHeader( query, value.data(), &bytes, &index)
				 : transport.queryHeaders( request, query, WINHTTP_HEADER_NAME_BY_INDEX,
										  value.data(), &bytes, &index)) ||
		   index <= before || bytes % 2U != 0U || bytes / 2U > value.size()) {
			return std::nullopt ;
		}

		value.resize( bytes / 2U) ;
		// 本照会成功後だけ存在を確定する
		if( present != nullptr) {
			*present = true ;
		}

		// APIが付けた末尾終端だけを除く
		if( !value.empty() && value.back() == L'\0') {
			value.pop_back() ;
		}

		// 改行・埋込みNUL等を許可しない
		if( std::any_of( value.begin(), value.end(),
					   []( wchar_t c) { return c < 0x20 || c > 0x7e ; })) {
			return std::nullopt ;
		}

		// 複数行を一つのlistとして扱う
		if( count != 0U) {
			combined += L"," ;
		}

		combined += value ;
		// 合計上限を超えた応答は条件付き再利用しない
		if( combined.size() > 2048U) {
			return std::nullopt ;
		}
	}

	return std::nullopt ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式配布の301と単独の元Locationを指定先に照合する
 * @param[in] request 元配布先の応答を保持する借用handle
 * @param[in] status 同じ応答のHTTP status
 * @param[in] destination 元配布と照合済みの正規HTTPS別originにある完全転送先
 * @param[in] transport 同じhandleの完全なI/O表
 * @param[in] observedWait 同じ応答で観測済みの待機です。nullの場合だけ応答から読み取ります
 * @return 単独の一致したLocationがあり未到来の待機や要確認がなければ0、それ以外はHRESULT
 */
//------------------------------------------------------------------------------
NativeError verifyExactPayloadRedirect( const HINTERNET request, const DWORD status,
									   const std::wstring_view			  destination,
									   const OfficialHttpTransport		 &transport,
									   const CollectorRedirectWait *const observedWait)
{
	// HTTPの元失敗を前段へ伝え、直接200や異なる転送方式は取得を保留する
	if( status != HTTP_STATUS_MOVED) {
		const auto statusError =
			// 元HTTP状態の拒否理由
			validateOfficialHttpResponseStatus( status, false, false) ;
		return statusError != 0 ? statusError : nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
	}

	// 元応答に結び付いた待機の観測を優先する
	const auto retry =
		observedWait != nullptr ? *observedWait : readCollectorRedirectWait( request, transport) ;
	// 元待機を無視した送信と、不明な待機応答からの送信を許さない
	if( retry.seconds != 0U || retry.needsReview) {
		return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
	}

	const auto location = collectorHeader( request, WINHTTP_QUERY_LOCATION, transport, nullptr,
										  nullptr, true) ;	// 応答に含まれる単独のLocationだけです
	// 同じ公式起点へ結合済みの指定先だけを許します
	return location && *location == destination
			   ? 0
			   : nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 秘密を保存せずRetry-Afterを有限の秒数またはUTCへ変換します
 * @param[in] request HTTP 301／429／503の応答handle
 * @param[in] transport 同じhandleを所有するI/O
 * @param[out] observation 形式不明は要確認、欠損は追加指定なし
 * @param[in,out] controlled 新modeだけの所有request制御。Nullは旧callerです
 * @param[in] headerUtcMillis 新modeの元header観測UTC。旧callerでは使用しません
 * @param[out] absoluteMillis 新modeの待機期限。欠損・不正では更新しません。Nullは旧callerです
 */
//------------------------------------------------------------------------------
void collectorRetryAfter( HINTERNET request, const OfficialHttpTransport &transport,
						 CollectorHttpObservation	  &observation,
						 ControlledCollectorRequest	  *controlled	   = nullptr,
						 std::uint64_t				   headerUtcMillis = 0U,
						 std::optional<std::uint64_t> *absoluteMillis  = nullptr)
{
	bool	   present{} ;	// 空値を欠損と区別する存在flag
	const auto header =
		// 日付の一部を別のheaderから連結して一つの待機指定を作りません
		collectorHeader( request, WINHTTP_QUERY_RETRY_AFTER, transport, &present, controlled, true) ;
	// 読取り不能を待機なしへ変換しない
	if( !header) {
		observation.retryAfterNeedsReview = true ;
		return ;
	}

	// 欠損時はcollectorの日次間隔に従う
	if( !present) {
		return ;
	}

	const auto		   first = header->find_first_not_of( L' ') ;	// OWS開始
	const auto		   last	 = header->find_last_not_of( L' ') ;	// OWS終端
	const std::wstring value = first == std::wstring::npos
								   ? L""
								   : header->substr( first, last - first + 1U) ;	// 解析用非保存値
	// 有限のdelay-secondsを桁ごとに検証する
	if( !value.empty() &&
	   std::all_of( value.begin(), value.end(), []( wchar_t c) { return c >= L'0' && c <= L'9' ; })) {
		std::uint64_t delay{} ;	// 最大30日の待機秒数
		// 乗算前に上限を確認してoverflowと短縮を防ぐ
		for( const wchar_t c : value) {
			const auto digit = static_cast<std::uint64_t>( c - L'0') ;	// 一桁
			// 過大指定は自動解除しない
			if( delay > (2592000U - digit) / 10U) {
				observation.retryAfterNeedsReview = true ;
				return ;
			}

			delay = delay * 10U + digit ;
		}

		observation.retryAfterDelaySeconds = delay ;
		// 新modeだけは明示0秒も含め元millisecondへ一回結合する
		if( absoluteMillis != nullptr) {
			*absoluteMillis = headerUtcMillis + delay * 1000U ;
		}

		return ;
	}

	SYSTEMTIME date{} ;										// HTTP日付のUTC暦日
	FILETIME   file{} ;										// 正しい暦日の整数時刻
	wchar_t	   canonical[WINHTTP_TIME_FORMAT_BUFSIZE]{} ;	// IMF-fixdate再構築
	// 部分parse、旧形式、余分なfield、曜日不一致を要確認へ送る
	if( value.size() != 29U || !WinHttpTimeToSystemTime( value.c_str(), &date) ||
	   !SystemTimeToFileTime( &date, &file) || !FileTimeToSystemTime( &file, &date) ||
	   !WinHttpTimeFromSystemTime( &date, canonical) || value != canonical) {
		observation.retryAfterNeedsReview = true ;
		return ;
	}

	const std::uint64_t ticks =
		(static_cast<std::uint64_t>( file.dwHighDateTime) << 32U) | file.dwLowDateTime ;	// 100ns UTC
	constexpr std::uint64_t epoch = 116444736000000000ULL ;									// Unix epoch差分
	// Epoch以前はすでに過ぎた指定として日次間隔だけを要求する
	observation.retryAfterUtcSeconds = ticks <= epoch ? 0U : (ticks - epoch) / 10000000U ;
	// HTTP-dateのUTCは秒境界であり、元指定をmillisecondへ変換する
	if( absoluteMillis != nullptr) {
		*absoluteMillis = observation.retryAfterUtcSeconds * 1000U ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 固定requestと同じ表現だけを再検証可能にします
 * @param[in] request 旧callerの所有外handle。Controlled使用時はnullを許します
 * @param[in] transport 同じhandleの完全I/O表
 * @param[in,out] controlled 新modeの所有request制御。Nullは旧callerです
 * @return Cache-ControlとVaryが固定表現を許す場合true
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool collectorAllowsRevalidation( const HINTERNET				request,
											   const OfficialHttpTransport &transport,
											   ControlledCollectorRequest  *controlled = nullptr)
{
	const auto vary = collectorHeader( request, WINHTTP_QUERY_VARY, transport, nullptr,
									  controlled) ;	// 表現選択header
	const auto cache =
		// 保存制限
		collectorHeader( request, WINHTTP_QUERY_CACHE_CONTROL, transport, nullptr, controlled) ;
	// Header確認不能は無条件200取得へ限定する
	if( !vary || !cache) {
		return false ;
	}

	std::wstring lowerCache = *cache ;	// ASCII小文字化したpolicy
	std::transform( lowerCache.begin(), lowerCache.end(), lowerCache.begin(), []( wchar_t c) {
		return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>( c + L'a' - L'A') : c ;
	}) ;
	// 保守的に部分一致でも条件付き保存を止める
	if( lowerCache.find( L"no-store") != std::wstring::npos ||
	   lowerCache.find( L"private") != std::wstring::npos) {
		return false ;
	}

	std::size_t offset{} ;	// Vary listの現在位置
	// 既定headerだけなら次回も表現選択条件が同じ
	while( offset < vary->size()) {
		const auto	 end = vary->find( L',', offset) ;	// 今回のlist区切り
		std::wstring token =
			// 一要素
			vary->substr( offset, end == std::wstring::npos ? end : end - offset) ;
		const auto first = token.find_first_not_of( L' ') ;	// 前の空白を除く
		const auto last	 = token.find_last_not_of( L' ') ;	// 後の空白を除く
		token = first == std::wstring::npos ? L"" : token.substr( first, last - first + 1U) ;
		std::transform( token.begin(), token.end(), token.begin(), []( wchar_t c) {
			return c >= L'A' && c <= L'Z' ? static_cast<wchar_t>( c + L'a' - L'A') : c ;
		}) ;
		// Cookieや未知の個人化条件を固定と推測しない
		if( token != L"accept" && token != L"accept-encoding" && token != L"accept-language" &&
		   token != L"user-agent" && token != L"host") {
			return false ;
		}

		// 最終要素で停止する
		if( end == std::wstring::npos) {
			break ;
		}

		offset = end + 1U ;
	}

	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元queryと最終ZIPの親ディレクトリに同じ公開ファイル識別子があるか確認します
 * @param[in] source 公式起点の解析済みpathとqueryを呼出し中だけ借用します
 * @param[in] destination 審査済み転送先の解析済みpathとqueryを呼出し中だけ借用します
 * @return 元の単一queryと完全一致する親識別子を持つ同じ配布の静的ZIPならtrueです
 * @note URLのhostと完全表記は呼出し元で確認します。通信と動的メモリ確保を行いません
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool validCollectorZipRedirectPaths( const std::wstring_view source,
												  const std::wstring_view destination) noexcept
{
	constexpr std::wstring_view tokens =
		L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-" ;	// 元queryの許可字句です
	constexpr std::wstring_view pathCharacters =
		L"/ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-" ;	// 静的パスの許可字句です
	// 代替表記やブラウザーの解決が関係しないパスだけを検査するlambdaは固定字句だけを借用します
	const auto plainPath = [pathCharacters]( const std::wstring_view path) {
		return path.size() > 1U && path.starts_with( L'/') &&
			   path.find_first_not_of( pathCharacters) == path.npos &&
			   path.find( L"//") == path.npos && path.find( L"/./") == path.npos &&
			   path.find( L"/../") == path.npos && !path.ends_with( L"/.") &&
			   !path.ends_with( L"/..") && !path.ends_with( L'/') ;
	} ;
	const auto question = source.find( L'?') ;	// 元URLの単一queryの境界です
	// 両URLを直接照合できる場合だけ、識別子の抽出へ進みます
	if( question == source.npos || !plainPath( source.substr( 0U, question)) ||
	   !plainPath( destination) || !destination.ends_with( L".zip")) {
		return false ;
	}

	const auto query = source.substr( question + 1U) ;	// 元queryの未分割範囲です
	const auto equal = query.find( L'=') ;				// キーと公開識別子の境界です
	// 空キーと複数指定から一つを選ばず、元識別子の表記を固定します
	if( equal == query.npos || equal == 0U || equal > 64U ||
	   query.substr( 0U, equal).find_first_not_of( tokens) != query.npos) {
		return false ;
	}

	const auto id	 = query.substr( equal + 1U) ;			// 元リンクの公開ファイル識別子です
	const auto slash = destination.find_last_of( L'/') ;	// ZIP basename直前の境界です
	// 元IDが最終パスで独立した親要素として存在できる形に限定します
	if( id.empty() || id.size() > 128U || id.find_first_not_of( tokens) != id.npos || slash == 0U ||
	   destination.size() - slash <= std::wstring_view{L"/.zip"}.size()) {
		return false ;
	}

	const auto parent	   = destination.substr( 0U, slash) ;	// 元ZIPを保持する最終ディレクトリです
	const auto parentSlash = parent.find_last_of( L'/') ;		// 直前の完全な親要素の境界です
	return parent.substr( parentSlash + 1U) == id ;
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 公式配布の301、429又は503の元Retry-Afterだけを非通信で読む
 * @param[in] response 同じ元応答を保持した借用requestです
 * @param[in] transport 応答のheaderと任意のUTC時計に使う完全I/O表です
 * @return 元UTC下限、残り待機の秒数と確認の要否です
 * @note Header本文やLocationを結果に保持しません。新しい送信は行いません
 */
//------------------------------------------------------------------------------
CollectorRedirectWait readCollectorRedirectWait( const HINTERNET				 response,
												const OfficialHttpTransport &transport)
{
	CollectorHttpObservation observation ;	// 他の収集GETと同じ原header文法を使用します
	collectorRetryAfter( response, transport, observation) ;
	CollectorRedirectWait wait{
		observation.retryAfterDelaySeconds, observation.retryAfterNeedsReview,
		observation.retryAfterUtcSeconds} ;	// 元の秒指定、確認要否と日時指定を保持します
	// 待機のある応答だけ同じ受信時点のUTCへ結びます
	if( observation.retryAfterUtcSeconds != 0U || wait.seconds != 0U) {
		const auto now =
			transport.utcNow ? transport.utcNow() : currentUtcSeconds() ;	// 同じ応答の観測時計です
		// 不明の時計や表現できない秒指定は、後続操作へ要確認を返します
		if( now == 0U || wait.seconds > (std::numeric_limits<std::uint64_t>::max)() - now) {
			wait.needsReview = true ;
		}
		// 日時指定は変換後の原UTCを保持し、時計から待機下限を作り直しません
		else if( observation.retryAfterUtcSeconds != 0U) {
			wait.seconds = wait.notBeforeUtcSeconds > now ? wait.notBeforeUtcSeconds - now : 0U ;
		} else {
			wait.notBeforeUtcSeconds = now + wait.seconds ;
		}
	}

	// 既存の定義収集と同じ七日超の要確認を適用する
	wait.needsReview = wait.needsReview || wait.seconds > 604800U ;
	return wait ;
}

//------------------------------------------------------------------------------
/**
 * @brief 収集台帳に保存できる有限ETag構文を検証します
 * @param[in] value 単一の引用符付きASCII tag。空と複数tagを拒否します
 * @return ADR 0212の文字集合と256文字上限を満たす場合true
 */
//------------------------------------------------------------------------------
bool isCollectorEntityTag( std::wstring_view value) noexcept
{
	// 有限ASCII subsetだけを永続化する
	if( value.size() > 256U) {
		return false ;
	}

	// 弱いvalidatorもIf-None-Matchの再確認に使用できる
	if( value.starts_with( L"W/")) {
		value.remove_prefix( 2U) ;
	}

	// 空のopaque値と不正なquoteを拒否する
	if( value.size() < 3U || value.front() != L'"' || value.back() != L'"') {
		return false ;
	}

	value.remove_prefix( 1U) ;
	value.remove_suffix( 1U) ;
	return std::all_of( value.begin(), value.end(), []( wchar_t c) {
		return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9') ||
			   c == L'.' || c == L'_' || c == L':' || c == L'-' ;
	}) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 収集専用の条件付きGETで200本文または304観測を返します
 * @param[in] url 組み込みsourceから再構築した公式起点
 * @param[in] resourceId 現sessionのlandingまたはmetadata用途
 * @param[in] maximumBytes 1～8 MiBの本文上限
 * @param[in] entityTag 空、または呼出側が保存射影へ再結合したETag
 * @param[out] text 200の厳密UTF-8本文。304・失敗は空です
 * @param[out] observation 数値HTTP状態と200の指紋。失敗でもstatusだけ保持します
 * @param[out] raw 非null時だけ200の原byteを返します。304・失敗時は空です。通常logへ渡しません
 * @return 成功0、拒否・通信失敗はHRESULT
 * @note 非cache・空ledgerのsession専用。304をsourceEvidenceへ追加しません
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCollectorMetadataForSource(
	const std::wstring_view url, const std::wstring_view resourceId,
	const std::uint64_t maximumBytes, const std::wstring_view entityTag, std::wstring &text,
	CollectorHttpObservation &observation, std::string *raw)
{
	text.clear() ;
	observation = {} ;
	// 明示出力も304・拒否では古い原本文を残しません
	if( raw != nullptr) {
		raw->clear() ;
	}

	// 既存cacheや他要求のevidenceを収集再検証へ混在させない
	if( useCatalogCache_ || metadataExecution_ != nullptr || !sourceEvidence_.empty() ||
	   maximumBytes == 0U || maximumBytes > 8U * 1024U * 1024U ||
	   (!entityTag.empty() && !isCollectorEntityTag( entityTag))) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	std::span<const std::wstring_view> hosts ;			// 登録済みsourceのhost集合
	std::uint32_t					   redirects{} ;	// 固定上限
	const NativeError				   sourceError =
		// Source検証
		resolveSourceHosts( resourceId, hosts, redirects) ;
	// Payload用途や未登録sessionには使えない
	if( sourceError != 0 ||
	   (!sourceResourceHasKind( resourceId, OfficialSourceResourceKind::LANDING_PAGE) &&
		!sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA))) {
		return sourceError != 0 ? sourceError : static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	const auto	  &transport = testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 固定I/O
	InternetHandle session( nullptr), connection( nullptr), request( nullptr) ;				// 今回専用handle
	DWORD		   status{} ;																// 元のHTTP状態
	std::vector<std::uint32_t> origins ;													// 有限redirect根拠
	const NativeError		   requestError = openGetRequestFollowingRedirects(
		 url, hosts, redirects, entityTag, {}, session, connection, request, status, origins,
		 nullptr, transport, true, nullptr, true) ;	// 応答開始
	observation.status = status >= 100U && status <= 599U ? status : 0U ;
	// HTTP失敗は同じ試行で再送しない
	if( requestError != 0) {
		// 失敗bodyを読み込まず待機指定だけを保持する
		if( request.valid() && (status == 429U || status == 503U)) {
			collectorRetryAfter( request.get(), transport, observation) ;
		}

		return requestError ;
	}

	const auto tag =
		// 全ETag header
		collectorHeader( request.get(), WINHTTP_QUERY_ETAG, transport) ;
	const bool reusable = origins.size() == 1U && tag && isCollectorEntityTag( *tag) &&
						  // 再確認可能な同じ表現
						  collectorAllowsRevalidation( request.get(), transport) ;
	// 304は本文・取得grantのevidenceを一切発行しない
	if( status == HTTP_STATUS_NOT_MODIFIED) {
		// 指定したvalidator以外への再確認成功を禁止する
		if( !reusable || entityTag.empty() || *tag != entityTag) {	// 指定したvalidatorとの完全一致
			return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
		}

		observation.entityTag = *tag ;
		return 0 ;
	}

	// 200以外にbody成功を与えない
	if( status != HTTP_STATUS_OK) {
		return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
	}

	std::vector<std::byte> received ;	// 上限内のraw本文。自己保存せず明示出力だけへ返す
	const NativeError	   bodyError = consumeResponse(
		 request.get(), maximumBytes,
		 [&received]( const std::span<const std::byte> chunk) {
			 received.insert( received.end(), chunk.begin(), chunk.end()) ;
			 return static_cast<NativeError>( 0) ;
		 },
		 []( std::uint64_t, std::uint64_t) {}, {}, nullptr, transport, true) ;	// 厳密な本文受信
	// 不完全本文はhashやevidenceへ進めない
	if( bodyError != 0) {
		return bodyError ;
	}

	std::wstring	  decoded ;												// 検証済みUTF-8の文字列
	const NativeError decodeError = decodeUtf8Body( received, decoded) ;	// 不正UTF-8拒否
	// NULや不正encodingをparserへ渡さない
	if( decodeError != 0) {
		return decodeError ;
	}

	std::wstring	  hash ;	// 原byteの指紋
	const NativeError hashError = computeCollectorMetadataSha256(
		std::string_view( reinterpret_cast<const char *>( received.data()), received.size()),
		hash) ;	// CNG計算
	// 本文根拠を確定する前にhashを得る
	if( hashError != 0) {
		return hashError ;
	}

	const NativeError evidenceError =
		// 実200証拠
		appendSourceEvidence( resourceId, origins, networkObservation( false)) ;
	// 完全なnetwork body以外には通常adapterの根拠を発行しない
	if( evidenceError != 0) {
		return evidenceError ;
	}

	observation.bodySha256 = std::move( hash) ;
	observation.entityTag  = reusable ? *tag : L"" ;
	// 文字列の再符号化ではなく、同じhash検証済み原byteだけを返します
	if( raw != nullptr) {
		// SDK byte bufferの非owning境界だけを文字byte viewとして借用します
		raw->assign( reinterpret_cast<const char *>( received.data()), received.size()) ;
	}

	text = std::move( decoded) ;
	return 0 ;
}

//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 永続permitを照合した開発用adapterだけが使う有限GETです
 * @param[in] url 共通builderから再構築した公式URL
 * @param[in] resourceId 現sessionのmetadata用途
 * @param[in] maximumBytes 予約済みの正数本文上限
 * @param[in] entityTag 空または厳密な単一validator
 * @param[in,out] control 同期workerのclaim済み制御。最終finishは行いません
 * @param[in] dnsApi 欠損を許さない有限DNS依存
 * @param[out] text 成功時だけ厳密UTF-8復号した本文。304・失敗は空
 * @param[out] observation status／待機は失敗時も保持。本文hashは200成功時だけ
 * @return 有限受信・decode／hash・所有者解放成功0、拒否HRESULT
 * @note Grant・通常取得根拠・OBSERVEDを発行せず、redirect・再送も行いません
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getControlledCollectorMetadataForSource(
	std::wstring_view url, std::wstring_view resourceId, std::uint64_t maximumBytes,
	std::wstring_view entityTag, OfficialCollectorHttpControl &control,
	const OfficialCollectorDnsApi &dnsApi, std::wstring &text,
	CollectorControlledHttpObservation &observation)
{
	text.clear() ;
	observation		 = {} ;
	const auto	&api = testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 元の完全I/O表
	std::wstring decoded ;															// 解放確認までは呼出し側へ出さない
	std::wstring hash ;																// 200のraw byteだけをhashする
	std::wstring reusableTag ;														// 検証済みETag
	// 元HRESULTを失わない共通拒否。Captureは同期scope中だけ有効
	const auto	 reject = [&]( NativeError error, CollectorIoCause cause, CollectorIoStage stage) {
		  control.fail(
			  cause,
			  {CollectorIoErrorDomain::HRESULT_ERROR, static_cast<std::uint32_t>( error), stage},
			  false) ;
		  return collectorControlError( control) ;
	} ;
	try {
		// 無効依存・別用途・既に使用されたsessionではDNSへ進まない
		if( useCatalogCache_ || metadataExecution_ != nullptr || !sourceEvidence_.empty() ||
		   maximumBytes == 0U || maximumBytes > 8U * 1024U * 1024U ||
		   (!entityTag.empty() && !isCollectorEntityTag( entityTag)) || !api.open || !api.connect ||
		   !api.openRequest || !api.setTimeouts || !api.setOption || !api.addHeaders ||
		   !api.sendRequest || !api.receiveResponse || !api.queryHeaders || !api.queryAvailable ||
		   !api.readData || !api.closeHandle || control.snapshot().sends != 0U) {
			return reject( static_cast<NativeError>( E_INVALIDARG), CollectorIoCause::SETUP,
						  CollectorIoStage::SETUP) ;
		}

		// Claim済みで生存中の予約だけに共通HTTPを接続する
		if( control.begin( CollectorIoStage::SETUP, RECEIVE_TIMEOUT_MILLISECONDS) == 0U) {
			return collectorControlError( control) ;
		}

		std::span<const std::wstring_view> hosts ;			// 組み込み公式originだけ
		std::uint32_t					   redirects{} ;	// 旧policy値は読むが新modeで追跡しない
		const auto						   sourceError =
			// 共通source検証
			resolveSourceHosts( resourceId, hosts, redirects) ;
		// Payload用途からこの入口を使わない
		if( sourceError != 0U ||
		   (!sourceResourceHasKind( resourceId, OfficialSourceResourceKind::LANDING_PAGE) &&
			!sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA))) {
			return reject( sourceError != 0U ? sourceError
											: static_cast<NativeError>( E_ACCESSDENIED),
						  CollectorIoCause::SETUP, CollectorIoStage::SETUP) ;
		}

		ParsedUrl  parsed ;											// URLは同期scope内だけ
		const auto urlError = parseHttpsUrl( url, hosts, parsed) ;	// 既存共通origin判定
		// 不正URLをDNS名だけで承認しない
		if( urlError != 0U) {
			return reject( urlError, CollectorIoCause::SETUP, CollectorIoStage::SETUP) ;
		}

		OfficialPublicDestinationEvidence destination ;	// 全address検証の非機密結果
		// 有限DNSと全public宛先判定の元結果
		const auto						  dnsError =
			resolveCollectorPublicDestination( parsed.host, control, dnsApi, destination) ;
		// DNS後の取消し・期限・解放失敗からWinHTTPへ進まない
		if( dnsError != 0U) {
			return dnsError ;
		}

		{
			ControlledCollectorRequest request( api, control) ;	// 全handleを本threadで解放する
			// Scoped lambdaを抜けた後に必ず解放結果を検査する。Scope外へhandleを渡さない
			const auto				   receive = [&]() -> NativeError {
				// 一回GETを開始できなければstatus・本文へ進まない
				if( !request.open( parsed, entityTag)) {
					return collectorControlError( control) ;
				}

				DWORD status{} ;						// 原HTTP status
				DWORD statusBytes = sizeof( status) ;	// 数値statusの固定容量
				// Status照会失敗は未観測のまま保持する
				if( !request.queryHeader( WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
														&status, &statusBytes, nullptr)) {
					return collectorControlError( control) ;
				}

				// HTTP範囲外を成功statusとして記録しない
				if( status < 100U || status > 599U || statusBytes != sizeof( status)) {
					return reject( static_cast<NativeError>( E_INVALIDARG), CollectorIoCause::HTTP,
												  CollectorIoStage::HEADERS) ;
				}

				observation.status = status ;
				// Retry-Afterの相対値を結合するheader観測時刻を固定する
				if( !control.noteHeaders()) {
					return collectorControlError( control) ;
				}

				// 429／503は本文なしで同じ厳密Retry-After parserへ接続する
				if( status == 429U || status == 503U) {
					collectorRetryAfter( nullptr, api, observation, &request,
														control.snapshot().headerUtcMillis.value(),
														&observation.retryAfterUtcMillis) ;
					// Header読取り中の停止を無視してHTTP拒否へ置換しない
					if( control.snapshot().cause != CollectorIoCause::NONE) {
						return collectorControlError( control) ;
					}

					// 新応答では正確なabsoluteMillisを正本とし、後段の秒再結合を禁止する
					observation.retryAfterDelaySeconds = 0U ;
					observation.retryAfterUtcSeconds   = 0U ;
				}

				// 自動redirect／認証retryを一切許可しない
				if( status != 200U && (status != 304U || entityTag.empty())) {
					control.fail( CollectorIoCause::HTTP,
												 {CollectorIoErrorDomain::HTTP, status, CollectorIoStage::HEADERS},
												 false) ;
					return collectorControlError( control) ;
				}

				const auto tag = collectorHeader( nullptr, WINHTTP_QUERY_ETAG, api, nullptr,
																 &request) ;	// 有限tag
				const bool reusable = tag && isCollectorEntityTag( *tag) &&
									  // 固定表現の再利用条件
									  collectorAllowsRevalidation( nullptr, api, &request) ;
				// Native error・取消しが発生した照会を単なるcache不可へ弱めない
				if( control.snapshot().cause != CollectorIoCause::NONE) {
					return collectorControlError( control) ;
				}

				// 304は本文hash・取得根拠を作らずvalidatorだけを返す
				if( status == 304U) {
					// 元requestと異なるvalidatorを受理しない
					if( !reusable || *tag != entityTag) {
						request.reject( CollectorIoCause::HTTP, ERROR_INVALID_DATA,
													   CollectorIoStage::HEADERS) ;
						return collectorControlError( control) ;
					}

					reusableTag = *tag ;
					return 0U ;
				}

				bool	   hasLength{} ;	// 欠損と空値を区別する
				bool	   hasTransfer{} ;	// Content-Length併存の検査
				bool	   hasCoding{} ;	// 圧縮を長さだけで成功にしない
				// 単一Content-Lengthの有限文字列。欠損と不正を区別する
				const auto length = collectorHeader( nullptr, WINHTTP_QUERY_CONTENT_LENGTH, api,
																	&hasLength, &request) ;
				// 本文区切りの併存検査に使うTransfer-Encoding
				const auto transfer = collectorHeader( nullptr, WINHTTP_QUERY_TRANSFER_ENCODING, api,
																	  &hasTransfer, &request) ;
				// 圧縮変換を長さ完了へ読み替えないためのContent-Encoding
				const auto coding = collectorHeader( nullptr, WINHTTP_QUERY_CONTENT_ENCODING, api,
																	&hasCoding, &request) ;
				// 不正／重複長や区切り矛盾をheader欠損へ変換しない
				if( !length || !transfer || !coding || (hasLength && hasTransfer) ||
				   (hasTransfer && *transfer != L"chunked") ||
				   (hasCoding && *coding != L"identity")) {
					request.reject( CollectorIoCause::HTTP, ERROR_INVALID_DATA,
												   CollectorIoStage::HEADERS) ;
					return collectorControlError( control) ;
				}

				std::optional<std::uint64_t> expected ;	// 厳密な単一長だけ値を持つ
				// 宣言長はASCII数字だけを上限付きで読む
				if( hasLength) {
					std::uint64_t value{} ;	// overflow前に検査する累積値
					// 空長は不正であり長さ欠損ではない
					if( length->empty()) {
						request.reject( CollectorIoCause::HTTP, ERROR_INVALID_DATA,
													   CollectorIoStage::HEADERS) ;
						return collectorControlError( control) ;
					}

					// 全文字を調べ、重複結合comma・符号等を拒否する
					for( const auto digit : *length) {
						// 数字でない宣言長は本文を読む前に止める
						if( digit < L'0' || digit > L'9') {
							request.reject( CollectorIoCause::HTTP, ERROR_INVALID_DATA,
														   CollectorIoStage::HEADERS) ;
							return collectorControlError( control) ;
						}

						const auto number =
							// 現在の一桁
							static_cast<std::uint64_t>( digit - L'0') ;
						// 有限上限を超えた宣言を切り詰めて使わない
						if( value > (std::numeric_limits<std::uint64_t>::max() - number) / 10U) {
							request.reject( CollectorIoCause::BODY_LIMIT, ERROR_FILE_TOO_LARGE,
														   CollectorIoStage::HEADERS) ;
							return collectorControlError( control) ;
						}

						value = value * 10U + number ;
					}

					// 宣言超過と空200を本文なしで拒否する
					if( value > maximumBytes || value == 0U) {
						request.reject( value == 0U ? CollectorIoCause::BODY_INCOMPLETE
																   : CollectorIoCause::BODY_LIMIT,
									   value == 0U ? ERROR_HANDLE_EOF : ERROR_FILE_TOO_LARGE,
									   CollectorIoStage::HEADERS) ;
						return collectorControlError( control) ;
					}

					expected = value ;
				}

				std::vector<std::byte> raw ;	// 本文上限内の一時byte列
				// 完全な終端確認前にdecode・hashへ進まない
				if( !request.body( maximumBytes, expected, raw)) {
					return collectorControlError( control) ;
				}

				// Decode前後も同じ全体期限を使用する
				if( control.begin( CollectorIoStage::DECODE, RECEIVE_TIMEOUT_MILLISECONDS) == 0U) {
					return collectorControlError( control) ;
				}

				const auto decodeError = decodeUtf8Body( raw, decoded) ;	// 共通の厳密UTF-8
				// 不正encodingの原HRESULTを保持する
				if( decodeError != 0U) {
					return reject( decodeError, CollectorIoCause::PARSER, CollectorIoStage::DECODE) ;
				}

				// Hashを別予算・別期限で実行しない
				if( control.begin( CollectorIoStage::HASH, RECEIVE_TIMEOUT_MILLISECONDS) == 0U) {
					return collectorControlError( control) ;
				}

				// CNG境界のbyte viewはrawの所有scope内だけで借用する
				const auto hashError = computeCollectorMetadataSha256(
					std::string_view( reinterpret_cast<const char *>( raw.data()), raw.size()), hash) ;
				// 共通hash失敗を固定hashで補完しない
				if( hashError != 0U) {
					return reject( hashError, CollectorIoCause::PARSER, CollectorIoStage::HASH) ;
				}

				reusableTag = reusable ? *tag : L"" ;
				return 0U ;
			} ;
			const auto error = receive() ;	// API／解析の元結果
			request.close() ;
			// 解放失敗を成功へ上書きしない
			if( error != 0U ||
			   control.begin( CollectorIoStage::CLEANUP, RECEIVE_TIMEOUT_MILLISECONDS) == 0U) {
				return collectorControlError( control) ;
			}
		}
		// HTTP成功だけでは最終COMPLETE／公式parserのOBSERVEDにしない
		text				   = std::move( decoded) ;
		observation.bodySha256 = std::move( hash) ;
		observation.entityTag  = std::move( reusableTag) ;
		return 0U ;
	} catch( const std::bad_alloc &) {
		return reject( static_cast<NativeError>( E_OUTOFMEMORY), CollectorIoCause::SETUP,
					  control.snapshot().stage) ;
	} catch( ...) {
		return reject( static_cast<NativeError>( E_FAIL), CollectorIoCause::SETUP,
					  control.snapshot().stage) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 取得根拠を保持していないHTTP clientを作成する。既定は通常cacheを維持し、falseでも公式取得の監査を省略しない
 * @param[in] useCatalogCache trueは通常cache、falseは読取り・保存なしの公式GET。 trueだけcatalog cacheを利用する
 * @note falseでもhost、TLS、応答上限、schemaの各検証境界は変更しない
 */
//------------------------------------------------------------------------------
OfficialHttpClient::OfficialHttpClient( const bool useCatalogCache) noexcept
	: useCatalogCache_( useCatalogCache)
{
}

//------------------------------------------------------------------------------
/**
 * @brief Record限定GETとlive HTML GETの非通信fixtureへ完全なI/O表を注入します
 * @param[in] transport WinHTTP ABIとdestination resolverを持つ完全な呼出し表
 * @note Source sessionの開始は呼出し側が行います。低位I/O表を他経路へ流用しません
 */
//------------------------------------------------------------------------------
OfficialHttpClient::OfficialHttpClient( OfficialHttpTransport transport) noexcept
	: useCatalogCache_( false), testTransport_( std::move( transport))
{
}

//------------------------------------------------------------------------------
/**
 * @brief Metadata専用の用途と予算へ固定したclientを作成する
 * @param[in,out] execution Clientの寿命全体で有効なworker所有context
 * @param[in] useCatalogCache trueだけ通常metadata cacheを利用する
 * @note この構築経路ではpayload・binary保存・POSTを拒否する
 */
//------------------------------------------------------------------------------
OfficialHttpClient::OfficialHttpClient( MetadataSearchExecutionContext &execution,
									   const bool					   useCatalogCache) noexcept
	: useCatalogCache_( useCatalogCache), metadataExecution_( &execution)
{
}

//------------------------------------------------------------------------------
/**
 * @brief Metadata専用の共通処理へ非通信I/Oを注入する内部試験constructor
 * @param[in,out] execution Clientより長生きする専用context
 * @param[in] transport 同じWinHTTP ABIを持つ完全な呼出し表。値をcopyして保持する
 * @param[in] cacheAccess Nullはcache無効。非nullはclientより長生きする完全な不変I/O表
 * @note UI、Provider request、設定fileからこの依存を指定しない。通常経路へのfallbackはない
 */
//------------------------------------------------------------------------------
OfficialHttpClient::OfficialHttpClient( MetadataSearchExecutionContext &execution,
									   OfficialHttpTransport		   transport,
									   const OfficialHttpCacheAccess  *cacheAccess) noexcept
	: useCatalogCache_( cacheAccess != nullptr), metadataExecution_( &execution),
	  testTransport_( std::move( transport)), testCacheAccess_( cacheAccess)
{
}

//------------------------------------------------------------------------------
/**
 * @brief Catalog cacheの読取り・保存を許可する設定か返す。不変の取得設定だけを返し、HTTPやcache I/Oは発生させない
 * @return 通常のcache有効modeはtrue、非cache検証modeはfalse。 Cache有効modeならtrue、非cache検証modeならfalse
 */
//------------------------------------------------------------------------------
bool OfficialHttpClient::usesCatalogCache() const noexcept
{
	return useCatalogCache_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 期待媒体型と単一UTF-8 charsetだけを有限な原headerへ照合します
 * @param[in] value 重複を結合済みのContent-Type原値です。最大256文字の印字可能ASCIIです
 * @param[in] expected 署名recordが指定した空でない媒体型です。parameterや複数値を含めません
 * @return 基底型の完全一致と、省略または単一UTF-8 charsetだけの場合trueです
 * @note 通信・文字変換を行いません。未知parameter・重複・複数値・制御文字を拒否します
 */
//------------------------------------------------------------------------------
bool matchesOfficialPayloadContentType( const std::wstring_view value,
									   const std::wstring_view expected) noexcept
{
	// 不明な型、過大header、parameter付き期待値や複数値を受理しません
	if( expected.empty() || expected.size() > 128U || value.empty() || value.size() > 256U ||
	   expected.find_first_of( L";, \t\r\n") != std::wstring_view::npos ||
	   !value.starts_with( expected)) {
		return false ;
	}

	// 元headerの全文字を検査し、制御文字・非ASCIIを拒否します
	for( const auto character : value) {
		// CRLF、NUL、非ASCIIを曖昧なparameterへ読み替えません
		if( character < 0x20 || character > 0x7e) {
			return false ;
		}
	}

	// 従来のbare媒体型の完全一致をそのまま維持します
	if( value == expected) {
		return true ;
	}

	auto parameter = value.substr( expected.size()) ;	// 基底型に続く未変更の短命viewです
	// 媒体型直後のHTTP spaceだけを読み飛ばします
	while( !parameter.empty() && parameter.front() == L' ') {
		parameter.remove_prefix( 1U) ;
	}

	// 型名の前方一致や空白だけを型一致へ昇格しません
	if( parameter.empty() || parameter.front() != L';') {
		return false ;
	}

	parameter.remove_prefix( 1U) ;
	// 単一parameterの先頭spaceだけを除きます
	while( !parameter.empty() && parameter.front() == L' ') {
		parameter.remove_prefix( 1U) ;
	}

	// 単一parameter末尾のHTTP spaceだけを除きます
	while( !parameter.empty() && parameter.back() == L' ') {
		parameter.remove_suffix( 1U) ;
	}

	const auto equalAscii = [parameter]( const std::wstring_view expectedParameter) {
		// 大小文字以外の構文差や余分なparameterを受理しません
		if( parameter.size() != expectedParameter.size()) {
			return false ;
		}

		// 固定のUTF-8 charset構文を全文字比較します
		for( std::size_t index = 0U; index < parameter.size(); ++index) {
			const auto character = parameter[index] ;	// 原ASCIIの一文字です
			const auto lower	 = character >= L'A' && character <= L'Z'
									   ? static_cast<wchar_t>( character + (L'a' - L'A'))
									   : character ;	// ASCII caseだけを比較します
			// 異なる値や区切りをUTF-8宣言へ補完しません
			if( lower != expectedParameter[index]) {
				return false ;
			}
		}

		return true ;
	} ; // 元viewを本関数中だけ借用し、payload byteを変更しません
	return equalAscii( L"charset=utf-8") || equalAscii( L"charset=\"utf-8\"") ;
}

//------------------------------------------------------------------------------
/**
 * @brief 受信済みHTTP statusを検証し、拒否statusをHRESULTに保持する。受信済みHTTP statusの受理条件と拒否診断値を確定する。ADR 0133のstatusだ
 *        けを受理し、通信・本文読取りを行わない。元のWinHTTP API errorをこの関数へ入力してはならない
 * @param[in] status HTTP responseの数値status。100～599以外は不正値とする。 受信済みの数値status。100～599が有効範囲
 * @param[in] allowNotModified If-None-Matchを送信したGETの場合だけtrue。 条件付きGETの場合だけtrue
 * @param[in] allowRedirects 後段でLocationを検証するGETの各hopの場合だけtrue。 後段でLocationを検証する場合だけtrue
 * @return 受理時は0。拒否時はFACILITY_HTTPとstatusを持つ失敗HRESULT。数値が不正な場合はWinHTTPの
 *         ERROR_WINHTTP_INVALID_SERVER_RESPONSE由来HRESULT。 受理時0、拒否時はHTTP statusを保持する失敗HRESULT。不正数値はWinHTTP無効
 *         応答error由来のHRESULT
 * @note 200、明示許可時の304、301／302／303／307／308だけを受理する。受理は本文検証、redirect先の許可、cache整合性、取得根拠の成立を意味しない
 */
//------------------------------------------------------------------------------
NativeError validateOfficialHttpResponseStatus( const std::uint32_t status,
											   const bool		   allowNotModified,
											   const bool		   allowRedirects) noexcept
{
	// HTTP statusではない値を16-bit codeへ切り詰めて別の診断にしない
	if( status < 100U || status > 599U) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
	}

	// 受理しても、本文・cache・redirect先の検証は呼出し元が後段で行う
	if( status == HTTP_STATUS_OK || (allowNotModified && status == HTTP_STATUS_NOT_MODIFIED) ||
	   (allowRedirects && isRedirectStatus( static_cast<DWORD>( status)))) {
		return 0 ;
	}

	return static_cast<NativeError>(
		MAKE_HRESULT( SEVERITY_ERROR, FACILITY_HTTP, static_cast<DWORD>( status))) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 絶対HTTPS URLが公式host allowlist内か通信せず検証する。絶対HTTPS URLを公式host allowlistへ照合する。Network requestを作
 *        らず、実取得と同じURL parserを使用する
 * @param[in] url 検証する絶対URL
 * @param[in] allowedHosts 許可する完全一致hostまたは先頭`.`付きdomain suffix。 完全一致hostまたはdot付きsuffix群
 * @return 検証成功時は0、不正policyまたは境界外URLはHRESULT bit pattern
 */
//------------------------------------------------------------------------------
NativeError validateOfficialHttpsUrl( const std::wstring_view				  url,
									 const std::span<const std::wstring_view> allowedHosts) noexcept
{
	try {
		ParsedUrl parsed ;	// 検証成功時だけ設定される一時component
		return parseHttpsUrl( url, allowedHosts, parsed) ;
	} catch( ...) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 起点とredirect先URL列を公式host allowlistへ照合する。公式HTTPS redirect経路を通信せず検証する。Productionの手動redirect追跡
 *        と同じURL・循環検証を使用する
 * @param[in] urls 起点を先頭とし、redirect順に並ぶ絶対HTTPS URL群。 起点とLocationをredirect順に並べたURL群
 * @param[in] allowedHosts 許可する完全一致hostまたは先頭`.`付きdomain suffix。 resourceに許可するorigin群
 * @param[in] maximumRedirects 許可するredirect回数。Application上限は5回
 * @param[out] originPolicyIndices 成功時のURLごとのallowlist index。 成功時のopaque origin経路
 * @return 全URLと回数の検証成功時は0、失敗時はHRESULT bit pattern。 全URLの検証成功時は0、不正経路はHRESULT
 */
//------------------------------------------------------------------------------
NativeError validateOfficialHttpsRedirectChain(
	const std::span<const std::wstring_view> urls,
	const std::span<const std::wstring_view> allowedHosts, const std::uint32_t maximumRedirects,
	std::vector<std::uint32_t> &originPolicyIndices) noexcept
{
	originPolicyIndices.clear() ;
	// 空の経路と許可回数を超える redirect 列を通信前に拒否する
	if( urls.empty() || maximumRedirects > MAXIMUM_REDIRECTS ||
	   urls.size() - 1U > maximumRedirects) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	try {
		std::unordered_set<std::wstring> visitedRequests ;	// 正規化済み循環検出key集合
		std::vector<std::uint32_t>		 validatedIndices ;	// 成功時にだけ公開するindex列
		visitedRequests.reserve( urls.size()) ;
		validatedIndices.reserve( urls.size()) ;
		// urlは起点から最終originまで順番に検証する現在の絶対URLである
		for( const std::wstring_view url : urls) {
			ParsedUrl		  parsed ;	// 現在URLの検証済みcomponent
			const NativeError error =
				appendValidatedRouteUrl( url, allowedHosts, visitedRequests, validatedIndices,
										parsed) ;	// 現在URL検証結果
			// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
			if( error != 0) {
				return error ;
			}
		}

		originPolicyIndices = std::move( validatedIndices) ;
		return 0 ;
	} catch( ...) {
		originPolicyIndices.clear() ;
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 公式network Providerの取得根拠sessionを開始する。公式取得元の監査sessionを開始する。以前の取得根拠を必ず失効させ、組み込みpolicyだけを使用する
 * @param[in] scanSessionId 呼出し側が割り当てた0ではないscan session ID
 * @param[in] providerId 組み込みsource policyを持つProvider stable ID。 公式network Providerのstable ID
 * @return 開始成功時は0、不正IDまたはpolicy不整合時はHRESULT bit pattern
 * @note 既存sessionと取得根拠は成功・失敗にかかわらず先に失効させる
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::beginSourceSession( const ScanSessionId	   scanSessionId,
												   const std::wstring_view providerId)
{
	// 内部試験の不完全I/O表を既定Windows APIへ補完しない
	if( testTransport_) {
		const auto &api = *testTransport_ ;	// Clientが所有する不変table
		// 一つでも欠損したbackendをnative APIで補完すると非通信境界が崩れるため拒否する
		if( !api.open || !api.connect || !api.openRequest || !api.setTimeouts || !api.setOption ||
		   !api.addHeaders || !api.sendRequest || !api.receiveResponse || !api.queryHeaders ||
		   !api.queryAvailable || !api.readData || !api.closeHandle ||
		   (testCacheAccess_ &&
			(!testCacheAccess_->load || !testCacheAccess_->store || !testCacheAccess_->discard))) {
			invalidateSourceSession() ;
			return static_cast<NativeError>( E_INVALIDARG) ;
		}
	}

	invalidateSourceSession() ;
	// 有効な scan session と Provider を持たない監査開始は拒否する
	if( scanSessionId == 0U || providerId.empty()) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	// 専用contextを別session・未選択Providerへ転用しない
	if( metadataExecution_ != nullptr && (metadataExecution_->scanSessionId() != scanSessionId ||
										 metadataExecution_->activeProviderId() != providerId)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	// 組込み取得元 policy の整合性が成立しなければ監査を開始しない
	if( !validateBuiltInOfficialSourcePolicies()) {
		return static_cast<NativeError>( E_UNEXPECTED) ;
	}

	const OfficialSourcePolicy *const policy =
		// Providerの組み込みpolicy
		officialSourcePolicyForProvider( providerId) ;
	// 登録済み policy と Provider ID が一致する監査だけを受理する
	if( policy == nullptr || policy->providerId != providerId) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	try {
		sourceProviderId_ = providerId ;
	} catch( ...) {
		invalidateSourceSession() ;
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}

	sourceScanSessionId_ = scanSessionId ;
	nextAcquisitionId_	 = 1U ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在の取得根拠sessionと全取得根拠を失効させる。公式取得元の監査sessionを失効させる。Session、Provider、取得連番と全取得根拠を同時に破棄する
 */
//------------------------------------------------------------------------------
void OfficialHttpClient::invalidateSourceSession() noexcept
{
	sourceEvidence_.clear() ;
	sourceProviderId_.clear() ;
	sourceScanSessionId_ = 0U ;
	nextAcquisitionId_	 = 1U ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在sessionで成功した公式resource取得根拠を登録順で返す。現在sessionの公式取得根拠を返す。URL、host、端末情報を含まないread-only viewだけ
 *        を返す
 * @return Clientの次回変更まで有効なURLを含まない取得根拠群。 次にclient状態を変更するまで有効な取得根拠群
 */
//------------------------------------------------------------------------------
std::span<const OfficialSourceEvidence> OfficialHttpClient::sourceEvidence() const noexcept
{
	return sourceEvidence_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在の取得根拠session identityを通信せず照合します
 * @param[in] scanSessionId 0でない現在scan session ID
 * @param[in] providerId 組み込みProvider stable ID
 * @return 現sessionと完全一致する場合true
 */
//------------------------------------------------------------------------------
bool OfficialHttpClient::matchesSourceSession( const ScanSessionId	  scanSessionId,
											  const std::wstring_view providerId) const noexcept
{
	return scanSessionId != 0U && scanSessionId == sourceScanSessionId_ && !providerId.empty() &&
		   providerId == sourceProviderId_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在sessionが指定resourceの有効な取得根拠を保持するか検証する。指定resourceの公式取得根拠を保持するか検証する。連番欠落、別session、別Provider
 *        、不正policyを全て拒否する
 * @param[in] scanSessionId 照合するscan session ID
 * @param[in] providerId 照合するProvider stable ID
 * @param[in] resourceId 必須とする用途別resource ID。 必須とするresource ID
 * @return Ledger全体と指定resourceが有効な場合は`true`
 */
//------------------------------------------------------------------------------
bool OfficialHttpClient::hasSourceEvidence( const ScanSessionId	   scanSessionId,
										   const std::wstring_view providerId,
										   const std::wstring_view resourceId) const noexcept
{
	// 現在 session・Provider・resource に結び付かない取得根拠は使用しない
	if( scanSessionId == 0U || scanSessionId != sourceScanSessionId_ || providerId.empty() ||
	   providerId != sourceProviderId_ || resourceId.empty()) {
		return false ;
	}

	bool		  found{} ;			// 指定resourceを一件以上確認した場合true
	std::uint64_t expectedId{1U} ;	// 現在entryへ期待する連続取得番号
	// Ledger全体を検証し、一部だけ有効な壊れたsessionを採用しない
	for( const OfficialSourceEvidence &evidence : sourceEvidence_) {
		// Ledger の各根拠が有効で、session と連番が連続していることを確認する
		if( !isValidOfficialSourceEvidence( evidence) ||
		   evidence.scanSessionId != sourceScanSessionId_ ||
		   evidence.providerId != sourceProviderId_ || evidence.acquisitionId != expectedId) {
			return false ;
		}

		found = found || evidence.resourceId == resourceId ;
		++expectedId ;
	}

	return found && nextAcquisitionId_ == expectedId ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在sessionのresource policyを検証してhost群を返す。現在sessionのresource hostを解決する。表示値またはURLからProviderと
 *        resourceを推測しない
 * @param[in] resourceId 解決する用途別resource ID
 * @param[out] allowedHosts 成功時のprocess lifetime中有効なhost群。 成功時の組み込みhost群
 * @param[out] maximumRedirects 成功時の有限redirect上限
 * @return 解決成功時は0、不正session、上限、未知resource時はHRESULT bit pattern。 解決成功時は0、不正session、上限、未知ID時はHRESULT
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::resolveSourceHosts( const std::wstring_view			   resourceId,
												   std::span<const std::wstring_view> &allowedHosts,
												   std::uint32_t &maximumRedirects) const noexcept
{
	allowedHosts	 = {} ;
	maximumRedirects = 0U ;
	// Context終端後に残ったclientから新しい通信を開始しない
	if( metadataExecution_ != nullptr &&
	   (metadataExecution_->scanSessionId() != sourceScanSessionId_ ||
		metadataExecution_->activeProviderId() != sourceProviderId_)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	// 監査 session または取得 ID が無効な状態では resource を解決しない
	if( sourceScanSessionId_ == 0U || sourceProviderId_.empty() || resourceId.empty() ||
	   nextAcquisitionId_ == 0U) {
		return static_cast<NativeError>( E_UNEXPECTED) ;
	}

	// 取得根拠の保持上限を超える要求は ledger を拡張せず拒否する
	if( sourceEvidence_.size() >= MAXIMUM_SOURCE_EVIDENCE_ENTRIES) {
		return nativeErrorFromWin32( ERROR_BUFFER_OVERFLOW) ;
	}

	const OfficialSourcePolicy *const policy =
		// 現在Providerのpolicy
		officialSourcePolicyForProvider( sourceProviderId_) ;
	// Provider の取得元 policy がない場合は host を推測しない
	if( policy == nullptr) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	const OfficialSourceResourcePolicy *const resource =
		// 用途別の取得境界
		findOfficialSourceResource( *policy, resourceId) ;
	// Resource 定義または許可 host がない要求は network へ渡さない
	if( resource == nullptr || resource->allowedHosts.empty()) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	allowedHosts	 = resource->allowedHosts ;
	maximumRedirects = resource->maximumRedirects ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在Providerのresourceが指定用途と一致するか判定する。Resourceが指定用途と一致するか判定する。Metadata APIでpayload hostを使用する用
 *        途混同を拒否する
 * @param[in] resourceId 検証する用途別resource ID。 検証するresource ID
 * @param[in] kind 呼出APIが要求するresource用途。 呼出APIが要求する用途
 * @return 組み込みpolicyの用途が一致する場合は`true`
 */
//------------------------------------------------------------------------------
bool OfficialHttpClient::sourceResourceHasKind( const std::wstring_view			resourceId,
											   const OfficialSourceResourceKind kind) const noexcept
{
	const OfficialSourcePolicy *const policy =
		// 現在Providerのpolicy
		officialSourcePolicyForProvider( sourceProviderId_) ;
	// Provider policy がない場合は resource の用途を一致と扱わない
	if( policy == nullptr) {
		return false ;
	}

	const OfficialSourceResourcePolicy *const resource =
		// 用途を検証するresource
		findOfficialSourceResource( *policy, resourceId) ;
	return resource != nullptr && resource->kind == kind ;
}

//------------------------------------------------------------------------------
/**
 * @brief 成功したresource取得を現在sessionのledgerへ追加する。成功した公式resource取得をledgerへ追加する。HTTP処理全体が成功した後だけ連番付き
 *        opaque根拠を確定する
 * @param[in] resourceId 取得時に検証した用途別resource ID。 取得時に検証したresource ID
 * @param[in] originPolicyIndices 起点から最終originまでのopaque index群。 検証済みopaque origin経路
 * @param[in] observation 本文取得処理が確定した実経路・時刻・cache許可値
 * @return 追加成功時は0、不整合または記憶域不足時はHRESULT bit pattern
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::appendSourceEvidence(
	const std::wstring_view resourceId, const std::span<const std::uint32_t> originPolicyIndices,
	const OfficialHttpAcquisitionObservation &observation) noexcept
{
	std::span<const std::wstring_view> allowedHosts ;		// Sessionとresourceの再検証結果
	std::uint32_t					   maximumRedirects{} ;	// Resourceに登録されたredirect上限
	const NativeError				   resolveError =
		// Policy解決結果
		resolveSourceHosts( resourceId, allowedHosts, maximumRedirects) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( resolveError != 0) {
		return resolveError ;
	}

	const OfficialSourcePolicy *const policy =
		// 現在Providerのpolicy
		officialSourcePolicyForProvider( sourceProviderId_) ;
	// 取得元 policy を失った状態では成功根拠を ledger に追加しない
	if( policy == nullptr) {
		return static_cast<NativeError>( E_UNEXPECTED) ;
	}

	// Origin 経路が空または許可 redirect 回数を超える根拠は拒否する
	if( originPolicyIndices.empty() || originPolicyIndices.size() > MAXIMUM_REDIRECTS + 1U ||
	   originPolicyIndices.size() - 1U > maximumRedirects) {
		return static_cast<NativeError>( E_UNEXPECTED) ;
	}

	try {
		const std::size_t redirectCount =	// 起点を除いた実redirect回数
			originPolicyIndices.size() - 1U ;
		OfficialSourceEvidence evidence{
			.scanSessionId		 = sourceScanSessionId_,
			.acquisitionId		 = nextAcquisitionId_,
			.providerId			 = sourceProviderId_,
			.policyId			 = std::wstring( policy->id),
			.resourceId			 = std::wstring( resourceId),
			.redirectCount		 = static_cast<std::uint32_t>( redirectCount),
			.originPolicyIndices = std::vector<std::uint32_t>(
				// 成功取得根拠
				originPolicyIndices.begin(), originPolicyIndices.end()),
			.acquisition			   = observation.acquisition,
			.bodyAcquiredUtcSeconds	   = observation.bodyAcquiredUtcSeconds,
			.originValidatedUtcSeconds = observation.originValidatedUtcSeconds,
			.cachePermitted			   = observation.cachePermitted} ;
		// 組み立てた取得根拠の整合性を検証し、不正な ledger 項目を残さない
		if( !isValidOfficialSourceEvidence( evidence)) {
			return static_cast<NativeError>( E_UNEXPECTED) ;
		}

		sourceEvidence_.push_back( std::move( evidence)) ;
	} catch( ...) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}

	++nextAcquisitionId_ ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在のsource session policyでUTF-8 catalogを取得して根拠を記録する。Source policy付きUTF-8 textを取得する。Source
 *        session解決から根拠確定までを一つの操作にする
 * @param[in] url 取得する絶対HTTPS URL
 * @param[in] resourceId Policyに登録済みのmetadata resource ID。 組み込みmetadata resource ID
 * @param[in] maximumBytes 応答bodyの上限byte数。 応答body上限byte数
 * @param[out] text 成功時のUTF-16 text。失敗時は空にする
 * @return 取得と根拠記録の成功時は0、失敗時はHRESULT bit pattern。 取得、変換、根拠記録の成功時は0、失敗時はHRESULT
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getUtf8TextForSource( const std::wstring_view url,
													 const std::wstring_view resourceId,
													 const std::uint64_t	 maximumBytes,
													 std::wstring			&text)
{
	std::span<const std::wstring_view> allowedHosts ;		// 用途別の組み込みhost群
	std::uint32_t					   maximumRedirects{} ;	// Resourceに登録されたredirect上限
	const NativeError				   resolveError =
		// Policy解決結果
		resolveSourceHosts( resourceId, allowedHosts, maximumRedirects) ;
	// 取得先を解決できなければ既存 text を消して失敗を返す
	if( resolveError != 0) {
		text.clear() ;
		return resolveError ;
	}

	// Landing page と metadata 以外の resource を text 取得へ流用しない
	if( !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::LANDING_PAGE) &&
	   !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA)) {
		text.clear() ;
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	// 同じ公式hostでも任意pathやpayload URLをmetadata用途名で要求させない
	if( metadataExecution_ != nullptr) {
		const auto fixedUrl =
			// 正本の固定起点
			officialMetadataEndpoint( sourceProviderId_, resourceId) ;
		// 未対応起点と一文字でも異なるURLはcache・resource計数・通信より前に拒否する
		if( fixedUrl.empty() || url != fixedUrl) {
			text.clear() ;
			return static_cast<NativeError>( E_ACCESSDENIED) ;
		}
	}

	const MetadataResourceScope resourceScope( metadataExecution_,
											  maximumBytes) ;	// 全return・例外で終端する予約
	// 予算や取消しで開始できなかったresourceは要求しない
	if( resourceScope.error() != 0) {
		text.clear() ;
		return resourceScope.error() ;
	}

	std::vector<std::uint32_t>		   originPolicyIndices ;	// 成功したopaque origin経路
	OfficialHttpAcquisitionObservation observation ;			// 実際のnetwork／cache取得経路
	const NativeError				   downloadError =
		getUtf8Text( url, allowedHosts, maximumRedirects, maximumBytes, text, originPolicyIndices,
					observation) ;	// Text取得とUTF-8検証結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( downloadError != 0) {
		return downloadError ;
	}

	// Decode待機中の取消し後に本文と成功ledgerを公開しない
	if( metadataExecution_ != nullptr) {
		const auto stopped = metadataExecution_->checkpoint() ;	// 公開直前の停止確認
		// 停止後にdecode済み本文や取得ledgerを発行しない
		if( stopped != 0) {
			text.clear() ;
			return stopped ;
		}
	}

	const NativeError evidenceError =
		// 根拠確定結果
		appendSourceEvidence( resourceId, originPolicyIndices, observation) ;
	// 取得根拠を保持できなければ、本文だけを成功結果として残さない
	if( evidenceError != 0) {
		text.clear() ;
	}

	return evidenceError ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式sourceの静的UTF-8 HTMLをcacheなしで有限GETします
 * @param[in] url Policy内の絶対HTTPS page URL
 * @param[in] resourceId 既存source sessionのlandingまたはmetadata用途ID
 * @param[in] cancellation 空または各hop・受信中の取消し確認先
 * @param[out] text 成功時だけNULなしUTF-16 HTML。失敗時は空
 * @param[out] finalUrl 成功時だけredirect後の絶対URL。親broker専用でworkerへ渡さない
 * @param[out] byteCount 非nullなら成功時のraw本文byte数。失敗時は0
 * @return 公開宛先・同一origin・HTTP 200・UTF-8 HTML・取得根拠が全て成立した場合0
 * @note 一page 2 MiB、redirect最大5回。HTML構造・link用途・総page予算は後段で検証します
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getLiveHtmlPageForSource(
	const std::wstring_view url, const std::wstring_view resourceId,
	const HttpCancellationCallback &cancellation, std::wstring &text, std::wstring &finalUrl,
	std::uint64_t *const byteCount)
{
	return getLiveTextForSource( url, resourceId, cancellation, false, text, finalUrl, byteCount,
								nullptr) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 公式metadata scriptを実行せず有限取得します
 * @param[in] url 公式metadata URL
 * @param[in] resourceId 現sessionのmetadata用途
 * @param[in] cancellation 取消しcallback
 * @param[out] raw 厳密UTF-8検証済みの原byte列。失敗時は空
 * @return 成功0、拒否HRESULT。64 KiB／redirect 0／公開DNSを要求します
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getLiveScriptMetadataForSource(
	const std::wstring_view url, const std::wstring_view resourceId,
	const HttpCancellationCallback &cancellation, std::string &raw)
{
	std::wstring decoded ;	// 共通decoderの検証結果。実行には使用しない
	std::wstring finalUrl ;	// 共通取得で検証する同一origin URL
	return getLiveTextForSource( url, resourceId, cancellation, true, decoded, finalUrl, nullptr,
								&raw) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保存した公式pageの一意なscript参照を監視側だけで有限取得します
 * @param[in] pageUrl 同sourceの原公式page URLです。実HTTPのfresh観測へ更新しません
 * @param[in] page 同pageの検証済み保存bodyです。Textarea/script内部の偽参照を認めません
 * @param[in] url 同originの一意な実srcへ一致する静的script URLです
 * @param[in] resourceId 現sourceのLANDING_PAGEまたはMETADATA用途です
 * @param[in] cancellation 有限な協調停止です
 * @param[out] raw Script MIME/厳密UTF-8/64KiB/redirect0成功時だけ原byteです
 * @return 成功0、未対応/拒否/通信失敗は元HRESULTです
 * @note Scriptを実行せず、同意・取得grant・payload能力は発行しません
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCollectorLinkedScriptForSource(
	const std::wstring_view pageUrl, const std::wstring_view page, const std::wstring_view url,
	const std::wstring_view resourceId, const HttpCancellationCallback &cancellation,
	std::string &raw)
{
	raw.clear() ;
	std::span<const std::wstring_view> hosts ;			// 現sourceの元用途hostだけです
	std::uint32_t					   redirects{} ;	// Scriptは元policyもredirect0を必要とします
	const auto						   resolved =
		// 元resourceの検査です
		resolveSourceHosts( resourceId, hosts, redirects) ;
	const auto pageEnd	 = pageUrl.find( L'/', 8U) ;	// 原公式originの境界です
	const auto scriptEnd = url.find( L'/', 8U) ;		// 原script originの境界です
	// 任意URLや別originを保存pageのlink根拠へ混入させません
	if( resolved != 0U || redirects != 0U || pageEnd == pageUrl.npos || scriptEnd == url.npos ||
	   pageUrl.substr( 0U, pageEnd) != url.substr( 0U, scriptEnd) ||
	   url.find_first_of( L"?#") != url.npos || validateOfficialHttpsUrl( pageUrl, hosts) != 0U ||
	   validateOfficialHttpsUrl( url, hosts) != 0U ||
	   !hasSingleStaticHtmlScriptReference( page, url, url.substr( scriptEnd))) {
		return resolved != 0U ? resolved : static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::wstring decoded ;	// 実行しない厳密UTF-8の一時値です
	std::wstring finalUrl ;	// 共通HTTPが検査する同originです
	return getLiveTextForSource( url, resourceId, cancellation, true, decoded, finalUrl, nullptr,
								&raw, true) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Live HTMLと非実行scriptの共通取得境界です
 * @param[in] url 公式URL
 * @param[in] resourceId 現sessionの用途
 * @param[in] cancellation 有限取消し
 * @param[in] script Script MIME／64 KiB／redirect 0を要求する場合true
 * @param[out] text 厳密UTF-8復号結果
 * @param[out] finalUrl 最終URL
 * @param[out] byteCount 成功したraw byte数。省略可
 * @param[out] raw 原byte列。省略可
 * @param[in] linkedLandingScript 保存pageの一意な同origin参照を別入口で検査した場合だけtrueです
 * @return 成功0、拒否HRESULT
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getLiveTextForSource(
	const std::wstring_view url, const std::wstring_view resourceId,
	const HttpCancellationCallback &cancellation, const bool script, std::wstring &text,
	std::wstring &finalUrl, std::uint64_t *const byteCount, std::string *const raw,
	const bool linkedLandingScript)
{
	text.clear() ;
	finalUrl.clear() ;
	// 原byte出力にも失敗前の古い結果を残さない
	if( raw != nullptr) {
		raw->clear() ;
	}

	// 失敗した応答の部分byte数をpage予算の成功値へ流用しない
	if( byteCount != nullptr) {
		*byteCount = 0U ;
	}

	// Metadata専用contextの固定endpoint・予算契約をlive遷移へ流用しない
	if( metadataExecution_ != nullptr) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::span<const std::wstring_view> allowedHosts ;		// 現sessionの用途別公式host
	std::uint32_t					   maximumRedirects{} ;	// 現resourceの有限redirect回数
	// 現sessionの公式resource／hostの照合結果
	const NativeError resolveError = resolveSourceHosts( resourceId, allowedHosts, maximumRedirects) ;
	// Sessionまたはresourceを解決できない要求はnetworkへ進めない
	if( resolveError != 0) {
		return resolveError ;
	}

	// Scriptの取得ではmetadata用途とredirect禁止を追加で要求する
	if( script &&
	   (maximumRedirects != 0U ||
		(!sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA) &&
		 !(linkedLandingScript &&
		   sourceResourceHasKind( resourceId, OfficialSourceResourceKind::LANDING_PAGE))))) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	// Payloadや署名resourceをHTML表示用途へ読み替えない
	if( !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::LANDING_PAGE) &&
	   !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	const OfficialHttpTransport &transport =
		testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 同一requestに固定したI/O表
	InternetHandle			   session( nullptr) ;					// 最終hopのWinHTTP session
	InternetHandle			   connection( nullptr) ;				// 最終hopのconnection
	InternetHandle			   request( nullptr) ;					// 最終HTTP response
	DWORD					   status{} ;							// 最終HTTP status
	std::vector<std::uint32_t> originPolicyIndices ;				// 起点から最終hopの公式policy index
	std::wstring			   receivedUrl ;						// 親だけへ返すredirect後URL
	// 公式hopの応答開始結果。元errorを保持する
	const NativeError		   requestError = openGetRequestFollowingRedirects(
		 url, allowedHosts, maximumRedirects, {}, cancellation, session, connection, request, status,
		 originPolicyIndices, nullptr, transport, true, &receivedUrl) ;
	// 各hopの公開宛先・同一origin・取消しに失敗した本文を公開しない
	if( requestError != 0) {
		return requestError ;
	}

	// HTML取得は条件付き304やbinary responseを成功としない
	if( status != HTTP_STATUS_OK) {
		return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
	}

	// HTMLまたは非実行scriptの用途別MIME検証結果
	const NativeError mimeError = validateLiveHtmlContentType( request.get(), transport, script) ;
	// Content-Type／charset確認前に本文を読み始めない
	if( mimeError != 0) {
		return mimeError ;
	}

	const std::uint64_t maximumBytes = script ? 64U * 1024U : 2U * 1024U * 1024U ;	// 用途別raw上限
	std::vector<std::byte> received ;												// 上限内のnetwork本文
	// 有限raw本文の受信結果。失敗時は根拠を発行しない
	const NativeError	   bodyError = consumeResponse(
		 request.get(), maximumBytes,
		 [&received]( const std::span<const std::byte> chunk) {
			 received.insert( received.end(), chunk.begin(), chunk.end()) ;
			 return static_cast<NativeError>( 0) ;
		 },
		 []( const std::uint64_t, const std::uint64_t) {}, cancellation, nullptr, transport, true) ;
	// 取消し、長さ超過、途中失敗を部分HTMLとして扱わない
	if( bodyError != 0) {
		return bodyError ;
	}

	std::wstring	  decoded ;	// 厳密UTF-8から変換した一page本文
	// 共通UTF-8変換の元HRESULT
	const NativeError decodeError = decodeUtf8Body( received, decoded) ;
	// 不正UTF-8・埋込みNULをHTML normalizerへ渡さない
	if( decodeError != 0) {
		return decodeError ;
	}

	std::string rawCopy ;	// Evidence確定前に割当てを完了する原byte copy
	// Hash照合用の出力はUTF-16から再符号化せず原byteを保持する
	if( raw != nullptr) {
		rawCopy.reserve( received.size()) ;
		// Byte順とBOMを含む応答全体をそのまま複製する
		for( const auto byte : received) {
			rawCopy.push_back( static_cast<char>( byte)) ;
		}
	}

	// 取得根拠の確定直前に観測した取消し結果
	const NativeError finalCancellation = checkCancellation( cancellation) ;
	// Decode完了後の取消しにも成功ledgerを発行しない
	if( finalCancellation != 0) {
		return finalCancellation ;
	}

	// 検証済み実取得だけをsessionへ結合した結果
	const NativeError evidenceError =
		appendSourceEvidence( resourceId, originPolicyIndices, networkObservation( false)) ;
	// 取得根拠を確定できない本文・最終URLは公開しない
	if( evidenceError != 0) {
		return evidenceError ;
	}

	text	 = std::move( decoded) ;
	finalUrl = std::move( receivedUrl) ;
	// 成功根拠と同じ応答の原byteだけを公開する
	if( raw != nullptr) {
		*raw = std::move( rawCopy) ;
	}

	// 成功したraw本文の実byte数だけを親の合計予算へ渡す
	if( byteCount != nullptr) {
		*byteCount = received.size() ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在のsource session policyで固定form POSTのUTF-8 metadataを取得する。Source policy付きform POSTでUTF-8
 *        metadataを取得する。Redirectとcacheを使わず、成功した一POSTごとに取得根拠を記録する。Form bodyはUIまたはlogへ渡さない
 * @param[in] url 取得する絶対HTTPS URL。 固定metadata endpointの絶対HTTPS URL
 * @param[in] resourceId Policyに登録済みのmetadata resource ID。 組み込みMetadata resource ID
 * @param[in] formBody 2 KiB以下のASCII form body。機密値を含めてはならない
 * @param[in] maximumBytes 応答bodyの上限byte数。 応答body上限byte数
 * @param[out] text 成功時のUTF-16 text。失敗時は空にする。 成功時のNULを含まないUTF-16 text
 * @return 取得、UTF-8変換、取得根拠記録の成功時は0、失敗時はHRESULT bit pattern。 取得、変換、根拠記録の成功時は0、失敗時はHRESULT
 * @note Redirectとcacheを使用せず、`application/x-www-form-urlencoded`だけを送信する
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::postFormUtf8TextForSource( const std::wstring_view url,
														  const std::wstring_view resourceId,
														  const std::string_view  formBody,
														  const std::uint64_t	  maximumBytes,
														  std::wstring			 &text)
{
	text.clear() ;
	// 初期metadata専用経路にはPOSTを登録していない。別APIへのfallbackを拒否する
	if( metadataExecution_ != nullptr) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::span<const std::wstring_view> allowedHosts ;		// 用途別の組み込みhost群
	std::uint32_t					   maximumRedirects{} ;	// 0だけを許可するpolicy値
	const NativeError				   resolveError =
		// Policy解決結果
		resolveSourceHosts( resourceId, allowedHosts, maximumRedirects) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( resolveError != 0) {
		return resolveError ;
	}

	// POST用途混同とredirect許可を拒否する
	if( maximumRedirects != 0U ||
	   !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::vector<std::byte>			   bytes ;					// POST responseのUTF-8 body
	std::vector<std::uint32_t>		   originPolicyIndices ;	// 成功した一originのopaque index
	OfficialHttpAcquisitionObservation observation ;			// Cacheを使用しないPOSTの実取得経路
	const NativeError				   fetchError =
		fetchPostFormResource( url, allowedHosts, formBody, maximumBytes, bytes, originPolicyIndices,
							  observation) ;	// 取得結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( fetchError != 0) {
		return fetchError ;
	}

	const NativeError decodeError = decodeUtf8Body( bytes, text) ;	// 厳密なUTF-8変換結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( decodeError != 0) {
		return decodeError ;
	}

	const NativeError evidenceError =
		// 取得根拠確定結果
		appendSourceEvidence( resourceId, originPolicyIndices, observation) ;
	// POST の取得根拠を保持できなければ metadata 本文を破棄する
	if( evidenceError != 0) {
		text.clear() ;
	}

	return evidenceError ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在のsource session policyでbinary catalogを保存して根拠を記録する。Source policy付きbinary catalogを取得する
 *        Cache再検証を含む成功後だけopaque取得根拠を確定する
 * @param[in] url 取得する絶対HTTPS URL
 * @param[in] resourceId Policyに登録済みのmetadataまたは署名resource ID。 Metadataまたは署名resource ID
 * @param[in] maximumBytes 応答bodyの上限byte数。 応答body上限byte数
 * @param[in] outputFile 書込み可能で現在位置が先頭の所有外file handle。 書込み可能な所有外file handle
 * @param[in] progressCallback 保存済みbyte数と総byte数の通知先。 保存進捗通知先
 * @return 取得、保存、根拠記録の成功時は0、失敗時はHRESULT bit pattern
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::downloadCatalogForSource(
	const std::wstring_view url, const std::wstring_view resourceId,
	const std::uint64_t maximumBytes, const HANDLE outputFile,
	const HttpDownloadProgressCallback &progressCallback)
{
	// 専用modeはbinary保存先handleを受理しない
	if( metadataExecution_ != nullptr) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::span<const std::wstring_view> allowedHosts ;		// 用途別の組み込みhost群
	std::uint32_t					   maximumRedirects{} ;	// Resourceに登録されたredirect上限
	const NativeError				   resolveError =
		// Policy解決結果
		resolveSourceHosts( resourceId, allowedHosts, maximumRedirects) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( resolveError != 0) {
		return resolveError ;
	}

	// Binary catalog では metadata と detached signature の用途だけを許可する
	if( !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::METADATA) &&
	   !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::DETACHED_SIGNATURE)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::vector<std::uint32_t>		   originPolicyIndices ;	// 成功したopaque origin経路
	OfficialHttpAcquisitionObservation observation ;			// 実際のnetwork／cache取得経路
	const NativeError				   downloadError = downloadCatalogToFile(
		 url, allowedHosts, maximumRedirects, maximumBytes, outputFile, progressCallback,
		 originPolicyIndices, observation) ;	// Catalog取得結果
	return downloadError == 0 ? appendSourceEvidence( resourceId, originPolicyIndices, observation)
							  : downloadError ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現在のsource session policyでpayloadを保存して根拠を記録する。Source policy付きpayloadを取得する。Payload保存成功後だけ同じ
 *        scan sessionへ根拠を追加する
 * @param[in] url 取得する絶対HTTPS URL
 * @param[in] resourceId Policyに登録済みのpayload resource ID。 組み込みpayload resource ID
 * @param[in] maximumBytes 応答bodyの上限byte数。 応答body上限byte数
 * @param[in] outputFile 書込み可能で現在位置が先頭の所有外file handle。 書込み可能な所有外file handle
 * @param[in] progressCallback 受信済みbyte数と判明した総byte数の通知先。 保存進捗通知先
 * @param[in] cancellationCallback 空または取消し状態を返す非blocking関数。 空または取消し状態の確認先
 * @return 取得、保存、根拠記録の成功時は0、失敗時はHRESULT bit pattern
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::downloadForSource(
	const std::wstring_view url, const std::wstring_view resourceId,
	const std::uint64_t maximumBytes, const HANDLE outputFile,
	const HttpDownloadProgressCallback &progressCallback,
	const HttpCancellationCallback	   &cancellationCallback)
{
	// 行flagやresource名にかかわらず専用modeからpayloadを取得しない
	if( metadataExecution_ != nullptr) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::span<const std::wstring_view> allowedHosts ;		// 用途別の組み込みhost群
	std::uint32_t					   maximumRedirects{} ;	// Resourceに登録されたredirect上限
	const NativeError				   resolveError =
		// Policy解決結果
		resolveSourceHosts( resourceId, allowedHosts, maximumRedirects) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( resolveError != 0) {
		return resolveError ;
	}

	// Payload 用 resource として登録されていない対象は取得しない
	if( !sourceResourceHasKind( resourceId, OfficialSourceResourceKind::PAYLOAD)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	std::vector<std::uint32_t> originPolicyIndices ;	// 成功したopaque origin経路
	const NativeError		   downloadError = downloadToFile(
		 url, allowedHosts, maximumRedirects, maximumBytes, outputFile, progressCallback,
		 cancellationCallback, originPolicyIndices) ;	// Payload取得結果
	// Payloadはcatalog cacheを使わず、成功時だけnetwork本文の確定時刻を作る
	const OfficialHttpAcquisitionObservation observation =
		downloadError == 0 ? networkObservation( false) : OfficialHttpAcquisitionObservation{} ;
	return downloadError == 0 ? appendSourceEvidence( resourceId, originPolicyIndices, observation)
							  : downloadError ;
}

//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 固定文脈の空JSON/query POSTを一回だけ非永続で読む
 * @param[in] post builderだけが作る固定source request
 * @param[in] checkpoint 同grantのclock/lease/取消しを検査する同期関数
 * @param[in] cancellation 元workerの取消し照会
 * @param[in] consume session内だけのUTF-16本文を同期解釈する関数
 * @param[out] observation 要求数/本文量/statusの閉実数。失敗でも保持
 * @param[out] addresses 全公開DNS検証済みのmetadata宛先数
 * @return HTTP/UTF-8/同期解釈成功0、元HRESULT
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::postEmptyJsonQuery(
	const OfficialEmptyJsonQueryPost &post, const std::function<NativeError()> &checkpoint,
	const HttpCancellationCallback						&cancellation,
	const std::function<NativeError( std::wstring_view)> &consume,
	OfficialAuxiliaryHttpObservation &observation, std::uint32_t &addresses)
{
	observation = {} ;
	addresses	= 0U ;
	// metadata専用modeや不完全制御から別用途POSTへfallbackしない
	if( metadataExecution_ || !post.valid() || !checkpoint || !consume) {
		return E_ACCESSDENIED ;
	}

	const auto &transport = testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 同じ低位I/O
	ParsedUrl	parsed ;																// 公開metadata起点
	auto		error = parseHttpsUrlComponents( post.url(), parsed) ;					// HTTPS/443/credential無し
	// 固定endpoint以外の注入をHTTPへ流さない
	if( error != 0 || parsed.host != L"cdnta.asus.com") {
		return error != 0 ? error : E_ACCESSDENIED ;
	}

	error = checkpoint() ;
	// 停止後にDNSを実行しない
	if( error != 0) {
		return error ;
	}

	OfficialPublicDestinationEvidence destination ;	// metadata宛先の全address検証
	error =
		validatePublicOfficialDestination( parsed.host, transport.resolveDestination, destination) ;
	// 一つでも非publicならproxy経由でも送らない
	if( error != 0) {
		return error ;
	}

	addresses = destination.addressCount ;
	InternetHandle			   session( nullptr) ;		// source POSTだけの所有handle
	InternetHandle			   connection( nullptr) ;	// 同source接続
	InternetHandle			   response( nullptr) ;		// 本文scopeだけのresponse
	DWORD					   status{} ;				// 原HTTP status
	const EmptyJsonPostContext context{&post, &checkpoint,
									   &observation} ;	// 任意method/header/bodyはない
	error = openGetRequest( parsed, session, connection, response, {}, status, nullptr, transport,
						   WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH, false, nullptr, nullptr, nullptr,
						   &context) ;
	observation.httpStatus = status ;
	// redirectを含むHTTP拒否は元FACILITY_HTTPへ保つ
	if( error == 0) {
		error = validateOfficialHttpResponseStatus( status, false, false) ;
	}

	// 失敗本文やLocationをtokenとして解析しない
	if( error != 0) {
		return error ;
	}

	std::vector<std::byte> body ;	// 16KiB内だけで生存する秘密本文
	std::wstring		   text ;	// 同scopeだけの復号値
	struct ClearBody {
		/// 消去対象の原byte所有値
		std::vector<std::byte> &body ;
		/// 消去対象の復号所有値
		std::wstring		   &text ;
		/**
		 * @brief 今回所有した二bufferだけを消去する
		 */
		~ClearBody()
		{
			SecureZeroMemory( body.data(), body.size()) ;
			SecureZeroMemory( text.data(), text.size() * sizeof( wchar_t)) ;
		}
	} clear{body, text} ; // 全return/例外で本文を保持しない
	error = consumeResponse(
		response.get(), 16384U,
		[&]( const std::span<const std::byte> bytes) {
			body.insert( body.end(), bytes.begin(), bytes.end()) ;
			return NativeError{} ;
		},
		[]( std::uint64_t, std::uint64_t) {}, cancellation, nullptr, transport, true, nullptr,
		nullptr, &observation, &checkpoint) ;
	// 応答は元byteの厳密UTF-8としてだけ読む
	if( error == 0) {
		error = decodeUtf8Body( body, text) ;
	}

	return error != 0 ? error : consume( text) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Record限定grantが所有するexact targetへ有限のGET取得を行います
 * @param[in,out] request Claim済みgrantのURLを所有する`READY` request。成否にかかわらず消費します
 * @param[in] outputFile 書込み可能で現在位置が先頭の所有外file handle
 * @param[in] progressCallback 受信済みbyte数と判明した総byte数の通知先
 * @param[in] cancellationCallback 空または取消し状態を返す非blocking関数
 * @param[out] destinationEvidence 成功時にだけURL非保持の宛先検証結果
 * @return 全hop検証・HTTP 200・有限受信・flush・grant終端の全成功時は0、それ以外はHRESULT bit pattern
 * @note Dynamic同一originは2回、固定payload hostへの一方向移行だけを許可します。System・per-user proxy設定を尊重し、serverの既定
 *       credential、Cookie、任意header、bodyを送信しません。AMDの同元公式ページだけ初回の参照元に使います。索引attestation出自だけは同grantの私有封印exact route・失効
 *       leaseを再照合します。一般のhost追加や公開DTO自己申告ではこのbranchを作れません。毎hopの公開DNSと実byte検査を維持します
 *       WiXでは元アンカーの単独Location付き301と所定の最終200を順に要求します
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::downloadDelegatedGet(
	OfficialDelegatedGetRequest &request, const HANDLE outputFile,
	const HttpDownloadProgressCallback &progressCallback,
	const HttpCancellationCallback	   &cancellationCallback,
	OfficialPublicDestinationEvidence  &destinationEvidence)
{
	destinationEvidence = {} ;
	const OfficialHttpTransport &transport =
		testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 一requestで固定するI/O表
	// 終端と秘密消去の成功時だけ元診断を返す失敗経路
	const auto finishFailure = [&request]( const OfficialDownloadGrantState outcome,
										  const NativeError				   error) noexcept {
		const NativeError finishError =
			// Grantとrequestの終端結果
			request.finish( outcome, error) ;
		return finishError == 0 ? error : finishError ;
	} ;

	// Ready request、保存先、callback、WinHTTP表、resolverのどれかが欠ければ送信しない
	if( request.state() != OfficialDelegatedGetState::READY || outputFile == nullptr ||
	   outputFile == INVALID_HANDLE_VALUE || !progressCallback || !transport.open ||
	   !transport.connect || !transport.openRequest || !transport.setTimeouts ||
	   !transport.setOption || !transport.addHeaders || !transport.sendRequest ||
	   !transport.receiveResponse || !transport.queryHeaders || !transport.queryAvailable ||
	   !transport.readData || !transport.closeHandle || !transport.resolveDestination ||
	   (testTransport_ && !transport.utcNow)) {
		const NativeError invalid =
			// 入力またはI/O表の診断
			static_cast<NativeError>( E_INVALIDARG) ;
		// Claim済みのREADY requestだけは失敗終端と秘密消去を必須にする
		if( request.state() == OfficialDelegatedGetState::READY) {
			return finishFailure( OfficialDownloadGrantState::FAILED, invalid) ;
		}

		return invalid ;
	}

	std::wstring_view exactTarget ;									// Requestの一回開始中だけ借りる秘密完全URL
	const NativeError beginError = request.beginGet( exactTarget) ;	// 一回GET開始結果
	// 同じrequestの再開始または所有権不整合を送信しない
	if( beginError != 0) {
		return beginError ;
	}

	try {
		std::uint32_t					   auxiliaryAddresses{} ;	// metadataの実公開DNS件数
		const std::function<NativeError()> checkpoint = [&]() -> NativeError {
			const auto cancelled = checkCancellation( cancellationCallback) ;	// 同worker取消し
			// 取消しの元診断を時計で上書きしない
			if( cancelled != 0) {
				return cancelled ;
			}

			const auto now =
				testTransport_ ? transport.utcNow() : currentUtcSeconds() ;	// 各送信直前UTC
			return request.validateStartDeadline( now) ;
		} ;
		// 元private grantの閉resolverだけを一度実行する
		if( const auto *plan = request.anonymousCdnPlan()) {
			OfficialEmptyJsonQueryPost post ;								// 固定source文脈だけの補助要求
			auto resolutionError = makeAsusAnonymousCdnPost( *plan, post) ;	// 公開値のpure構築
			OfficialAnonymousCdnResolution resolved ;						// 永続化しない同response結果
			// 元public値が不正ならHTTPを始めない
			if( resolutionError == 0) {
				resolutionError = postEmptyJsonQuery(
					post, checkpoint, cancellationCallback,
					[&]( const std::wstring_view body) {
						return parseAsusAnonymousCdnResponse( body, *plan, resolved) ;
					},
					request.auxiliary_, auxiliaryAddresses) ;
			}

			// 解釈後も元lease/時計/取消しを再検査してから封印する
			if( resolutionError == 0) {
				resolutionError = checkpoint() ;
			}

			// 原query/record/epochへ結んだ値だけを同grantに封印する
			if( resolutionError == 0) {
				resolutionError = request.acceptAnonymousCdnResolution(
					resolved, testTransport_ ? transport.utcNow() : currentUtcSeconds()) ;
			}

			// 不完全解決をcanonical GETやretryへ落とさない
			if( resolutionError != 0) {
				return finishFailure(
					resolutionError == static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))
						? OfficialDownloadGrantState::CANCELLED
						: OfficialDownloadGrantState::FAILED,
					resolutionError) ;
			}

			exactTarget = request.targetUrl_.view() ;
		}

		const OfficialSourcePolicy *const policy = officialSourcePolicyForProvider(
			// Grantに再結合した組み込みpolicy
			request.providerId()) ;
		const OfficialSourceResourcePolicy *const payloadResource =
			policy == nullptr
				? nullptr
				: findOfficialSourceResource(
					  *policy, request.payloadResourceId()) ;	// Cross-originで使う固定payload境界
		const bool signedIndex = request.origin() ==
								 OfficialDownloadGrantOrigin::
									 SIGNED_INDEX_COLLECTOR_ATTESTATION ;	// 私有grantが決めた出自
		// Grant発行後もProviderとpayload resource用途を組み込みregistryへ再照合する
		if( !signedIndex && (policy == nullptr || payloadResource == nullptr ||
							payloadResource->kind != OfficialSourceResourceKind::PAYLOAD ||
							payloadResource->allowedHosts.empty() ||
							payloadResource->maximumRedirects > MAXIMUM_REDIRECTS)) {
			return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
								 static_cast<NativeError>( E_ACCESSDENIED)) ;
		}

		const auto wixDestination =
			// 元索引に封印した転送先です
			request.signedWixRedirectDestination() ;
		// WiX対象の転送封印が不成立なら、別方式のGETやDNSへ進みません
		if( wixDestination && wixDestination->empty()) {
			return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED, E_ACCESSDENIED) ;
		}

		InternetHandle				   session( nullptr) ;		// 最終responseのsystem proxy session
		InternetHandle				   connection( nullptr) ;	// 最終responseのconnection handle
		InternetHandle				   response( nullptr) ;		// 本文を受信する最終response handle
		SecretOfficialUrl			   redirectTarget ;			// 現在のLocationから得た秘密完全URL
		SecretOfficialUrl			   dynamicOrigin ;			// 未登録起点の小文字host
		std::vector<SecretOfficialUrl> visitedRequests ;		// 循環検出後にzero clearするhost／path key
		visitedRequests.reserve( MAXIMUM_REDIRECTS + 1U) ;
		std::uint32_t redirectCount{} ;			// 全originを通算した完了redirect数
		std::uint32_t dynamicRedirectCount{} ;	// 未登録originから発生したredirect数
		std::uint32_t fixedRedirectCount{} ;	// 固定payload originから発生したredirect数
		std::uint32_t validatedAddressCount{
			auxiliaryAddresses} ;				// 全hopでpublicと確定したaddress合計
		bool				  fixedRoute{} ;	// 固定payload allowlistへ移行済みの場合true
		DWORD				  finalStatus{} ;	// 本文を読む最終HTTP status
		CollectorRedirectWait wixWait ;			// 別の送信へ渡さず、同じ301の判定に使う待機です
		const std::function<void( HINTERNET, DWORD)> observeWixRetry =
			[&request, &transport, &wixWait, &redirectCount]( HINTERNET response, DWORD status) {
				// 元アンカーの301と、いずれかの配布元からの混雑応答だけを対象とします
				if( (status == HTTP_STATUS_MOVED && redirectCount == 0U) || status == 429U ||
				   status == 503U) {
					wixWait				  = readCollectorRedirectWait( response, transport) ;
					request.payloadRetry_ = {wixWait.notBeforeUtcSeconds, status,
											 wixWait.needsReview} ;
				}
			} ; // 同じ要求中だけ受信handleと数値の所有先を借用します

		// Exact targetと最大5回のLocationを順に検証し、最終responseで終了する
		while( true) {
			const std::uint64_t hopUtcSeconds =
				testTransport_ ? transport.utcNow() : currentUtcSeconds() ;	// Hop開始直前UTC
			const NativeError deadlineError =
				// 30秒安全余裕の再検証結果
				request.validateStartDeadline( hopUtcSeconds) ;
			// 期限不足または時計異常後にURL解析・DNS・HTTP処理を開始しない
			if( deadlineError != 0) {
				const OfficialDownloadGrantState outcome =
					hopUtcSeconds == 0U
						? OfficialDownloadGrantState::FAILED
						: OfficialDownloadGrantState::GRANT_EXPIRED ;	// 時計と期限を分離
				return finishFailure( outcome, deadlineError) ;
			}

			const std::wstring_view currentTarget =
				// 現在hopの秘密URL
				redirectCount == 0U ? exactTarget : redirectTarget.view() ;
			ParsedUrl				   parsed ;					// 現在hopの秘密host・path・query
			const SecretParsedUrlScope parsedScope( parsed) ;	// 参照終了時にcomponentを消去
			const NativeError		   parseError = parseHttpsUrlComponents(
				 currentTarget, parsed) ;	// HTTPS・443・credentialなしの検証結果
			// 一hopでも基本URL構文が不正なら後続hopを作らない
			if( parseError != 0) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED, parseError) ;
			}

			// 索引由来は同じDNS／HTTPへ進む前に封印したexact URL順だけを受理する
			if( signedIndex &&
			   request.validateSignedIndexHop( currentTarget, redirectCount, false) != 0) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED, E_ACCESSDENIED) ;
			}

			std::uint32_t fixedOriginIndex{} ;	// 一意に一致した固定payload host index
			const bool	  inFixedAllowlist =
				!signedIndex && findAllowedHostIndex( parsed.host, payloadResource->allowedHosts,
													 fixedOriginIndex) ;	// 固定origin照合結果
			// 従来live起点のdynamic／fixed境界は索引branchの権限で変更しない
			if( !signedIndex) {
				// 起点が固定payload hostでない場合はそのoriginを動的直結対象として固定する
				if( redirectCount == 0U) {
					fixedRoute = inFixedAllowlist ;
					// 未登録起点のhostだけを後続の同一origin照合用に秘密保持する
					if( !fixedRoute) {
						dynamicOrigin.replace( std::wstring{parsed.host}) ;
					}
				} else {
					// 固定payloadへ移行後はallowlist外originへ戻るredirectを拒否する
					if( fixedRoute && !inFixedAllowlist) {
						return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
											 static_cast<NativeError>( E_ACCESSDENIED)) ;
					}

					// Dynamic origin中は同一hostか、審査済み固定payload hostへの一方向移行だけを許可する
					if( !fixedRoute && parsed.host != dynamicOrigin.view() && !inFixedAllowlist) {
						return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
											 static_cast<NativeError>( E_ACCESSDENIED)) ;
					}

					// 審査済み固定hostへ到達した後はdynamic originを再許可しない
					if( !fixedRoute && inFixedAllowlist) {
						fixedRoute = true ;
					}
				}
			}

			std::wstring requestKey = parsed.host + L"\n" + parsed.pathQuery ;	// 秘密循環検出key
			const bool	 alreadyVisited =
				std::any_of( visitedRequests.begin(), visitedRequests.end(),
							[&requestKey]( const SecretOfficialUrl &visited) {
								return visited.view() == requestKey ;
							}) ; // Host・path・queryが完全一致する既訪問判定
			// 同じrequest targetへの循環は回数以内でも拒否する
			if( alreadyVisited) {
				SecureZeroMemory( requestKey.data(), requestKey.size() * sizeof( wchar_t)) ;
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
									 nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED)) ;
			}

			visitedRequests.emplace_back( std::move( requestKey)) ;
			OfficialPublicDestinationEvidence hopDestination ;	// 現在hopのURL非保持宛先結果
			const NativeError				  destinationError =
				validatePublicOfficialDestination( parsed.host, transport.resolveDestination,
												  hopDestination) ;	// 現在hopのSSRF宛先検証結果
			// 全addressがpublicでないhopへはsystem proxy経由でも送信しない
			if( destinationError != 0) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED, destinationError) ;
			}

			validatedAddressCount += hopDestination.addressCount ;
			const NativeError cancellationError =
				// 現在hopのWinHTTP session作成前取消し結果
				checkCancellation( cancellationCallback) ;
			// 取消し後にproxyまたはdestinationへのhandleを作らない
			if( cancellationError != 0) {
				return finishFailure( OfficialDownloadGrantState::CANCELLED, cancellationError) ;
			}

			InternetHandle	  currentSession( nullptr) ;	// 現在hopのsystem proxy session
			InternetHandle	  currentConnection( nullptr) ;	// 現在hopのconnection handle
			InternetHandle	  currentResponse( nullptr) ;	// 現在hopのresponse handle
			DWORD			  currentStatus{} ;				// 現在hopのHTTP status
			const NativeError requestError = openGetRequest(
				parsed, currentSession, currentConnection, currentResponse, {}, currentStatus,
				nullptr, transport, WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH, false, nullptr, nullptr,
				nullptr, nullptr, &checkpoint, wixDestination ? &observeWixRetry : nullptr,
				static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS),
				redirectCount == 0U ? request.signedAmdProductReferer()
									: nullptr) ;	// 初回だけ同元ページを渡す
			// HTTP API失敗で部分fileを成功として閉じない
			if( requestError != 0) {
				const bool expiredTarget =
					// 再解決を許す最初の期限付き公式GETの応答だけを失効とする
					redirectCount == 0U && request.canReresolveExpiringTarget() &&
					(currentStatus == HTTP_STATUS_DENIED ||
					 currentStatus == HTTP_STATUS_FORBIDDEN) &&
					requestError == validateOfficialHttpResponseStatus( currentStatus, false, true) ;
				return finishFailure( expiredTarget ? OfficialDownloadGrantState::GRANT_EXPIRED
												   : OfficialDownloadGrantState::FAILED,
									 requestError) ;
			}

			// WiXは同じ元アンカーが指定先を単独の301で返した場合だけ二件目へ進みます
			if( wixDestination && redirectCount == 0U) {
				const auto redirectError = verifyExactPayloadRedirect(
					currentResponse.get(), currentStatus, *wixDestination, transport,
					&wixWait) ;	// 同じ応答で既に観測した待機を使います
				// 待機、元200への変更や別の転送では次の接続を行いません
				if( redirectError != 0) {
					return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
										 redirectError) ;
				}

				redirectTarget.replace( std::wstring{*wixDestination}) ;
				++redirectCount ;
				continue ;
			}

			// Redirect以外のresponseに到達したら所有handleとstatusを本文受信へ移す
			if( !isRedirectStatus( currentStatus)) {
				session		= std::move( currentSession) ;
				connection	= std::move( currentConnection) ;
				response	= std::move( currentResponse) ;
				finalStatus = currentStatus ;
				break ;
			}

			// 指定先の再転送を読まず、WiXを従来の有限転送方式へ切り替えません
			if( wixDestination) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
									 nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED)) ;
			}

			// Application全体の5 redirect上限を超えるLocationは読み取らない
			if( redirectCount >= MAXIMUM_REDIRECTS) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
									 nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED)) ;
			}

			// 固定payload originからのredirectはresourceの審査済み上限までに限る
			if( !signedIndex && fixedRoute) {
				// 現在responseが固定resourceの上限を使い切った場合はLocationを追跡しない
				if( fixedRedirectCount >= payloadResource->maximumRedirects) {
					return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
										 nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED)) ;
				}

				++fixedRedirectCount ;
			}
			// 旧dynamic起点だけへ従来の2回制限を適用する
			else if( !signedIndex) {
				// 旧dynamic起点だけへ従来の2回制限を適用する
				// 未登録originから開始するredirectはcross-origin移行を含め最大2回に限る
				if( dynamicRedirectCount >= 2U) {
					return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
										 nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED)) ;
				}

				++dynamicRedirectCount ;
			}

			std::wstring	  location ;	// WinHTTP responseから取り出す未検証の秘密Location
			const NativeError locationError = queryRedirectLocation(
				// 有限Location取得結果
				currentResponse.get(), location, transport) ;
			// Location取得失敗時は現在responseの本文や別URLを使わない
			if( locationError != 0) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED, locationError) ;
			}

			redirectTarget.replace( std::move( location)) ;
			++redirectCount ;
		}

		const NativeError statusError = validateOfficialHttpResponseStatus(
			finalStatus, false, false) ;	// Redirect以外の最終200限定結果
		// 最終200以外の本文をpayloadとして保存しない
		if( statusError != 0) {
			return finishFailure( OfficialDownloadGrantState::FAILED, statusError) ;
		}

		// 索引routeの途中に200を返す応答を別の最終payloadへ読み替えない
		if( signedIndex &&
		   request.validateSignedIndexHop( redirectCount == 0U ? exactTarget : redirectTarget.view(),
										  redirectCount, true) != 0) {
			return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED, E_ACCESSDENIED) ;
		}

		// 索引の期待media typeは共通の有限header readerで実最終応答へ照合する
		if( signedIndex) {
			const auto contentType = collectorHeader( response.get(), WINHTTP_QUERY_CONTENT_TYPE,
													 transport) ;	// 原最終header
			// 欠損・重複・形式不一致では本文を保存しない
			if( !contentType ||
			   !matchesOfficialPayloadContentType( *contentType, request.expectedContentType())) {
				return finishFailure( OfficialDownloadGrantState::TARGET_REJECTED,
									 HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
			}
		}

		const NativeError receiveError = consumeResponse(
			response.get(), request.maximumBytes(),
			[outputFile]( const std::span<const std::byte> chunk) {
				DWORD written{} ;	// 今回のchunkでfileへ書込み済みのbyte数
				// 受信chunkの書込み失敗をHTTP成功へ変換しない
				if( WriteFile( outputFile, chunk.data(), static_cast<DWORD>( chunk.size()), &written,
							 nullptr) == FALSE) {
					return nativeErrorFromWin32( GetLastError()) ;
				}

				// Partial writeを完全なpayloadとして扱わない
				if( written != static_cast<DWORD>( chunk.size())) {
					return nativeErrorFromWin32( ERROR_WRITE_FAULT) ;
				}

				return static_cast<NativeError>( 0) ;
			},
			progressCallback, cancellationCallback, nullptr, transport) ;
		// 取消しとそれ以外の受信／保存失敗を別のgrant結果へ保持する
		if( receiveError != 0) {
			const NativeError cancelled =
				// 取消し固定診断
				static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED)) ;
			const OfficialDownloadGrantState outcome =
				receiveError == cancelled ? OfficialDownloadGrantState::CANCELLED
										  : OfficialDownloadGrantState::FAILED ;	// 受信終端区分
			return finishFailure( outcome, receiveError) ;
		}

		// File systemに受信内容を固定できなければ検査用取得成功にしない
		if( FlushFileBuffers( outputFile) == FALSE) {
			return finishFailure( OfficialDownloadGrantState::FAILED,
								 nativeErrorFromWin32( GetLastError())) ;
		}

		const NativeError finishError = request.finish(
			OfficialDownloadGrantState::ACQUIRED_FOR_INSPECTION, 0) ;	// Grant成功と秘密URL消去結果
		// Request終端を固定できなければ受信成功だけを返さない
		if( finishError != 0) {
			return finishError ;
		}

		destinationEvidence.addressCount	= validatedAddressCount ;
		destinationEvidence.locallyResolved = true ;
		return 0 ;
	} catch( const std::bad_alloc &) {
		return finishFailure( OfficialDownloadGrantState::FAILED,
							 static_cast<NativeError>( E_OUTOFMEMORY)) ;
	} catch( ...) {
		// Callbackや内部境界の未知例外をworker外へ漏らさずgrantを閉じる
		return finishFailure( OfficialDownloadGrantState::FAILED, static_cast<NativeError>( E_FAIL)) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief UTF-8 catalog resourceを上限とcache再検証付きで取得する。UTF-8 text resourceを上限付きで取得する。UTF-8の妥当性と応答上限を検証し
 *        てから出力を更新する
 * @param[in] url 取得する絶対HTTPS URL
 * @param[in] allowedHosts 接続を許可する完全一致hostまたは先頭`.`付きdomain suffix。 許可する公式host
 * @param[in] maximumRedirects 許可する有限redirect回数。 許可するredirect回数
 * @param[in] maximumBytes 応答bodyの上限byte数
 * @param[out] text 成功時のUTF-16 text。失敗時は空にする
 * @param[out] originPolicyIndices 成功時の起点から最終originまでのopaque index群。 成功時のopaque origin経路
 * @param[out] observation 成功時に実利用したnetwork／cache経路とUTC
 * @return 成功時は0、失敗時はHRESULT bit pattern
 * @note UTF-8 BOMは任意で一つだけ許可し、戻り値から除去する
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getUtf8Text( const std::wstring_view					 url,
											const std::span<const std::wstring_view> allowedHosts,
											const std::uint32_t maximumRedirects,
											const std::uint64_t maximumBytes, std::wstring &text,
											std::vector<std::uint32_t>		   &originPolicyIndices,
											OfficialHttpAcquisitionObservation &observation) const
{
	text.clear() ;
	originPolicyIndices.clear() ;
	observation = {} ;
	std::vector<std::byte> bytes ;	// Cacheまたはnetworkから取得したUTF-8 body
	const std::uint64_t	   effectiveLimit =
		   metadataExecution_ != nullptr ? std::min( maximumBytes, MetadataSearchLimits{}.resourceBytes)
										 : maximumBytes ;	// Cache読取りも固定上限以内
	const int receiveTimeoutMilliseconds =
		// 通常のAMD公式検索だけに短い受信待ちを使用する
		metadataExecution_ == nullptr && sourceProviderId_ == AMD_PROVIDER_ID
			? AMD_METADATA_RECEIVE_MILLISECONDS
			: static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS) ;
	const NativeError fetchError =	// Cacheを含むcatalog取得結果
		fetchCatalogResource(
			useCatalogCache_, url, allowedHosts, maximumRedirects, effectiveLimit,
			[]( const std::uint64_t, const std::uint64_t) {}, bytes, originPolicyIndices,
			observation, metadataExecution_,
			testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT, testCacheAccess_,
			receiveTimeoutMilliseconds) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( fetchError != 0) {
		return fetchError ;
	}

	return decodeUtf8Body( bytes, text) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Binary catalogをcache再検証して呼出し側のfile handleへ保存する。Binary catalogをcache再検証してfileへ保存する。Cache本文も
 *        Providerの署名・hash検証へ渡す保護一時fileへ毎回複写し、cacheだけを信頼判定に使用しない
 * @param[in] url 取得する絶対HTTPS URL
 * @param[in] allowedHosts 接続を許可する完全一致hostまたは先頭`.`付きdomain suffix。 許可する公式host
 * @param[in] maximumRedirects 許可する有限redirect回数。 許可するredirect回数
 * @param[in] maximumBytes 応答bodyの上限byte数。 応答body上限byte数
 * @param[in] outputFile 書込み可能で現在位置が先頭の所有外file handle。 書込み可能な所有外file handle
 * @param[in] progressCallback 保存済みbyte数と総byte数の通知先。 保存進捗通知先
 * @param[out] originPolicyIndices 成功時の起点から最終originまでのopaque index群。 成功時のopaque origin経路
 * @param[out] observation 成功時に実利用したnetwork／cache経路とUTC
 * @return 保存とflush成功時は0、失敗時はHRESULT bit pattern
 * @note 呼出し後もcatalogのschema、hash、署名等をProviderが毎回再検証する
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::downloadCatalogToFile(
	const std::wstring_view url, const std::span<const std::wstring_view> allowedHosts,
	const std::uint32_t maximumRedirects, const std::uint64_t maximumBytes, const HANDLE outputFile,
	const HttpDownloadProgressCallback &progressCallback,
	std::vector<std::uint32_t>		   &originPolicyIndices,
	OfficialHttpAcquisitionObservation &observation) const
{
	originPolicyIndices.clear() ;
	observation = {} ;
	// 出力 handle、callback、redirect・取得上限の不正を保存前に拒否する
	if( outputFile == nullptr || outputFile == INVALID_HANDLE_VALUE || !progressCallback ||
	   maximumRedirects > MAXIMUM_REDIRECTS || maximumBytes == 0) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	std::vector<std::byte> content ;	// Cacheまたはnetworkから取得したbinary catalog
	const NativeError	   fetchError =	// Catalog取得とcache検証結果
		fetchCatalogResource( useCatalogCache_, url, allowedHosts, maximumRedirects, maximumBytes,
							 progressCallback, content, originPolicyIndices, observation) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( fetchError != 0) {
		return fetchError ;
	}

	// WriteFile の長さ範囲を超える catalog は narrowing せず拒否する
	if( content.size() > std::numeric_limits<DWORD>::max()) {
		return nativeErrorFromWin32( ERROR_FILE_TOO_LARGE) ;
	}

	DWORD written{} ;	// WriteFileが保存したcatalog byte数
	// Catalog 本文の書込み失敗を Windows の診断値で返す
	if( WriteFile( outputFile, content.data(), static_cast<DWORD>( content.size()), &written,
				 nullptr) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// 本文の全 byte を保存できなければ書込み成功と扱わない
	if( written != static_cast<DWORD>( content.size())) {
		return nativeErrorFromWin32( ERROR_WRITE_FAULT) ;
	}

	// Catalog 出力の flush 失敗も保存失敗として返す
	if( FlushFileBuffers( outputFile) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief HTTPS payloadを呼出し側が所有するfile handleへ保存する。HTTPS payloadをfile handleへ保存する。呼出し側がCREATE_NEWで作成し
 *        たfileへ順次保存する
 * @param[in] url 取得する絶対HTTPS URL
 * @param[in] allowedHosts 接続を許可する完全一致hostまたは先頭`.`付きdomain suffix。 許可する公式host
 * @param[in] maximumRedirects 許可する有限redirect回数。 許可するredirect回数
 * @param[in] maximumBytes 応答bodyの上限byte数
 * @param[in] outputFile 書込み可能で現在位置が先頭の所有外file handle。 書込み可能な所有外file handle
 * @param[in] progressCallback 受信済みbyte数と判明した総byte数の通知先。 受信進捗通知先
 * @param[in] cancellationCallback 空または取消し状態を返す非blocking関数。 空または取消し状態の確認先
 * @param[out] originPolicyIndices 成功時の起点から最終originまでのopaque index群。 成功時のopaque origin経路
 * @param[in] collectorInspection 収集検査だけでpublic同一origin・cookie／credential無効を追加する
 * @param[out] transfer 収集専用だけの実転送観測です。他用途では拒否します
 * @param[in] checkpoint 非null時は収集専用の同session期限を実send直前にも検査します
 * @param[in] collectorRedirectUrl 空または収集専用の審査済み転送先です。非空時は二つのexact hostと最大一回を要求します
 * @param[in] redirectShape 明示転送の元パスと最終配布の対応です。ZIPでは転送先が必須です
 * @param[in] productPage 同一のAMD配布を掲載した確認済み公式ページ。空は参照元なし
 * @return 保存とflush成功時は0、失敗時はHRESULT bit pattern
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::downloadToFile(
	const std::wstring_view url, const std::span<const std::wstring_view> allowedHosts,
	const std::uint32_t maximumRedirects, const std::uint64_t maximumBytes, const HANDLE outputFile,
	const HttpDownloadProgressCallback &progressCallback,
	const HttpCancellationCallback	   &cancellationCallback,
	std::vector<std::uint32_t> &originPolicyIndices, const bool collectorInspection,
	CollectorHttpTransferObservation *transfer, const std::function<NativeError()> *checkpoint,
	const std::wstring_view collectorRedirectUrl, const CollectorPayloadRedirectShape redirectShape,
	const std::wstring_view productPage) const
{
	originPolicyIndices.clear() ;
	CollectorHttpTransferObservation ignored ;	// 観測不要の旧callerにも同じ保存処理を使います
	CollectorHttpTransferRecorder	 recorder(
		   transfer != nullptr ? *transfer : ignored,
		CollectorHttpTransferStage::PAYLOAD) ;	// 完了はflush後だけです
	// 無効な保存先と取得 policy・callback の不備を送信前に拒否する
	if( maximumRedirects > MAXIMUM_REDIRECTS || maximumBytes == 0 || outputFile == nullptr ||
	   outputFile == INVALID_HANDLE_VALUE || !progressCallback ||
	   (transfer != nullptr && !collectorInspection) ||
	   (collectorInspection && maximumRedirects > 2U) ||
	   (checkpoint != nullptr && (!collectorInspection || !*checkpoint)) ||
	   (redirectShape != CollectorPayloadRedirectShape::SAME_EXE_PATH &&
		(redirectShape != CollectorPayloadRedirectShape::FILE_ID_ZIP ||
		 collectorRedirectUrl.empty()))) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	// 収集で掲載を照合した公式AMD直接EXEだけに参照元を送ります
	if( !productPage.empty() &&
	   (!collectorInspection || maximumRedirects != 0U || !collectorRedirectUrl.empty() ||
		!isAmdProductDownloadRoute( productPage, url))) {
		return E_ACCESSDENIED ;
	}

	// 明示転送を審査した元配布と、起点・転送先の順で固定した二つのoriginへ限定します
	if( !collectorRedirectUrl.empty()) {
		ParsedUrl original ;	// 元配布の検証済みcomponent
		ParsedUrl delegated ;	// 同じ取得でだけ許す転送先component
		// Hostの部分一致や代替URL表記を転送条件へ入れません
		if( !collectorInspection || maximumRedirects != 1U || allowedHosts.size() != 2U ||
		   parseHttpsUrl( url, allowedHosts, original) != 0 ||
		   parseHttpsUrl( collectorRedirectUrl, allowedHosts, delegated) != 0 ||
		   original.host != allowedHosts[0] || delegated.host != allowedHosts[1] ||
		   original.host == delegated.host ||
		   url != L"https://" + original.host + original.pathQuery ||
		   collectorRedirectUrl != L"https://" + delegated.host + delegated.pathQuery) {
			return static_cast<NativeError>( E_INVALIDARG) ;
		}

		const bool validPaths =
			// EXEとZIPは各形式で閉じたパスの対応を要求します
			redirectShape == CollectorPayloadRedirectShape::FILE_ID_ZIP
				? validCollectorZipRedirectPaths( original.pathQuery, delegated.pathQuery)
				: original.pathQuery == delegated.pathQuery &&
					  original.pathQuery.find_first_not_of(
						  L"/ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-") ==
						  std::wstring::npos &&
					  original.pathQuery.find( L"//") == std::wstring::npos &&
					  original.pathQuery.find( L"/./") == std::wstring::npos &&
					  original.pathQuery.find( L"/../") == std::wstring::npos &&
					  original.pathQuery.ends_with( L".exe") ;
		// 元リンクと転送先を同じ公式配布へ結べる場合だけ要求を開始します
		if( !validPaths) {
			return static_cast<NativeError>( E_INVALIDARG) ;
		}
	}

	const NativeError cancellationError =
		// Network開始前の取消し確認結果
		checkCancellation( cancellationCallback) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( cancellationError != 0) {
		return cancellationError ;
	}

	InternetHandle	   session( nullptr) ;		// Requestと同じ期間保持するsession handle
	InternetHandle	   connection( nullptr) ;	// Requestと同じ期間保持するconnection handle
	InternetHandle	   request( nullptr) ;		// Response bodyを読み取るrequest handle
	DWORD			   status{} ;				// Payload requestで許可するHTTP 200 status
	const auto		  &transport = collectorInspection && testTransport_
									   ? *testTransport_
									   : NATIVE_HTTP_TRANSPORT ;	// 旧経路へ試験表を流用しない
	const std::wstring referer( productPage) ;						// WinHTTP呼出しの間だけ使う終端付き公開ページ
	const NativeError  requestError = openGetRequestFollowingRedirects(
		 url, allowedHosts, maximumRedirects, {}, cancellationCallback, session, connection, request,
		 status, originPolicyIndices, nullptr, transport, collectorInspection, nullptr,
		 collectorInspection, collectorInspection ? &recorder : nullptr, checkpoint,
		 collectorRedirectUrl, static_cast<int>( RECEIVE_TIMEOUT_MILLISECONDS),
		 // 転送なしの同一配布へだけ送る
		 referer.empty() ? nullptr : referer.c_str()) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( requestError != 0) {
		return requestError ;
	}

	const NativeError statusError =	// Payload最終応答も200だけを許可し、部分応答を拒否する
		validateOfficialHttpResponseStatus( status, false, false) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( statusError != 0) {
		return statusError ;
	}

	const NativeError receiveError = consumeResponse(
		request.get(), maximumBytes,
		[outputFile]( const std::span<const std::byte> chunk) {
			DWORD written{} ;	// WriteFileが保存したchunk byte数
			// 受信 chunk の書込み失敗時は payload 保存を中止する
			if( WriteFile( outputFile, chunk.data(), static_cast<DWORD>( chunk.size()), &written,
						 nullptr) == FALSE) {
				return nativeErrorFromWin32( GetLastError()) ;
			}

			// Chunk の一部しか書けなければ完全な payload として扱わない
			if( written != static_cast<DWORD>( chunk.size())) {
				return nativeErrorFromWin32( ERROR_WRITE_FAULT) ;
			}

			return static_cast<NativeError>( 0) ;
		},
		progressCallback, cancellationCallback, nullptr, transport, collectorInspection, nullptr,
		collectorInspection ? &recorder : nullptr) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( receiveError != 0) {
		return receiveError ;
	}

	// 保存終了前の取消しとcallback障害を元診断のまま保持します
	if( collectorInspection) {
		const auto cancelled = checkCancellation( cancellationCallback) ;	// 同終端の元診断です
		// Callback例外のE_UNEXPECTEDを取消しへ置き換えません
		if( cancelled != 0) {
			return cancelled ;
		}
	}

	auto flush = &FlushFileBuffers ;	// 同じ取得handleの全保存を確定するOS境界です
#ifdef DRIVERCRATE_REGISTRY_JOB_TESTING
	// 故障注入は専用targetの収集保存だけへ限定します
	if( collectorInspection && collectorFlushProbe_ != nullptr) {
		flush = collectorFlushProbe_ ;
	}
#endif
	// Payload 出力を flush できなければ取得完了を返さない
	if( flush( outputFile) == FALSE) {
		return nativeErrorFromWin32( GetLastError()) ;
	}

	// Flush待機中の取消しを完全精算へ進めません
	if( collectorInspection) {
		const auto contentType =
			// 同じ最終応答だけを読み、生ヘッダーを結果へ残さない
			collectorHeader( request.get(), WINHTTP_QUERY_CONTENT_TYPE, transport) ;
		const auto cancelled = checkCancellation( cancellationCallback) ;	// 終端の同じ停止です
		// 停止診断を成功に上書きしません
		if( cancelled != 0) {
			return cancelled ;
		}

		auto payloadOctetStream =
			CollectorPayloadOctetStream::NONE ;	// 単独の実応答値だけを保持します
		// 従来の汎用媒体型を現応答から確認します
		if( contentType && *contentType == L"application/octet-stream") {
			payloadOctetStream = CollectorPayloadOctetStream::APPLICATION ;
		}
		// 別名を従来値に置き換えず、同じ最終応答の実値を保持します
		else if( contentType && *contentType == L"binary/octet-stream") {
			payloadOctetStream = CollectorPayloadOctetStream::BINARY ;
		}

		recorder.complete( payloadOctetStream, contentType && *contentType == L"application/zip") ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 収集adapterの実HTMLまたは指定公開JSONを同一originで有限取得する
 * @param[in] url 検査済み起点URL
 * @param[in] host 小文字exact host
 * @param[in] cancellation 同じ取消し
 * @param[out] text 成功200の厳密UTF-8本文。失敗時空
 * @param[out] finalUrl 同じ成功本文の実最終URL。相対hrefのbase専用で、失敗時空
 * @param[out] observation 任意の同原byte観測です。Nullなら追加hashを計算せず、失敗時は空です
 * @param[out] transfer 任意の私有転送観測です。失敗時も実数とUNKNOWNを保持します
 * @param[out] raw 任意の同原本文です。成功時だけ所有権を渡し、失敗時空です
 * @param[in] collectorJson 閉model API、固定GooGet索引またはWCH固定APIをJSONで読む場合true
 * @param[in] allowRedirects 許可された旧形式だけ同一origin二回まで追随します。WCHとGooGetは常に転送なしです
 * @return 全受信成功0、拒否HRESULT。組み込みledgerを発行しない
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCollectorInspectionPage(
	std::wstring_view url, std::wstring_view host, const HttpCancellationCallback &cancellation,
	std::wstring &text, std::wstring &finalUrl, CollectorInspectionPageObservation *observation,
	CollectorHttpTransferObservation *transfer, std::vector<std::byte> *raw,
	const bool collectorJson, const bool allowRedirects)
{
	const auto kind = collectorJson ? CollectorInspectionPageKind::JSON
									: CollectorInspectionPageKind::HTML ;	// 従来の用途と媒体型です
	return getCollectorInspectionPageImpl( url, host, cancellation, text, finalUrl, observation,
										  transfer, raw, kind, allowRedirects) ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIPの公式一覧へ送る完全URLを公開機種と対象OSから構成する
 * @param[in] model 符号化する前の公式公開機種名
 * @param[in] os Windowsクライアントx64の公式選択肢
 * @return 元値が有効なら一意なHTTPS URL、不正な機種・OSなら空
 * @throws std::bad_alloc URLの所有領域を確保できない場合
 * @note 通信や配布の取得許可を発行しない
 */
//------------------------------------------------------------------------------
std::wstring makeAsusModelDriverZipListUrl( const std::wstring_view	  model,
										   const AsusModelDriverZipOs os)
{
	const auto osId = asusModelDriverZipOsId( os) ;	// 公式一覧と元配布行で共通の選択値
	// 不正な機種名と未知のOSからは公式要求を組み立てない
	if( !validAsusModelDriverZipModel( model) || osId.empty()) {
		return {} ;
	}

	std::wstring url = L"https://" ;	// 唯一の公式起点に閉じたURL
	url.append( ASUS_DRIVER_LIST_HOST).append( ASUS_DRIVER_LIST_PATH) ;
	url.append( L"?website=global&model=") ;
	// 公式一覧のqueryではASCII空白を+で表し、他の元機種文字はそのまま保持する
	for( const wchar_t c : model) {
		url.push_back( c == L' ' ? L'+' : c) ;
	}

	url.append( L"&osid=").append( osId).append( L"&siteID=www&sitelang=en") ;
	return url ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASUSの公開機種名とWindows x64の選択値から構成した一つの公式一覧を取得します
 * @param[in] model 符号化前の公式公開機種名です
 * @param[in] os 一覧要求に結ぶWindowsクライアントx64の公式選択肢です
 * @param[in] cancellation 同じ収集workerの期限と取消しです
 * @param[out] text 成功時だけ厳密UTF-8を復号したJSON本文です
 * @param[out] finalUrl 成功時だけ同じ固定要求の完全URLです
 * @param[out] observation 任意の成功応答の原時刻・hashです。失敗時は空です
 * @param[out] transfer 任意のHTTPの実数です。失敗時も元statusと受信量を保持します
 * @param[out] raw 任意の応答原byteです。成功時だけ渡します
 * @return HTTPS・公開DNS・転送0・HTTP200・JSON・有限全受信成功時は0です
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCollectorAsusModelDriverZipList(
	const std::wstring_view model, const AsusModelDriverZipOs os,
	const HttpCancellationCallback &cancellation, std::wstring &text, std::wstring &finalUrl,
	CollectorInspectionPageObservation *observation, CollectorHttpTransferObservation *transfer,
	std::vector<std::byte> *raw)
{
	const auto url = makeAsusModelDriverZipListUrl( model, os) ;	// 原観測の読戻しと共通の固定URL
	return getCollectorInspectionPageImpl(
		url, ASUS_DRIVER_LIST_HOST, cancellation, text, finalUrl, observation, transfer, raw,
		CollectorInspectionPageKind::ASUS_MODEL_DRIVER_ZIP_LIST, false) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 収集頁のHTTPS、公開DNS、応答型と原byte観測を共通処理します
 * @param[in] url 検査するHTTPS起点です。型付き一覧では元値から構成した固定URLです
 * @param[in] host 固定の小文字DNS hostです
 * @param[in] cancellation 同じworkerの期限と取消しです
 * @param[out] text 全受信と厳密UTF-8復号に成功した本文です
 * @param[out] finalUrl 成功時の最終URLです
 * @param[out] observation 任意の成功応答原byteの観測です。失敗時は空です
 * @param[out] transfer 任意のHTTP実数です。失敗時も元statusと受信量を保持します
 * @param[out] raw 任意の成功応答の原byteです
 * @param[in] kind 収集頁の媒体型と固定経路の区分です
 * @param[in] allowRedirects 従来の対応形式だけ同一originの転送を許す場合trueです
 * @return 同じ元応答を全検査できた場合は0、それ以外は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCollectorInspectionPageImpl(
	std::wstring_view url, std::wstring_view host, const HttpCancellationCallback &cancellation,
	std::wstring &text, std::wstring &finalUrl, CollectorInspectionPageObservation *observation,
	CollectorHttpTransferObservation *transfer, std::vector<std::byte> *raw,
	const CollectorInspectionPageKind kind, const bool allowRedirects)
{
	text.clear() ;
	finalUrl.clear() ;
	CollectorHttpTransferObservation ignored ;	// 旧callerも実I/Oの意味は同じです
	CollectorHttpTransferRecorder	 recorder(
		   transfer != nullptr ? *transfer : ignored,
		CollectorHttpTransferStage::PAGE) ;	// 未送信を含めUNKNOWNから始めます
	// 原本文を旧proofから引き継ぎません
	if( raw != nullptr) {
		raw->clear() ;
	}

	// 失敗や再使用時に以前の成功観測を残しません
	if( observation != nullptr) {
		*observation = {} ;
	}

	const bool asusDriverList =
		// 型付き公式一覧です
		kind == CollectorInspectionPageKind::ASUS_MODEL_DRIVER_ZIP_LIST ;
	const bool collectorJson = kind != CollectorInspectionPageKind::HTML ;	// 対応するJSON媒体型です
	// 型付き構成が成立しなかった入力は、DNSやHTTPを開始せず拒否します
	if( asusDriverList && url.empty()) {
		return E_INVALIDARG ;
	}

	const std::array<std::wstring_view, 1U> hosts{host} ;	// 外部定義の一hostです
	ParsedUrl parsed ;										// 共通照合で確定した接続先を用途の判定にも使います
	try {
		// Cache・metadata専用・旧ledger付きclientや共通HTTPS検証の失敗を接続前に拒否する
		if( useCatalogCache_ || metadataExecution_ != nullptr || sourceScanSessionId_ != 0U ||
		   parseHttpsUrl( url, hosts, parsed) != 0) {
			return E_ACCESSDENIED ;
		}
	} catch( ...) {
		// 共通URL検証中の例外も取得開始前の拒否として扱う
		return E_ACCESSDENIED ;
	}

	const std::wstring_view pathQuery{parsed.pathQuery} ;				// 構造検査済みの配布元pathとqueryです
	const auto path = pathQuery.substr( 0U, pathQuery.find( L'?')) ;	// 固定endpointの比較対象です
	const bool asusEndpoint = parsed.host == ASUS_DRIVER_LIST_HOST &&
							  // 型付き一覧の固定起点です
							  path == ASUS_DRIVER_LIST_PATH ;
	// 通常HTMLや従来JSONからの直接指定を型付き一覧の権限に置き換えません
	if( asusDriverList != asusEndpoint) {
		return E_ACCESSDENIED ;
	}

	const bool wchMetadata = parsed.host == WCH_PUBLIC_METADATA_HOST ;	// WCHの公開API専用originです
	// 接続先で専用originを判定し、別表記のhost指定やHTML用途から固定経路を迂回させない
	if( wchMetadata &&
	   (host != WCH_PUBLIC_METADATA_HOST || !collectorJson || !isWchPublicMetadataUrl( url))) {
		return E_ACCESSDENIED ;
	}

	constexpr std::wstring_view REPO_PREFIX =
		L"https://packages.cloud.google.com/yuck/repos/" ;	// 固定の公式GooGetリポジトリ配下です
	constexpr std::wstring_view INDEX_SUFFIX = L"/index" ;	// 索引取得を許可する固定末尾です
	const bool					gooGetIndex =
		collectorJson && host == L"packages.cloud.google.com" && url.starts_with( REPO_PREFIX) &&
		url.ends_with( INDEX_SUFFIX) && url.size() > REPO_PREFIX.size() + INDEX_SUFFIX.size() &&
		url.size() <= REPO_PREFIX.size() + 96U + INDEX_SUFFIX.size() &&
		url.substr( REPO_PREFIX.size(), url.size() - REPO_PREFIX.size() - INDEX_SUFFIX.size())
				.find_first_not_of( L"abcdefghijklmnopqrstuvwxyz0123456789-_") ==
			url.npos ;	// 単一のリポジトリの索引です
	// JSON用途を先に検証した固定API、固定索引と従来の閉model APIに限定する
	if( collectorJson && !asusDriverList && !wchMetadata && !gooGetIndex &&
	   (host != L"www.asus.com" ||
		!url.starts_with(
			L"https://www.asus.com/support/webapi/ProductV2/GetPDBIOS?website=global&model="))) {
		return E_ACCESSDENIED ;
	}

	const auto &transport = testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 同じI/O表
	// 不完全fixtureをnativeで補完せず、HTTP handle作成前に拒否する
	if( !transport.open || !transport.connect || !transport.openRequest || !transport.setTimeouts ||
	   !transport.setOption || !transport.addHeaders || !transport.sendRequest ||
	   !transport.receiveResponse || !transport.queryHeaders || !transport.queryAvailable ||
	   !transport.readData || !transport.closeHandle || !transport.resolveDestination) {
		return E_INVALIDARG ;
	}

	InternetHandle			   session( nullptr) ;		// 全returnで回収するHTTP所有者
	InternetHandle			   connection( nullptr) ;	// 同じ起点の接続
	InternetHandle			   request( nullptr) ;		// 最終response
	DWORD					   status{} ;				// 成功200だけを本文へ渡す
	std::vector<std::uint32_t> origins ;				// 非永続の最大三hop
	std::wstring			   receivedUrl ;			// 同じ応答の相対link base
	const std::uint32_t		   redirectLimit =
		   allowRedirects && !asusDriverList && !gooGetIndex && !wchMetadata
				   ? 2U
				   : 0U ;	// 固定索引と固定APIは転送しません
	// 未知の起点でworkerを長く占有しないよう各同期操作を制限する
	constexpr int METADATA_WAIT_MILLISECONDS = 5'000 ;	// 転送先も同じ上限で配布物は対象外
	auto		  error						 = openGetRequestFollowingRedirects(
		  url, hosts, redirectLimit, {}, cancellation, session, connection, request, status, origins,
		  nullptr, transport, true, &receivedUrl, true, &recorder, nullptr, {},
		  METADATA_WAIT_MILLISECONDS, nullptr, !collectorJson) ;	// 共通GET
	// 同一origin・全public・HTTP200確認前に本文を認定しない
	if( error != 0 || status != HTTP_STATUS_OK) {
		return error != 0 ? error : HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
	}

	// 型付き一覧の観測は構成時の完全な元URLと一致した応答だけに結びます
	if( asusDriverList && receivedUrl != url) {
		return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
	}

	error =
		validateLiveHtmlContentType( request.get(), transport, false, !collectorJson, collectorJson) ;
	// 用途外の媒体型と不正charsetを有限受信前に拒否する
	if( error != 0) {
		return error ;
	}

	std::vector<std::byte> body ;	// 上限2 MiBの原HTTP本文
	error = consumeResponse(
		request.get(), 2ULL * 1024ULL * 1024ULL,
		[&body]( const std::span<const std::byte> chunk) {
			body.insert( body.end(), chunk.begin(), chunk.end()) ;
			return static_cast<NativeError>( 0) ;
		},
		[]( std::uint64_t, std::uint64_t) {}, cancellation, nullptr, transport, true, nullptr,
		&recorder) ;
	// 部分本文をparserへ渡さない
	if( error != 0) {
		return error ;
	}

	std::wstring decoded ;	// 全復号後だけ公開する本文
	error = decodeUtf8Body( body, decoded) ;
	// 不正UTF-8・取消し後には成功本文を設定しない
	if( error == 0) {
		error = checkCancellation( cancellation) ;
	}

	std::wstring bodyHash ;	// 任意観測を要求した同原byteだけのhashです
	// 復号後文字列を再encodeして原HTTP hashと取り違えません
	if( error == 0 && observation != nullptr) {
		// std::byte領域を文字aliasで借用し、同じ原byteを変更せずCNGへ渡します
		error = computeCollectorMetadataSha256(
			{reinterpret_cast<const char *>( body.data()), body.size()}, bodyHash) ;
	}

	// 実受信・MIME・全復号成功後だけ同じcallerへ渡す
	if( error == 0) {
		text	 = std::move( decoded) ;
		finalUrl = std::move( receivedUrl) ;
		// 同じ取得で確定した有限値だけを公開します
		if( observation != nullptr) {
			observation->httpStatus = status ;
			observation->bodyBytes	= body.size() ;
			observation->bodySha256 = std::move( bodyHash) ;
			observation->observedAtUtc =
				std::chrono::floor<std::chrono::seconds>( std::chrono::system_clock::now()) ;
			observation->finalUrl = finalUrl ;
			observation->requestCount =
				transfer != nullptr ? transfer->attemptedRequests() : ignored.attemptedRequests() ;
		}

		// 完全な同一取得の原byteだけをproof所有者へ移します
		if( raw != nullptr) {
			*raw = std::move( body) ;
		}

		recorder.complete() ;
	}

	return error ;
}

//------------------------------------------------------------------------------
/**
 * @brief 認証adapterが公式リンクへ結合した規約を原byteで取得します
 * @param[in] url 元認証textDocumentのexact静的URLです
 * @param[in] host 同公式起点へ照合済みのexact DNS hostです
 * @param[in] exactBytes 元本文byte数です。新staticSectionだけ2MiB、従来は256KiB以内です
 * @param[in] html 明示HTMLの場合trueです。旧profileの使用時上限は256KiBです
 * @param[in] cancellation 同workerの協調停止です
 * @param[out] raw 全受信成功時だけ原byteを保持します。失敗時は空です
 * @param[out] text 全受信・厳密UTF-8成功時だけ全文です。失敗時は空です
 * @param[in] staticSection 独立文書profileを認証adapterが検証した場合だけtrueです
 * @return HTTPS/public DNS/redirect0/HTTP200/固定MIME/全長成功0、拒否時は元HRESULTです
 * @note Cache、通常ledger、永続保存を使用せず、任意公開URL入口にはしません
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getSignedIndexTermsDocument(
	const std::wstring_view url, const std::wstring_view host, const std::uint64_t exactBytes,
	const bool html, const HttpCancellationCallback &cancellation, std::string &raw,
	std::wstring &text, const bool staticSection)
{
	raw.clear() ;
	text.clear() ;
	const std::array<std::wstring_view, 1U> hosts{host} ;	// 元adapterが検証した一hostだけです
	// 規約用途をcacheや既存source ledgerへ混入せず、元有限容量を必要とします
	if( useCatalogCache_ || metadataExecution_ != nullptr || sourceScanSessionId_ != 0U ||
	   exactBytes == 0U ||
	   exactBytes > (html && staticSection ? 2ULL * 1024ULL * 1024ULL : 256ULL * 1024ULL) ||
	   validateOfficialHttpsUrl( url, hosts) != 0U) {
		return E_ACCESSDENIED ;
	}

	const auto &transport = testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 同元I/Oです
	// 完全fixtureの欠損をnativeの通信で補完しません
	if( !transport.open || !transport.connect || !transport.openRequest || !transport.setTimeouts ||
	   !transport.setOption || !transport.addHeaders || !transport.sendRequest ||
	   !transport.receiveResponse || !transport.queryHeaders || !transport.queryAvailable ||
	   !transport.readData || !transport.closeHandle || !transport.resolveDestination) {
		return E_INVALIDARG ;
	}

	InternetHandle			   session( nullptr) ;		// 同期GETの所有sessionです
	InternetHandle			   connection( nullptr) ;	// 同originの所有接続です
	InternetHandle			   request( nullptr) ;		// exact応答の所有handleです
	DWORD					   status{} ;				// HTTP200だけを受理します
	std::vector<std::uint32_t> origins ;				// redirect0の原宛先検証結果です
	auto error = openGetRequestFollowingRedirects( url, hosts, 0U, {}, cancellation, session,
												  connection, request, status, origins, nullptr,
												  transport, true, nullptr, true) ;	// 共通GETです
	// 全public DNSと応答成立の前に規約本文を認定しません
	if( error != 0U || status != HTTP_STATUS_OK) {
		return error != 0U ? error
						   : static_cast<NativeError>(
								 HRESULT_FROM_WIN32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE)) ;
	}

	const auto mime =
		// 全同名headerです
		collectorHeader( request.get(), WINHTTP_QUERY_CONTENT_TYPE, transport) ;
	// HTMLは別の共通MIME検査へ進め、plainのexact MIME契約を保持します
	if( !mime || (html ? validateLiveHtmlContentType( request.get(), transport, false) != 0U
					  : *mime != L"text/plain; charset=utf-8")) {
		return HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
	}

	std::vector<std::byte> body ;	// 元exact容量以下のRAM原byteです
	const std::uint64_t	   maximumBytes =
		   html ? (staticSection ? 2ULL * 1024ULL * 1024ULL : 256ULL * 1024ULL)
				: exactBytes ;	// 新profileだけ2MiBです
	error = consumeResponse(
		request.get(), maximumBytes,
		[&body]( const std::span<const std::byte> chunk) {
			body.insert( body.end(), chunk.begin(), chunk.end()) ;
			return static_cast<NativeError>( 0U) ;
		},
		[]( std::uint64_t, std::uint64_t) {}, cancellation, nullptr, transport,
		true) ;	// 同期中だけbodyを借用します
	// 部分本文や元長不一致を同意不要へ変換しません
	if( error != 0U || body.empty() || (!html && body.size() != exactBytes)) {
		return error != 0U ? error : static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CRC)) ;
	}

	std::wstring decoded ;	// 全byte受信後だけの厳密UTF-8出力です
	error = decodeUtf8Body( body, decoded) ;
	// 取消し後に全文を発行しません
	if( error == 0U) {
		error = checkCancellation( cancellation) ;
	}

	// 全共通検証成立後だけRAMの原byteと全文を一緒に返します
	if( error == 0U) {
		raw.assign( reinterpret_cast<const char *>( body.data()),
				   // 非所有byte境界のlossless表現です
				   body.size()) ;
		text = std::move( decoded) ;
	}

	return error ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定currentを匿名・redirect0・96KiBで取得します
 * @param[in,out] control 同refreshの共有停止・送信・受信状態です
 * @param[out] raw 成功時だけ原byteです。失敗時空です
 * @param[out] status 失敗時も実観測HTTP statusを保持します
 * @param[in] schemaVersion 固定入口を選びます。1は旧配信、2は個別期限の配信です
 * @return 全HTTP検査成功0、拒否時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getSignedIndexCurrent( SignedIndexHttpControl &control,
													  std::vector<std::byte> &raw,
													  std::uint32_t			 &status,
													  const std::uint32_t	  schemaVersion)
{
	// 知らない版を既存の公開入口へ自動で結びません
	if( schemaVersion != 1U && schemaVersion != 2U) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 指定した署名版に対応する固定配布入口です
	const std::wstring_view url =
		schemaVersion == 1U
			? L"https://raw.githubusercontent.com/EnterOgawa/drivercrate/driver-index/index/current.json"
			: L"https://raw.githubusercontent.com/EnterOgawa/drivercrate/driver-index/index/current-v2.json" ;
	return getSignedIndexBytes( url, SignedIndexRole::CURRENT, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 認証済みmanifest由来の固定immutable assetだけを取得します
 * @param[in] manifest 製品または内部RAM検証が発行した不変receiptです
 * @param[in,out] control currentと同じ有限状態です
 * @param[out] raw 成功時だけ原圧縮byteです
 * @param[out] status 実観測HTTP statusです
 * @return 用途・全hop・本文検査成功0、拒否HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getSignedIndexAsset( const AuthenticatedIndexManifest &manifest,
													SignedIndexHttpControl			 &control,
													std::vector<std::byte>			 &raw,
													std::uint32_t					 &status)
{
	const auto &asset = manifest.data().asset ;	// 署名済みのimmutable識別だけです
	// Move元や任意asset名を固定Release以外へ投影しません
	if( asset.tag.empty() || asset.name != "index.json.gz" || asset.sizeBytes == 0U ||
	   asset.sizeBytes > INDEX_ASSET_MAX_BYTES) {
		raw.clear() ;
		status = 0 ;
		return E_INVALIDARG ;
	}

	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring( asset.tag.begin(), asset.tag.end()) +
							 L"/index.json.gz" ;	// Codec認証済みASCII tagです
	return getSignedIndexBytes( url, SignedIndexRole::GZIP, asset.sizeBytes, control, raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 認証tagに結合した固定manifest.jsonだけを匿名取得します
 * @param[in] manifest 原署名と現在UTCの認証済みreceiptです
 * @param[in,out] control 三resourceで共有する固定停止状態です
 * @param[out] raw 全成功時だけ原envelopeです
 * @param[out] status 失敗時も実観測HTTP statusです
 * @return 全検査成功0、元拒否HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getSignedIndexManifestAsset(
	const AuthenticatedIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// Codecで認証済みのimmutable tagです
	// Move済みreceiptや異なるassetを固定manifest取得へ流用しません
	if( asset.tag.empty() || asset.name != "index.json.gz") {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring( asset.tag.begin(), asset.tag.end()) +
							 L"/manifest.json" ;	// 任意URL入力なしです
	return getSignedIndexBytes( url, SignedIndexRole::MANIFEST, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIP索引の固定ポインターを匿名取得します
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw 転送なしで受信に成功した最大96KiBの原バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTP検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getAsusModelZipIndexCurrent( SignedIndexHttpControl &control,
															std::vector<std::byte> &raw,
															std::uint32_t		   &status)
{
	// 署名索引と公開で共通の固定パスをRaw配布元へ結びます
	const std::wstring url =
		L"https://raw.githubusercontent.com/EnterOgawa/drivercrate/driver-index/" +
		std::wstring( ASUS_MODEL_ZIP_INDEX_POINTER.begin(), ASUS_MODEL_ZIP_INDEX_POINTER.end()) ;
	return getSignedIndexBytes( url, SignedIndexRole::CURRENT, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 認証済みの専用Releaseから固定GZipを匿名取得し、署名された実長を照合します
 * @param[in] manifest 専用署名を同じ親v2に結合済みの不変値です
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw HTTPと実長の検査に成功した原圧縮バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTPと実長の検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getAsusModelZipIndexAsset(
	const AuthenticatedAsusModelZipIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 専用署名に結合した元タグ・元サイズです
	// 移動後の欠損や専用名以外を送信前に拒否します
	if( !asset.tag.starts_with( ASUS_MODEL_ZIP_INDEX_TAG_PREFIX) ||
	   asset.name != ASUS_MODEL_ZIP_INDEX_ASSET || asset.sizeBytes == 0U ||
	   asset.sizeBytes > INDEX_ASSET_MAX_BYTES) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 検査済みのASCIIタグと固定名に限って配布先を構成します
	const std::wstring url =
		L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
		std::wstring( asset.tag.begin(), asset.tag.end()) + L"/" +
		std::wstring( ASUS_MODEL_ZIP_INDEX_ASSET.begin(), ASUS_MODEL_ZIP_INDEX_ASSET.end()) ;
	return getSignedIndexBytes( url, SignedIndexRole::GZIP, asset.sizeBytes, control, raw, status,
							   true) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 認証済みの専用Releaseから固定manifest.jsonを匿名取得します
 * @param[in] manifest 専用署名を同じ親v2に結合済みの不変値です
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw HTTP検査に成功した最大96KiBの原バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTP検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getAsusModelZipIndexManifestAsset(
	const AuthenticatedAsusModelZipIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 専用署名に結合した元タグです
	// 移動後の欠損や専用名以外を送信前に拒否します
	if( !asset.tag.starts_with( ASUS_MODEL_ZIP_INDEX_TAG_PREFIX) ||
	   asset.name != ASUS_MODEL_ZIP_INDEX_ASSET) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 検査済みのASCIIタグから同じReleaseにある固定署名ファイルを選びます
	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring( asset.tag.begin(), asset.tag.end()) + L"/manifest.json" ;
	return getSignedIndexBytes( url, SignedIndexRole::MANIFEST, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 二段リンク規約索引の固定ポインターを匿名取得します
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw 転送なしで受信に成功した最大96KiBの原バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTP検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getLinkedTermsIndexCurrent( SignedIndexHttpControl &control,
														   std::vector<std::byte> &raw,
														   std::uint32_t		  &status)
{
	// 既存の公開branchに固定した二段規約の署名ポインターです
	const std::wstring url =
		L"https://raw.githubusercontent.com/EnterOgawa/drivercrate/driver-index/" +
		std::wstring( LINKED_TERMS_INDEX_POINTER.begin(), LINKED_TERMS_INDEX_POINTER.end()) ;
	// 同じ固定パスを公開処理と共用し、currentの転送は認めません
	return getSignedIndexBytes( url, SignedIndexRole::CURRENT, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 認証済みの二段リンク規約索引のReleaseから固定GZipを匿名取得します
 * @param[in] manifest 二段リンク規約の専用署名を同じ親v2に結合済みの不変値です
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw HTTPと署名済み実長の検査に成功した原圧縮バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTPと実長の検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getLinkedTermsIndexAsset(
	const AuthenticatedLinkedTermsIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 専用署名に結合した元タグ・元サイズです
	// 移動後の欠損や専用名以外を送信前に拒否します
	if( !asset.tag.starts_with( LINKED_TERMS_INDEX_TAG_PREFIX) ||
	   asset.name != LINKED_TERMS_INDEX_ASSET || asset.sizeBytes == 0U ||
	   asset.sizeBytes > INDEX_ASSET_MAX_BYTES) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 認証済み元タグの同じ不変Releaseからだけ原GZipを取得します
	const std::wstring url =
		L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
		std::wstring( asset.tag.begin(), asset.tag.end()) + L"/" +
		std::wstring( LINKED_TERMS_INDEX_ASSET.begin(), LINKED_TERMS_INDEX_ASSET.end()) ;
	// 同じ共通HTTPで署名済みの実長まで照合します
	return getSignedIndexBytes( url, SignedIndexRole::GZIP, asset.sizeBytes, control, raw, status,
							   true) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 認証済みの二段リンク規約索引のReleaseから固定manifest.jsonを匿名取得します
 * @param[in] manifest 二段リンク規約の専用署名を同じ親v2に結合済みの不変値です
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw HTTP検査に成功した最大96KiBの原バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTP検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getLinkedTermsIndexManifestAsset(
	const AuthenticatedLinkedTermsIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 専用署名に結合した元タグです
	// 移動後の欠損や専用名以外を送信前に拒否します
	if( !asset.tag.starts_with( LINKED_TERMS_INDEX_TAG_PREFIX) ||
	   asset.name != LINKED_TERMS_INDEX_ASSET) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 認証済みのASCIIタグから同じReleaseにある固定署名ファイルを選びます
	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring( asset.tag.begin(), asset.tag.end()) + L"/manifest.json" ;
	return getSignedIndexBytes( url, SignedIndexRole::MANIFEST, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief Catalog追加配布索引の固定ポインターを転送なしで匿名取得します
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw 全HTTP検査に成功した最大96KiBの原バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTP検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCatalogOverflowIndexCurrent( SignedIndexHttpControl &control,
															   std::vector<std::byte> &raw,
															   std::uint32_t		  &status)
{
	// 認証対象を配布プロファイルの固定ポインターに限定します
	const std::wstring url =
		L"https://raw.githubusercontent.com/EnterOgawa/drivercrate/driver-index/" +
		std::wstring( CATALOG_OVERFLOW_INDEX_POINTER.begin(), CATALOG_OVERFLOW_INDEX_POINTER.end()) ;
	// 公開と共通の固定パスを転送なしで取得します
	return getSignedIndexBytes( url, SignedIndexRole::CURRENT, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 親v2に結合したCatalog追加配布用Releaseの固定GZipを匿名取得します
 * @param[in] manifest 独立署名と同じ親v2への結合を検査した不変値です
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw HTTPと署名済み実長を検査した原圧縮バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return 全検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCatalogOverflowIndexAsset(
	const AuthenticatedCatalogOverflowIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 専用署名に結合した元タグと元サイズです
	// 移動後の欠損や用途外の配布名を送信前に拒否します
	if( !asset.tag.starts_with( CATALOG_OVERFLOW_INDEX_TAG_PREFIX) ||
	   asset.name != CATALOG_OVERFLOW_INDEX_ASSET || asset.sizeBytes == 0U ||
	   asset.sizeBytes > INDEX_ASSET_MAX_BYTES) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 検査済みのASCIIタグと固定名に限って配布先を構成します
	const std::wstring url =
		L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
		std::wstring( asset.tag.begin(), asset.tag.end()) + L"/" +
		std::wstring( CATALOG_OVERFLOW_INDEX_ASSET.begin(), CATALOG_OVERFLOW_INDEX_ASSET.end()) ;
	return getSignedIndexBytes( url, SignedIndexRole::GZIP, asset.sizeBytes, control, raw, status,
							   true) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 親v2に結合したCatalog追加配布用Releaseの固定manifest.jsonを匿名取得します
 * @param[in] manifest 独立署名と同じ親v2への結合を検査した不変値です
 * @param[in,out] control 同じ索引読取りの停止・送信・受信状態です
 * @param[out] raw HTTP検査に成功した最大96KiBの原バイトです。失敗時は空です
 * @param[out] status 実観測HTTP statusです。応答前の失敗時は0です
 * @return HTTP検査成功時は0、失敗時は元HRESULTです
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCatalogOverflowIndexManifestAsset(
	const AuthenticatedCatalogOverflowIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 専用署名に結合した元タグです
	// 移動後の欠損や用途外の配布名を送信前に拒否します
	if( !asset.tag.starts_with( CATALOG_OVERFLOW_INDEX_TAG_PREFIX) ||
	   asset.name != CATALOG_OVERFLOW_INDEX_ASSET) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	// 認証済み元タグの同じ不変Releaseからだけ固定署名ファイルを取得します
	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring( asset.tag.begin(), asset.tag.end()) + L"/manifest.json" ;
	return getSignedIndexBytes( url, SignedIndexRole::MANIFEST, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}
//------------------------------------------------------------------------------
/**
 * @brief 配置付きSFX専用索引の現在署名を固定ポインターから匿名取得する
 * @param[in,out] control 同一の索引取得に使う期限・停止・通信観測
 * @param[out] raw 検査済みHTTP本文の原バイト。失敗時は空
 * @param[out] status 元HTTP状態。応答前に失敗した場合は0
 * @return 成功時は0、失敗時は元HRESULT
 * @note 取得先からの転送を許可しない
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCopyInfIndexCurrent( SignedIndexHttpControl &control,
													   std::vector<std::byte> &raw,
													   std::uint32_t		  &status)
{
	const std::wstring url =
		L"https://raw.githubusercontent.com/EnterOgawa/drivercrate/driver-index/" +
		std::wstring{COPY_INF_INDEX_POINTER.begin(),
					 // 固定の公開索引先
					 COPY_INF_INDEX_POINTER.end()} ;
	return getSignedIndexBytes( url, SignedIndexRole::CURRENT, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ親v2に結合した署名が示す配置付きSFX専用GZipを取得する
 * @param[in] manifest 専用署名と元親を認証した不変値
 * @param[in,out] control 現在署名の取得と共有する期限・停止・通信観測
 * @param[out] raw 署名の実長とHTTP検査が成立した元圧縮。失敗時は空
 * @param[out] status 元HTTP状態。応答前に失敗した場合は0
 * @return 成功時は0、失敗時は元HRESULT
 * @note 元GZipの署名ハッシュと本文は取得後に共通codecが検査する
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCopyInfIndexAsset(
	const AuthenticatedCopyInfIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 認証済みの元タグ・元ファイル名・実長
	// 移動済みの値や用途が異なる配布先を送信前に拒否する
	if( !asset.tag.starts_with( COPY_INF_INDEX_TAG_PREFIX) || asset.name != COPY_INF_INDEX_ASSET ||
	   asset.sizeBytes == 0U || asset.sizeBytes > INDEX_ASSET_MAX_BYTES) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring{asset.tag.begin(), asset.tag.end()} + L"/" +
							 std::wstring{COPY_INF_INDEX_ASSET.begin(),
										  // 元タグに固定した匿名配布先
										  COPY_INF_INDEX_ASSET.end()} ;
	return getSignedIndexBytes( url, SignedIndexRole::GZIP, asset.sizeBytes, control, raw, status,
							   true) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 認証済みの配置付きSFX専用タグから不変の署名ファイルを匿名で取得する
 * @param[in] manifest 同じ親v2と専用用途を認証した不変値
 * @param[in,out] control 同じ公開読戻しの期限・停止・通信観測
 * @param[out] raw 検査した署名ファイルの原バイト。失敗時は空
 * @param[out] status 元HTTP状態。応答前に失敗した場合は0
 * @return 成功時は0、失敗時は元HRESULT
 * @note 原署名の一致は同じ予約の読戻しで別に確認する
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getCopyInfIndexManifestAsset(
	const AuthenticatedCopyInfIndexManifest &manifest, SignedIndexHttpControl &control,
	std::vector<std::byte> &raw, std::uint32_t &status)
{
	const auto &asset = manifest.data().asset ;	// 親v2と専用署名を照合した元タグ
	// 移動後の欠損のある値や別の署名用途からは送信しない
	if( !asset.tag.starts_with( COPY_INF_INDEX_TAG_PREFIX) || asset.name != COPY_INF_INDEX_ASSET) {
		raw.clear() ;
		status = 0U ;
		return E_INVALIDARG ;
	}

	const std::wstring url = L"https://github.com/EnterOgawa/drivercrate/releases/download/" +
							 std::wstring( asset.tag.begin(), asset.tag.end()) +
							 L"/manifest.json" ;	// 元タグに結ぶ不変の署名ファイル
	return getSignedIndexBytes( url, SignedIndexRole::MANIFEST, INDEX_ENVELOPE_MAX_BYTES, control,
							   raw, status) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 索引専用policyを共通URL/DNS/request/streamへ適用します
 * @param[in] url 固定currentか認証済みassetの起点だけです
 * @param[in] role 私有の三用途からMIMEとredirect規則を選びます
 * @param[in] maximumBytes 元codecの正の上限です
 * @param[in,out] control 同一refreshの協調停止状態です
 * @param[out] raw 全成功時の所有原byteです
 * @param[out] status 失敗時も保持する実HTTP statusです
 * @param[in] exactSize trueの場合は実受信長とmaximumBytesの一致も要求します
 * @return 成功0、元拒否診断です。通常cache/ledgerは使いません
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getSignedIndexBytes( const std::wstring_view url,
													const SignedIndexRole	role,
													const std::uint64_t		maximumBytes,
													SignedIndexHttpControl &control,
													std::vector<std::byte> &raw,
													std::uint32_t &status, const bool exactSize)
{
	raw.clear() ;
	status			   = 0 ;
	const bool current = role == SignedIndexRole::CURRENT ;	// 通常currentのredirect0を維持します
	// 署名索引の用途を通常cache、metadata context、Provider ledgerへ混入しません
	if( useCatalogCache_ || metadataExecution_ != nullptr || sourceScanSessionId_ != 0U ||
	   maximumBytes == 0U) {
		return E_ACCESSDENIED ;
	}

	const auto &transport =
		testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 同一所有者の全I/O表です
	// Fixture欠損をnative通信で補完しません
	if( !transport.open || !transport.connect || !transport.openRequest || !transport.setTimeouts ||
	   !transport.setOption || !transport.addHeaders || !transport.sendRequest ||
	   !transport.receiveResponse || !transport.queryHeaders || !transport.queryAvailable ||
	   !transport.readData || !transport.closeHandle || !transport.resolveDestination) {
		return E_INVALIDARG ;
	}

	const std::array<std::wstring_view, 3U> hosts{
		L"raw.githubusercontent.com", L"github.com",
		L"release-assets.githubusercontent.com"} ;		// 索引用途だけのexact originです
	std::wstring					 currentUrl( url) ;	// 期限付きqueryはこの同期処理のRAMだけです
	std::unordered_set<std::wstring> visited ;			// 同じURLへの循環を送信前に拒否します
	std::vector<std::uint32_t>		 origins ;			// 固有hopだけの非機密な検査indexです
	// Currentは一回、assetは最大三redirectの四hopで必ず終了します
	for( std::uint32_t hop = 0U; hop < 4U; ++hop) {
		// DNS/handle生成前に同じ停止を確認します
		if( control.checkpoint() != 0) {
			return control.stopped ;
		}

		ParsedUrl			 parsed ;				// 共通parserが検査した借用先です
		SecretParsedUrlScope clearParsed( parsed) ;	// CDN queryを通常stateへ残しません
		auto				 error = appendValidatedRouteUrl( currentUrl, hosts, visited, origins,
															 parsed) ;	// 共通HTTPS/host/循環検査です
		// 用途違い、任意port、current redirect、CDNからGitHubへの逆戻りを送信前に拒否します
		if( error != 0 || parsed.port != INTERNET_DEFAULT_HTTPS_PORT ||
		   (current && (hop != 0U || parsed.host != hosts[0] || currentUrl != url)) ||
		   (!current &&
			((hop == 0U && parsed.host != hosts[1]) || (hop != 0U && parsed.host != hosts[2])))) {
			return error != 0 ? error : static_cast<NativeError>( E_ACCESSDENIED) ;
		}

		OfficialPublicDestinationEvidence destination ;	// URLを持たない全address検査結果です
		error = validatePublicOfficialDestination( parsed.host, transport.resolveDestination,
												  destination) ;
		// Private/DNS拒否を別の接続やcacheへ迂回しません
		if( error != 0) {
			return error ;
		}

		// Resolver待機中の取消し・期限を送信前に再確認します
		if( control.checkpoint() != 0) {
			return control.stopped ;
		}

		InternetHandle session( nullptr) ;		// 現hopだけの所有sessionです
		InternetHandle connection( nullptr) ;	// 現hopだけの所有接続です
		InternetHandle request( nullptr) ;		// 現hopだけの所有requestです
		DWORD		   observed{} ;				// ABIに合うHTTP status格納先です
		error  = openGetRequest( parsed, session, connection, request, {}, observed, nullptr,
								transport, WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH, true, &control) ;
		status = observed ;
		// 元HTTP/WinHTTP診断を保持し、部分本文を返しません
		if( error != 0) {
			return error ;
		}

		// 索引のredirectだけをexact CDNへ有限追跡します
		if( isRedirectStatus( observed)) {
			// Currentは追跡0、assetも上限到達時に追加送信しません
			if( current || hop >= 3U) {
				return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
			}

			std::wstring location ;	// 同一応答の未検査Locationです
			error = queryRedirectLocation( request.get(), location, transport) ;
			// 欠損・過大・不正Locationで別導線を探索しません
			if( error != 0) {
				return error ;
			}

			currentUrl = std::move( location) ;
			continue ;
		}

		// 無条件GETの304やHTML errorをfresh成功にしません
		if( observed != HTTP_STATUS_OK) {
			return nativeErrorFromWin32( ERROR_WINHTTP_INVALID_SERVER_RESPONSE) ;
		}

		const auto mime		= collectorHeader( request.get(), WINHTTP_QUERY_CONTENT_TYPE,
											  transport) ;	// 全同名MIMEを厳密照合します
		const auto encoding = collectorHeader( request.get(), WINHTTP_QUERY_CONTENT_ENCODING,
											  transport) ;	// 圧縮転送の自動解釈をしません
		// 未知encoding、HTML、MIME parameter差を拒否します
		if( !mime || !encoding || (!encoding->empty() && *encoding != L"identity") ||
		   (current ? !(matchesOfficialPayloadContentType( *mime, L"application/json") ||
						matchesOfficialPayloadContentType( *mime, L"text/plain"))
					: (role == SignedIndexRole::MANIFEST
						   ? !(matchesOfficialPayloadContentType( *mime, L"application/json") ||
							   *mime == L"application/octet-stream")
						   : !(*mime == L"application/gzip" || *mime == L"application/x-gzip" ||
							   *mime == L"application/octet-stream")))) {
			return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		std::vector<std::byte>		   body ;	// 上限+1 probeをconsumerへ渡さない所有本文です
		const HttpCancellationCallback cancellation = [&control]() {
			return control.checkpoint() != 0 ;
		} ; // 元停止はcontrol側へ保持します
		error = consumeResponse(
			request.get(), maximumBytes,
			[&body]( const std::span<const std::byte> chunk) {
				body.insert( body.end(), chunk.begin(), chunk.end()) ;
				return static_cast<NativeError>( 0) ;
			},
			[]( std::uint64_t, std::uint64_t) {}, cancellation, nullptr, transport, true, &control) ;
		// 期限・取消しは共通bool callbackによる診断へ丸めません
		if( control.checkpoint() != 0) {
			return control.stopped ;
		}

		// 部分受信・長さ矛盾・空本文を拒否し、必要な場合は署名長まで照合します
		if( error != 0 || body.empty() || (exactSize && body.size() != maximumBytes)) {
			return error != 0 ? error : nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		raw = std::move( body) ;
		return 0 ;
	}

	return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定latestまたは元宣言に結合したApp Setupだけを取得します
 * @param[in] release Nullはmetadata、非nullは検証する元Setup宣言です
 * @param[in] output Setup専用の非所有書込みfileです
 * @param[in,out] control App更新一回だけの有限期限と取消しです
 * @param[out] result status/待機と成功metadataだけです
 * @return 全HTTP検査成功0、元の拒否診断です
 */
//------------------------------------------------------------------------------
NativeError OfficialHttpClient::getAppUpdateResource( const AppUpdateRelease		   *release,
													 const HANDLE					output,
													 SignedIndexHttpControl		   &control,
													 app_update_detail::HttpResult &result)
{
	result				= {} ;
	const bool metadata = release == nullptr ;	// Nullだけを固定latestへ結びます
	// App更新をProvider/索引の取得資格へ混入させません
	if( useCatalogCache_ || metadataExecution_ != nullptr || sourceScanSessionId_ != 0U ||
	   (metadata
			? output != nullptr
			: (!validAppUpdateRelease( *release) || !output || output == INVALID_HANDLE_VALUE))) {
		return E_INVALIDARG ;
	}

	const auto &transport =
		testTransport_ ? *testTransport_ : NATIVE_HTTP_TRANSPORT ;	// 同じ所有I/Oです
	// 欠損fixtureをWindows通信で補完しません
	if( !transport.open || !transport.connect || !transport.openRequest || !transport.setTimeouts ||
	   !transport.setOption || !transport.addHeaders || !transport.sendRequest ||
	   !transport.receiveResponse || !transport.queryHeaders || !transport.queryAvailable ||
	   !transport.readData || !transport.closeHandle || !transport.resolveDestination) {
		return E_INVALIDARG ;
	}

	const std::array<std::wstring_view, 4U> hosts{
		L"api.github.com", L"github.com", L"objects.githubusercontent.com",
		L"release-assets.githubusercontent.com"} ;	// 固定App配布のhostだけです
	std::wstring					 url = metadata
											   ? L"https://api.github.com/repos/EnterOgawa/drivercrate/releases/latest"
											   : appUpdateAssetUrl( *release) ;		// 任意URLを受け取りません
	std::unordered_set<std::wstring> visited ;										// 循環を送信前に拒否します
	std::vector<std::uint32_t>		 origins ;										// ルート検査の内部値です
	const std::uint64_t maximum = metadata ? 256U * 1024U : release->sizeBytes ;	// 実byte上限です
	bool				mirror{} ;													// 匿名APIの残数0だけが同じ正式版の添付情報へ進めます
	std::optional<AppVersion> tag ;													// latestの転送先と本文の一致を要求します
	// API一回と添付情報の三要求、またはSetupの最大四転送を元期限内に限定します
	for( std::uint32_t hop{}; hop < 5U; ++hop) {
		// DNS前にも取消しと元期限を確認します
		if( control.checkpoint() != 0) {
			return control.stopped ;
		}

		ParsedUrl			 parsed ;				// 秘密queryは同期scope内だけです
		SecretParsedUrlScope clearParsed( parsed) ;	// 終了後にURLを残しません
		auto				 error =
			// 共通URL検査です
			appendValidatedRouteUrl( url, hosts, visited, origins, parsed) ;
		// 起点の固定用途とCDNへの一方向遷移を要求します
		if( error != 0 || parsed.port != INTERNET_DEFAULT_HTTPS_PORT ||
		   (metadata && !mirror && (hop != 0U || parsed.host != hosts[0])) ||
		   (mirror && (hop <= 2U ? parsed.host != hosts[1]
								 : (parsed.host != hosts[2] && parsed.host != hosts[3]))) ||
		   (!metadata && ((hop == 0U && parsed.host != hosts[1]) ||
						  (hop != 0U && parsed.host != hosts[2] && parsed.host != hosts[3])))) {
			return error != 0 ? error : static_cast<NativeError>( E_ACCESSDENIED) ;
		}

		OfficialPublicDestinationEvidence destination ;	// 公開DNSだけの証拠です
		error = validatePublicOfficialDestination( parsed.host, transport.resolveDestination,
												  destination) ;
		// 宛先拒否や停止から別hostへ逃げません
		if( error != 0 || control.checkpoint() != 0) {
			return error != 0 ? error : control.stopped ;
		}

		InternetHandle session( nullptr) ;		// このhopの所有sessionです
		InternetHandle connection( nullptr) ;	// このhopの所有connectionです
		InternetHandle request( nullptr) ;		// このhopの所有requestです
		DWORD		   status{} ;				// 実HTTP statusです
		bool		   exhausted{} ;			// 同じ応答で利用枠の残数0を確認した場合だけ真です
		const std::function<void( HINTERNET, DWORD)> observer = [&result, &transport, &exhausted](
																   HINTERNET response, DWORD code) {
			result.status = code ;
			// 拒否時には要求の所有権が戻らないため応答の有効期間内に残数を読みます
			if( code == 403U || code == 429U) {
				wchar_t remaining[4]{} ;			// 単一の0だけを受けます
				DWORD	size = sizeof( remaining) ;	// 終端込みの容量です
				exhausted =
					transport.queryHeaders( response, WINHTTP_QUERY_CUSTOM, L"X-RateLimit-Remaining",
										   remaining, &size, nullptr) &&
					size == sizeof( wchar_t) && remaining[0] == L'0' ;
			}

			CollectorHttpObservation wait ;	// 共通parserの待機数値だけを使います
			collectorRetryAfter( response, transport, wait) ;
			FILETIME now{} ;	// header観測時の現在UTCです
			GetSystemTimeAsFileTime( &now) ;
			const std::uint64_t ticks = (static_cast<std::uint64_t>( now.dwHighDateTime) << 32U) |
										now.dwLowDateTime ;							// APIからの100ns値です
			constexpr std::uint64_t EPOCH = 116444736000000000ULL ;					// Unix epochとの差です
			const auto utc = ticks <= EPOCH ? 0U : (ticks - EPOCH) / 10000000U ;	// UTC秒です
			result.retryAfterSeconds = wait.retryAfterDelaySeconds ;
			// 絶対待機も観測UTCからの残秒へ結びます
			if( wait.retryAfterUtcSeconds > utc) {
				result.retryAfterSeconds =
					std::max( result.retryAfterSeconds, wait.retryAfterUtcSeconds - utc) ;
			}

			// 不明headerを即時再送の許可にしません
			if( wait.retryAfterNeedsReview) {
				result.retryAfterSeconds =
					std::max<std::uint64_t>( result.retryAfterSeconds, 86400U) ;
			}
		} ; // 任意本文/URLは保存しません
		error = openGetRequest( parsed, session, connection, request, {}, status, nullptr, transport,
							   WINHTTP_AUTOLOGON_SECURITY_LEVEL_HIGH, true, &control, nullptr,
							   nullptr, nullptr, nullptr, &observer) ;
		result.status = status ;
		// 匿名APIの利用上限だけを区別し、通常の拒否や明示待機を再試行しません
		if( metadata && hop == 0U && exhausted && result.retryAfterSeconds == 0U &&
		   control.checkpoint() == 0) {
			mirror = true ;
			url =
				L"https://github.com/EnterOgawa/drivercrate/releases/latest/download/DriverCrate-update.json" ;
			continue ;
		}

		// HTTPの失敗と観測待機をそのまま返します
		if( error != 0) {
			return error ;
		}

		// 固定添付情報とSetupの配布経路だけを追います
		if( isRedirectStatus( status)) {
			// APIの転送と上限超過を送信前に止めます
			if( (metadata && !mirror) || hop == 4U || (mirror && hop >= 3U)) {
				return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
			}

			std::wstring location ;	// 同応答の未検査Locationです
			error = queryRedirectLocation( request.get(), location, transport) ;
			// 不正Locationから探索し直しません
			if( error != 0) {
				return error ;
			}

			// latestから同一repoの正規版への一回の転送だけを許可します
			if( mirror && hop == 1U) {
				// 同じ公開先の正式タグだけを対象とします
				constexpr std::wstring_view PREFIX =
					L"https://github.com/EnterOgawa/drivercrate/releases/download/v" ;
				// 更新情報の名前は固定します
				constexpr std::wstring_view SUFFIX = L"/DriverCrate-update.json" ;
				// 別repoや別assetへの遷移を送信前に拒否します
				if( !location.starts_with( PREFIX) || !location.ends_with( SUFFIX) ||
				   location.size() <= PREFIX.size() + SUFFIX.size()) {
					return E_ACCESSDENIED ;
				}

				const auto version =
					location.substr( PREFIX.size(), location.size() - PREFIX.size() -
													   // 正規表記の版だけです
													   SUFFIX.size()) ;
				// ASCII以外を縮小変換しません
				if( version.find_first_not_of( L"0123456789.") != std::wstring::npos) {
					return E_ACCESSDENIED ;
				}

				std::string ascii ;	// 数字と点に限定した版です
				// 検査済みの文字だけを縮小します
				for( const auto digit : version) {
					ascii.push_back( static_cast<char>( digit)) ;
				}

				tag = parseAppVersion( ascii) ;
				// 無効な版を新しい正式版にしません
				if( !tag) {
					return E_ACCESSDENIED ;
				}
			}

			url = std::move( location) ;
			continue ;
		}

		const auto mime =
			// MIMEだけです
			collectorHeader( request.get(), WINHTTP_QUERY_CONTENT_TYPE, transport) ;
		const auto encoding = collectorHeader( request.get(), WINHTTP_QUERY_CONTENT_ENCODING,
											  transport) ;	// 符号化です
		const bool binaryMime =
			mime &&
			(*mime == L"application/octet-stream" || *mime == L"application/x-msdownload" ||
			 *mime == L"application/x-ms-dos-executable" ||
			 *mime == L"application/vnd.microsoft.portable-executable") ;	// 公式EXEの媒体型です
		// HTTP成功だけでHTMLや未知圧縮を受理しません
		if( status != HTTP_STATUS_OK || !mime || !encoding ||
		   (!encoding->empty() && *encoding != L"identity") ||
		   (metadata ? (!matchesOfficialPayloadContentType( *mime, L"application/json") &&
						!(mirror && *mime == L"application/octet-stream"))
					 : !binaryMime)) {
			return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		std::string					   text ;	// Metadataだけの所有UTF-8です
		const HttpCancellationCallback cancellation = [&control]() {
			return control.checkpoint() != 0 ;
		} ; // 元の期限・取消しを共通streamへ渡します
		error = consumeResponse(
			request.get(), maximum,
			[&text, metadata, output]( const std::span<const std::byte> chunk) {
				// 小さいmetadataだけをRAMへ保持します
				if( metadata) {
					text.append( reinterpret_cast<const char *>( chunk.data()), chunk.size()) ;
					return static_cast<NativeError>( 0) ;
				}

				DWORD written{} ;	// 一chunkで保存した実byte数です
				// 部分保存を成功にせず元file API値を返します
				if( chunk.size() > std::numeric_limits<DWORD>::max() ||
				   !WriteFile( output, chunk.data(), static_cast<DWORD>( chunk.size()), &written,
							  nullptr)) {
					return nativeErrorFromWin32( GetLastError()) ;
				}

				return written == chunk.size() ? 0 : nativeErrorFromWin32( ERROR_WRITE_FAULT) ;
			},
			[]( std::uint64_t, std::uint64_t) {}, cancellation, nullptr, transport, true, &control) ;
		// 同期受信中の停止と部分結果を成功へ変えません
		if( control.checkpoint() != 0 || error != 0) {
			return control.stopped != 0 ? control.stopped : error ;
		}

		// 転送された正式版と本文が一致した場合だけ通常の現用版比較へ戻します
		if( mirror) {
			std::optional<AppUpdateRelease> declared ;	// 取得許可には使わない照合用の値です
			// 元のJSON検査で固定Setupの宣言全体を確認します
			if( !tag ||
			   parseAppUpdateReleaseJson( text, {}, declared).kind != AppUpdateFailureKind::NONE ||
			   !declared || declared->version != *tag) {
				return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
			}
		}

		// 成功metadataだけを所有移転します
		if( metadata) {
			result.metadata = std::move( text) ;
		}

		return 0 ;
	}

	return nativeErrorFromWin32( ERROR_WINHTTP_REDIRECT_FAILED) ;
}
} // namespace drivercrate
