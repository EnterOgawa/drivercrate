//------------------------------------------------------------------------------
/**
 * @file official_zip.cpp
 * @brief 公式ZIP package安全展開実装
 * @version 01.03.00
 * @date 2026/09/03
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
 * Ver.0.1.0    Shunji Ogawa  2026/09/03  新規作成
 * Ver.0.1.0    Shunji Ogawa  2026/09/03  固定subdirectory選択展開追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/03  固定file集合の選択展開追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/04  展開fileのSHA-256確定追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  承認済みコーディング書式へ統一
 * </pre>
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/09/11  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/09/15  Windows区切りZIPを正規化して全path検査へ接続
 * Ver.01.00.02  Shunji Ogawa  2026/10/16  特殊メンバーの所有権・既定動作の契約を明記
 * Ver.01.01.00 Shunji Ogawa  2026/11/05  共通検査・CRC展開を有限memory出力でも再利用
 * Ver.01.01.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.01.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.00 Shunji Ogawa  2026/11/22  規約メンバーの一件展開と原バイト照合を追加
 * Ver.01.03.00 Shunji Ogawa  2026/11/30  指定EXE一件の事前検査と有界ストリーム展開を追加
 * </pre>
 *
 * @note ZIP metadataを全件検証してから、CRC検証付きstream展開を行います。Archive名を絶対pathへ直接連結せず、保護workspace境界を再検証します
 */
//------------------------------------------------------------------------------

#include "platform/official_zip.h"

#include "platform/official_download_workspace.h"
#include "platform/official_file_verifier.h"

#include <Windows.h>
#include <miniz.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <new>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace drivercrate {
namespace {

//------------------------------------------------------------------------------
// 定数定義
//------------------------------------------------------------------------------

constexpr std::size_t	MAXIMUM_ARCHIVE_PATH_BYTES	   = 160 ;			// 受理するentry相対pathの最大byte数
constexpr std::size_t	MAXIMUM_PATH_COMPONENT_BYTES   = 96 ;			// 一path要素の最大byte数
constexpr std::size_t	MAXIMUM_NOTICE_BYTES		   = 64U * 1024U ;	// 規約メンバー一件の展開上限
constexpr std::size_t	MAXIMUM_NOTICE_STATEMENT_BYTES = 512U ;			// 規約指定文の原ASCII最大byte数
constexpr std::uint64_t MAXIMUM_SELECTED_EXECUTABLE_BYTES =
	2ULL * 1024ULL * 1024ULL * 1024ULL ;				// 指定EXE一件の展開上限
constexpr mz_uint16 UNIX_HOST_SYSTEM	= 3 ;			// ZIP made-byのUnix識別値
constexpr mz_uint32 UNIX_FILE_TYPE_MASK = 0170000U ;	// Unix modeのfile type mask
constexpr mz_uint32 UNIX_REGULAR_FILE	= 0100000U ;	// Unix modeの通常file type
constexpr mz_uint32 UNIX_DIRECTORY		= 0040000U ;	// Unix modeのdirectory type

//------------------------------------------------------------------------------
// 内部型定義
//------------------------------------------------------------------------------

/**
 * @brief ZIP内のpath衝突確認で、fileと親directoryを区別する
 */
enum class ZipNodeKind {
	/// 親要素として別entryを保持できるdirectory
	DIRECTORY,
	/// 子要素または同名nodeを許可しない通常file
	FILE,
} ;

/**
 * @brief 大文字小文字を含む元pathと種別を保持し、Windows上の衝突を検出する
 */
struct ZipNode {
	/// Windows上で衝突判定するnode種別
	ZipNodeKind kind ;
	/// 最初に確認した大文字小文字を保持する相対path
	std::string exactName ;
} ;

/**
 * @brief 検証済みの公開entryを、同じarchive内の展開対象indexへ結び付ける
 */
struct ParsedZipEntry {
	/// Miniz central directory上のentry index
	mz_uint			 archiveIndex ;
	/// 呼出し側へ公開できる検証済み情報
	OfficialZipEntry publicEntry ;
} ;

/**
 * @brief 同期ZIP検査中に最初の取消しを保持する
 */
struct ZipCancellation {
	/// 呼出し中だけ借用する非blocking取消し照会。空の場合は未取消し
	const std::function<bool()> &check ;
	/// 明示取消しまたは照会の例外を保持し、以後の照会を止める
	bool						 stopped{} ;

	/**
	 * @brief C callbackから例外を漏らさず取消しを照会する
	 * @return 今回か以前に取消しが成立した場合はtrue
	 */
	[[nodiscard]] bool			 requested() noexcept
	{
		// 一度成立した取消しは以後の照会なしに保持する
		if( !stopped && check) {
			try {
				stopped = check() ;
			} catch( ...) {
				// 照会不能のまま出力を成功させない
				stopped = true ;
			}
		}

		return stopped ;
	}
} ;

/**
 * @brief 取消し付きMiniz readerが同期中に借用する原ZIPと照会状態を保持する
 */
struct ZipReadContext {
	/// コピーせずに参照するZIP原byte全体
	std::span<const std::byte> archive ;
	/// Readerより長く生存する取消し状態。通常入口ではnullptr
	ZipCancellation			  *cancellation ;
} ;

/**
 * @brief 展開callbackが借用する出力handleと、連続書込み位置・最初の失敗を保持する
 */
struct ExtractionContext {
	/// Workspaceが所有権を呼出し側へ渡した出力handle
	HANDLE			 file ;
	/// 次に受理する連続出力offset
	std::uint64_t	 nextOffset ;
	/// Callback内で最初に発生したWin32 error
	NativeError		 error ;
	/// 事前検査で確定したこのfileの最大出力offset
	std::uint64_t	 expectedBytes ;
	/// 指定EXEの取消し状態。通常展開ではnullptr
	ZipCancellation *cancellation ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 書込み先へ原ZIPの指定範囲を供給する
 * @param[in,out] opaque 同期中だけ借用するZipReadContext
 * @param[in] offset 原ZIP内の入力offset
 * @param[out] bytes Minizが用意した書込み先
 * @param[in] byteCount 要求byte数
 * @return 範囲全体を供給した場合はbyteCount。取消しや入力範囲不正は0
 */
//------------------------------------------------------------------------------
[[nodiscard]] size_t readZipBytes( void *opaque, const mz_uint64 offset, void *bytes,
								  const size_t byteCount) noexcept
{
	auto &context = *static_cast<ZipReadContext *>( opaque) ;	// Minizに登録した同期借用状態
	// 取消し後の読み出しと原ZIPの外を参照する要求を拒否する
	if( context.cancellation->requested() || offset > context.archive.size() ||
	   byteCount > context.archive.size() - offset || byteCount == 0) {
		return 0 ;
	}

	std::memcpy( bytes, context.archive.data() + static_cast<std::size_t>( offset), byteCount) ;
	return byteCount ;
}

/**
 * @brief Miniz ZIP readerの終了処理を保証する
 */
class ZipReader final {
public:
	//------------------------------------------------------------------------------
	/**
     * @brief 原ZIPを借用するreaderと任意の取消し付きread callbackを初期化する
     *
     * @param[in] archive Reader存続中に有効なZIP全byte列
     * @param[in] cancellation Reader存続中に有効な取消し状態。通常入口はnullptr
     */
	//------------------------------------------------------------------------------
	explicit ZipReader( const std::span<const std::byte> archive,
					   ZipCancellation				   *cancellation = nullptr) noexcept
		: readContext_{archive, cancellation}
	{
		mz_zip_zero_struct( &archive_) ;
		// 通常ZIPの入口では従来のmemory readerを使用する
		if( cancellation == nullptr) {
			initialized_ =
				mz_zip_reader_init_mem( &archive_, archive.data(), archive.size(), 0) != 0 ;
		} else {
			// 格納形式でもMinizの有界読取りを経由させ、読取り・CRC間で停止可能にする
			archive_.m_pRead	  = readZipBytes ;
			archive_.m_pIO_opaque = &readContext_ ;
			initialized_		  = mz_zip_reader_init( &archive_, archive.size(), 0) != 0 ;
		}
	}

