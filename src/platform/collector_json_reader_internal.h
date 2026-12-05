//------------------------------------------------------------------------------
/**
 * @file collector_json_reader_internal.h
 * @brief 収集の元メタデータを解析する有限JSONリーダー
 * @version 01.00.00
 * @date 2026/11/24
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
 * Ver.01.00.00 Shunji Ogawa   2026/11/24  新規作成
 * </pre>
 *
 * @note 元UTF-8を借用し、全構文と各Object内のキーを検査する。通信や配布の選択は行わない
 * @see docs/adr/0577-public-numeric-download-metadata.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "core/update_types.h"
#include "platform/signed_index_json_internal.h"

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <windows.h>

namespace drivercrate::collector_json {

//------------------------------------------------------------------------------
// 解析上限と結果
//------------------------------------------------------------------------------

inline constexpr std::size_t MAX_JSON_DEPTH	  = 16U ;	// Objectと配列の最大入れ子深さです
inline constexpr std::size_t MAX_JSON_ARRAY	  = 4096U ;	// 配列一つの最大要素数です
inline constexpr std::size_t MAX_JSON_MEMBERS = 512U ;	// Object一つの最大field数です
inline constexpr std::size_t MAX_JSON_KEY	  = 1024U ;	// 解除後のJSON key一つのbyte上限です
inline constexpr std::size_t MAX_JSON_TEXT =
	64U * 1024U ;										// 解除後のmetadata文字列一つのbyte上限です
inline constexpr std::size_t CANCEL_INTERVAL = 4096U ;	// 入力解析で取消しを再確認するbyte間隔です
inline constexpr NativeError INVALID_DATA =
	// 構文と意味の不成立です
	HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
inline constexpr NativeError TOO_LARGE =
	// 原byteまたは解析量の上限です
	HRESULT_FROM_WIN32( ERROR_FILE_TOO_LARGE) ;
inline constexpr NativeError CANCELLED =
	// 呼出し元が要求した停止です
	HRESULT_FROM_WIN32( ERROR_CANCELLED) ;

// 符号化処理に使う有限JSONの拒否型です
using signed_index_json::require ;
using JsonFailure = signed_index_json::Failure<NativeError> ;

//------------------------------------------------------------------------------
/**
 * @brief JSONの一文字をASCII十進桁として判定する
 * @param[in] character 解析中の一byte
 * @return ASCIIの十進桁のときだけtrue
 */
//------------------------------------------------------------------------------
[[nodiscard]] inline bool decimalDigit( const char character) noexcept
{
	return character >= '0' && character <= '9' ;
}

//------------------------------------------------------------------------------
/**
 * @brief 任意の同期取消し確認を処理します
 * @param[in] cancel 呼出し中だけ借用する取消し確認です
 * @throws JsonFailure 取消しを要求された場合、または取消し確認が例外で終わった場合
 */
//------------------------------------------------------------------------------
inline void checkCancelled( const std::function<bool()> &cancel)
{
	// 任意の取消し確認が指定されていない場合は解析を続ける
	if( !cancel) {
		return ;
	}

	bool cancelled{} ;	// 呼出し元が正常に返した取消し要求です
	try {
		cancelled = cancel() ;
	} catch( ...) {
		// 確認処理の例外を診断値に変換し、選択を確定しない
		throw JsonFailure{E_UNEXPECTED} ;
	}

	require( !cancelled, CANCELLED) ;
}

/**
 * @brief 未解釈のmetadataも全構文と解除後重複keyを検査する有限JSON readerです
 * @note 文字列解除とUTF-8検査は既存の厳格読取りへ委譲し、metadataのDOMを作りません
 */
class Reader final {
public:
	/**
	 * @brief 借用入力の独立した実byte上限と開始時取消しを確認します
	 * @param[in] bytes Readerの寿命中に変更しない元JSON
	 * @param[in] byteLimit 呼出し層の正の実byte上限
	 * @param[in] cancel Readerの寿命中に借用する同期取消し確認
	 * @throws JsonFailure 空入力か上限を超えた場合、または取消しを要求された場合
	 */
	Reader( const std::string_view bytes, const std::size_t byteLimit,
		   const std::function<bool()> &cancel)
		: bytes_( bytes), cancel_( cancel)
	{
		checkCancelled( cancel_) ;
		require( bytes.size() <= byteLimit, TOO_LARGE) ;
		require( !bytes.empty(), INVALID_DATA) ;
	}

