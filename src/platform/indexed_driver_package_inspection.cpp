//------------------------------------------------------------------------------
/**
 * @file indexed_driver_package_inspection.cpp
 * @brief 索引hintから通常共通検査への非導入結合を実装する
 * @version 01.11.00
 * @date 2026/10/05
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/05  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/11/03  共通公式packageの手動索引と選択内容検査を接続
 * Ver.01.02.00 Shunji Ogawa  2026/11/03  有界large archiveと共有内容保持・標準serviceを接続
 * Ver.01.03.00 Shunji Ogawa  2026/11/03  署名原範囲の非実行resource内容を接続
 * Ver.01.03.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.03.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.04.00 Shunji Ogawa  2026/11/16  選択storageの原全作用・私有資格と通常導入経路を接続
 * Ver.01.05.00 Shunji Ogawa  2026/11/19  独自クラスの再検証を内容専用入口へ接続
 * Ver.01.06.00 Shunji Ogawa  2026/11/22  公式範囲の元署名と現在Windowsの全行を比較
 * Ver.01.07.00 Shunji Ogawa  2026/11/22  保持した元閉包の全ファイルとCATを再検査
 * Ver.01.07.01 Shunji Ogawa  2026/11/22  INFの媒体宣言を一意な元展開位置へ照合
 * Ver.01.08.00 Shunji Ogawa  2026/11/29  機種別の元ZIPとINF・CAT・署名者・Modelsを照合
 * Ver.01.09.00 Shunji Ogawa  2026/11/30  機種別の元選択を署名付き内包SFXの検査へ結ぶ
 * Ver.01.10.00 Shunji Ogawa  2026/12/03  公式Catalog v3音声子の元CAB・Models・選択作用を照合
 * Ver.01.11.00 Shunji Ogawa  2026/12/04  Store関連付けの公式レコードと元INF・CATを照合
 * </pre>
 *
 * @note File検査は既存共通層へ委譲する。全体失敗時は部分閉包を保持せず、外部取得・
 *       installer実行・staging・Windows設定変更は行わない
 */
//------------------------------------------------------------------------------

#include "indexed_driver_package_inspection.h"
#include "platform/client_min_build_scope.h"
#include "core/pending_reference_version.h"
#include "platform/official_file_verifier.h"
#include "platform/official_resource_content.h"
#include "platform/official_download_workspace.h"
#include "platform/signed_index_codec_internal.h"
#include "platform/signed_index_asus_model_zip_record.h"
#include "platform/signed_index_candidate_binding.h"

#include <Windows.h>
#include <objbase.h>
#include <algorithm>
#include <array>

