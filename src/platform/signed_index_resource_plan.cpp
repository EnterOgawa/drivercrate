//------------------------------------------------------------------------------
/**
 * @file signed_index_resource_plan.cpp
 * @brief descriptor-v2の閉じた親範囲計画をstrict readerで読む
 * @version 01.02.00
 * @date 2026/11/03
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
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/11/03  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/03  匿名CDNの同record二要求と有限予約を接続
 * Ver.01.01.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.01.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.00 Shunji Ogawa  2026/12/02  元SFXとCopyINFの配置をstrict readerへ接続
 * </pre>
 * @note 元申告を読むだけで、取得・由来・署名・適合・導入を許可しない
 */
//------------------------------------------------------------------------------
#include "platform/signed_index_acquisition_descriptor_internal.h"
#include "platform/official_driver_closure.h"
#include <Windows.h>
#include <algorithm>
#include <array>
#include <set>
#include <utility>

namespace drivercrate::signed_index_acquisition {
namespace {
using signed_index_json::require ;
constexpr auto BAD = IndexRecordsStatus::INVALID_EVIDENCE ;	// この元申告の固定拒否区分
//------------------------------------------------------------------------------
/**
 * @brief strict UTF-8原textをWindowsの原UTF-16へ変換する
 * @param[in] text 既存readerの検査済み有限text
 * @return 正規化しない元値
 */
//------------------------------------------------------------------------------
std::wstring   resourceWide( const std::string &text)
{
	const auto size = MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
										  // 原UTF-16長
										  static_cast<int>( text.size()), nullptr, 0) ;
	require( size > 0, BAD) ;
	std::wstring value( static_cast<std::size_t>( size), L'\0') ;	// 欠損なく変換する所有値
	require( MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, text.data(),
								static_cast<int>( text.size()), value.data(), size) == size,
			BAD) ;
	return value ;
}

//------------------------------------------------------------------------------
/**
 * @brief 7zの元memberを指すスラッシュ区切りの原名を読む
 * @param[in,out] reader 既存の厳格なJSON読取り器
 * @return 一意なWindows相対名。区切り以外の表記を保持する
 * @throws signed_index_json::Failure<IndexRecordsStatus> 絶対名、空要素、危険な構文を含む
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring readCopyInfPath( DescriptorReader &reader)
{
	const auto raw = reader.text( 260U) ;	// 元7zが扱う名前の長さに揃える
	require(
		!raw.empty() && !raw.starts_with( '/') && !raw.ends_with( '/') &&
			raw.find_first_of( "\\:*\"?<>|") == raw.npos &&
			std::ranges::all_of(
				raw, []( const unsigned char value) { return value >= 0x20U && value <= 0x7eU ; }),
		BAD) ;

	std::string_view rest{raw} ;	// まだ検査していない構成名だけを借りる
	// 全構成名を一度ずつ読んで、Windows名の末尾補正や親移動を拒否する
	while( !rest.empty()) {
		const auto slash	 = rest.find( '/') ;			// この構成名の終端
		const auto component = rest.substr( 0U, slash) ;	// 変換前の元名
		require( !component.empty() && !component.ends_with( '.') && !component.ends_with( ' '), BAD) ;
		// 最後の構成名を検査したら終了する
		if( slash == rest.npos) {
			break ;
		}

		rest.remove_prefix( slash + 1U) ;
	}

	auto path = resourceWide( raw) ;	// Windows側で完全名として比較する所有名
	std::ranges::replace( path, L'/', L'\\') ;
	return path ;
}

//------------------------------------------------------------------------------
/**
 * @brief 配置のSHA-256を従来の小文字hex文法で検査して保持する
 * @param[in,out] reader 厳格なJSON読取り器
 * @return 64桁の原SHA-256
 * @throws signed_index_json::Failure<IndexRecordsStatus> 原hexの長さまたは文法が不正
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring readCopyInfHash( DescriptorReader &reader)
{
	const auto hash = reader.text( 64U) ;	// 元SFXまたは展開memberの原hex
	static_cast<void>( signed_index_json::decodeHash( hash, BAD)) ;
	return {hash.begin(), hash.end()} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 一つの元memberの配置と実byteハッシュを読み取る
 * @param[in,out] reader 既存の厳格なJSON読取り器
 * @return 元・配置先と元hashを保持する三つ組
 */