	//------------------------------------------------------------------------------
	/**
     * @brief ZIP readerを終了する
     *
     * 初期化済みreaderの内部allocationだけを解放する
     */
	//------------------------------------------------------------------------------
	~ZipReader()
	{
		// 初期化に成功した ZIP reader だけを終了処理へ渡す
		if( initialized_) {
			mz_zip_reader_end( &archive_) ;
		}
	}

	/**
	 * @brief ZIP内部allocationの終了責務の二重管理を防ぐため、コピー構築を禁止する
	 */
	ZipReader( const ZipReader &) = delete ;
	/**
	 * @brief ZIP内部allocationの終了責務を別個体の状態で上書きさせないため、コピー代入を禁止する
	 */
	ZipReader &operator=( const ZipReader &) = delete ;
	/**
	 * @brief ZIP内部allocationの終了責務を初期化したZIP readerに留めるため、移動構築を禁止する
	 */
	ZipReader( ZipReader &&) = delete ;
	/**
	 * @brief 初期化したZIP readerへの結合を保つため、移動代入による管理状態の置換を禁止する
	 */
	ZipReader		  &operator=( ZipReader &&) = delete ;

	//------------------------------------------------------------------------------
	/**
     * @brief Reader初期化結果を取得する
     *
     * 呼出し側が無効なreaderへMiniz APIを呼ばないために使う
     * @return Central directoryを読めた場合は`true`
     */
	//------------------------------------------------------------------------------
	[[nodiscard]] bool valid() const noexcept
	{
		return initialized_ ;
	}

	//------------------------------------------------------------------------------
	/**
     * @brief Miniz readerを参照する
     *
     * 所有権を移さず、現在scope内の検証と展開にだけ使用する
     * @return 本instanceが所有するMiniz readerへの参照
     */
	//------------------------------------------------------------------------------
	[[nodiscard]] mz_zip_archive &get() noexcept
	{
		return archive_ ;
	}

private:
	/// 指定EXE入口でreaderに登録する原ZIPと取消し照会
	ZipReadContext readContext_ ;
	/// Destructorで終了するMiniz reader状態
	mz_zip_archive archive_{} ;
	/// `true`の場合だけreader終了処理を行う
	bool		   initialized_{} ;
} ;

/**
 * @brief File handleのCloseHandleを保証する
 */
class UniqueFile final {
public:
	//------------------------------------------------------------------------------
	/**
     * @brief Workspaceから受け取ったhandleのscope管理を開始する
     *
     * @param[in] handle CloseHandleで解放する所有file handle
     */
	//------------------------------------------------------------------------------
	explicit UniqueFile( const HANDLE handle) noexcept : handle_( handle)
	{
	}

	//------------------------------------------------------------------------------
	/**
     * @brief 所有file handleを解放する
     *
     * 有効なhandleだけを一度CloseHandleする
     */
	//------------------------------------------------------------------------------
	~UniqueFile()
	{
		// 無効な値を解放APIへ渡さず、保持している有効なresourceの後始末を行う
		if( handle_ != INVALID_HANDLE_VALUE) {
			CloseHandle( handle_) ;
		}
	}