#include <new>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace drivercrate {
namespace {

constexpr std::uint64_t MAXIMUM_ARCHIVE_BYTES =
	2ULL * 1024ULL * 1024ULL * 1024ULL ;	// 通常共通層と同じ入力上限

//------------------------------------------------------------------------------
/**
 * @brief 小文字64桁の非秘密hash参照だけを受理する
 * @param[in] value 索引・record・archiveの識別hash
 * @return 全桁がASCII小文字hexならtrue
 */
//------------------------------------------------------------------------------
bool isLowerHash( const std::wstring_view value) noexcept
{
	// 短縮・欠損hashを完全なidentityとして使わない
	if( value.size() != 64U) {
		return false ;
	}

	// 文字列を正規化して別の索引参照を作らない
	for( const wchar_t character : value) {
		// ASCII hex以外をschemaへ混入させない
		if( !((character >= L'0' && character <= L'9') ||
			 (character >= L'a' && character <= L'f'))) {
			return false ;
		}
	}

	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief 内部入力へnetwork・device path・ADSを混入させない
 * @param[in] path 既存workspaceが所有するlocal drive上の絶対path
 * @return Drive絶対構文と有限長を満たす場合true
 * @note 保護store所有権の検証は呼出し側の既存取得／copy層が担当する
 */
//------------------------------------------------------------------------------
bool isLocalInputPath( const std::wstring_view path) noexcept
{
	return path.size() >= 4U && path.size() <= 32767U && path[1] == L':' && path[2] == L'\\' &&
		   ((path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z')) &&
		   path.find( L':', 2U) == std::wstring_view::npos &&
		   path.find( L'\0') == std::wstring_view::npos ;
}

//------------------------------------------------------------------------------
/**
 * @brief 全体失敗時の部分閉包を破棄し、入力結合の到達事実だけを残す
 * @param[in,out] result 所有する通常検査結果を失う出力
 * @param[in] state 失敗・取消しの終端段階
 * @param[in] error 0ではない元HRESULT
 * @return 入力の元HRESULT
 */
//------------------------------------------------------------------------------
NativeError fail( IndexedDriverPackageInspection &result, const IndexedDriverInspectionState state,
				 const NativeError error)
{
	result.inspection = {} ;
	result.state	  = state ;
	result.error	  = error ;
	return error ;
}

//------------------------------------------------------------------------------
/**
 * @brief 固定32byteハッシュをWindowsファイル検査の小文字hexへ変換します
 * @param[in] digest 元SHA-256です
 * @return 全64桁の元値です
 */
//------------------------------------------------------------------------------
std::wstring scopedHashText( const IndexManifestSha256 &digest)
{
	constexpr std::wstring_view digits = L"0123456789abcdef" ;	// 4bitから一桁の小文字hexへの対応表
	std::wstring				value ;							// 元バイト順のハッシュ文字列
	value.reserve( 64U) ;
	// 元の32バイトを順に上位・下位の二桁へ変換する
	for( const auto byte : digest) {
		value.push_back( digits[byte >> 4U]) ;
		value.push_back( digits[byte & 15U]) ;
	}

	return value ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元Models全節の順序、ダイジェストと元Hardware欄の位置を比較します
 * @param[in] expected 元証拠で固定した節と位置です
 * @param[in] actual 同元INFからWindowsが選択した節と位置です
 * @return 全節と全一致行が同じ場合trueです
 * @note 実行中Windowsの観測と比較する場合も元節の比較を省略しません
 */
//------------------------------------------------------------------------------
bool sameScopedModels( const OfficialInfScopedModelsEvidence &expected,
					  const OfficialInfScopedModelsEvidence &actual)
{
	return expected.infSha256 == actual.infSha256 &&
		   std::ranges::equal(
			   expected.sections, actual.sections, []( const auto &left, const auto &right) {
				   return left.modelSection == right.modelSection &&
						  left.modelRows == right.modelRows && left.idFields == right.idFields &&
						  left.orderedRowsSha256 == right.orderedRowsSha256 &&
						  std::ranges::equal( left.matches, right.matches,
											 []( const auto &first, const auto &second) {
												 return first.modelRow == second.modelRow &&
														first.hardwareId == second.hardwareId &&
														first.installBase == second.installBase ;
											 }) ;
			   }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 原証拠の相対位置を既存のWindows member表記に直します
 * @param[in] value 元codecが検証した配布内の相対位置です
 * @return Windows区切り文字を使う相対位置です
 */
//------------------------------------------------------------------------------
std::wstring scopedMemberPath( const std::string_view value)
{
	std::wstring path( value.begin(), value.end()) ;	// 区切りだけを変える元相対位置のコピー
	std::ranges::replace( path, L'/', L'\\') ;
	return path ;
}

//------------------------------------------------------------------------------
/**
 * @brief INFの媒体宣言をWindowsの比較規則で同じ閉包の元エントリへ解決する
 * @param[in] entries 検査した元ファイルの相対位置とハッシュ。戻り値の使用中は変更しない
 * @param[in] path INFが指定した閉包内の全相対位置
 * @return 一意に一致した元エントリの借用ポインター。欠落・曖昧・範囲外ではnullptr
 * @note 元エントリの表記を保持し、索引の署名済み相対位置を正規化しない
 */
//------------------------------------------------------------------------------
[[nodiscard]] const OfficialZipEntry *findScopedArchiveMember(
	const std::span<const OfficialZipEntry> entries, const std::wstring_view path) noexcept
{
	// 空の名前やWindowsの有限パス長を超える宣言を照合しない
	if( path.empty() || path.size() > 32767U) {
		return nullptr ;
	}

	const int length = static_cast<int>( path.size()) ;	// Windowsのordinal比較に渡す文字数
	const OfficialZipEntry *match{} ;					// 一致した唯一の元エントリを借用
	// 不一致の媒体を飛ばし、大小文字を区別しない全位置の一致が一つだけ存在するか検査する
	for( const auto &entry : entries) {
		// 別位置のファイルを同名候補へ加えず、明示長で比較して途中の終端を採用しない
		if( entry.relativePath.size() != path.size() ||
		   CompareStringOrdinal( entry.relativePath.data(), length, path.data(), length, TRUE) !=
			   CSTR_EQUAL) {
			continue ;
		}

		// 大小文字違いを含む複数一致を任意の先頭へ縮約しない
		if( match != nullptr) {
			return nullptr ;
		}

		match = &entry ;
	}

	return match ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ原証拠が指す選択基本INFと保持閉包の元用途を照合します
 * @param[in] session 同じ配布物を所有するworker scanです
 * @param[in] hint 取得時に固定した配布物と選択INFです
 * @param[in] proof 同じ署名レコードから得た配布と全Modelsの元証拠です
 * @param[in] content 基本INFと全必須INFを保持する元内容検査です
 * @return 同じ配布物、保護閉包、基本INFと同じ元範囲の場合0です
 * @note 元ファイルの実バイトとCATは呼出し側が別に検査します
 */
//------------------------------------------------------------------------------
NativeError matchIndexedScopedContent(
	const ScanSessionId session, const IndexedDriverArchiveHint &hint,
	const signed_index_detail::CollectorScopedModelsEvidence &proof,
	const CollectorDriverPackageContent						 &content)
{
	// 元内容の失敗を索引の不一致として上書きしない
	if( content.error != 0) {
		return content.error ;
	}

	// 取得時のsessionと元CABの同一性、単一の公式Models範囲を求める
	if( session == 0U || content.scanSessionId != session || hint.selectedInfs.size() != 1U ||
	   hint.archiveBytes != proof.archiveBytes ||
	   hint.archiveSha256 != scopedHashText( proof.archiveSha256) ||
	   content.archiveBytes != hint.archiveBytes || content.archiveSha256 != hint.archiveSha256 ||
	   content.infs.size() != 1U || !proof.models.platform || proof.models.sections.empty()) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	const auto &inf		 = content.infs.front() ;		// 元CABから検査した基本INFの内容
	const auto &selector = hint.selectedInfs.front() ;	// 取得時に指定した唯一の相対位置
	// 内容と作用参照の失敗を後段の拒否で隠さない
	if( inf.error != 0 || inf.effectInventoryError != 0) {
		return inf.error != 0 ? inf.error : inf.effectInventoryError ;
	}

	// 同じ保護領域にある元INFと全必須INFの参照を閉包として要求する
	if( inf.scanSessionId != session || inf.state != CommonInfInspectionState::VERIFIED ||
	   !inf.workspace || inf.workspace->protectionMode() != OfficialWorkspaceMode::ADMINISTRATOR ||
	   inf.infRelativePath != selector.infIdentity ||
	   inf.infRelativePath != scopedMemberPath( proof.infIdentity) ||
	   inf.nestedArchivePath != selector.nestedArchive ||
	   inf.nestedArchivePath != scopedMemberPath( proof.nestedArchiveIdentity) ||
	   inf.closure.packages.size() != 1U || inf.closure.entries.empty() ||
	   inf.effects.size() != inf.requiredInfPackages.size() + 1U ||
	   !std::ranges::all_of( inf.effects, []( const auto &effect) {
		   return effect.referenceCoverage == MaintenanceInfReferenceCoverage::COMPLETE ;
	   })) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	const auto		  &package = inf.closure.packages.front() ;	// 検査済みの基本INF構造
	// 元索引のクラスをWindows APIへ渡すための文字列
	const std::wstring expectedClass( proof.classGuid.begin(), proof.classGuid.end()) ;
	// INFの媒体宣言に一意に対応する閉包内の元CAT
	const auto *catalog = findScopedArchiveMember( inf.closure.entries, package.catalogRelativePath) ;
	// INFの宣言に対応する元CATを署名索引の正確な相対位置とハッシュへ結ぶ
	if( package.role != DriverPlanRole::BASE_DRIVER ||
	   package.inspectionPurpose != OfficialInfInspectionPurpose::COLLECTOR_CONTENT ||
	   package.infRelativePath != inf.infRelativePath || catalog == nullptr ||
	   catalog->relativePath != scopedMemberPath( proof.catalogIdentity) ||
	   catalog->sha256 != scopedHashText( proof.catalogSha256) ||
	   CompareStringOrdinal( package.classGuid.c_str(), -1, expectedClass.c_str(), -1, TRUE) !=
		   CSTR_EQUAL ||
	   !package.scopedModels || package.scopedModels->platform != proof.models.platform ||
	   !sameScopedModels( proof.models, *package.scopedModels)) {
		return static_cast<NativeError>( E_ACCESSDENIED) ;
	}

	return 0 ;
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 索引hintと固定済み入力の有限identityだけを非I/Oで照合する
 * @param[in] activeScanSessionId 現在の0ではないworker scan session
 * @param[in] hint 呼出し側が選択した期待値。全hashは小文字64桁
 * @param[in] input 既存保護copyまたは共通取得層が固定したarchive
 * @param[in] format ZIP、CABINETまたは非実行SEVEN_ZIP_SFX。実行形式の推測は行わない
 * @return Session・hash・size・local path構文・形式が一致する場合true
 * @note 実byte、索引本文・署名、公式取得根拠や許可の検査を代替しない
 */
//------------------------------------------------------------------------------
bool matchesIndexedDriverArchiveHint( const ScanSessionId			   activeScanSessionId,
									 const IndexedDriverArchiveHint	  &hint,
									 const DriverArchiveInput		  &input,
									 const OfficialDriverArchiveFormat format) noexcept
{
	const bool resource =
		// 元形式の閉じた選択
		format == OfficialDriverArchiveFormat::PE_RESOURCE_CONTAINER ;
	const bool planBound =
		resource
			? hint.resourceContent && input.resourceContent &&
				  *hint.resourceContent == *input.resourceContent &&
				  validOfficialResourceContentPlan( *hint.resourceContent) &&
				  hint.resourceContent->rootBytes == hint.archiveBytes &&
				  hint.resourceContent->rootSha256 == hint.archiveSha256 &&
				  hint.selectedInfs.size() == 1U && hint.selectedInfs[0].nestedArchive.empty() &&
				  hint.selectedInfs[0].infIdentity == hint.resourceContent->selectedInf
			: !hint.resourceContent && !input.resourceContent ;	// 別形式への計画流用を拒否
	return planBound && activeScanSessionId != 0 && input.scanSessionId == activeScanSessionId &&
		   hint.selectedInfs.size() <= 128U &&
		   std::ranges::all_of(
			   hint.selectedInfs,
			   []( const auto &selector) {
				   return isSafeOfficialArchiveMember( selector.infIdentity, L'\\') &&
						  (selector.nestedArchive.empty() ||
						   isSafeOfficialArchiveMember( selector.nestedArchive, L'\\')) ;
			   }) &&
		   hint.archiveBytes > 0 && hint.archiveBytes <= MAXIMUM_ARCHIVE_BYTES &&
		   input.byteCount == hint.archiveBytes && isLowerHash( hint.indexSha256) &&
		   isLowerHash( hint.recordSha256) && isLowerHash( hint.archiveSha256) &&
		   input.sha256 == hint.archiveSha256 && isLocalInputPath( input.inspectionPath) &&
		   (format == OfficialDriverArchiveFormat::ZIP ||
			format == OfficialDriverArchiveFormat::CABINET ||
			format == OfficialDriverArchiveFormat::SEVEN_ZIP_SFX ||
			format == OfficialDriverArchiveFormat::PE_RESOURCE_CONTAINER) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 索引の期待値と実fileを再照合し、通常の共通内容・署名検査へ接続する
 * @param[in] activeScanSessionId 現在のworker scan session
 * @param[in] hint 呼出し側が選択した元取得archiveの期待identity
 * @param[in] input 呼出し中に変更しない、既存の保護archive入力
 * @param[in] format ZIP、CABINETまたは非実行SEVEN_ZIP_SFX。未対応形式は拒否する
 * @param[in] asusModelZip 認証済み機種別ZIPの指定SFXを検査する場合だけtrueです
 * @param[out] result 全体完了時だけ通常検査結果を保持する。失敗時は段階・診断だけ
 * @param[in] cancellation 空またはworker内の非blocking取消し照会
 * @return 通常検査完了時0。それ以外は元HRESULT。0件内容合格も完了に含む
 * @pre Inputの保護workspaceは全呼出し中有効であり、入力はresultとaliasしない
 * @note Blockingする。通常policyを維持し、保守根拠・grant・Windows適合・導入へ昇格しない
 */
//------------------------------------------------------------------------------
static NativeError inspectIndexedDriverPackageImpl( const ScanSessionId activeScanSessionId,
												   const IndexedDriverArchiveHint	&hint,
												   const DriverArchiveInput			&input,
												   const OfficialDriverArchiveFormat format,
												   const bool						 asusModelZip,
												   IndexedDriverPackageInspection	&result,
												   const std::function<bool()>		&cancellation)
{
	result = {} ;
	// 不一致hintではfile I/Oや取消しcallbackを開始しない
	if( !matchesIndexedDriverArchiveHint( activeScanSessionId, hint, input, format)) {
		return fail( result, IndexedDriverInspectionState::INPUT_REJECTED,
					static_cast<NativeError>( E_INVALIDARG)) ;
	}

	try {
		// 事前取消しでは署名検査やfile I/Oを開始しない
		if( cancellation && cancellation()) {
			return fail( result, IndexedDriverInspectionState::CANCELLED,
						static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))) ;
		}

		const NativeError identityError = verifyOfficialFileMetadata(
			input.inspectionPath, {hint.archiveBytes, hint.archiveSha256}) ;	// 実byteの共通再照合
		// 呼出し側の文字列一致だけを実入力検査の成功としない
		if( identityError != 0) {
			return fail( result, IndexedDriverInspectionState::INPUT_REJECTED, identityError) ;
		}

		result.inputBound = true ;
		CommonDriverPackageInspection inspection ;			// 通常の全体・個別結果を一時所有する
		NativeError					  inspectionError{} ;	// 選択集合の最初の全体拒否を保持します
		// 元selectorのない従来hintだけは全INFを検査します
		if( hint.selectedInfs.empty()) {
			inspectionError = inspectCommonDriverPackage( input, format, inspection, cancellation) ;
		} else {
			std::vector<std::pair<std::wstring_view, std::wstring_view>>
				selected ;	// 元署名recordの集合だけです
			selected.reserve( hint.selectedInfs.size()) ;
			// arbitrary UI/pathではなく同じhintへ結ばれた元選択だけを渡します
			for( const auto &selector : hint.selectedInfs) {
				selected.emplace_back( selector.nestedArchive, selector.infIdentity) ;
			}

			inspectionError =
				asusModelZip
					? inspectAsusModelZipDriverPackages( input, selected, inspection, cancellation)
					: inspectSelectedDeviceDriverPackages( input, format, selected, inspection,
														  cancellation) ;
		}

		// 全体失敗では一部の内容合格を外へ持ち出さない
		if( inspectionError != 0) {
			return fail( result,
						inspectionError ==
								static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))
							? IndexedDriverInspectionState::CANCELLED
							: IndexedDriverInspectionState::INSPECTION_FAILED,
						inspectionError) ;
		}

		// 合格閉包は同一通常policyで直前再検査する。個別拒否は保持する
		for( const CommonInfInspection &inf : inspection.infs) {
			// 拒否済みINFを成功扱いで再検査へ渡さない
			if( inf.state != CommonInfInspectionState::VERIFIED) {
				continue ;
			}

			// 各署名API前の取消しも全体結果へ反映する
			if( cancellation && cancellation()) {
				return fail( result, IndexedDriverInspectionState::CANCELLED,
							static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))) ;
			}

			const NativeError error =
				// 元用途と署名を再確認する
				reverifyCommonDriverInfContent( inf) ;
			// 参照や署名の変更は検査結果全体を失効させる
			if( error != 0) {
				return fail( result, IndexedDriverInspectionState::INSPECTION_FAILED, error) ;
			}
		}

		// 最後の同期検査中に届いた取消しを取りこぼさない
		if( cancellation && cancellation()) {
			return fail( result, IndexedDriverInspectionState::CANCELLED,
						static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))) ;
		}

		const NativeError finalError = verifyOfficialFileMetadata(
			input.inspectionPath, {hint.archiveBytes, hint.archiveSha256}) ;	// 公開直前の原入力照合
		// 再検査の間に原入力が変わった場合は部分結果を破棄する
		if( finalError != 0) {
			return fail( result, IndexedDriverInspectionState::INSPECTION_FAILED, finalError) ;
		}

		result.inspection = std::move( inspection) ;
		result.state	  = IndexedDriverInspectionState::INSPECTION_COMPLETED ;
		return 0 ;
	} catch( const std::bad_alloc &) {
		return fail( result, IndexedDriverInspectionState::INSPECTION_FAILED,
					static_cast<NativeError>( E_OUTOFMEMORY)) ;
	} catch( const std::length_error &) {
		return fail( result, IndexedDriverInspectionState::INSPECTION_FAILED,
					static_cast<NativeError>( E_INVALIDARG)) ;
	} catch( ...) {
		// 外部callback例外をworker外へ漏らさず、部分結果も残さない
		return fail( result, IndexedDriverInspectionState::INSPECTION_FAILED,
					static_cast<NativeError>( E_UNEXPECTED)) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ索引に照合した実ファイルと元選択を通常の共通内容検査へ渡します
 * @param[in] activeScanSessionId 現在の0ではないworker scan sessionです
 * @param[in] hint 元取得ファイルと選択INFの期待値です
 * @param[in] input 呼出し中生存する保護入力です。出力とは別の値です
 * @param[in] format 元配布から確定した非実行の容器形式です
 * @param[out] result 全体完了時だけ通常検査結果を保持します。失敗時は段階と診断を返します
 * @param[in] cancellation 空又は同workerの協調取消しです
 * @return 通常検査完了時0、入力・検査・停止の失敗時は元HRESULTです
 * @note Blockingする内容検査です。適合性・取得・導入権限は返しません
 */
//------------------------------------------------------------------------------
NativeError inspectIndexedDriverPackage( const ScanSessionId				  activeScanSessionId,
										const IndexedDriverArchiveHint	 &hint,
										const DriverArchiveInput		 &input,
										const OfficialDriverArchiveFormat format,
										IndexedDriverPackageInspection	 &result,
										const std::function<bool()>		 &cancellation)
{
	return inspectIndexedDriverPackageImpl( activeScanSessionId, hint, input, format, false, result,
										   cancellation) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 保護ZIPが同じ機種別行の内容であることを通常のWindows検査へ通します
 * @param[in] activeScanSessionId ZIPと元行を選んだスキャンです
 * @param[in] manifestSha256 認証済みの元マニフェストの小文字SHA-256です
 * @param[in] row 呼出し側が元索引の署名・行・時刻条件を確認した一行です
 * @param[in] input 同workerがこの呼出し中保持する保護ZIPで、出力とは別の値です
 * @param[out] content 全確認が成立したときだけ一つの保護閉包を所有します
 * @param[in] cancellation 空または同workerの協調取消しです
 * @return 一致は0、入力・内容の不一致や各Windows APIの失敗は元HRESULTです
 * @note INFを実行せず、適合性や導入許可を返しません
 */
//------------------------------------------------------------------------------
NativeError inspectIndexedAsusModelZip( const ScanSessionId			  activeScanSessionId,
									   const std::wstring_view		  manifestSha256,
									   const AsusModelZipIndexRecord &row,
									   const DriverArchiveInput		 &input,
									   CommonInfInspection			 &content,
									   const std::function<bool()>	 &cancellation)
{
	try {
		content					= {} ;
		const auto &expected	= row.acquisition ;	// 認証済みの元行が指定した配布物と内容です
		const auto &deviceMatch = row.deviceMatch ;	// 同じINFで確認されたClassとDriverVerです
		constexpr NativeError mismatch =
			// 元内容との不一致です
			HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH) ;
		// 未照合または変更された保護入力から展開を始めません
		if( input.byteCount != expected.archiveBytes || input.sha256 != expected.release.sha256 ||
		   !isLowerHash( expected.infSha256) || !isLowerHash( expected.catalogSha256) ||
		   expected.models.empty() || expected.verifiedPublisher.empty()) {
			return mismatch ;
		}

		IndexedDriverArchiveHint hint ;	// 既存の検査へ同じ元署名、元行とZIPを渡します
		hint.indexSha256   = manifestSha256 ;
		hint.archiveBytes  = expected.archiveBytes ;
		hint.archiveSha256 = expected.release.sha256 ;
		const auto hashError =
			// 署名行の全バイトです
			computeBytesSha256( row.originalBytes, hint.recordSha256) ;
		// 行の全バイトを比較用の識別子にできない場合は検査しません
		if( hashError != 0U) {
			return hashError ;
		}

		IndexedDriverInfSelector selector{expected.nestedArchiveIdentity,
										  expected.infIdentity} ;	// 元相対位置です
		std::ranges::replace( selector.nestedArchive, L'/', L'\\') ;
		std::ranges::replace( selector.infIdentity, L'/', L'\\') ;
		hint.selectedInfs.push_back( selector) ;
		IndexedDriverPackageInspection indexed ;	// 元ZIPと通常の署名・閉包の個別結果です
		const auto					   inspected = inspectIndexedDriverPackageImpl(
			activeScanSessionId, hint, input, OfficialDriverArchiveFormat::ZIP, true, indexed,
			cancellation) ;	// 元ZIP一件だけを検査します
		// ZIP全体の拒否・取消しを個別内容へ取り違えません
		if( inspected != 0U) {
			return inspected ;
		}

		// 指定INF以外の成功や複数のrootを選択行の代用にしません
		if( indexed.inspection.infs.size() != 1U) {
			return mismatch ;
		}

		auto &inf = indexed.inspection.infs.front() ;	// 一件の通常検査結果です
		// 選んだINFの署名・参照閉包が有効でない場合は内容の元診断を返します
		if( inf.state != CommonInfInspectionState::VERIFIED || inf.error != 0U || !inf.workspace ||
		   inf.nestedArchivePath != selector.nestedArchive ||
		   inf.infRelativePath != selector.infIdentity || inf.closure.packages.size() != 1U) {
			return inf.error != 0U ? inf.error : mismatch ;
		}

		const auto	&package = inf.closure.packages.front() ;	// 署名と参照が成立した同じINFです
		std::wstring catalogPath =
			expected.catalogIdentity ;	// 元CATの相対位置をWindows形式で比較します
		std::ranges::replace( catalogPath, L'/', L'\\') ;
		// 公式ZIPの中に、同じ元配布に含まれる署名済みINFとCATがあることを確認します
		if( package.providerName != expected.provider ||
		   package.driverDate != deviceMatch.driverDate ||
		   package.driverVersion != deviceMatch.driverVersion ||
		   CompareStringOrdinal( package.catalogRelativePath.c_str(), -1, catalogPath.c_str(), -1,
								TRUE) != CSTR_EQUAL ||
		   std::ranges::count_if( inf.closure.entries, [&catalogPath, &expected]( const auto &entry) {
			   return entry.sha256 == expected.catalogSha256 &&
					  CompareStringOrdinal( entry.relativePath.c_str(), -1, catalogPath.c_str(), -1,
										   TRUE) == CSTR_EQUAL ;
		   }) != 1) {
			return mismatch ;
		}

		OfficialInfPublishedIdentity identity ;	// 元と同じWindows条件で読んだClassと全Modelsです
		const auto					 identityError = readOfficialInfPublishedIdentityForPlatform(
			  *inf.workspace, package, expected.modelsPlatform, expected.infSha256,
			  identity) ;	// 元INFの実SHA-256を再照合します
		// Windowsが元INFを照合できない場合は異なる観測から補完しません
		if( identityError != 0U) {
			return identityError ;
		}

		GUID observedClass{} ;	// 同じ実INFから読み取ったClassGUIDです
		// ID種別と節順の異なるModelsを同じ原証拠にしません
		if( FAILED( IIDFromString( identity.classGuid.c_str(), &observedClass)) ||
		   !IsEqualGUID( observedClass, deviceMatch.classGuid) ||
		   !std::ranges::equal( expected.models, identity.models,
							   []( const auto &original, const auto &actual) {
								   return original.modelSection == actual.modelSection &&
										  original.hardwareIds == actual.hardwareIds &&
										  original.compatibleIds == actual.compatibleIds ;
							   })) {
			return mismatch ;
		}

		// 同期INF読取り中の取消し後は署名者照合を始めません
		if( cancellation && cancellation()) {
			return HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		std::wstring publisher ;	// 同じ元CATのWindows署名者です
		// 通常のCAT署名ポリシーで署名者を読み直した結果です
		const auto	 publisherError =
			readWindowsInfPackagePublisher( *inf.workspace, package, publisher) ;
		// 署名者をINFのProvider表記で代用しません
		if( publisherError != 0U || publisher != expected.verifiedPublisher) {
			return publisherError != 0U ? publisherError : mismatch ;
		}

		// 署名者の読取り中に終了した検査の閉包は保持しません
		if( cancellation && cancellation()) {
			return HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		content = std::move( inf) ;
		return 0U ;
	} catch( const std::bad_alloc &) {
		return E_OUTOFMEMORY ;
	} catch( ...) {
		return E_UNEXPECTED ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 公式Catalog v3のSoftwareComponentを専用の内容検査へ渡せるか確認します
 * @param[in] record 認証済み索引をcodecで読んだ元レコードです
 * @return 公式Catalogの同一形式とクラスの場合trueです。媒体や作用は照合していません
 */
//------------------------------------------------------------------------------
bool mayInspectIndexedAudioComponent( const IndexDistributionRecord &record) noexcept
{
	const auto &identity =
		record.publishedIdentityEvidence ;	// 元署名のINFとSoftwareComponentクラスです
	constexpr std::string_view CLASS =
		"{5c4c3332-344d-483c-8739-259e934c9cc8}" ;	// WindowsのクラスIDです
	return record.recordSchemaVersion == 3U && record.catalogHardwareScope &&
		   record.driverKind.value == IndexDriverKind::NORMAL_DRIVER &&
		   record.acquisition.value == IndexAcquisitionKind::STANDARD_INF_ARCHIVE &&
		   record.acquisitionDescriptor &&
		   record.acquisitionDescriptor->state == IndexDescriptorState::KNOWN &&
		   record.acquisitionDescriptor->format == IndexPayloadFormat::CABINET &&
		   record.inspectionStage == IndexInspectionStage::CONTENT_INSPECTED &&
		   record.architecture.value == IndexArchitecture::X64 &&
		   (record.targetOs.value == IndexTargetOs::WINDOWS_10 ||
			record.targetOs.value == IndexTargetOs::WINDOWS_11) &&
		   identity.state == IndexEvidenceState::PUBLISHED &&
		   identity.kind == IndexIdentityEvidenceKind::INF &&
		   identity.nestedArchiveIdentity.empty() && identity.evidenceSha256 &&
		   std::ranges::equal( identity.classGuid, CLASS, []( char left, char right) {
			   return (left >= 'A' && left <= 'F' ? left + ('a' - 'A') : left) == right ;
		   }) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元公式レコードがStore関連付けの更新条件と利用者通知を持つか確認します
 * @param[in] record 同じ認証済み索引の元レコードです
 * @return Windows 11 25H2以降の完全対象と元INFに結ぶ通知がそろった場合trueです
 */
//------------------------------------------------------------------------------
bool mayInspectIndexedStoreComponent( const IndexDistributionRecord &record) noexcept
{
	// 通常の署名済み音声子候補と、Store作用を案内する元レコードを区別します
	if( !mayInspectIndexedAudioComponent( record) ||
	   record.targetOs.value != IndexTargetOs::WINDOWS_11) {
		return false ;
	}

	const auto scope = readClientMinimumBuildScope( record) ;	// 元の公式OS範囲です
	// 元Catalogの対象OSが正規に照合できない場合は、ビルド値だけで補完しません
	if( scope.state != ClientMinBuildState::VALID || scope.minimumBuild != 26200U) {
		return false ;
	}

	const auto &items = record.acquisitionDescriptor->prerequisites.items ;	// 元署名の確認条件です
	const auto &hash  = *record.publishedIdentityEvidence.evidenceSha256 ;	// 同じ元INFです
	return std::ranges::count_if( items, [&]( const auto &item) {
			   return item.kind == IndexPrerequisiteKind::USER_CONFIRMATION &&
					  item.description == INDEX_STORE_ASSOCIATION_CONFIRMATION &&
					  item.evidenceSha256 == hash &&
					  item.evidenceUrl == record.publishedIdentityEvidence.evidenceUrl ;
		   }) == 1 ;
}

namespace {
//------------------------------------------------------------------------------
/**
 * @brief 元署名行と同一かを保護されたCABの取得期待値で確認します
 * @param[in] session 同じ取得を所有するスキャンです
 * @param[in] hint 取得物と元選択に結ぶ期待値です
 * @param[in] input 元CABの取得結果です
 * @param[in] record 同じ公式v3元レコードです
 * @return 元行・同じ元CAB・唯一の元INFが一致する場合trueです
 */
//------------------------------------------------------------------------------
bool matchesAudioComponentInput( ScanSessionId session, const IndexedDriverArchiveHint &hint,
								const DriverArchiveInput	  &input,
								const IndexDistributionRecord &record)
{
	return mayInspectIndexedAudioComponent( record) &&
		   matchesIndexedDriverArchiveHint( session, hint, input,
										   OfficialDriverArchiveFormat::CABINET) &&
		   input.workspaceMode == OfficialWorkspaceMode::ADMINISTRATOR &&
		   hint.selectedInfs.size() == 1U && hint.selectedInfs.front().nestedArchive.empty() &&
		   hint.recordSha256 == scopedHashText( record.recordSha256) &&
		   record.packageEvidence.size.value == hint.archiveBytes &&
		   record.packageEvidence.calculatedHash.sha256 &&
		   hint.archiveSha256 == scopedHashText( *record.packageEvidence.calculatedHash.sha256) &&
		   hint.selectedInfs.front().infIdentity ==
			   scopedMemberPath( record.publishedIdentityEvidence.infIdentity) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ公式v3の完全INF、元対象と元サービス・共有作用を現在OSの元ファイルで照合します
 * @param[in] hint 同一CABと選択の取得期待値です
 * @param[in] record 元公式対象・発行元・全IDを持つ同じレコードです
 * @param[in] content 通常検査で取得した元署名と全参照ファイルを所有します
 * @param[in] archiveEntries 同じ元CABの全通常ファイル一覧です
 * @param[out] basic 検査した元基本導入節です。失敗時は呼出し側が破棄します
 * @param[out] effects 検査済みの元選択作用です。失敗時は呼出し側が破棄します
 * @param[in] cancellation 同期読取り中の取消し照会です
 * @return 全元バイト、公式Models対象と選択作用が一致する場合0、その他はHRESULTです
 */
//------------------------------------------------------------------------------
NativeError inspectAudioComponentEffects( const IndexedDriverArchiveHint		 &hint,
										 const IndexDistributionRecord		 &record,
										 const CommonDriverPackageInspection &content,
										 std::span<const OfficialZipEntry>	  archiveEntries,
										 std::wstring &basic, SelectedComponentInfEffects &effects,
										 const std::function<bool()> &cancellation)
{
	constexpr auto mismatch =
		// 元の一意な内容と異なる場合です
		static_cast<NativeError>( E_ACCESSDENIED) ;
	// 一件の同じ元CABだけを照合し、取得や解析が中断された結果を使いません
	if( content.infs.size() != 1U || content.error != 0U ||
	   content.inventoryFileCount != archiveEntries.size()) {
		return mismatch ;
	}

	const auto &inf = content.infs.front() ;	// 通常取得で保持した元INFと署名閉包です
	// 個別の元診断、閉包の不成立と追加INFを保持します
	if( inf.state != CommonInfInspectionState::VERIFIED || !inf.workspace || inf.error != 0U ||
	   inf.closure.packages.size() != 1U || !inf.requiredInfPackages.empty() ||
	   inf.closure.archiveDepth != 0U) {
		return inf.error != 0U ? inf.error : mismatch ;
	}

	const auto &package = inf.closure.packages.front() ;	// 元署名で確定した元SoftwareComponentです
	// 標準INFの参照を持つ元Componentだけを照合し、通常の単独Componentは既存経路に残します
	if( package.role != DriverPlanRole::DRIVER_COMPONENT || !package.unresolvedIncludeNeeds ||
	   package.inspectionPurpose != OfficialInfInspectionPurpose::STANDARD_DRIVER) {
		return HRESULT_FROM_WIN32( ERROR_NOT_SUPPORTED) ;
	}

	OfficialInfPublishedIdentity actual ;	// 保護INFの元クラス・ハッシュ・Models・型付きIDです
	auto						 error =
		// 元の読み取り診断です
		readOfficialInfPublishedIdentity( *inf.workspace, package, actual) ;
	// 署名行と同一の全公開IDを持つ元INF以外に選択を補完しません
	if( error != 0U || !matchesIndexPublishedInf( record, content, hint, inf, actual) ||
	   !record.version.value || !record.acquisitionDescriptor->publisher.value) {
		return error != 0U ? error : mismatch ;
	}

	// 署名行の元版を四要素の比較に渡します
	const std::wstring expectedVersion{record.version.value->begin(), record.version.value->end()} ;
	const auto version = parseFourPartDriverVersion( package.driverVersion) ;	// 検査した元INFの版です
	// 同じ元配布に書かれた版だけを取得済み候補へ引き継ぎます
	if( !version || version != parseFourPartDriverVersion( expectedVersion)) {
		return mismatch ;
	}

	const auto &expectedPublisher =
		*record.acquisitionDescriptor->publisher.value ;	// 元記述のUTF-8発行元です
	std::array<wchar_t, 256U> decodedPublisher{} ;			// 元記述の発行元をUTF-8のまま検査して比較します
	// 変換の長さを固定し、切詰めや不正な置換文字を許しません
	if( expectedPublisher.empty() || expectedPublisher.size() > decodedPublisher.size() * 4U) {
		return mismatch ;
	}

	// 元署名者と比較できる完全な変換文字数です
	const auto characters =
		MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, expectedPublisher.data(),
							static_cast<int>( expectedPublisher.size()), decodedPublisher.data(),
							static_cast<int>( decodedPublisher.size())) ;
	std::wstring publisher ;	// 検証した元CATの実署名者です
	error = readWindowsInfPackagePublisher( *inf.workspace, package, publisher) ;
	// 元記録が指定した署名者以外をハッシュ一致だけで認めません
	if( error != 0U || characters <= 0 ||
	   publisher !=
		   std::wstring_view{decodedPublisher.data(), static_cast<std::size_t>( characters)}) {
		return error != 0U ? error : mismatch ;
	}

	std::vector<std::wstring> hardwareIds ;	// 同じCatalogがこのModelsへ指定した主Hardware IDです
	// 現在機器の値を公式配布の選択条件に使いません
	for( const auto &id : record.catalogHardwareScope->hardwareIds) {
		hardwareIds.emplace_back( id.begin(), id.end()) ;
	}

	OfficialInfScopedModelsEvidence models ;	// 現在OSで元ハッシュから選んだ正式な全Models行です
	error = readOfficialInfScopedModels( *inf.workspace, inf.infRelativePath, actual.infSha256,
										nullptr, hardwareIds, models, cancellation) ;
	// 公式対象にない互換IDから元の基本節を決めません
	if( error != 0U || hardwareIds.empty()) {
		return error != 0U ? error : mismatch ;
	}

	const auto &section =
		record.publishedIdentityEvidence.modelSection ;	// 署名が指定した元Modelsです
	const std::wstring expectedSection{section.begin(),
									   // 署名済みModelsの元表記です
									   section.end()} ;
	const auto		   selected = std::ranges::find(
		models.sections, expectedSection,
		&OfficialInfScopedModelsSection::modelSection) ;	// 元表記と同じ現在OS節です
	// 署名された同じ節に公式の全主Hardware IDがあり、同じ元作用を選ぶ場合だけ保ちます
	if( selected == models.sections.end() || selected->matches.size() != hardwareIds.size() ||
	   !std::ranges::all_of( selected->matches, [&]( const auto &row) {
		   return row.installBase == selected->matches.front().installBase ;
	   })) {
		return mismatch ;
	}

	basic		  = selected->matches.front().installBase ;
	auto confined = package ;	// 全署名と未解決の標準INF参照を保持して元の基本節を選択します
	confined.selectedBasicSection = basic ;
	confined.selectedInstallSection.clear() ;
	return verifySelectedComponentInfEffects( *inf.workspace, inf.closure.entries, archiveEntries,
											 confined, effects) ;
}
} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 元公式レコードと保持したStore関連付けのINF・CATを再照合します
 * @param[in] session 同じ取得を所有するスキャンです
 * @param[in] hint 同じ取得、元CABと唯一の選択INFの期待値です
 * @param[in] record 同じ認証済みの公式レコードです
 * @param[in] content 非実行内容検査で保持した元閉包です
 * @return 全照合に成功した場合0、それ以外はHRESULTです
 */
//------------------------------------------------------------------------------
NativeError reverifyIndexedStoreComponent( ScanSessionId						   session,
										  const IndexedDriverArchiveHint	  &hint,
										  const IndexDistributionRecord		  &record,
										  const CollectorDriverPackageContent &content)
{
	// 元の取得、署名レコードと同じ一件の閉包以外には作用を認めません
	if( !mayInspectIndexedStoreComponent( record) || session == 0U ||
	   content.scanSessionId != session || content.error != 0U || content.infs.size() != 1U ||
	   content.archiveSha256 != hint.archiveSha256 || content.archiveBytes != hint.archiveBytes ||
	   hint.selectedInfs.size() != 1U || !hint.selectedInfs.front().nestedArchive.empty() ||
	   hint.recordSha256 != scopedHashText( record.recordSha256)) {
		return E_ACCESSDENIED ;
	}

	const auto &inf = content.infs.front() ;	// 元の保護された選択INFとCATです
	// 通常の成功種別へ補完せず、検査済みの無媒体閉包だけを使います
	if( inf.state != CommonInfInspectionState::STORE_ASSOCIATION_VERIFIED || inf.error != 0U ||
	   !inf.workspace || inf.workspace->protectionMode() != OfficialWorkspaceMode::ADMINISTRATOR ||
	   inf.scanSessionId != session ||
	   inf.infRelativePath != hint.selectedInfs.front().infIdentity ||
	   !inf.nestedArchivePath.empty() || inf.closure.archiveDepth != 0U ||
	   inf.closure.packages.size() != 1U || inf.closure.entries.size() != 2U ||
	   !inf.requiredInfPackages.empty()) {
		return E_ACCESSDENIED ;
	}

	const auto &package = inf.closure.packages.front() ;	// 元CATの所属を確認した子の内容です
	// 同じ選択に付随するINFや媒体を追加しません
	if( !package.filelessStoreAssociation || package.role != DriverPlanRole::DRIVER_COMPONENT ||
	   !package.sourceFiles.empty() || !package.unresolvedCopyInfPaths.empty() ||
	   package.infRelativePath != inf.infRelativePath ||
	   !findScopedArchiveMember( inf.closure.entries, package.catalogRelativePath)) {
		return E_ACCESSDENIED ;
	}

	// 閉包に含まれる二件を最初の失敗まで同じ元バイトに再照合します
	for( const auto &entry : inf.closure.entries) {
		// 元INFとCATのそれぞれを保護領域で元サイズ・全ハッシュに照合します
		const auto error = verifyOfficialFileMetadata( inf.workspace->path( entry.relativePath),
													  {entry.uncompressedSize, entry.sha256}) ;
		// 不一致の閉包から別の署名元を探しません
		if( error != 0U) {
			return error ;
		}
	}

	OfficialInfPublishedIdentity actual ;												// 同じ現OS向け元INFの完全Modelsです
	auto error = readOfficialInfPublishedIdentity( *inf.workspace, package, actual) ;	// 読取診断です
	// 元署名のクラスやModelsを読み直せなければ、互換候補を作りません
	if( error != 0U) {
		return error ;
	}

	CommonDriverPackageInspection archive ;	// 共通の公開identity比較に渡す外側の原証拠です
	archive.archiveSha256 = content.archiveSha256 ;
	archive.archiveBytes  = content.archiveBytes ;
	CommonInfInspection member ;	// 共通比較が参照する元選択位置だけです
	member.infRelativePath = inf.infRelativePath ;
	const auto &version	   = record.version.value ;	// 元レコードの候補版です
	// 元の公式Models全集合、INFハッシュと版を現バイトから照合します
	if( !matchesIndexPublishedInf( record, archive, hint, member, actual) || !version ||
	   parseFourPartDriverVersion( package.driverVersion) !=
		   parseFourPartDriverVersion( std::wstring{version->begin(), version->end()})) {
		return E_ACCESSDENIED ;
	}

	std::wstring publisher ;	// 署名ポリシーで確認した元CATの発行者です
	error				 = readWindowsInfPackagePublisher( *inf.workspace, package, publisher) ;
	const auto &expected = record.acquisitionDescriptor->publisher.value ;	// 元署名の期待値です
	// CATの信頼とメンバー所属を確認した発行者だけを元記述と照合します
	if( error != 0U || !expected || expected->empty() || expected->size() > 1024U) {
		return error != 0U ? error : E_ACCESSDENIED ;
	}

	std::array<wchar_t, 1024U> decoded{} ;	// 切詰めずに比較する元発行者です
	// 元署名にある発行者のUTF-8を置換なしでWindows文字列に変換します
	const auto length = MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, expected->data(),
											static_cast<int>( expected->size()), decoded.data(),
											static_cast<int>( decoded.size())) ;
	return length > 0 &&
				   publisher == std::wstring_view{decoded.data(), static_cast<std::size_t>( length)}
			   ? 0U
			   : E_ACCESSDENIED ;
}

//------------------------------------------------------------------------------
/**
 * @brief 元公式CABからStore関連付けを持つ元INFとCATだけを検査して保持します
 * @param[in] session 同じ取得を所有するスキャンです
 * @param[in] hint 元署名と取得に結ぶ元CABと唯一の選択INFです
 * @param[in] input 元取得を保持した管理者保護領域です
 * @param[in] record 同じ認証済みの公式レコードです
 * @param[out] content 全照合に成功した元閉包です。失敗時は空です
 * @param[in] cancellation 協調取消しを照会します
 * @return 元閉包を保持した場合0、それ以外はHRESULTです
 */
//------------------------------------------------------------------------------
NativeError inspectIndexedStoreComponent( ScanSessionId					 session,
										 const IndexedDriverArchiveHint &hint,
										 const DriverArchiveInput		&input,
										 const IndexDistributionRecord	&record,
										 CollectorDriverPackageContent	&content,
										 const std::function<bool()>	&cancellation)
{
	content = {} ;
	// 原レコード、元CABと唯一の選択INFが同時に成立したときだけ展開します
	if( !mayInspectIndexedStoreComponent( record) ||
	   !matchesAudioComponentInput( session, hint, input, record)) {
		return E_ACCESSDENIED ;
	}

	try {
		const std::array			  selected{std::pair<std::wstring_view, std::wstring_view>{
			 {}, hint.selectedInfs.front().infIdentity}} ;	// 元のCAB内の選択位置です
		CollectorDriverPackageContent inspected ;			// すべて成立するまで保持する非実行閉包です
		// 元CABの構造、INFとCATの検査診断を受け取ります
		auto						  error = inspectCollectorDriverPackageContent(
			 input, OfficialDriverArchiveFormat::CABINET, selected, inspected, cancellation) ;
		// 抽出で元閉包が成立した場合だけ、現OS向け元署名行との一致を確認します
		if( error == 0U) {
			error = reverifyIndexedStoreComponent( session, hint, record, inspected) ;
		}

		// 検査失敗と終了済みの取得は候補内容へ渡しません
		if( error != 0U || (cancellation && cancellation())) {
			return error != 0U ? error : HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		content = std::move( inspected) ;
		return 0U ;
	} catch( const std::bad_alloc &) {
		return E_OUTOFMEMORY ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 通常検査した署名閉包を同じ署名行の元CAB・全一覧・作用へ照合します
 * @param[in] session 同取得を所有するスキャンです
 * @param[in] hint 元行と同一の取得物・選択INFの証拠です
 * @param[in] input 同じCABを固定した管理者保護領域の取得結果です
 * @param[in] record 同一の認証済みv3元レコードです
 * @param[in] content 通常検査で同じ元CABから保持した一件の署名閉包です
 * @param[out] result 元一覧と作用を所有する結果です。失敗時は空です
 * @param[in] cancellation 同workerの協調取消しです
 * @return 元内容と作用が一致して0、その他は元HRESULTです
 * @pre 呼出し側が元索引・許可・実取得sealと期限を検証します
 * @note 元配布の読取りだけを行い、Windowsの端末適合も導入許可も発行しません
 */
//------------------------------------------------------------------------------
NativeError inspectIndexedAudioComponent(
	ScanSessionId session, const IndexedDriverArchiveHint &hint, const DriverArchiveInput &input,
	const IndexDistributionRecord &record, const CommonDriverPackageInspection &content,
	IndexedAudioComponentInspection &result, const std::function<bool()> &cancellation)
{
	result = {} ;
	try {
		// 元署名行、元閉包、元アーカイブは同じスキャンに属する場合だけ検査します
		if( !matchesAudioComponentInput( session, hint, input, record) ||
		   content.scanSessionId != session) {
			return E_ACCESSDENIED ;
		}

		// 検査開始前の取消しで内容を保持しません
		if( cancellation && cancellation()) {
			return HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		constexpr auto format = OfficialDriverArchiveFormat::CABINET ;	// 公式行が指定した元形式です
		constexpr OfficialDriverClosurePolicy POLICY{
			{}, {2ULL << 30U, 512ULL << 20U, 3ULL << 30U, 4096U}, {}, 1U, 4096U, 3ULL << 30U, 200U,
			0U} ;									// 選択元CABの非実行検査と同様に有界な全一覧を読みます
		IndexedAudioComponentInspection made ;		// 終端まで成立するまで保持する仮の検査結果です
		OfficialDriverArchiveInventory	inventory ;	// 選択しなかったファイルも含む元CABの全一覧です
		auto error = inspectDriverArchiveInventory( {&input, format, {}}, POLICY,
												   inventory) ;	// 元一覧の診断です
		// 全一覧と通常取得が保持した署名閉包から同じ選択作用を照合します
		if( error == 0U) {
			error = inspectAudioComponentEffects( hint, record, content, inventory.entries,
												 made.basicSection, made.effects, cancellation) ;
		}

		// 検査の最終照合で内容失敗や取消しを正常結果に変えません
		if( error != 0U || (cancellation && cancellation())) {
			return error != 0U ? error : HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		error = verifyOfficialFileMetadata( input.inspectionPath,
										   {hint.archiveBytes, hint.archiveSha256}) ;
		// 元CAB再照合の途中に届いた取消しも結果の保持前に確認します
		if( error != 0U || (cancellation && cancellation())) {
			return error != 0U ? error : HRESULT_FROM_WIN32( ERROR_CANCELLED) ;
		}

		made.archiveEntries = std::move( inventory.entries) ;
		made.recordSha256	= hint.recordSha256 ;
		made.indexSha256	= hint.indexSha256 ;
		result				= std::move( made) ;
		return 0U ;
	} catch( const std::bad_alloc &) {
		return E_OUTOFMEMORY ;
	} catch( ...) {
		return E_UNEXPECTED ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 保持した音声子の元行と全作用を同一CABと保護済み元ファイルへ再照合します
 * @param[in] session 同取得を所有するスキャンです
 * @param[in] hint 元行と同じ取得物の期待値です
 * @param[in] input 元の保護CABです
 * @param[in] record 認証済みの同じ元レコードです
 * @param[in] content 通常検査で保持した同じ元CABの署名閉包です
 * @param[in] result 同じ選択から得た保持中の元検査結果です
 * @return 元byte、全閉包、署名と作用が一致する場合0、その他は元HRESULTです
 * @pre 呼出し側が元取得の所有・許可・期限を検証します
 */
//------------------------------------------------------------------------------
NativeError reverifyIndexedAudioComponent( ScanSessionId							 session,
										  const IndexedDriverArchiveHint		&hint,
										  const DriverArchiveInput				&input,
										  const IndexDistributionRecord			&record,
										  const CommonDriverPackageInspection	&content,
										  const IndexedAudioComponentInspection &result)
{
	try {
		// 同じ元索引とレコードへ固定した内容だけを再検査に渡します
		if( !matchesAudioComponentInput( session, hint, input, record) ||
		   result.recordSha256 != hint.recordSha256 || result.indexSha256 != hint.indexSha256 ||
		   content.scanSessionId != session) {
			return E_ACCESSDENIED ;
		}

		// 再検査の先頭で元CABを保護入力へ照合します
		auto error = verifyOfficialFileMetadata( input.inspectionPath,
												{hint.archiveBytes, hint.archiveSha256}) ;
		// 元CABが変わった場合は保持内容を有効としません
		if( error != 0U) {
			return error ;
		}

		std::wstring				basic ;		// 同じ署名済みModelsから読み直す元基本節です
		SelectedComponentInfEffects effects ;	// 現在Windowsの標準参照を含む再観測値です
		error = inspectAudioComponentEffects( hint, record, content, result.archiveEntries, basic,
											 effects, {}) ;
		// 署名と同じ作用・選択の完全一致を要求します
		if( error != 0U || basic != result.basicSection || effects != result.effects) {
			return error != 0U ? error : HRESULT_FROM_WIN32( ERROR_RETRY) ;
		}

		return verifyOfficialFileMetadata( input.inspectionPath,
										  {hint.archiveBytes, hint.archiveSha256}) ;
	} catch( const std::bad_alloc &) {
		return E_OUTOFMEMORY ;
	} catch( ...) {
		return E_UNEXPECTED ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 管理者領域の元CABと記録時および実OSのModels全行を照合します
 * @param[in] activeScanSessionId 同取得を所有するworkerのscanです
 * @param[in] hint 同索引行に結び付く元CABと唯一の選択INFです
 * @param[in] input 取得層が管理者領域に固定した元CABです
 * @param[in] proof 原INF・CAT・公式対象・全Modelsの元証拠です
 * @param[out] content 一致した元署名と全参照を持つ非実行検査結果です
 * @param[in] cancellation 同workerの協調取消しです
 * @return 成功時0です。全体又は個別の原診断を保持し、失敗時は出力を空にします
 * @note 本検査は内容の同一性だけを確認します。機器観測と導入許可には別の検証が必要です
 */
//------------------------------------------------------------------------------
NativeError inspectIndexedScopedDriverPackage(
	const ScanSessionId activeScanSessionId, const IndexedDriverArchiveHint &hint,
	const DriverArchiveInput								 &input,
	const signed_index_detail::CollectorScopedModelsEvidence &proof,
	CollectorDriverPackageContent &content, const std::function<bool()> &cancellation)
{
	content				  = {} ;
	constexpr auto format = OfficialDriverArchiveFormat::CABINET ;	// 公式Models照合で受理する元容器
	// 一つの保護済みCAB選択と有界な公式範囲だけを内容検査へ渡す
	if( !matchesIndexedDriverArchiveHint( activeScanSessionId, hint, input, format) ||
	   hint.selectedInfs.size() != 1U ||
	   input.workspaceMode != OfficialWorkspaceMode::ADMINISTRATOR || !proof.models.platform ||
	   proof.models.sections.empty() ||
	   proof.models.sections.size() > OFFICIAL_SCOPED_MODELS_MAX_SECTIONS ||
	   proof.catalog.packageHardwareIds.empty() ||
	   proof.catalog.packageHardwareIds.size() > OFFICIAL_SCOPED_MODELS_MAX_TARGETS) {
		return static_cast<NativeError>( E_INVALIDARG) ;
	}

	try {
		const auto &selector = hint.selectedInfs.front() ;	// 取得時に固定した一件のINF指定
		// 元SHA-256、容量、相対位置が署名索引から変わった場合は展開しない
		if( input.byteCount != proof.archiveBytes ||
		   input.sha256 != scopedHashText( proof.archiveSha256) ||
		   selector.nestedArchive != scopedMemberPath( proof.nestedArchiveIdentity) ||
		   selector.infIdentity != scopedMemberPath( proof.infIdentity)) {
			return static_cast<NativeError>( E_ACCESSDENIED) ;
		}

		std::vector<std::wstring> hardwareIds ;	// 同じ元公式明細をWindows文字形式で保持
		hardwareIds.reserve( proof.catalog.packageHardwareIds.size()) ;
		// 公式に掲載された完全IDを欠落や並べ替えなしで渡す
		for( const auto &id : proof.catalog.packageHardwareIds) {
			hardwareIds.emplace_back( id.begin(), id.end()) ;
		}

		const auto catalogHash = scopedHashText( proof.catalogSha256) ;	// 同じ選択の元CATの全SHA-256
		// 元CATとINFのダイジェストで一意なModels読取りに結ぶ要求
		const OfficialInfScopedModelsRequest request{.platform		= &*proof.models.platform,
													 .hardwareIds	= hardwareIds,
													 .infSha256		= proof.models.infSha256,
													 .cancellation	= &cancellation,
													 .catalogSha256 = catalogHash} ;
		// 同期中だけ借用する元アーカイブとINFの一組の位置
		const std::array			  selected{std::pair<std::wstring_view, std::wstring_view>{
			 selector.nestedArchive, selector.infIdentity}} ;
		CollectorDriverPackageContent inspected ;	// 全検査に成功するまで公開しない仮の保護閉包
		// 元内容検査から順に結果を保持し、最初の失敗を返す
		auto error = inspectCollectorDriverPackageContent( input, format, selected, inspected,
														  cancellation, &request) ;
		// 元内容検査に失敗した閉包へ索引の資格を与えない
		if( error != 0) {
			return error ;
		}

		error = matchIndexedScopedContent( activeScanSessionId, hint, proof, inspected) ;
		// 元索引が示す同じ閉包だけを現在Windowsの観測へ進める
		if( error != 0) {
			return error ;
		}

		// 配布側の明示観測が揃っても、現在Windowsによる元節の選択を省略しません
		const auto					   &inf = inspected.infs.front() ;
		OfficialInfScopedModelsEvidence current ;	// 現在Windowsが選択した同じ元INFの全Models節
		error =
			readOfficialInfScopedModels( *inf.workspace, inf.infRelativePath, proof.models.infSha256,
										nullptr, hardwareIds, current, cancellation) ;
		// 現在Windowsが選ぶ節と元索引の証拠が異なる場合は閉包を破棄する
		if( error != 0 || !sameScopedModels( proof.models, current)) {
			return error != 0 ? error : static_cast<NativeError>( E_ACCESSDENIED) ;
		}

		// 検査後の取消しも結果の引渡しを止める
		if( cancellation && cancellation()) {
			return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED)) ;
		}

		error = verifyOfficialFileMetadata( input.inspectionPath,
										   {hint.archiveBytes, hint.archiveSha256}) ;
		// 検査中に元CABが変わった場合は部分結果を引き渡さない
		if( error != 0) {
			return error ;
		}

		content = std::move( inspected) ;
		return 0 ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	} catch( ...) {
		return static_cast<NativeError>( E_UNEXPECTED) ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 同じ公式範囲の保護閉包を元ファイルとCAT所属から再検査します
 * @param[in] activeScanSessionId 元CABの取得を所有するworker scanです
 * @param[in] hint 元取得時のCABと選択INFです
 * @param[in] proof 認証済み元レコードに結び付く元INFとCATの証拠です
 * @param[in] content 同取得が保持した全参照付きの検査結果です
 * @return 同じ保護閉包、全ファイルの長さとhash、全CATの署名と所属の再確認に成功した場合0です
 * @pre 呼出し側が同じ元CABと有効な元署名レコードを再確認します
 * @note この関数はファイルの読取りだけを行い、端末適用性や導入資格を作りません
 */
//------------------------------------------------------------------------------
NativeError reverifyIndexedScopedDriverPackage(
	const ScanSessionId activeScanSessionId, const IndexedDriverArchiveHint &hint,
	const signed_index_detail::CollectorScopedModelsEvidence &proof,
	const CollectorDriverPackageContent						 &content)
{
	try {
		// 保護済み閉包と元索引の同一性を先に照合した結果
		const auto matched = matchIndexedScopedContent( activeScanSessionId, hint, proof, content) ;
		// 元の内容・選択が変わった閉包のファイルは開かない
		if( matched != 0) {
			return matched ;
		}

		const auto &inf	 = content.infs.front() ;			// 照合済みの選択INFと保護閉包
		const auto &root = inf.closure.packages.front() ;	// 署名索引が指定した基本INFの構造
		// 署名索引の一意な元選択と同じ表記で保持したINFの実エントリ
		const auto	originalInf = std::ranges::find( inf.closure.entries, root.infRelativePath,
													&OfficialZipEntry::relativePath) ;
		// 選択INFの元表記と実ファイルのハッシュを署名索引へ結ぶ
		if( originalInf == inf.closure.entries.end() ||
		   originalInf->sha256 != proof.models.infSha256) {
			return static_cast<NativeError>( TRUST_E_BAD_DIGEST) ;
		}

		// 保護閉包の全エントリを元長さと元SHA-256へ再照合する
		for( const auto &entry : inf.closure.entries) {
			// 完全ハッシュがない場合は実ファイル照合の根拠がない
			if( !isLowerHash( entry.sha256)) {
				return static_cast<NativeError>( E_ACCESSDENIED) ;
			}

			// エントリ自身の元表記で開いたファイルの再検査結果
			const auto error = verifyOfficialFileMetadata( inf.workspace->path( entry.relativePath),
														  {entry.uncompressedSize, entry.sha256}) ;
			// 一件でも不一致なら、その元HRESULTで全閉包の署名再検査を止める
			if( error != 0) {
				return error ;
			}
		}

		// 同期中の保護閉包を借用し、各INF宣言が指す全元エントリの存在と署名・所属を確認する
		const auto verifyPackage = [&inf]( const OfficialInfPackage &package) -> NativeError {
			const auto missing = [&inf]( const std::wstring_view path) {
				return findScopedArchiveMember( inf.closure.entries, path) == nullptr ;
			} ; // 同じ閉包内で一意に解決できない宣言を検出する
			// 参照の欠落や曖昧な位置をWindowsの署名検査へ渡さない
			if( missing( package.infRelativePath) || missing( package.catalogRelativePath) ||
			   std::ranges::any_of( package.sourceFiles, missing)) {
				return static_cast<NativeError>( E_ACCESSDENIED) ;
			}

			return verifyWindowsInfPackageIntegrity( *inf.workspace, package) ;
		} ;
		auto error = verifyPackage( root) ;	// 基本INFと必須INFの最初の検査失敗を保持する値
		// 基本INFの署名と所属が成立した場合だけ必須INFへ進む
		if( error != 0) {
			return error ;
		}

		// 元参照で到達した全必須INFの署名と所属を一件ずつ検査する
		for( const auto &required : inf.requiredInfPackages) {
			error = verifyPackage( required) ;
			// 閉包を構成する必須INFの失敗も基本INFと同じ条件で拒否する
			if( error != 0) {
				return error ;
			}
		}

		return 0 ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

} // namespace drivercrate