//------------------------------------------------------------------------------
[[nodiscard]] OfficialCopyInfSourceMember readCopyInfMember( DescriptorReader &reader)
{
	constexpr std::array<std::string_view, 3U> FIELDS{"originalPath", "targetPath",
													  "sha256"} ;	// 一配置の必須field
	OfficialCopyInfSourceMember				   member ;				// 全fieldが揃うまで返さない元の一配置
	reader.object( FIELDS, [&]( const std::size_t index) {
		// hashには相対名を入れず、小文字hexの文法だけを認める
		if( index == 2U) {
			member.sha256 = readCopyInfHash( reader) ;
		} else {
			(index == 0U ? member.originalPath : member.targetPath) = readCopyInfPath( reader) ;
		}
	}) ;
	return member ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASCII相対名の重複照合に用いる大小比較用の値を作る
 * @param[in] path 字句検査済みの元完全名のコピー
 * @return Windowsの大小を区別しない照合に使う比較値
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring copyInfComparisonPath( std::wstring path)
{
	std::ranges::transform( path, path.begin(), []( const wchar_t character) {
		return static_cast<wchar_t>( character >= L'A' && character <= L'Z' ? character - L'A' + L'a'
																		   : character) ;
	}) ;
	return path ;
}
//------------------------------------------------------------------------------
/**
 * @brief 順序によらず型付きresource atomを読む
 * @param[in,out] reader 元recordのstrict reader
 * @return 数値と文字列を区別した元atom
 */
//------------------------------------------------------------------------------
OfficialResourceIdentifier atom( DescriptorReader &reader)
{
	constexpr std::array<std::string_view, 2U> fields{"kind", "value"} ;	// 閉じたatom field
	OfficialResourceIdentifier				   value ;						// 全構造成功まで公開しない値
	std::string								   kind ;						// 元kind文字列
	bool									   text{} ;						// 元valueのJSON型
	std::uint64_t							   id{} ;						// narrowing前の数値
	reader.object( fields, [&]( const std::size_t index) {
		// kindの順序でvalueのJSON型を推測しない
		if( index == 0U) {
			kind = reader.text( 16U) ;
		}
		// JSON textだけを原UTF-16名へ変換する
		else if( (text = reader.textAhead())) {
			value.text = resourceWide( reader.text( 256U)) ;
		} else {
			id = reader.number() ;
		}
	}) ;
	require( (kind == "STRING" && text) || (kind == "ID" && !text && id <= 65535U), BAD) ;
	value.named = text ;
	value.id	= static_cast<std::uint32_t>( id) ;
	return value ;
}
//------------------------------------------------------------------------------
/**
 * @brief PEの三段tupleを読む
 * @param[in,out] reader 元strict reader
 * @return 明示languageを含む元tuple
 */
//------------------------------------------------------------------------------
OfficialResourceTuple tuple( DescriptorReader &reader)
{
	constexpr std::array<std::string_view, 3U> fields{"type", "name",
													  "language"} ;	// 段を明示するfield
	OfficialResourceTuple					   value ;				// 原tuple
	reader.object( fields, [&]( const std::size_t index) {
		const auto item = atom( reader) ;	// 現段の元atom
		// 三段の役割はfield名だけで定める
		if( index == 0U) {
			value.type = item ;
		}
		// 第二段nameを原tupleへ保持する
		else if( index == 1U) {
			value.name = item ;
		} else {
			require( !item.named, BAD) ;
			value.language = item.id ;
		}
	}) ;
	return value ;
}
//------------------------------------------------------------------------------
/**
 * @brief 親範囲へ後で結ぶ原sliceを読む
 * @param[in,out] reader 元strict reader
 * @return 全必須fieldを読んだslice
 */
//------------------------------------------------------------------------------
OfficialResourceSlice slice( DescriptorReader &reader)
{
	constexpr std::array<std::string_view, 4U> fields{"resource", "offset", "length",
													  "sha256"} ;	// 全必須field
	OfficialResourceSlice					   value ;				// 元範囲
	reader.object( fields, [&]( const std::size_t index) {
		// 元JSON型をfieldごとに固定する
		if( index == 0U) {
			value.resource = tuple( reader) ;
		}
		// raw offsetは非負の原整数として読む
		else if( index == 1U) {
			value.offset = reader.number() ;
		}
		// 原slice長は元整数で保持する
		else if( index == 2U) {
			value.length = reader.number() ;
		} else {
			value.sha256 = resourceWide( reader.text( 64U)) ;
		}
	}) ;
	return value ;
}
//------------------------------------------------------------------------------
/**
 * @brief 一roleの元名と原範囲を読む
 * @param[in,out] reader 元strict reader
 * @return 全必須fieldを読んだfile
 */
//------------------------------------------------------------------------------
OfficialResourceRoleFile file( DescriptorReader &reader)
{
	constexpr std::array<std::string_view, 6U> fields{"role",	"basename", "resource", "offset",
													  "length", "sha256"} ;	// flat roleの全field
	OfficialResourceRoleFile				   value ;						// 原role file
	reader.object( fields, [&]( const std::size_t index) {
		// 役割を拡張子から補完しない
		if( index == 0U) {
			const auto role = reader.text( 32U) ;	// 元enum文字列
			require( role == "INF" || role == "CATALOG" || role == "DRIVER_FILE", BAD) ;
			value.role = role == "INF"		 ? OfficialResourceRole::INF
						 : role == "CATALOG" ? OfficialResourceRole::CATALOG
											 : OfficialResourceRole::DRIVER_FILE ;
		}
		// 出力logical basenameの原textを読む
		else if( index == 1U) {
			value.basename = resourceWide( reader.text( 260U)) ;
		}
		// collectorの原tupleを別段の位置へ変換しない
		else if( index == 2U) {
			value.slice.resource = tuple( reader) ;
		}
		// inner親へのraw offsetを読む
		else if( index == 3U) {
			value.slice.offset = reader.number() ;
		}
		// roleの原byte数を読む
		else if( index == 4U) {
			value.slice.length = reader.number() ;
		} else {
			value.slice.sha256 = resourceWide( reader.text( 64U)) ;
		}
	}) ;
	return value ;
}
//------------------------------------------------------------------------------
/**
 * @brief 再帰を持たない三段contentだけを読む
 * @param[in,out] reader 元strict reader
 * @return 原親と全roleに静的結合した計画
 */
//------------------------------------------------------------------------------
OfficialResourceContentPlan content( DescriptorReader &reader)
{
	constexpr std::array<std::string_view, 6U> fields{"kind",  "root",		 "archive", "member",
													  "files", "selectedInf"} ;	// 固定三段のfield
	OfficialResourceContentPlan				   value ;							// 原計画
	reader.object( fields, [&]( const std::size_t index) {
		// kindごとの再帰解釈は行わない
		if( index == 0U) {
			require( reader.text( 64U) == "PE_RESOURCE_RANGES_V1", BAD) ;
		}
		// root identityの必須size/hashを読む
		else if( index == 1U) {
			constexpr std::array<std::string_view, 2U> rootFields{"bytes",
																  "sha256"} ;	// 原outer identity
			reader.object( rootFields, [&]( const std::size_t field) {
				// 原親の全byte/hashを要求する
				if( field == 0U) {
					value.rootBytes = reader.number() ;
				} else {
					value.rootSha256 = resourceWide( reader.text( 64U)) ;
				}
			}) ;
		}
		// 原outer内の7z sliceだけを読む
		else if( index == 2U) {
			value.archive = slice( reader) ;
		}
		// 中間一memberの原名/size/hashを読む
		else if( index == 3U) {
			constexpr std::array<std::string_view, 3U> memberFields{"path", "bytes",
																	"sha256"} ;	// 一member identity
			reader.object( memberFields, [&]( const std::size_t field) {
				// 中間fileは原名/size/hashを全て読む
				if( field == 0U) {
					value.memberPath = resourceWide( reader.text( 260U)) ;
				}
				// 中間memberの正確なbyte宣言を読む
				else if( field == 1U) {
					value.memberBytes = reader.number() ;
				} else {
					value.memberSha256 = resourceWide( reader.text( 64U)) ;
				}
			}) ;
		}
		// 有限role inventoryを原順に読む
		else if( index == 4U) {
			reader.array(
				32U, [&] { value.files.push_back( file( reader)) ; }, IndexRecordsStatus::COUNT_LIMIT) ;
		} else {
			value.selectedInf = resourceWide( reader.text( 260U)) ;
		}
	}) ;
	require( validOfficialResourceContentPlan( value), BAD) ;
	return value ;
}
} // namespace
//------------------------------------------------------------------------------
/**
 * @brief v2の閉じた取得方法と三段resource計画をstrict readerで読む
 * @param[in,out] reader 元recordを借用するstrict reader
 * @param[out] anonymousCdn 明示された匿名解決の公開値。STATIC_URL時は空
 * @return 全静的結合を成功した計画。取得/導入能力はない
 */