	/**
	 * @brief file HANDLEの解放責務の二重管理を防ぐため、コピー構築を禁止する
	 */
	UniqueFile( const UniqueFile &) = delete ;
	/**
	 * @brief file HANDLEの解放責務を別個体の状態で上書きさせないため、コピー代入を禁止する
	 */
	UniqueFile &operator=( const UniqueFile &) = delete ;
	/**
	 * @brief file HANDLEの解放責務を取得したfile ownerに留めるため、移動構築を禁止する
	 */
	UniqueFile( UniqueFile &&) = delete ;
	/**
	 * @brief 取得したfile ownerへの結合を保つため、移動代入による管理状態の置換を禁止する
	 */
	UniqueFile &operator=( UniqueFile &&) = delete ;

private:
	/// Destructorで解放する所有file handle
	HANDLE handle_{INVALID_HANDLE_VALUE} ;
} ;

//------------------------------------------------------------------------------
// 内部関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief Win32 errorをNativeErrorへ変換する
 *
 * Provider共通結果に元の診断値を保持する
 *
 * @param[in] error Win32 APIまたは検証用error code
 * @return HRESULT_FROM_WIN32で変換したbit pattern
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError nativeErrorFromWin32( const DWORD error) noexcept
{
	return static_cast<NativeError>( HRESULT_FROM_WIN32( error)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASCII文字列を小文字へ変換する
 *
 * Windows file systemの大文字小文字無視による衝突を検出する
 *
 * @param[in] value 検証済みの表示不能情報を含まないASCII文字列
 * @return A～Zだけを小文字化した比較用文字列
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string asciiLower( const std::string_view value)
{
	std::string result( value) ;	// 変換結果を所有する比較key
	std::transform( result.begin(), result.end(), result.begin(), []( const char character) {
		return character >= 'A' && character <= 'Z' ? static_cast<char>( character + ('a' - 'A'))
													: character ;
	}) ;
	return result ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP path要素が安全なWindows通常名か検証する
 *
 * Dot component、禁止文字、末尾dot／space、DOS device名を拒否する
 *
 * @param[in] value Slashを含まないASCII path要素
 * @return Windowsで通常file名として安全な場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isSafeZipComponent( const std::string_view value) noexcept
{
	// 空・長すぎる・dot 要素・曖昧な末尾を持つ ZIP path 要素を拒否する
	if( value.empty() || value.size() > MAXIMUM_PATH_COMPONENT_BYTES || value == "." ||
	   value == ".." || value.back() == '.' || value.back() == ' ') {
		return false ;
	}

	// 全byteを検証し、alternate separatorやADSを構成できる文字を拒否する
	for( const unsigned char character : value) {
		// 印字可能 ASCII 以外と Windows path の禁止文字を拒否する
		if( character < 0x20U || character > 0x7eU ||
		   std::string_view( "<>:\"\\|?*").find( static_cast<char>( character)) !=
			   std::string_view::npos) {
			return false ;
		}
	}

	const std::string stem = asciiLower( value.substr( 0, value.find( '.'))) ;	// 予約名判定用stem
	// 拡張子を除いた名前が Windows の固定予約名なら拒否する
	if( stem == "con" || stem == "prn" || stem == "aux" || stem == "nul") {
		return false ;
	}

	// COM1等の番号付きWindows予約device名を拒否するための条件
	const bool numberedDevice = stem.size() == 4 && stem[3] >= '1' && stem[3] <= '9' ;
	return !numberedDevice || (stem.substr( 0, 3) != "com" && stem.substr( 0, 3) != "lpt") ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP entry名を安全なWorkspace相対pathへ変換する
 *
 * Archive文字encodingを推測せず、安全なASCII subsetだけをWindows pathへ変換する
 *
 * @param[in] rawPath Central directoryが保持するentry名
 * @param[in] directory Directory entryの場合は`true`
 * @param[out] relativePath 成功時の`\\`区切りASCII相対path
 * @param[out] comparisonKey 成功時の小文字`/`区切り比較key
 * @return 成功時は0、不正名またはpath traversalはHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError parseZipPath( const std::string_view rawPath, const bool directory,
									   std::wstring &relativePath, std::string &comparisonKey)
{
	relativePath.clear() ;
	comparisonKey.clear() ;
	// 空・上限超過・絶対 path・逆 slash・埋込み NUL を持つ entry 名を拒否する
	if( rawPath.empty() || rawPath.size() > MAXIMUM_ARCHIVE_PATH_BYTES || rawPath.front() == '/' ||
	   rawPath.front() == '\\' || rawPath.find( '\\') != std::string_view::npos ||
	   rawPath.find( '\0') != std::string_view::npos) {
		return nativeErrorFromWin32( ERROR_INVALID_NAME) ;
	}

	std::string_view path = rawPath ;	// Directory終端slashを除いた検証対象
	// Directory entry の末尾区切りだけを除いて要素を検証する
	if( directory && path.back() == '/') {
		path.remove_suffix( 1) ;
	}

	// 末尾区切りの除去後も空または余分な区切りがある名前を拒否する
	if( path.empty() || path.back() == '/') {
		return nativeErrorFromWin32( ERROR_INVALID_NAME) ;
	}

	std::size_t beginning{} ;	// 現在検証するpath要素の開始位置
	// Slashごとに全path要素を検証し、Windows用separatorへ変換する
	while( beginning < path.size()) {
		const std::size_t separator = path.find( '/', beginning) ;	// 次のslash位置
		const std::size_t ending =
			// 要素終端位置
			separator == std::string_view::npos ? path.size() : separator ;
		const std::string_view component =
			// 現在のpath要素
			path.substr( beginning, ending - beginning) ;
		// 各 path 要素が安全な Windows 通常名でなければ entry を拒否する
		if( !isSafeZipComponent( component)) {
			return nativeErrorFromWin32( ERROR_INVALID_NAME) ;
		}

		// 先行要素がある場合だけ Windows の区切りを追加する
		if( !relativePath.empty()) {
			relativePath.push_back( L'\\') ;
		}

		// 検証済みASCIIだけを同じcode pointのwchar_tへ変換する
		for( const unsigned char character : component) {
			relativePath.push_back( static_cast<wchar_t>( character)) ;
		}

		beginning = ending + 1 ;
	}

	comparisonKey = asciiLower( path) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief Windows上で衝突しないZIP nodeを登録する
 *
 * Case違い、file／directory同名、file配下のentryを拒否する
 *
 * @param[in] exactPath 元のcaseを保持する検証済み相対path
 * @param[in] key 小文字化した比較key
 * @param[in] kind 登録するfileまたはdirectory種別
 * @param[in,out] nodes 既知nodeと新規nodeの登録先
 * @return 衝突なく登録できた場合は0、重複または親file時はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError registerZipNode( const std::string_view exactPath,
										  const std::string_view key, const ZipNodeKind kind,
										  std::map<std::string, ZipNode> &nodes)
{
	std::size_t separator = key.find( '/') ;	// 次に確認する親directory終端
	// 全親directoryを登録し、途中に通常fileが存在しないことを確認する
	while( separator != std::string_view::npos) {
		const std::string parentKey( key.substr( 0, separator)) ;			// 親の比較key
		const std::string parentExact( exactPath.substr( 0, separator)) ;	// 親の元表記
		const auto		  existing = nodes.find( parentKey) ;				// 既存親node
		// 既存の親 node では directory 種別と厳密な表記の一致を確認する
		if( existing != nodes.end()) {
			// 親 path の file 衝突または大文字小文字だけ異なる表記を拒否する
			if( existing->second.kind != ZipNodeKind::DIRECTORY ||
			   existing->second.exactName != parentExact) {
				return nativeErrorFromWin32( ERROR_DUP_NAME) ;
			}
		} else {
			nodes.emplace( parentKey, ZipNode{ZipNodeKind::DIRECTORY, parentExact}) ;
		}

		separator = key.find( '/', separator + 1) ;
	}

	const auto existing = nodes.find( std::string( key)) ;	// 同じWindows pathの既存node
	// 同じ出力 key が既にある場合は同一 directory の再出現だけを検討する
	if( existing != nodes.end()) {
		// 表記も種別も同一の directory は既存 node を再利用する
		if( kind == ZipNodeKind::DIRECTORY && existing->second.kind == ZipNodeKind::DIRECTORY &&
		   existing->second.exactName == exactPath) {
			return 0 ;
		}

		return nativeErrorFromWin32( ERROR_DUP_NAME) ;
	}

	nodes.emplace( std::string( key), ZipNode{kind, std::string( exactPath)}) ;
	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief Unix由来entryが通常fileまたはdirectoryか検証する
 *
 * Unix modeを持たないentryはWindows通常fileとして扱い、明示された特殊file typeだけを拒否する
 *
 * @param[in] status Minizが復元したcentral directory情報
 * @return Symlink等の特殊fileでなければ`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool hasSafeEntryType( const mz_zip_archive_file_stat &status) noexcept
{
	// NTFS等のreparse表現を通常fileへ変換して受理しません
	if( (status.m_external_attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0U) {
		return false ;
	}

	const mz_uint16 hostSystem =
		// 作成元OS識別値
		static_cast<mz_uint16>( status.m_version_made_by >> 8U) ;
	// Unix 由来以外の entry には Unix mode の種別解釈を適用しない
	if( hostSystem != UNIX_HOST_SYSTEM) {
		return true ;
	}

	const mz_uint32 fileType =
		(status.m_external_attr >> 16U) & UNIX_FILE_TYPE_MASK ;	// Unix modeのfile type
	return fileType == 0 || fileType == UNIX_REGULAR_FILE || fileType == UNIX_DIRECTORY ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP全entryを展開前に検証する
 *
 * 一件でも不正なら候補を返さず、展開処理を開始させない
 *
 * @param[in] archive ZIP container全byte列
 * @param[in] policy Providerが固定した有限上限
 * @param[in,out] reader `archive`を参照する初期化済みreader
 * @param[out] entries 成功時の通常file一覧
 * @param[in] selectedExecutable 空、または特別上限を適用する検証済みの完全一致EXE名
 * @param[in,out] cancellation 指定EXE入口の取消し状態。通常入口はnullptr
 * @return 全entryが安全なら0、不正形式または上限違反はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError parseZipEntries( const std::span<const std::byte>	 archive,
										  const OfficialZipExtractionPolicy &policy,
										  ZipReader &reader, std::vector<ParsedZipEntry> &entries,
										  const std::wstring_view selectedExecutable = {},
										  ZipCancellation		 *cancellation		 = nullptr)
{
	entries.clear() ;
	// 空 archive とゼロ・相互矛盾のある展開上限を事前検証で拒否する
	if( archive.empty() || policy.maximumArchiveBytes == 0 || policy.maximumSingleFileBytes == 0 ||
	   policy.maximumTotalExpandedBytes == 0 || policy.maximumEntryCount == 0 ||
	   policy.maximumSingleFileBytes > policy.maximumTotalExpandedBytes) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	// ZIP 全体の size が取得上限を超える場合は entry を解析しない
	if( archive.size() > policy.maximumArchiveBytes) {
		return nativeErrorFromWin32( ERROR_FILE_TOO_LARGE) ;
	}

	// Reader の初期化が成立しない ZIP は不正 data として拒否する
	if( !reader.valid()) {
		return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
	}

	mz_zip_archive &zip		   = reader.get() ;							// 検証対象reader
	const mz_uint	entryCount = mz_zip_reader_get_num_files( &zip) ;	// 全entry数
	// 空または上限超過の entry 集合は展開対象として受理しない
	if( entryCount == 0 || entryCount > policy.maximumEntryCount) {
		return nativeErrorFromWin32( ERROR_TOO_MANY_OPEN_FILES) ;
	}

	std::map<std::string, ZipNode> nodes ;					// Windows上のpath衝突検出表
	std::uint64_t				   totalExpandedBytes{} ;	// 通常fileの展開後byte数合計
	try {
		entries.reserve( entryCount) ;
		// Central directoryの全entryを有限上限内で検証する
		for( mz_uint index = 0; index < entryCount; ++index) {
			// 全entry検証は取消し済みのまま継続しない
			if( cancellation != nullptr && cancellation->requested()) {
				entries.clear() ;
				return nativeErrorFromWin32( ERROR_CANCELLED) ;
			}

			mz_zip_archive_file_stat status{} ;	// 現在entryのcentral directory情報
			// Entry 情報の取得失敗、未対応・暗号化形式、危険な種別を拒否する
			if( mz_zip_reader_file_stat( &zip, index, &status) == 0 || status.m_is_supported == 0 ||
			   status.m_is_encrypted != 0 || !hasSafeEntryType( status)) {
				entries.clear() ;
				return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
			}

			std::array<char, MAXIMUM_ARCHIVE_PATH_BYTES + 2> nameBuffer{} ;	// Entry名buffer
			const mz_uint									 required =
				// Nullを含む必要byte数
				mz_zip_reader_get_filename( &zip, index, nullptr, 0) ;
			// Entry 名を許可 buffer 内で完全に取得できなければ一覧を破棄する
			if( required <= 1 || required > nameBuffer.size() ||
			   mz_zip_reader_get_filename( &zip, index, nameBuffer.data(),
										  static_cast<mz_uint>( nameBuffer.size())) != required) {
				entries.clear() ;
				return nativeErrorFromWin32( ERROR_INVALID_NAME) ;
			}

			std::string canonicalPath( nameBuffer.data(),
									  required - 1) ;	// 同じWindows pathの一意表記
			// 区切りだけを統一し、逸脱・空要素・ADS・衝突は従来の全件検査で拒否する
			std::replace( canonicalPath.begin(), canonicalPath.end(), '\\', '/') ;
			const bool directory = status.m_is_directory != 0 ||
								   (canonicalPath.ends_with( '/') && status.m_uncomp_size == 0 &&
									status.m_comp_size == 0 &&
									// 空entryだけをdirectoryへ正規化する
									status.m_crc32 == 0) ;
			std::wstring relativePath ;		// Workspace用相対path
			std::string	 comparisonKey ;	// Case無視衝突判定key
			NativeError	 error =
				// Path結果
				parseZipPath( canonicalPath, directory, relativePath, comparisonKey) ;
			// Entry path の検証に失敗した場合は途中までの一覧を残さない
			if( error != 0) {
				entries.clear() ;
				return error ;
			}

			error = registerZipNode(
				canonicalPath.ends_with( '/') ? canonicalPath.substr( 0, canonicalPath.size() - 1)
											 : canonicalPath,
				comparisonKey, directory ? ZipNodeKind::DIRECTORY : ZipNodeKind::FILE, nodes) ;
			// Path node の登録に失敗した場合は衝突を含む一覧全体を拒否する
			if( error != 0) {
				entries.clear() ;
				return error ;
			}

			// 指定EXE入口では選択外も中央情報とローカルヘッダーの整合を確認する
			if( !selectedExecutable.empty() &&
			   mz_zip_validate_file( &zip, index, MZ_ZIP_FLAG_VALIDATE_HEADERS_ONLY) == 0) {
				entries.clear() ;
				return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
			}

			// Directory entry は path 確認後に通常 file の展開量集計から除く
			if( directory) {
				continue ;
			}

			const bool selected =
				// 一意な大文字小文字込みの相対名
				relativePath == selectedExecutable ;
			// 指定EXEの空データをMinizの早期成功へ渡さない
			if( selected && (status.m_uncomp_size == 0 || status.m_comp_size == 0)) {
				entries.clear() ;
				return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
			}

			const std::uint64_t maximumSingleFileBytes =
				selected ? MAXIMUM_SELECTED_EXECUTABLE_BYTES
						 : policy.maximumSingleFileBytes ;	// 現在fileに適用する上限
			// 指定EXEでも、適用する個別上限と既存の累積枠をともに守る
			if( status.m_uncomp_size > maximumSingleFileBytes ||
			   status.m_uncomp_size > policy.maximumTotalExpandedBytes - totalExpandedBytes) {
				entries.clear() ;
				return nativeErrorFromWin32( ERROR_FILE_TOO_LARGE) ;
			}

			totalExpandedBytes += status.m_uncomp_size ;
			entries.push_back( ParsedZipEntry{
				index, OfficialZipEntry{std::move( relativePath), status.m_uncomp_size}}) ;
		}
	} catch( const std::bad_alloc &) {
		entries.clear() ;
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}

	return entries.empty() ? nativeErrorFromWin32( ERROR_INVALID_DATA) : 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定選択directoryをZIP path規則で検証する
 *
 * Entryと同じcomponent規則を適用し、呼出側policyによるtraversalやalternate separatorを許可しない
 *
 * @param[in] subdirectory `\\`区切りの固定相対directory
 * @return 安全なASCII相対directoryの場合は0、それ以外はHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError validateSubdirectory( const std::wstring_view subdirectory)
{
	// 空・先頭区切り・末尾区切りを持つ選択 directory は受理しない
	if( subdirectory.empty() || subdirectory.front() == L'\\' || subdirectory.back() == L'\\') {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	try {
		std::string rawPath ;	// `parseZipPath`へ渡す`/`区切りASCII表現
		rawPath.reserve( subdirectory.size() + 1U) ;
		// Wide文字をASCIIだけへ限定し、APIで許可するseparatorだけを変換する
		for( const wchar_t character : subdirectory) {
			// Windows の区切りを ZIP の検証用区切りへ変換する
			if( character == L'\\') {
				rawPath.push_back( '/') ;
				continue ;
			}

			// 選択 directory の非 ASCII・制御文字・混在区切りを拒否する
			if( character < 0x20 || character > 0x7e || character == L'/') {
				return static_cast<NativeError>( E_INVALIDARG) ;
			}

			rawPath.push_back( static_cast<char>( character)) ;
		}

		rawPath.push_back( '/') ;
		std::wstring	  parsedPath ;		// Entry規則を適用したWindows相対path
		std::string		  comparisonKey ;	// 検証APIが返す未使用のcase無視比較key
		const NativeError error =
			// 構文検証結果
			parseZipPath( rawPath, true, parsedPath, comparisonKey) ;
		// Path 検証が失敗する場合と往復変換で表記が変わる指定を拒否する
		if( error != 0 || parsedPath != subdirectory) {
			return error != 0 ? error : static_cast<NativeError>( E_INVALIDARG) ;
		}

		return 0 ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 固定選択file path集合をZIP path規則で検証する
 *
 * Entryと同じcomponent規則を適用し、case差の重複、directory表現、alternate separatorを展開前に拒否する
 *
 * @param[in] selectedFiles `\\`区切りの固定相対file path群
 * @return 一件以上の安全で重複しないpath集合なら0
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError validateSelectedFiles(
	const std::span<const std::wstring_view> selectedFiles)
{
	// 空の file 選択を全件取得として解釈しない
	if( selectedFiles.empty()) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	try {
		std::vector<std::string> comparisonKeys ;	// Case無視重複検出用の正規化path群
		comparisonKeys.reserve( selectedFiles.size()) ;
		// 全選択pathへZIP entryと同じ構文および重複規則を適用する
		for( const std::wstring_view selectedFile : selectedFiles) {
			// 空名または directory 形式の区切りを持つ file 指定を拒否する
			if( selectedFile.empty() || selectedFile.front() == L'\\' ||
			   selectedFile.back() == L'\\') {
				return static_cast<NativeError>( E_INVALIDARG) ;
			}

			std::string rawPath ;	// `parseZipPath`へ渡す`/`区切りASCII表現
			rawPath.reserve( selectedFile.size()) ;
			// Wide文字をASCIIへ限定し、許可したseparatorだけを変換する
			for( const wchar_t character : selectedFile) {
				// 選択 file の Windows 区切りを ZIP 検証用に変換する
				if( character == L'\\') {
					rawPath.push_back( '/') ;
					continue ;
				}

				// 選択 file の制御文字・非 ASCII・混在区切りを拒否する
				if( character < 0x20 || character > 0x7e || character == L'/') {
					return static_cast<NativeError>( E_INVALIDARG) ;
				}

				rawPath.push_back( static_cast<char>( character)) ;
			}

			std::wstring	  parsedPath ;		// Entry規則を適用したWindows相対path
			std::string		  comparisonKey ;	// ASCII case無視比較用の正規化key
			const NativeError error =
				// 構文結果
				parseZipPath( rawPath, false, parsedPath, comparisonKey) ;
			// Path の不正、往復表記の不一致、同じ出力 key の重複を拒否する
			if( error != 0 || parsedPath != selectedFile ||
			   std::ranges::find( comparisonKeys, comparisonKey) != comparisonKeys.end()) {
				return error != 0 ? error : static_cast<NativeError>( E_INVALIDARG) ;
			}

			comparisonKeys.push_back( std::move( comparisonKey)) ;
		}

		return 0 ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief Entryが固定directoryの子孫か判定する
 *
 * Component境界を必須とし、同じ文字で始まる別directoryを選択しない。空directoryは全entryを選択する
 *
 * @param[in] path 事前検証済みZIP file相対path
 * @param[in] subdirectory 検証済み固定相対directory
 * @return Windows上で大文字小文字を無視して子孫の場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isSubdirectoryEntry( const std::wstring_view path,
									   const std::wstring_view subdirectory) noexcept
{
	// Directory 絞込みが未指定なら entry の場所による除外を行わない
	if( subdirectory.empty()) {
		return true ;
	}

	// Prefix の後が区切りでない path は指定 directory の子孫と扱わない
	if( path.size() <= subdirectory.size() || path[subdirectory.size()] != L'\\') {
		return false ;
	}

	// Locale非依存ASCII比較でWindows file systemと同じcase差を吸収する
	for( std::size_t index = 0; index < subdirectory.size(); ++index) {
		const wchar_t left	= path[index] >= L'A' && path[index] <= L'Z'
								  ? static_cast<wchar_t>( path[index] - L'A' + L'a')
								  : path[index] ;	// Entry側の小文字化ASCII
		const wchar_t right = subdirectory[index] >= L'A' && subdirectory[index] <= L'Z'
								  ? static_cast<wchar_t>( subdirectory[index] - L'A' + L'a')
								  : subdirectory[index] ;	// Policy側の小文字化ASCII
		// 正規化済み prefix の文字が一致しなければ子孫条件を不成立とする
		if( left != right) {
			return false ;
		}
	}

	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP entryが固定選択file集合に含まれるか判定する
 *
 * Prefix一致を許さず、指定した一つの通常fileだけを選ぶ
 *
 * @param[in] path 事前検証済みZIP file相対path
 * @param[in] selectedFiles 検証済み固定相対file path群
 * @return Windows上のASCII case差を除いて完全一致する場合は`true`
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isSelectedFile( const std::wstring_view				   path,
								  const std::span<const std::wstring_view> selectedFiles) noexcept
{
	return std::ranges::any_of( selectedFiles, [path]( const std::wstring_view selected) noexcept {
		return path.size() == selected.size() &&
			   std::ranges::equal(
				   path, selected, []( const wchar_t left, const wchar_t right) noexcept {
					   const wchar_t normalizedLeft = left >= L'A' && left <= L'Z'
														  ? static_cast<wchar_t>( left - L'A' + L'a')
														  : left ;	// Entry側の小文字化ASCII
					   const wchar_t normalizedRight =
						   right >= L'A' && right <= L'Z'
							   ? static_cast<wchar_t>( right - L'A' + L'a')
							   : right ;	// Policy側の小文字化ASCII
					   return normalizedLeft == normalizedRight ;
				   }) ;
	}) ;
}

//------------------------------------------------------------------------------
/**
 * @brief Miniz展開byte列をWorkspace fileへ書き込む
 *
 * 連続offsetだけを書込む。指定EXEでは宣言長を超えるbyteと短い書込みを拒否する
 *
 * @param[in,out] opaque `ExtractionContext`への非所有pointer
 * @param[in] fileOffset Entry先頭からの出力offset
 * @param[in] bytes Miniz所有の展開済みbyte列
 * @param[in] byteCount 今回の書込みbyte数
 * @return 全byteを書込めた場合は`byteCount`、失敗時は0
 */
//------------------------------------------------------------------------------
[[nodiscard]] size_t writeExtractedBytes( void *opaque, const mz_uint64 fileOffset,
										 const void *bytes, const size_t byteCount) noexcept
{
	// 書込み context と非空 data の pointer が欠ける callback を拒否する
	if( opaque == nullptr || (bytes == nullptr && byteCount != 0)) {
		return 0 ;
	}

	auto &context = *static_cast<ExtractionContext *>( opaque) ;	// 呼出し側の書込み状態
	// 既存失敗または連続しない出力 offset があれば追加書込みを行わない
	if( context.error != 0 || fileOffset != context.nextOffset) {
		return 0 ;
	}

	// 指定EXEの宣言長を超える入力はディスクへ書き込まない
	if( context.cancellation != nullptr && byteCount > context.expectedBytes - context.nextOffset) {
		context.error = nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		return 0 ;
	}

	const auto *source = static_cast<const std::byte *>( bytes) ;	// 今回byte列の先頭
	std::size_t offset{} ;											// 今回byte列内の次の書込み位置
	// WriteFileのDWORD上限ごとに全byteを順序どおり書き込む
	while( offset < byteCount) {
		// 取消し成立後は次の有界チャンクを保存しない
		if( context.cancellation != nullptr && context.cancellation->requested()) {
			context.error = nativeErrorFromWin32( ERROR_CANCELLED) ;
			return 0 ;
		}

		const DWORD requested = static_cast<DWORD>( std::min<std::size_t>(
			byteCount - offset, std::numeric_limits<DWORD>::max())) ;	// 今回の要求byte数
		DWORD		written{} ;											// WriteFileが実際に保存したbyte数
		const BOOL	writeSucceeded = WriteFile( context.file, source + offset, requested, &written,
											   nullptr) ;	// OSの書込み結果
		// I/O失敗、進捗停止、指定EXEの短い書込みではそのentryを成功させない
		if( writeSucceeded == FALSE || written == 0 ||
		   (context.cancellation != nullptr && written != requested)) {
			DWORD error = writeSucceeded == FALSE ? GetLastError() : ERROR_WRITE_FAULT ;	// 原診断値
			// 停止に診断値がない場合も成功扱いせず書込み失敗へ変換する
			if( error == ERROR_SUCCESS) {
				error = ERROR_WRITE_FAULT ;
			}

			context.error = nativeErrorFromWin32( error) ;
			return 0 ;
		}

		offset += written ;
		context.nextOffset += written ;
	}

	return byteCount ;
}

//------------------------------------------------------------------------------
/**
 * @brief 検証済み通常file一件を作成し、CRC・長さを照合してSHA-256を返す
 * @param[in,out] zip 検証済み元ZIPのreader
 * @param[in] archiveIndex CRC付きで展開する元entry index
 * @param[in,out] entry 検証済みの相対名と長さ。成功時にSHA-256を追加する
 * @param[in,out] workspace 新規fileを所有する保護領域
 * @param[in,out] cancellation 指定EXEの停止と失敗時回収の状態。通常展開はnullptr
 * @return 完全な展開と識別に成功すれば0。取消し・I/O・整合性失敗はHRESULT
 * @note 指定EXEの途中fileは直ちに回収を試み、失敗時もworkspaceが所有を保持する
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError extractParsedEntry( mz_zip_archive &zip, const mz_uint archiveIndex,
											 OfficialZipEntry		   &entry,
											 OfficialDownloadWorkspace &workspace,
											 ZipCancellation		   *cancellation = nullptr)
{
	HANDLE		rawFile = INVALID_HANDLE_VALUE ;								// Workspaceが作成する所有handle
	NativeError error	= workspace.createFile( entry.relativePath, rawFile) ;	// 新規file作成結果
	// 新規作成に失敗した場合は元から存在したfileに触れない
	if( error != 0) {
		return error ;
	}

	{
		const UniqueFile  file( rawFile) ;	// 展開終了時に閉じるhandle
		ExtractionContext context{rawFile, 0, 0, entry.uncompressedSize,
								  cancellation} ;	// Callbackが借用する連続書込み状態
		// CRC、展開長または書込みの不一致を拒否し、I/O診断値があれば保持する
		if( mz_zip_reader_extract_to_callback( &zip, archiveIndex, writeExtractedBytes, &context,
											 0) == 0 ||
		   context.nextOffset != entry.uncompressedSize) {
			error = context.error != 0 ? context.error : nativeErrorFromWin32( ERROR_INVALID_DATA) ;
		}

		// 読取りまたは書込みで成立した取消しをMinizの形式失敗へ置き換えない
		if( cancellation != nullptr &&
		   (cancellation->stopped || (error == 0 && cancellation->requested()))) {
			error = nativeErrorFromWin32( ERROR_CANCELLED) ;
		}

		// 指定EXEはCRC展開したhandleを閉じず、差替えを許さない同じ実体からhashを求める
		if( error == 0 && cancellation != nullptr) {
			try {
				// 同期hashが同じ取消し状態を借り、readごとに停止を確認する
				const auto hashCancellation = [cancellation]() noexcept {
					return cancellation->requested() ;
				} ;
				error = computeOpenedFileSha256( rawFile, entry.sha256, hashCancellation) ;
			} catch( const std::bad_alloc &) {
				error = static_cast<NativeError>( E_OUTOFMEMORY) ;
			}

			// Hash終端で成立した取消しでも選択結果を返さない
			if( error == 0 && cancellation->requested()) {
				error = nativeErrorFromWin32( ERROR_CANCELLED) ;
			}
		}
	}

	// 通常ZIPは従来どおりCRCと長さの照合後に出力pathを再度開く
	if( error == 0 && cancellation == nullptr) {
		try {
			const std::wstring extractedPath =
				// 保護領域内の展開先
				workspace.path( entry.relativePath) ;
			error = extractedPath.empty() ? static_cast<NativeError>( E_UNEXPECTED)
										  : computeFileSha256( extractedPath, entry.sha256) ;
		} catch( const std::bad_alloc &) {
			error = static_cast<NativeError>( E_OUTOFMEMORY) ;
		}
	}

	// 指定EXEの途中fileだけを閉じた後に回収し、元の診断値を維持する
	if( error != 0 && cancellation != nullptr) {
		try {
			static_cast<void>( workspace.discardFile( entry.relativePath)) ;
		} catch( const std::bad_alloc &) {
			// 回収準備の割当てに失敗してもworkspaceの所有記録を維持する
			return error ;
		}
	}

	return error ;
}

//------------------------------------------------------------------------------
/**
 * @brief 事前検証済みZIP entryを選択して展開する
 *
 * 選択外entryを作成せず、途中失敗時は公開結果を空に保つ
 *
 * @param[in,out] zip 入力archiveを参照する初期化済みMiniz reader
 * @param[in] parsedEntries ZIP全体の事前検証済み通常file群
 * @param[in] subdirectory 空または展開を許可する固定directory
 * @param[in] selectedFiles 空または展開を許可する固定file群
 * @param[in,out] workspace 選択fileを単独所有する保護領域
 * @param[out] entries 全選択file成功時だけ公開する一覧
 * @return 一件以上の選択fileをCRC検証付きで展開した場合は0
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError extractParsedEntries(
	mz_zip_archive &zip, const std::span<const ParsedZipEntry> parsedEntries,
	const std::wstring_view subdirectory, const std::span<const std::wstring_view> selectedFiles,
	OfficialDownloadWorkspace &workspace, std::vector<OfficialZipEntry> &entries)
{
	entries.clear() ;
	try {
		// 固定file選択では全指定pathの存在を確認し、部分展開を開始しない
		for( const std::wstring_view selectedFile : selectedFiles) {
			const std::array selection{selectedFile} ;	// 一件だけの選択view
			const bool		 present = std::ranges::any_of(
				  parsedEntries, [&selection]( const ParsedZipEntry &entry) noexcept {
					  return isSelectedFile( entry.publicEntry.relativePath, selection) ;
				  }) ; // 現在の固定path存在判定
			// 要求した file が検証済み一覧にない場合は出力作成前に拒否する
			if( !present) {
				return nativeErrorFromWin32( ERROR_FILE_NOT_FOUND) ;
			}
		}

		std::vector<OfficialZipEntry> selectedEntries ;	// 成功まで非公開の選択file群
		selectedEntries.reserve( parsedEntries.size()) ;
		// Archive順を維持し、policyが選択した通常fileだけを作成する
		for( const ParsedZipEntry &entry : parsedEntries) {
			const bool selected =
				selectedFiles.empty()
					? isSubdirectoryEntry( entry.publicEntry.relativePath, subdirectory)
					: isSelectedFile( entry.publicEntry.relativePath,
									 selectedFiles) ;	// 選択判定
			// 選択条件に一致しない entry は出力しない
			if( !selected) {
				continue ;
			}

			OfficialZipEntry  completedEntry = entry.publicEntry ;	// Hash確定後の公開値
			const NativeError error = extractParsedEntry( zip, entry.archiveIndex, completedEntry,
														 workspace) ;	// 一件の展開・hash結果
			// 一件でも失敗があれば途中までの一覧を公開しない
			if( error != 0) {
				return error ;
			}

			selectedEntries.push_back( std::move( completedEntry)) ;
		}

		// 選択条件に合う通常 file がなければ対象未検出を返す
		if( selectedEntries.empty()) {
			return nativeErrorFromWin32( ERROR_FILE_NOT_FOUND) ;
		}

		entries = std::move( selectedEntries) ;
		return 0 ;
	} catch( const std::bad_alloc &) {
		entries.clear() ;
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 公式ZIPの全entryと展開量を、fileを作成せず検証する。公式ZIPの全entryをfile作成なしで検証する。展開前preflightとしてpath、種別、圧縮方式、展開量
 *        を検証し、成功時だけimmutable相当の一覧を公開する
 * @param[in] archive ZIP container全体。有効期間は本呼出し中に限る。 ZIP container全byte列
 * @param[in] policy Providerが固定した入力、展開量、entry数上限。 Providerが固定した有限上限
 * @param[out] entries 成功時の通常file一覧。Directory entryは含めない
 * @return 成功時は0、形式不正、path不正、重複、上限超過時はHRESULT bit pattern。 全entryが安全なら0、不正形式または上限違反はHRESULT
 * @note ASCII file名、storedまたはDeflate、単一disk archiveだけを受理する
 */
//------------------------------------------------------------------------------
NativeError inspectOfficialZip( const std::span<const std::byte>	  archive,
							   const OfficialZipExtractionPolicy &policy,
							   std::vector<OfficialZipEntry>	 &entries)
{
	entries.clear() ;
	ZipReader					reader( archive) ;	// Scope終了時に解放するreader
	std::vector<ParsedZipEntry> parsedEntries ;		// 全検証成功まで非公開のentry群
	const NativeError			error =
		// Preflight結果
		parseZipEntries( archive, policy, reader, parsedEntries) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( error != 0) {
		return error ;
	}

	try {
		entries.reserve( parsedEntries.size()) ;
		// Archive indexを除いた公開情報だけを元順序で複写する
		for( const ParsedZipEntry &entry : parsedEntries) {
			entries.push_back( entry.publicEntry) ;
		}
	} catch( const std::bad_alloc &) {
		entries.clear() ;
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 全entryを共通検査し、CRC検証後の全通常fileをmemoryへ展開します
 * @param[in] archive 呼出し中だけ借用するZIP全byteです
 * @param[in] policy 呼出側が固定した有限入力・展開上限です
 * @param[out] files 成功時だけ公開する通常file群です。失敗時は空です
 * @return 成功0、形式・path・上限・CRC違反はHRESULT bit patternです
 * @note fileを作成せず、内容の真正性や実行許可を発行しません
 */
//------------------------------------------------------------------------------
NativeError readOfficialZip( const std::span<const std::byte>   archive,
							const OfficialZipExtractionPolicy &policy,
							std::vector<OfficialZipFile>	  &files)
{
	files.clear() ;
	ZipReader					reader( archive) ;									// scope中だけ同じ原ZIPを借用します
	std::vector<ParsedZipEntry> entries ;											// 全metadata検証後だけ使う通常file群です
	const NativeError error = parseZipEntries( archive, policy, reader, entries) ;	// 原検査値です
	// 危険なentryを一件でも含むarchiveは部分成功として公開しません
	if( error != 0) {
		return error ;
	}

	try {
		std::vector<OfficialZipFile> completed ;	// 全CRC成功まで呼出側へ渡さない所有値です
		completed.reserve( entries.size()) ;
		// 検証済み有限集合だけを展開し、失敗時は完成済みbyteもscopeで破棄します
		for( const auto &entry : entries) {
			// size_tへ収まらない展開量はallocation前に拒否します
			if( entry.publicEntry.uncompressedSize > std::numeric_limits<std::size_t>::max()) {
				return nativeErrorFromWin32( ERROR_FILE_TOO_LARGE) ;
			}

			// 全metadata検証で確定したサイズだけを所有memoryへ確保します
			OfficialZipFile file{entry.publicEntry.relativePath,
								 std::vector<std::byte>(
									 static_cast<std::size_t>( entry.publicEntry.uncompressedSize))} ;
			// Minizの通常展開は展開長とCRCを照合し、破損を成功へ変換しません
			if( !mz_zip_reader_extract_to_mem( &reader.get(), entry.archiveIndex, file.bytes.data(),
											 file.bytes.size(), 0)) {
				return nativeErrorFromWin32( ERROR_CRC) ;
			}

			completed.push_back( std::move( file)) ;
		}

		files = std::move( completed) ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief 全ZIPエントリーを事前検査し、正規相対名が一致する一件の規約メンバーを照合します
 * @param[in] archive 呼出し中だけ借用する取得済みZIPの原byteです
 * @param[in] policy 選択外を含むZIP全体の固定展開上限です
 * @param[in] expected 固定の相対名、原サイズ、SHA-256と指定文のbyte位置および内容です
 * @return 全照合が成立すれば0、不正入力・形式・不一致はHRESULTです
 * @note CRCと原byteを照合しても展開ファイルを作成せず、ZIP全体の出典や権限を確定しません
 */
//------------------------------------------------------------------------------
NativeError verifyOfficialZipNotice( const std::span<const std::byte>	archive,
									const OfficialZipExtractionPolicy  &policy,
									const OfficialZipNoticeExpectation &expected)
{
	// 確保や展開前に、審査済み指定の原範囲と字句を確認します
	if( archive.empty() || expected.relativePath.size() > MAXIMUM_ARCHIVE_PATH_BYTES ||
	   expected.byteCount == 0U || expected.byteCount > MAXIMUM_NOTICE_BYTES ||
	   expected.sha256.size() != 64U ||
	   !std::ranges::all_of( expected.sha256,
							[]( const wchar_t digit) {
								// 呼出側が保有する原照合値に小文字hexだけを許可します
								return (digit >= L'0' && digit <= L'9') ||
									   (digit >= L'a' && digit <= L'f') ;
							}) ||
	   expected.statement.empty() || expected.statement.size() > MAXIMUM_NOTICE_STATEMENT_BYTES ||
	   expected.statementOffset > expected.byteCount ||
	   expected.statement.size() > expected.byteCount - expected.statementOffset ||
	   !std::ranges::all_of( expected.statement, []( const char character) {
		   // 指定文だけをASCIIへ限定し、ファイル全体は原byteで扱います
		   return character >= ' ' && character <= '~' ;
	   })) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	// 全体の取得上限を超えるZIPは中央ディレクトリを読みません
	if( archive.size() > policy.maximumArchiveBytes) {
		return nativeErrorFromWin32( ERROR_FILE_TOO_LARGE) ;
	}

	const std::array paths{expected.relativePath} ;					// 規約照合で指定する一件だけの相対名です
	const auto		 pathError = validateSelectedFiles( paths) ;	// 既存の選択path構文を適用します
	// 正規化で別の相対名に変わる入力を検索しません
	if( pathError != 0) {
		return pathError ;
	}

	ZipReader					reader( archive) ;									// 同じ原ZIPを借用するreaderです
	std::vector<ParsedZipEntry> entries ;											// 規約名の検索に使う全件検証済みの通常ファイルです
	const auto parseError = parseZipEntries( archive, policy, reader, entries) ;	// 共通事前検査です
	// 選択外のパス・種別・衝突・展開量も既存規則で拒否します
	if( parseError != 0) {
		return parseError ;
	}

	const auto entry =
		std::ranges::find( entries, expected.relativePath, []( const ParsedZipEntry &item) {
			// 大文字小文字を保持した正規相対名を検索中だけ借用します
			return std::wstring_view{item.publicEntry.relativePath} ;
		}) ; // 選択先は審査済みと同じ相対名を持つ一件です
	// 大文字小文字の差、別階層、欠落は同じ規約として扱いません
	if( entry == entries.end()) {
		return nativeErrorFromWin32( ERROR_FILE_NOT_FOUND) ;
	}

	// 事前確認したサイズと異なるメンバーをメモリーに展開しません
	if( entry->publicEntry.uncompressedSize != expected.byteCount) {
		return nativeErrorFromWin32( ERROR_BAD_LENGTH) ;
	}

	mz_zip_archive_file_stat status{} ;	// 選択した一件の追加ヘッダー検査に使う中央情報です
	// 空圧縮データの早期成功を防ぎ、同じ元名のローカルヘッダーを展開前に検査します
	if( !mz_zip_reader_file_stat( &reader.get(), entry->archiveIndex, &status) ||
	   status.m_comp_size == 0U ||
	   !mz_zip_validate_file( &reader.get(), entry->archiveIndex,
							 MZ_ZIP_FLAG_VALIDATE_HEADERS_ONLY)) {
		return nativeErrorFromWin32( ERROR_INVALID_DATA) ;
	}

	try {
		std::string notice( static_cast<std::size_t>( expected.byteCount),
						   '\0') ;	// 選択一件だけの原byteです
		// Minizで展開サイズとCRCを照合し、原データの破損を拒否します
		if( !mz_zip_reader_extract_to_mem( &reader.get(), entry->archiveIndex, notice.data(),
										 notice.size(), 0)) {
			return nativeErrorFromWin32( ERROR_CRC) ;
		}

		std::wstring actualSha256 ;											// 選択した原byte全体のSHA-256です
		const auto hashError = computeBytesSha256( notice, actualSha256) ;	// 文字変換なしで検査します
		// 原ハッシュを確定できなければ指定文が見えても一致扱いにしません
		if( hashError != 0) {
			return hashError ;
		}

		// 指定文が同じでも、原規約の別部分が変わった場合は審査済みと扱いません
		if( actualSha256 != expected.sha256) {
			return nativeErrorFromWin32( ERROR_CRC) ;
		}

		const auto statement =
			std::string_view{notice}.substr( static_cast<std::size_t>( expected.statementOffset),
											// 元の指定位置です
											expected.statement.size()) ;
		return statement == expected.statement ? 0 : nativeErrorFromWin32( ERROR_INVALID_DATA) ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 公式ZIPを事前検証し、全通常fileを保護workspaceへ展開する。公式ZIPを保護workspaceへ安全に展開する。全entryを事前検証後、CREATE_NEWした
 *        fileへstream展開する。失敗時の部分fileはworkspace destructorが既知pathだけ除去する
 * @param[in] archive ZIP container全体。有効期間は本呼出し中に限る。 ZIP container全byte列
 * @param[in] policy Providerが固定した入力、展開量、entry数上限。 Providerが固定した有限上限
 * @param[in,out] workspace 初期化済みで空の保護workspace。 初期化済みの保護workspace
 * @param[out] entries 成功時に作成した通常file一覧。失敗時は空にする
 * @return 成功時は0、検証、file作成、CRCまたは展開失敗時はHRESULT bit pattern。 全fileのCRC検証付き展開成功時は0、失敗時はHRESULT
 * @note 本関数はZIPの真正性を保証しない。呼出側でhashまたは展開後署名を検証すること
 */
//------------------------------------------------------------------------------
NativeError extractOfficialZip( const std::span<const std::byte>	  archive,
							   const OfficialZipExtractionPolicy &policy,
							   OfficialDownloadWorkspace		 &workspace,
							   std::vector<OfficialZipEntry>	 &entries)
{
	entries.clear() ;
	ZipReader					reader( archive) ;									// Scope終了時に解放するreader
	std::vector<ParsedZipEntry> parsedEntries ;										// Preflight済み通常file群
	NativeError error = parseZipEntries( archive, policy, reader, parsedEntries) ;	// Preflight結果
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( error != 0) {
		return error ;
	}

	mz_zip_archive &zip = reader.get() ;	// CRC検証付き展開に使うreader
	return extractParsedEntries( zip, parsedEntries, {}, {}, workspace, entries) ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP全体を事前検証し、固定subdirectory内の通常fileだけを展開する。公式ZIPの固定subdirectoryだけを安全に展開する。選択外entryも事前検証するが、
 *        実行可能fileを含めfileを作成しない
 * @param[in] archive ZIP container全体。有効期間は本呼出し中に限る。 ZIP container全byte列
 * @param[in] policy ZIP全体へ適用する入力、展開量、entry数上限。 ZIP全体へ適用する有限上限
 * @param[in] subdirectory ASCIIと`\\`で表す、末尾separatorなしの固定相対directory。 選択する固定ASCII相対directory
 * @param[in,out] workspace 初期化済みで空の保護workspace。 初期化済みの保護workspace
 * @param[out] entries 成功時に選択して作成した通常file一覧。失敗時は空にする。 成功時に作成した選択file一覧
 * @return 全entryの事前検証と選択fileのCRC検証付き展開成功時は0。 ZIP全体と選択fileの検証・展開成功時は0
 * @note 選択外entryも有限上限、path、重複、形式を検証するがfileを作成しない
 */
//------------------------------------------------------------------------------
NativeError extractOfficialZipSubdirectory( const std::span<const std::byte>	  archive,
										   const OfficialZipExtractionPolicy &policy,
										   const std::wstring_view			  subdirectory,
										   OfficialDownloadWorkspace		 &workspace,
										   std::vector<OfficialZipEntry>	 &entries)
{
	entries.clear() ;
	const NativeError subdirectoryError =
		// 固定選択directoryの構文結果
		validateSubdirectory( subdirectory) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( subdirectoryError != 0) {
		return subdirectoryError ;
	}

	ZipReader					reader( archive) ;	// Scope終了時に解放するreader
	std::vector<ParsedZipEntry> parsedEntries ;		// ZIP全体の事前検証済みfile群
	const NativeError			parseError =
		// 全entry検証結果
		parseZipEntries( archive, policy, reader, parsedEntries) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( parseError != 0) {
		return parseError ;
	}

	mz_zip_archive &zip = reader.get() ;	// 選択entryのCRC検証付き展開に使うreader
	return extractParsedEntries( zip, parsedEntries, subdirectory, {}, workspace, entries) ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP全体を事前検証し、固定相対pathの通常fileだけを展開する。公式ZIPの固定file集合だけを安全に展開する。選択外entryを事前検査だけに留め、fileとして作成しない
 * @param[in] archive ZIP container全体。有効期間は本呼出し中に限る。 ZIP container全byte列
 * @param[in] policy ZIP全体へ適用する入力、展開量、entry数上限。 ZIP全体へ適用する有限上限
 * @param[in] selectedFiles 一件以上のASCII `\\`区切り相対file path。 選択する固定ASCII相対file path群
 * @param[in,out] workspace 初期化済みで空の保護workspace。 選択fileを単独所有する保護workspace
 * @param[out] entries 成功時に選択して作成した通常file一覧。失敗時は空にする。 成功時に作成した選択file一覧
 * @return 全entryと固定pathの検証および選択fileのCRC検証付き展開成功時は0。 ZIP全体、選択集合、CRC検証付き展開の全成功時は0
 * @note 選択pathの欠落、重複、不正pathをfile作成前にfail-closedで拒否する
 */
//------------------------------------------------------------------------------
NativeError extractOfficialZipFiles( const std::span<const std::byte>		 archive,
									const OfficialZipExtractionPolicy		&policy,
									const std::span<const std::wstring_view> selectedFiles,
									OfficialDownloadWorkspace				&workspace,
									std::vector<OfficialZipEntry>			&entries)
{
	entries.clear() ;
	const NativeError selectionError =
		// 固定file集合の構文結果
		validateSelectedFiles( selectedFiles) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( selectionError != 0) {
		return selectionError ;
	}

	ZipReader					reader( archive) ;	// Scope終了時に解放するreader
	std::vector<ParsedZipEntry> parsedEntries ;		// ZIP全体の事前検証済みfile群
	const NativeError			parseError =
		// 全entry検証結果
		parseZipEntries( archive, policy, reader, parsedEntries) ;
	// 検出した失敗を後続処理で上書きせず、同じ診断値を呼出し元へ返す
	if( parseError != 0) {
		return parseError ;
	}

	mz_zip_archive &zip = reader.get() ;	// 選択entryのCRC検証付き展開に使うreader
	return extractParsedEntries( zip, parsedEntries, {}, selectedFiles, workspace, entries) ;
}

//------------------------------------------------------------------------------
/**
 * @brief ZIP全体を事前検証し、指定相対名と完全一致する通常EXE一件を保護領域へ展開する
 * @param[in] archive 呼出し中だけ借用する検証済みZIPの原byte
 * @param[in] policy ZIP全体と指定外の通常fileに適用する有限上限
 * @param[in] selectedFile 大文字小文字を保持したASCIIの`\\`区切り相対EXE名
 * @param[in,out] workspace 初期化済みの保護領域。展開先と途中失敗時の回収を所有する
 * @param[out] entry 成功時の相対名、展開長、SHA-256。失敗時は空の値
 * @param[in] cancellation 同期中だけ借用する任意の非blocking取消し照会。空は照会なし
 * @return 成功0、取消し、形式・上限違反、CRCまたは入出力失敗はHRESULT
 * @pre selectedFileはentryが所有する文字列へのviewでないこと
 * @note 指定EXEの個別上限は2 GiB。原ZIPと展開EXEの真正性は呼出し側が別途確認する
 */
//------------------------------------------------------------------------------
NativeError extractOfficialZipSelectedExecutable( const std::span<const std::byte>	archive,
												 const OfficialZipExtractionPolicy &policy,
												 const std::wstring_view			selectedFile,
												 OfficialDownloadWorkspace		   &workspace,
												 OfficialZipEntry				   &entry,
												 const std::function<bool()>	   &cancellation)
{
	entry = {} ;
	ZipCancellation stop{cancellation} ;	// 読取りから出力公開まで共有する取消し状態
	// 取消し済みの操作から解析や出力を開始しない
	if( stop.requested()) {
		return nativeErrorFromWin32( ERROR_CANCELLED) ;
	}

	// 入力上限を超えるZIPにはreaderを初期化しない
	if( archive.size() > policy.maximumArchiveBytes) {
		return nativeErrorFromWin32( ERROR_FILE_TOO_LARGE) ;
	}

	constexpr int EXTENSION_LENGTH = 4 ;	// .exeを構成するASCII文字数
	// 純粋な相対EXE名として検査可能な長さ・拡張子に限定する
	if( selectedFile.size() <= EXTENSION_LENGTH ||
	   selectedFile.size() > MAXIMUM_ARCHIVE_PATH_BYTES ||
	   CompareStringOrdinal( selectedFile.data() + selectedFile.size() - EXTENSION_LENGTH,
							EXTENSION_LENGTH, L".exe", EXTENSION_LENGTH, TRUE) != CSTR_EQUAL) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	const std::array  selection{selectedFile} ;								// 共通の相対file名検査へ渡す一件の指定
	const NativeError selectionError = validateSelectedFiles( selection) ;	// 展開前の構文結果
	// traversalや区切りの異なる指定には拡張上限を与えない
	if( selectionError != 0) {
		return selectionError ;
	}

	ZipReader					reader( archive, &stop) ;	// 原ZIPの借用と有界入出力を管理するreader
	std::vector<ParsedZipEntry> parsedEntries ;				// 同じZIPの検証済み通常file一覧
	const NativeError			parseError = parseZipEntries( archive, policy, reader, parsedEntries,
															 selectedFile, &stop) ;	// 全件の事前検査結果
	// 読取りから伝わった取消しを保持し、事前検査失敗時はfileを作成しない
	if( stop.stopped || (parseError == 0 && stop.requested())) {
		return nativeErrorFromWin32( ERROR_CANCELLED) ;
	}

	// 選択外も含む事前検査に失敗した場合は書込みを開始しない
	if( parseError != 0) {
		return parseError ;
	}

	const auto selected =
		std::ranges::find( parsedEntries, selectedFile, []( const ParsedZipEntry &item) noexcept {
			// 元ZIPの大文字小文字を保持する相対名を検索中だけ借用する
			return std::wstring_view{item.publicEntry.relativePath} ;
		}) ; // 検証済みの一意な完全一致file
	// 同名の別階層、表記差、欠落を別の展開先へ振り替えない
	if( selected == parsedEntries.end()) {
		return nativeErrorFromWin32( ERROR_FILE_NOT_FOUND) ;
	}

	const NativeError extractionError =
		extractParsedEntry( reader.get(), selected->archiveIndex, selected->publicEntry, workspace,
						   &stop) ;	// 当該一件のCRC・長さ・SHA-256結果
	// 展開や取消しで失敗した場合は出力を空のままにする
	if( extractionError != 0) {
		return extractionError ;
	}

	entry = std::move( selected->publicEntry) ;
	return 0 ;
}

} // namespace drivercrate
