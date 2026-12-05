//------------------------------------------------------------------------------
/**
 * @file signed_index_asus_model_zip.cpp
 * @brief ASUS機種別ZIP索引の原GZipと本文を検査し、元候補を統合します
 * @version 01.05.00
 * @date 2026/11/29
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
 * Ver.01.00.00 Shunji Ogawa  2026/11/29  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/29  署名前の元参照と機種別索引で更新順序を共有
 * Ver.01.02.00 Shunji Ogawa  2026/11/29  署名前と認証済みの機種別GZip検査を共有
 * Ver.01.03.00 Shunji Ogawa  2026/11/29  元GZipの展開実長を認証済み索引へ結合
 * Ver.01.04.00 Shunji Ogawa  2026/11/29  署名前の全配布照合へ機種別原行と実展開長を渡す
 * Ver.01.05.00 Shunji Ogawa  2026/11/30  公式パッケージ版の異形式比較を元の公開日へ結ぶ
 * </pre>
 * @note 入力は同期中に借用します。出力は元候補の全バイトを所有します
 * @see docs/adr/0611-asus-model-driver-zip-acquisition.md
 */
//------------------------------------------------------------------------------

#include "platform/signed_index_asus_model_zip.h"

#include "core/index_capacity_limits.h"
#include "platform/official_file_verifier.h"
#include "platform/official_gzip.h"
#include "platform/signed_index_codec_internal.h"
#include "platform/signed_index_json_internal.h"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <string_view>
#include <utility>
#include <winrt/Windows.Data.Json.h>
#include <winrt/base.h>