	/**
	 * @brief Objectの全keyと値を一度ずつ読み、解除後の重複を拒否します
	 * @tparam Handler 直後の値を消費する同期関数の型
	 * @param[in] depth 現在のObjectを含む深さ
	 * @param[in] handler 解除したkeyを受け取り値を一つ消費する関数
	 */
	template <class Handler> void object( const std::size_t depth, Handler handler)
	{
		require( depth <= MAX_JSON_DEPTH, TOO_LARGE) ;
		consume( '{') ;
		// 空Objectの意味は呼出し側に委ねる
		if( accept( '}')) {
			return ;
		}

		std::set<std::string> keys ;	// このObjectだけが所有する解除済みkey集合です
		// 元順序で全fieldを処理し、正規終端か最初の不正で終了する
		for( std::size_t count = 0U; count < MAX_JSON_MEMBERS; ++count) {
			const auto key = keys.insert( text( MAX_JSON_KEY)) ;	// 直後の値の解除済みkeyです
			require( key.second, INVALID_DATA) ;
			consume( ':') ;
			handler( *key.first) ;
			// 全値を消費した位置の閉じbraceだけを現在の終端として使う
			if( accept( '}')) {
				return ;
			}

			consume( ',') ;
		}

		throw JsonFailure{TOO_LARGE} ;
	}

	/**
	 * @brief 配列に含まれる値を全て元順序で消費します
	 * @tparam Handler 配列の次の値を消費する同期関数の型
	 * @param[in] depth 現在の配列を含む深さ
	 * @param[in] handler 一値を構文と意味に従って処理する関数
	 */
	template <class Handler> void array( const std::size_t depth, Handler handler)
	{
		require( depth <= MAX_JSON_DEPTH, TOO_LARGE) ;
		consume( '[') ;
		// 空配列の意味は呼出し側に委ねる
		if( accept( ']')) {
			return ;
		}

		// 上限内の全要素を読み、正規終端か最初の不正で終了する
		for( std::size_t count = 0U; count < MAX_JSON_ARRAY; ++count) {
			handler() ;
			// 終端までの全要素を消費した場合だけ配列の検査を終える
			if( accept( ']')) {
				return ;
			}

			consume( ',') ;
		}

		throw JsonFailure{TOO_LARGE} ;
	}

	/**
	 * @brief 有限な元JSON文字列を読み、元Unicodeを保持するUTF-8へ解除します
	 * @param[in] limit 解除後のbyte上限
	 * @return 解除後の所有文字列です
	 */
	[[nodiscard]] std::string text( const std::size_t limit)
	{
		whitespace() ;
		const std::size_t start = position_ ;	// 原の開始quote位置です
		consume( '"') ;
		// Escapeの次の一byteを区切り候補から外し、有限な原tokenの終端を探す
		while( position_ - start < limit * 6U + 2U) {
			const char character = take() ;	// 原tokenの次の一byteです
			// 完全な原tokenを既存readerへ渡し、UTF-8と全escapeを検査する
			if( character == '"') {
				const auto token =
					// 開始・終了quoteを含む借用byteです
					bytes_.substr( start, position_ - start) ;
				return signed_index_json::Reader( token, INVALID_DATA, token.size()).text( limit) ;
			}

			// Backslashが保護する次のbyteは原quoteとして扱わない
			if( character == '\\') {
				static_cast<void>( take()) ;
			}
		}

		throw JsonFailure{TOO_LARGE} ;
	}

	/**
	 * @brief 別の対象行に含まれる意味を解釈せず、文字列の場合だけ元値を保持します
	 * @param[in] depth 直後の値を含む深さ
	 * @return 解除後の文字列。文字列以外のJSON値は空で表します
	 */
	[[nodiscard]] std::string optionalText( const std::size_t depth)
	{
		whitespace() ;
		// 文字列だけが配布識別と照合できる
		if( peek() == '"') {
			return text( MAX_JSON_TEXT) ;
		}

		value( depth) ;
		return {} ;
	}

	/**
	 * @brief 浮動小数へ変換する前に非負の32ビット整数トークンを確認する
	 * @throws JsonFailure 十進整数構文から外れるか32ビットの範囲を超える場合
	 * @note 小数・指数の後続文字は親の区切り検査で拒否する
	 */
	void unsignedInteger()
	{
		whitespace() ;
		const auto start = position_ ;	// 十進整数の原開始位置
		digits() ;
		const auto length = position_ - start ;	// 消費した十進桁の数
		require( length <= 10U && (length == 1U || bytes_[start] != '0'), INVALID_DATA) ;
		const auto	  first = bytes_.data() + start ;					// 変換する元の先頭桁
		const auto	  end	= first + length ;							// 変換する元の末尾直後
		std::uint32_t value{} ;											// 32ビット範囲を確認するための値
		const auto	  integer = std::from_chars( first, end, value) ;	// 原桁を丸めずに変換した結果
		require( integer.ec == std::errc{} && integer.ptr == end, INVALID_DATA) ;
	}