//------------------------------------------------------------------------------
OfficialResourceContentPlan readResourcePayloadPlan(
	DescriptorReader &reader, std::optional<OfficialAnonymousCdnPlan> &anonymousCdn)
{
	constexpr std::array<std::string_view, 2U> fields{"retrieval", "content"} ;	// 独立した二つの境界
	OfficialResourceContentPlan				   value ;							// 全成功後だけ返す原選択
	reader.object( fields, [&]( const std::size_t index) {
		// 明示された閉じた取得種別だけを元public文脈へ結ぶ
		if( index == 0U) {
			constexpr std::array<std::string_view, 4U> retrievalFields{
				"kind", "model", "path", "systemCode"} ;	// 旧一fieldまたは新全四field
			std::string				 kind ;					// 元の閉じた取得種別
			OfficialAnonymousCdnPlan plan ;					// public値だけの元文脈
			const auto				 present =
				reader.objectWithPresence( retrievalFields, [&]( const std::size_t field) {
					// Field順序からJSON型を推測しない
					if( field == 0U) {
						kind = reader.text( 64U) ;
					}
					// 元modelだけを有限ASCII値として保持する
					else if( field == 1U) {
						plan.model = resourceWide( reader.text( 64U)) ;
					}
					// 原pathを正規化せず保持する
					else if( field == 2U) {
						plan.path = resourceWide( reader.text( 512U)) ;
					} else {
						plan.systemCode = resourceWide( reader.text( 16U)) ;
					}
				}) ;
			require( (kind == "STATIC_URL" && present == 1U) ||
						(kind == "ANONYMOUS_CDN_TOKEN_V1" && present == 15U &&
						 validAsusAnonymousCdnPlan( plan)),
					BAD) ;
			// STATICへ未知resolverを黙って落とさない
			if( kind == "ANONYMOUS_CDN_TOKEN_V1") {
				anonymousCdn = std::move( plan) ;
			}
		} else {
			value = content( reader) ;
		}
	}) ;
	return value ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元SFXの内容検査用の配置を閉じたJSONから読む
 * @param[in] raw 呼出し中だけ借用する原JSON
 * @return 原SFX・元INF・全配置の完全名を保持する内容条件
 * @throws signed_index_json::Failure<IndexRecordsStatus> 構造、相対名、hashまたは親の不一致
 * @note 公式性・取得・署名・適用性・導入を許可しない
 */
//------------------------------------------------------------------------------
OfficialCopyInfPlacement readCopyInfPlacementValue( const std::string_view raw)
{
	constexpr std::array<std::string_view, 3U> FIELDS{"archiveSha256", "rootInf",
													  "members"} ;	// 元SFXに結ぶ一申告の必須field
	DescriptorReader		 reader( raw, BAD, 32U * 1024U, 4U) ;	// 明示した一配置のJSONだけを読む
	OfficialCopyInfPlacement placement ;							// 全検証前に公開しない原申告
	reader.object( FIELDS, [&]( const std::size_t index) {
		// 元SFXのhashを別の文字列型へ置き換えない
		if( index == 0U) {
			placement.archiveSha256 = readCopyInfHash( reader) ;
		}
		// 選択INFは完全相対名として読む
		else if( index == 1U) {
			placement.rootInf = readCopyInfPath( reader) ;
		} else {
			reader.array(
				24U, [&] { placement.members.push_back( readCopyInfMember( reader)) ; },
				IndexRecordsStatus::COUNT_LIMIT) ;
		}
	}) ;
	reader.finish() ;

	const auto root		 = copyInfComparisonPath( placement.rootInf) ;	// 大小を除く元選択
	const auto parentEnd = root.find_last_of( L'\\') ;					// 元INFの親区切り
	require( parentEnd != root.npos && root.ends_with( L".inf") && !placement.members.empty(), BAD) ;
	const std::wstring_view parent{root.data(), parentEnd} ;	// 全配置が属する基準の親
	std::set<std::wstring>	originals ;							// 同じ原memberの使い回しを拒否する集合
	std::set<std::wstring>	targets ;							// Windowsで重なる配置先を拒否する集合
	// 同名の別候補を探索せず、明示の元leafと基本INFの親を全行で結ぶ
	for( const auto &member : placement.members) {
		auto	   original = copyInfComparisonPath( member.originalPath) ;	// 重複検査だけの元比較値
		auto	   target = copyInfComparisonPath( member.targetPath) ;		// 重複検査だけの配置先比較値
		const auto originalEnd = original.find_last_of( L'\\') ;			// 元memberの親区切り
		const auto targetEnd   = target.find_last_of( L'\\') ;				// 配置先の親区切り
		require( originalEnd != original.npos && targetEnd != target.npos &&
					std::wstring_view( target).substr( 0U, targetEnd) == parent && target != root &&
					original != target &&
					std::wstring_view( original).substr( originalEnd + 1U) ==
						std::wstring_view( target).substr( targetEnd + 1U),
				BAD) ;
		require( originals.insert( std::move( original)).second &&
					targets.insert( std::move( target)).second,
				BAD) ;
	}

	return placement ;
}
} // namespace drivercrate::signed_index_acquisition