namespace drivercrate {
namespace {

// この本文に用いる閉じた形式名です
constexpr std::string_view BODY_SCHEMA = "driver-index-asus-model-driver-zip-v1" ;
// 外側の形式名・世代・配列区切りを格納するための固定長の上限です
constexpr std::size_t	   BODY_HEADER_MAX_BYTES = 128U ;

//------------------------------------------------------------------------------
/**
 * @brief 元候補のUTF-8を、元byteを保持する一つのJSON文字列へ変換します
 * @param[in] original 検証済みの元候補行です
 * @return 本文にそのまま追記できるJSON文字列です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::string  quotedRow( const std::string_view original)
{
	return winrt::to_string(
		winrt::Windows::Data::Json::JsonValue::CreateStringValue( winrt::to_hstring( original))
			.Stringify()) ;
}

/** @brief 索引の原候補を省略せず保持するための累積量です */
struct RowCapacity {
	/// 元UTF-8行の合計バイト数です
	std::size_t rawBytes{} ;
	/// 外側を除くJSON文字列と区切りの合計バイト数です
	std::size_t wireBytes{} ;
	/// 元Modelsの公開ID総数です
	std::size_t publicIds{} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 索引に一行追加した場合の実byte枠とID枠を確認します
 * @param[in,out] used 既に採用した行の累積量です。失敗時は維持します
 * @param[in] row 同じ取得用途で検証済みの元候補です
 * @param[in] wireBytes 候補を本文に格納する文字列の実バイト長と区切りです
 * @return 上限内で累積に追加できた場合trueです
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool charge( RowCapacity &used, const AsusModelZipIndexRecord &row,
						  const std::size_t wireBytes) noexcept
{
	// 各残量へ収まる場合だけ加算し、候補の一部を落としません
	if( row.originalBytes.size() > index_capacity::TOTAL_RECORD_BYTES - used.rawBytes ||
	   wireBytes > index_capacity::EXPANDED_BYTES - BODY_HEADER_MAX_BYTES - used.wireBytes ||
	   row.publicIdCount > index_capacity::WHOLE_PUBLIC_IDS - used.publicIds) {
		return false ;
	}

	used.rawBytes += row.originalBytes.size() ;
	used.wireBytes += wireBytes ;
	used.publicIds += row.publicIdCount ;
	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief 認証済みGZipから得た展開本文を元の署名情報と照合します
 * @param[in] raw 有限に展開した本文の元UTF-8です
 * @param[in] manifest 同じGZipの発行時刻、世代と行数です
 * @return 元バイト・元時刻とIDの一意性を確認した全行、または不一致で空です
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::optional<std::vector<AsusModelZipIndexRecord>> readBody(
	const std::string_view raw, const AsusModelZipIndexManifestData &manifest)
{
	std::vector<AsusModelZipIndexRecord> records ;		// 成功時だけ返す有界の所有行です
	std::set<std::string>				 recordIds ;	// 署名本文内の同一候補を二重に数えません
	RowCapacity							 used ;			// 正規化前の実バイト・公開IDの累積量です
	auto latest = std::chrono::sys_seconds::min() ;		// 全行のうち最も遅い元期限です
	using signed_index_json::require ;
	try {
		signed_index_json::Reader reader(
			raw, false, index_capacity::EXPANDED_BYTES) ;	// 同じ展開本文の有界読取りです
		// 署名に結んだ本文だけで受理する固定フィールドです
		constexpr std::array<std::string_view, 3U> FIELDS{"schema", "generation", "records"} ;
		// 固定フィールドの値を同じReaderから消費し、借用はこの同期呼出しに限定します
		reader.object( FIELDS, [&]( const std::size_t field) {
			// 別用途の本文をこの署名用途として解釈しません
			if( field == 0U) {
				require( reader.text( BODY_SCHEMA.size()) == BODY_SCHEMA, false) ;
			}
			// 署名に記録した親と同じ世代へ本文も結びます
			else if( field == 1U) {
				require( reader.number() == manifest.generation, false) ;
			} else {
				reader.array(
					static_cast<std::size_t>( manifest.recordCount),
					[&] {
						std::string original ;	// 文字列から復元した一行の完全な元UTF-8です
						const auto	wire = reader.originalValue( [&] {
							 original = reader.text( index_capacity::RECORD_BYTES) ;
						 }) ; // 同じ文字列の外側表現も有界の枠へ数えます
						auto row = decodeAsusModelZipIndexRecord( original) ;	// 専用行の実証拠です
						require( row && row->checkedAtUtc <= manifest.publishedAtUtc &&
									manifest.publishedAtUtc < row->validUntilUtc &&
									recordIds.insert( row->recordId).second &&
									charge( used, *row, wire.size() + 1U),
								false) ;
						latest = std::max( latest, row->validUntilUtc) ;
						records.push_back( std::move( *row)) ;
					},
					false) ;
			}
		}) ;
		reader.finish() ;
		require( records.size() == manifest.recordCount && manifest.expiresAtUtc <= latest, false) ;
	} catch( const signed_index_json::Failure<bool> &) {
		return std::nullopt ;
	}

	return records ;
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 認証した元マニフェストと有限の本文を所有します
 * @param[in] manifest 専用署名に結んだ元時刻と元GZipの情報です
 * @param[in] records 検証済み本文の全元行です
 * @param[in] expandedSizeBytes 検証済みの展開原UTF-8の実バイト数です
 */
//------------------------------------------------------------------------------
AuthenticatedAsusModelZipIndex::AuthenticatedAsusModelZipIndex(
	AuthenticatedAsusModelZipIndexManifest manifest, std::vector<AsusModelZipIndexRecord> records,
	const std::size_t expandedSizeBytes) noexcept
	: manifest_( std::move( manifest)), records_( std::move( records)),
	  expandedSizeBytes_( expandedSizeBytes)
{
}

//------------------------------------------------------------------------------
/**
 * @brief 専用署名に結んだ全元候補を借用します
 * @return この値の寿命内だけ有効な元行です。使用時に個別期限を評価します
 */
//------------------------------------------------------------------------------
std::span<const AsusModelZipIndexRecord> AuthenticatedAsusModelZipIndex::records() const noexcept
{
	return records_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ本文に結んだ元マニフェストを借用します
 * @return この値の寿命内だけ有効な認証済みの元署名情報です
 */
//------------------------------------------------------------------------------
const AsusModelZipIndexManifestData &AuthenticatedAsusModelZipIndex::manifest() const noexcept
{
	return manifest_.data() ;
}

//------------------------------------------------------------------------------
/**
 * @brief 認証済み元GZipの展開実長を返します
 * @return 外側JSONを含む元UTF-8のバイト数です
 */
//------------------------------------------------------------------------------
std::size_t AuthenticatedAsusModelZipIndex::expandedSizeBytes() const noexcept
{
	return expandedSizeBytes_ ;
}

//------------------------------------------------------------------------------
/**
 * @brief 親と専用マニフェストに結んだGZipの全元行を検査します
 * @param[in] data 署名前又は署名後の共通codecが親へ照合した元値です
 * @param[in] gzip 固定容量内の圧縮原バイトです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @param[out] expandedSizeBytes この検査で展開した原UTF-8の実バイト数です
 * @return 検査済み本文の元行、または時刻・原バイト・展開・構造の不一致で空です
 */
//------------------------------------------------------------------------------
[[nodiscard]] static std::optional<std::vector<AsusModelZipIndexRecord>> checkAsusModelZipAsset(
	const AsusModelZipIndexManifestData &data, const std::span<const std::byte> gzip,
	const std::chrono::sys_seconds nowUtc, std::size_t &expandedSizeBytes)
{
	expandedSizeBytes = 0U ;
	// 実圧縮長・用途と現在時刻を確認してから原GZipを処理します
	if( nowUtc < data.publishedAtUtc || nowUtc >= data.expiresAtUtc || gzip.size() < 18U ||
	   gzip.size() != data.asset.sizeBytes || gzip.size() > index_capacity::GZIP_BYTES ||
	   gzip[3] != std::byte{} || data.recordCount == 0U ||
	   data.recordCount > index_capacity::RECORDS) {
		return std::nullopt ;
	}

	// 一memberの実圧縮バイトを借用し、署名した完全長を使います
	const std::string_view bytes{reinterpret_cast<const char *>( gzip.data()), gzip.size()} ;
	std::wstring		   digest ;	// 共通CNGが照合した同じGZipの実SHA-256です
	// 解凍より先に、署名に結び付いた原圧縮byteを検査します
	if( computeDriverContainerSha256( bytes, digest) != 0 ||
	   signed_index_json::decodeHash( winrt::to_string( digest), false) != data.asset.sha256) {
		return std::nullopt ;
	}

	// 同じ原GZipの展開絶対枠と比率枠のうち小さい方を使います
	const auto limit =
		std::min( index_capacity::EXPANDED_BYTES, gzip.size() * index_capacity::COMPRESSION_RATIO) ;
	std::vector<std::byte> expanded ;	// 共通GZipのCRCと単一member検査を通った本文です
	// 展開率・CRC・余分なmemberなどを共通の有限処理で検査します
	if( decompressOfficialGzip( gzip, limit, expanded) != 0 || expanded.empty()) {
		return std::nullopt ;
	}

	// UTF-8として読むのは同じ圧縮hashとCRCを確認した有限のbyteだけです
	const std::string_view raw{reinterpret_cast<const char *>( expanded.data()), expanded.size()} ;
	expandedSizeBytes = raw.size() ;
	return readBody( raw, data) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 親と専用署名に結んだGZipを検査します
 * @param[in] manifest 同じ親の元GZipまで照合済みの専用マニフェストです
 * @param[in] gzip 固定容量内の圧縮原バイトです
 * @param[in] nowUtc 確認済みの現在UTCです
 * @return 検査済み本文、または時刻・原バイト・展開・構造の不一致で空です
 */
//------------------------------------------------------------------------------
std::optional<AuthenticatedAsusModelZipIndex> authenticateAsusModelZipIndex(
	const AuthenticatedAsusModelZipIndexManifest &manifest, const std::span<const std::byte> gzip,
	const std::chrono::sys_seconds nowUtc)
{
	std::size_t expandedSizeBytes{} ;	// 認証済み本文の展開実長です
	auto		rows = checkAsusModelZipAsset( manifest.data(), gzip, nowUtc,
											  expandedSizeBytes) ;	// 同じ世代の認証済み本文です
	// 本文構造または元候補が不成立なら認証済み本文を作りません
	if( !rows) {
		return std::nullopt ;
	}

	return AuthenticatedAsusModelZipIndex{manifest, std::move( *rows), expandedSizeBytes} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 新しい機種別索引の原マニフェスト、原GZipと元行を署名前に検査します
 * @param[in] raw 未署名の元マニフェストです
 * @param[in] gzip 同じ原マニフェストが参照する原GZipです
 * @param[in] base 通常の公開用v2検査で実GZipまで照合済みの親です
 * @param[in] nowUtc 署名前の確認済みUTCです
 * @param[out] validatedRows 指定時は全検査成功時だけ未署名の元行を返します
 * @param[out] expandedBytes 指定時は全検査成功時だけ実展開長を返します
 * @return 検査した型付き元データです。不一致で空です
 * @note 認証済みの型や署名は発行しません
 */
//------------------------------------------------------------------------------
std::optional<AsusModelZipIndexManifestData> validateUnsignedAsusModelZipIndex(
	const std::string_view raw, const std::span<const std::byte> gzip,
	const IndexManifestData &base, const std::chrono::sys_seconds nowUtc,
	std::vector<AsusModelZipIndexRecord> *validatedRows, std::size_t *expandedBytes)
{
	// 署名後と同じ閉形式と親の照合を、鍵を開く前に行います
	auto data = signed_index_detail::decodeUnsignedAsusModelZipIndexManifestData( raw, base, nowUtc) ;
	// 共通GZip検査には同じ親と元バイトに照合したマニフェストが必要です
	if( !data) {
		return std::nullopt ;
	}

	std::size_t expandedSizeBytes{} ;	// 実展開長です
	auto		rows = checkAsusModelZipAsset( *data, gzip, nowUtc,
											  expandedSizeBytes) ;	// 同じ元本文の検査済み行です
	// 署名前の値を署名済みに昇格せず、元行を全件検査できなければ拒否します
	if( !rows) {
		return std::nullopt ;
	}

	// 合算検査を要求する呼出し元だけに完全な元行を移します
	if( validatedRows) {
		*validatedRows = std::move( *rows) ;
	}

	// 実展開長は完全な本文の検査後だけを返します
	if( expandedBytes) {
		*expandedBytes = expandedSizeBytes ;
	}

	return data ;
}

//------------------------------------------------------------------------------
/**
 * @brief 期限内の前回行と信用済みの完了記録から読み戻した今回行を統合します
 * @param[in] prior 同じ公開先の確認済み前回本文です。初回時はnullです
 * @param[in] fresh 同じ所有runの完了記録に結んだ候補の原UTF-8です
 * @param[in] nowUtc 統合時の確認済みUTCです
 * @param[in] cutoff 行を新しい本文に含められる期限の下限です
 * @return 元行を保持した未署名候補です。時刻条件の不一致は空です
 */
//------------------------------------------------------------------------------
std::optional<AsusModelZipIndexMergeResult> mergeAsusModelZipIndex(
	const AuthenticatedAsusModelZipIndex *prior, const std::span<const std::string> fresh,
	const std::chrono::sys_seconds nowUtc, const std::chrono::sys_seconds cutoff)
{
	// 未来に発行された本文や、古い時点に照合した失効本文を前回成功へ戻しません
	if( cutoff < nowUtc || (prior && (nowUtc < prior->manifest().publishedAtUtc ||
									 nowUtc >= prior->manifest().expiresAtUtc))) {
		return std::nullopt ;
	}

	std::map<std::string, AsusModelZipIndexRecord> selected ;	// 維持する行を候補ID順で所有します
	RowCapacity used ;											// 以後も全行の元バイトとIDの上限を維持します
	// 前回の署名済み本文がある場合、有効な集合を先に固定します
	if( prior) {
		// 失効した一行は他の有効行と独立に取り除きます
		for( const auto &row : prior->records()) {
			// 今回の公開窓を越えて有効な前回行だけを引き継ぎます
			if( row.validUntilUtc > cutoff) {
				// 前回の有効集合が成立しない状態で置換案を返しません
				if( !charge( used, row, quotedRow( row.originalBytes).size() + 1U)) {
					return std::nullopt ;
				}

				selected.emplace( row.recordId, row) ;
			}
		}
	}

	AsusModelZipIndexMergeResult result ;										// 正常に採用できた原候補と今回の保留数です
	std::map<std::string, std::optional<AsusModelZipIndexRecord>> incoming ;	// nullは今回の衝突です
	std::size_t rawBytes{} ;													// 一時的な今回候補の全入力も既存の索引枠内に保ちます
	// 今回行を正規化せず先に検査し、重複した入力に並び順で優先権を与えません
	for( const auto &raw : fresh) {
		// 一つの完了集合が原バイト枠を超えた場合は、有効な前回行だけを維持します
		if( fresh.size() > index_capacity::RECORDS ||
		   raw.size() > index_capacity::TOTAL_RECORD_BYTES - rawBytes) {
			incoming.clear() ;
			result.heldRecords = fresh.size() ;
			break ;
		}

		rawBytes += raw.size() ;
		auto row = decodeAsusModelZipIndexRecord( raw) ;	// 元検査を再確認した一行です
		// 発行以降の確認を事前の実測にせず、元期限内の候補だけを扱います
		if( !row || row->checkedAtUtc > nowUtc || row->validUntilUtc <= cutoff) {
			++result.heldRecords ;
			continue ;
		}

		const auto id = row->recordId ;	// 所有候補を移しても比較に使える元IDです
		// 今回入力の同じIDを識別し、先行行の保存位置も得ます
		const auto [position, inserted] = incoming.try_emplace( id, std::move( *row)) ;
		// 二重の候補は両方とも保留し、そのIDの前回行へ影響させません
		if( !inserted) {
			result.heldRecords += position->second ? 2U : 1U ;
			position->second.reset() ;
		}
	}

	// 同じ原候補を決定的な順序で統合し、前回行の元バイトを優先して保持します
	for( auto &[id, incomingRow] : incoming) {
		// 入力の複数行で衝突を確認した候補は前回集合を変えません
		if( !incomingRow) {
			continue ;
		}

		const auto old	 = selected.find( id) ;	// 同じ一系列・一OS・一INFの前回行です
		auto	   trial = used ;				// 今回行が容量枠内に収まれば確定する試行値です
		// 前回と同じ作用に限り、新しい元観測と公式版で置き換えます
		if( old != selected.end()) {
			const auto &previous = old->second ;	// 変更前の完全な前回候補です
			// 完全な再読戻しは変更も保留も作りません
			if( incomingRow->originalBytes == previous.originalBytes) {
				continue ;
			}

			// 同時刻の別候補、原観測の再生、公式配布版の退行は前回候補を維持します
			if( !isNewerAsusModelZipRecord( *incomingRow, previous)) {
				++result.heldRecords ;
				continue ;
			}

			trial.rawBytes -= previous.originalBytes.size() ;
			trial.wireBytes -= quotedRow( previous.originalBytes).size() + 1U ;
			trial.publicIds -= previous.publicIdCount ;
		}

		// 新規又は更新の試行が枠内に収まらなければ前回候補の元内容を保持します
		if( (old == selected.end() && selected.size() == index_capacity::RECORDS) ||
		   !charge( trial, *incomingRow, quotedRow( incomingRow->originalBytes).size() + 1U)) {
			++result.heldRecords ;
			continue ;
		}

		selected.insert_or_assign( id, std::move( *incomingRow)) ;
		used = trial ;
	}

	result.records.reserve( selected.size()) ;
	// 選択された全元候補を同じID順で返し、署名上の表示件数を操作しません
	for( auto &entry : selected) {
		result.records.push_back( std::move( entry.second)) ;
	}

	return result ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ候補IDの既存行を今回の元証拠で更新できるかを比較します
 * @param[in] candidate 同じ用途で検証済みの今回行です
 * @param[in] previous 元時刻内の既存行です
 * @return 初回観測と内容検査が新しく、同形式の公式配布版が同じか新版、異形式なら公開日が後の場合trueです
 */
//------------------------------------------------------------------------------
bool isNewerAsusModelZipRecord( const AsusModelZipIndexRecord &candidate,
							   const AsusModelZipIndexRecord &previous) noexcept
{
	const auto &currentVersion	= candidate.releaseVersion ;	// 今回の公式パッケージ版です
	const auto &previousVersion = previous.releaseVersion ;		// 元行の公式パッケージ版です
	const bool	canReplaceVersion =
		// 異なる形式の数値は直接比較せず、公式の公開日を使います
		currentVersion.calendar == previousVersion.calendar
			? currentVersion.order >= previousVersion.order
			: candidate.acquisition.release.releaseDate > previous.acquisition.release.releaseDate ;
	return candidate.recordId == previous.recordId &&
		   candidate.firstObservedAtUtc > previous.firstObservedAtUtc &&
		   candidate.checkedAtUtc > previous.checkedAtUtc && canReplaceVersion ;
}

//------------------------------------------------------------------------------
/**
 * @brief 統合済みの候補列を専用GZipの展開本文へ格納します
 * @param[in] generation 同じ親マニフェストと結ぶ公開世代です
 * @param[in] merged 同じ公開準備で作成した未署名候補集合です
 * @return 完全な有限展開本文、または空集合・不正世代・容量超過で空です
 * @note 元行を正規化せず、署名は発行しません
 */
//------------------------------------------------------------------------------
std::optional<std::string> encodeAsusModelZipIndex( const std::uint64_t				   generation,
												   const AsusModelZipIndexMergeResult &merged)
{
	// 空索引や不定の世代を署名準備に渡しません
	if( generation == 0U || merged.records.empty() ||
	   merged.records.size() > index_capacity::RECORDS) {
		return std::nullopt ;
	}

	std::string output = R"({"schema":")" ;	// 元行を載せる専用の展開本文です
	output.append( BODY_SCHEMA) ;
	output.append( R"(","generation":)") ;
	output.append( std::to_string( generation)) ;
	output.append( R"(,"records":[)") ;
	RowCapacity		 used ;		// 追記する前に元バイトとIDを数えます
	std::string_view previous ;	// 直前のIDを借用し、重複又は未整列を拒否します
	// 認証時に読んだ元行の全バイトを、ID順の一つのJSON文字列として保ちます
	for( const auto &row : merged.records) {
		const auto quoted = quotedRow( row.originalBytes) ;	// 元行を変更しない外側表現です
		// 並びと容量に矛盾する場合は途中までの本文を返しません
		if( row.recordId <= previous || !charge( used, row, quoted.size() + 1U)) {
			return std::nullopt ;
		}

		// 最初の行以降にだけ配列の区切りを入れます
		if( !previous.empty()) {
			output.push_back( ',') ;
		}

		output.append( quoted) ;
		previous = row.recordId ;
	}

	output.append( "]}") ;
	return output ;
}

} // namespace drivercrate