	/**
	 * @brief 利用しない追加metadataを任意の標準JSON値として検査します
	 * @param[in] depth 直後の値を含む深さ
	 */
	void value( const std::size_t depth)
	{
		whitespace() ;
		// 型に応じた構文を消費し、利用しない値から処理を発行しない
		switch( peek()) {
			// 入れ子Objectも重複keyを確認する
			case '{':
				// 各値を再帰検査する間だけReaderを借用し、階層を値で保持する
				object( depth, [this, depth]( const std::string &) { value( depth + 1U) ; }) ;
				return ;

			// 入れ子配列も全要素の正規構文を要求する
			case '[':
				// 各要素を再帰検査する間だけReaderを借用し、階層を値で保持する
				array( depth, [this, depth] { value( depth + 1U) ; }) ;
				return ;

			// 文字列のUnicodeを含めて検査し、意味は使用しない
			case '"':
				static_cast<void>( text( MAX_JSON_TEXT)) ;
				return ;

			// JSONのnullを完全に消費する
			case 'n':
				literal( "null") ;
				return ;

			// JSONの真値を完全に消費する
			case 't':
				literal( "true") ;
				return ;

			// JSONの偽値を完全に消費する
			case 'f':
				literal( "false") ;
				return ;

			// 他の値は標準JSON数値に合う場合だけ消費する
			default:
				number() ;
				return ;
		}
	}

	/**
	 * @brief 最後の値の後に標準余白だけがあることと、最終の取消し状態を確認します
	 */
	void finish()
	{
		whitespace() ;
		checkCancelled( cancel_) ;
		require( position_ == bytes_.size(), INVALID_DATA) ;
	}

private:
	/**
	 * @brief 次の原byteを読み、読取り位置を変えません
	 * @return 次のbyte、または入力終端を表すNULです
	 */
	[[nodiscard]] char peek() const noexcept
	{
		return position_ == bytes_.size() ? '\0' : bytes_[position_] ;
	}

	/**
	 * @brief 取消しを有界間隔で確認しながら原byteを一つ消費します
	 * @return 消費した元byteです
	 */
	[[nodiscard]] char take()
	{
		require( position_ < bytes_.size(), INVALID_DATA) ;
		// 値や余白が長い場合も一定範囲の読取りごとに取消しを確認する
		if( position_ % CANCEL_INTERVAL == 0U && position_ != 0U) {
			checkCancelled( cancel_) ;
		}

		return bytes_[position_++] ;
	}

	/**
	 * @brief 標準JSONの四種類の余白を消費します
	 */
	void whitespace()
	{
		// 標準余白を含む有限入力の先頭から、最初の別byteか入力終端まで進む
		while( peek() == ' ' || peek() == '\t' || peek() == '\n' || peek() == '\r') {
			static_cast<void>( take()) ;
		}
	}

	/**
	 * @brief 次の非空白byteが指定区切りなら消費します
	 * @param[in] expected 一つの構文区切り
	 * @return 指定区切りを消費した場合trueです
	 */
	[[nodiscard]] bool accept( const char expected)
	{
		whitespace() ;
		// 指定区切りの位置からだけ一byte先へ進める
		if( peek() == expected) {
			static_cast<void>( take()) ;
			return true ;
		}

		return false ;
	}

	/**
	 * @brief 必須の構文区切りを読みます
	 * @param[in] expected 次に要求する区切り
	 */
	void consume( const char expected)
	{
		require( accept( expected), INVALID_DATA) ;
	}

	/**
	 * @brief 次の位置から固定JSON literalを完全一致で消費します
	 * @param[in] expected 文字の列で表す固定literal
	 */
	void literal( const std::string_view expected)
	{
		// 短い固定literalの全byteを順に照合し、最初の不一致で停止する
		for( const char character : expected) {
			require( take() == character, INVALID_DATA) ;
		}
	}

	/**
	 * @brief 次の位置から連続する一つ以上のASCII十進桁を消費します
	 */
	void digits()
	{
		require( decimalDigit( peek()), INVALID_DATA) ;
		// 数値へ変換せず、有限入力から十進成分の末尾に到達するまで走査する
		while( decimalDigit( peek())) {
			static_cast<void>( take()) ;
		}
	}

	/**
	 * @brief JSON数値の符号、整数、小数、指数を構文として確認します
	 * @note 追加metadataとして読み飛ばすため、数値へ変換せず丸めやoverflowを生じません
	 */
	void number()
	{
		// 最初のminusだけを値の符号として扱う
		if( peek() == '-') {
			static_cast<void>( take()) ;
		}

		// 先頭zeroは一桁の整数部だけに限定し、後続桁は親の区切り検査で拒否する
		if( peek() == '0') {
			static_cast<void>( take()) ;
		} else {
			digits() ;
		}

		// 小数点の後には一桁以上を要求する
		if( peek() == '.') {
			static_cast<void>( take()) ;
			digits() ;
		}

		// 指数には任意の一符号と一桁以上を要求する
		if( peek() == 'e' || peek() == 'E') {
			static_cast<void>( take()) ;
			// 指数の先頭に限りplusまたはminusを許す
			if( peek() == '+' || peek() == '-') {
				static_cast<void>( take()) ;
			}

			digits() ;
		}
	}

	/// 呼出し元がReaderの寿命中に保持する有限な元byteです
	std::string_view			 bytes_ ;
	/// Readerの全処理中に借用する同期取消し確認です
	const std::function<bool()> &cancel_ ;
	/// 次の未消費byteの位置です。終端のときbytes_の長さです
	std::size_t					 position_{} ;
} ;

} // namespace drivercrate::collector_json
