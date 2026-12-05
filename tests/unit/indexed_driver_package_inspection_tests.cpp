//------------------------------------------------------------------------------
/**
 * @file indexed_driver_package_inspection_tests.cpp
 * @brief 索引hint結合と通常検査の拒否境界を検証する
 * @version 01.02.04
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
 * Ver.01.00.01  Shunji Ogawa  2026/10/16  特殊メンバーの所有権・既定動作の契約を明記
 * Ver.01.01.00 Shunji Ogawa  2026/11/03  共通公式packageの手動索引と選択内容検査を接続
 * Ver.01.02.00 Shunji Ogawa  2026/11/03  有界large archiveと共有内容保持・標準serviceを接続
 * Ver.01.02.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.02.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.02.03 Shunji Ogawa  2026/11/22  公式範囲の元CAT表記・ハッシュ・曖昧名の拒否を確認
 * Ver.01.02.04 Shunji Ogawa  2026/11/29  ASUS機種別ZIPの原SHA-256・相対位置・取消しを検証
 * </pre>
 *
 * @note 小さい架空fileだけを保護workspaceへ置き、実device・導入APIを呼ばない
 * @see docs/adr/0262-index-hint-to-acquired-package-inspection.md
 */
//------------------------------------------------------------------------------

#include "indexed_driver_package_inspection_tests.h"
#include "test_framework.h"
#include "platform/indexed_driver_package_inspection.h"
#include "platform/official_download_workspace.h"
#include "platform/signed_index_acquisition_descriptor_internal.h"
#include "platform/signed_index_asus_model_zip_record.h"
#include "platform/signed_index_codec_internal.h"

#include <Windows.h>

#include <array>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace drivercrate::test {
namespace {

constexpr ScanSessionId SESSION = 6302U ;	// 架空試験だけの非0session
constexpr std::uint64_t MAXIMUM_BYTES =
	2ULL * 1024ULL * 1024ULL * 1024ULL ;	// 固定mappingする共通入力上限
constexpr wchar_t FIXTURE_HASH[] =
	L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" ;	// abcのSHA-256

/** @brief 架空writerの唯一のHANDLEをscope終了時に閉じる */
class FixtureHandle final {
public:
	/**
	 * @brief 未所有のwriterを作成する
	 */
	FixtureHandle() = default ;
	/**
	 * @brief 成功時だけ取得したwriterを必ず閉じる
	 */
	~FixtureHandle()
	{
		// 未所有HANDLEへCloseHandleを呼ばない
		if( value != INVALID_HANDLE_VALUE) {
			CloseHandle( value) ;
		}
	}
	/**
	 * @brief 架空writer HANDLEの解放責務の二重管理を防ぐため、コピー構築を禁止する
	 */
	FixtureHandle( const FixtureHandle &) = delete ;
	/**
	 * @brief 架空writer HANDLEの解放責務を別個体の状態で上書きさせないため、コピー代入を禁止する
	 */
	FixtureHandle &operator=( const FixtureHandle &) = delete ;
	/// createFileの出力を単独所有する。既定では未所有
	HANDLE		   value{INVALID_HANDLE_VALUE} ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief 同一recordを参照する架空hintを作る
 * @return 3 byteの期待identity。索引認証を意味しない
 */
//------------------------------------------------------------------------------
IndexedDriverArchiveHint hintFixture()
{
	return {std::wstring( 64, L'1'), std::wstring( 64, L'2'), FIXTURE_HASH, 3} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 非I/Oの照合専用入力を作る
 * @return 実在を要求しない架空local入力
 */
//------------------------------------------------------------------------------
DriverArchiveInput inputFixture()
{
	return {SESSION, L"C:\\fixture.zip", 3, FIXTURE_HASH} ;
}

//------------------------------------------------------------------------------
/**
 * @brief 正例とmetadata・pathの拒否を検証する
 * @param[in,out] context Assertionの所有者
 */
//------------------------------------------------------------------------------
void testHintIdentity( TestContext &context)
{
	const auto hint			  = hintFixture() ;		// 常に有効な比較基準
	const auto input		  = inputFixture() ;	// File I/Oをしない基準入力
	auto	   selectedHint	  = hint ;				// 元recordの一INFを持つ正例です
	selectedHint.selectedInfs = {{L"driver.exe", L"driver\\sample.inf"}} ;
	DRIVERCRATE_EXPECT( context, matchesIndexedDriverArchiveHint( SESSION, selectedHint, input,
																OfficialDriverArchiveFormat::ZIP)) ;
	selectedHint.selectedInfs.front().infIdentity = L"..\\sample.inf" ;
	DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint( SESSION, selectedHint, input,
																 OfficialDriverArchiveFormat::ZIP)) ;
	DRIVERCRATE_EXPECT( context, matchesIndexedDriverArchiveHint( SESSION, hint, input,
																OfficialDriverArchiveFormat::ZIP)) ;
	DRIVERCRATE_EXPECT( context, matchesIndexedDriverArchiveHint(
									SESSION, hint, input, OfficialDriverArchiveFormat::CABINET)) ;
	DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint( 0, hint, input,
																 OfficialDriverArchiveFormat::ZIP)) ;
	DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint( SESSION + 1, hint, input,
																 OfficialDriverArchiveFormat::ZIP)) ;
	DRIVERCRATE_EXPECT(
		context, !matchesIndexedDriverArchiveHint( SESSION, hint, input,
												  static_cast<OfficialDriverArchiveFormat>( 99))) ;
	const std::array<std::wstring, 5> badHashes = {L"", std::wstring( 63, L'0'),
												   std::wstring( 65, L'0'), std::wstring( 64, L'A'),
												   // 非canonical値
												   std::wstring( 64, L'g')} ;
	// 三種類のhashを別々に破損させ、どれかを無視する実装を防ぐ
	for( const std::wstring &hash : badHashes) {
		auto mutated		= hint ;	// 一項目だけを変える独立fixture
		mutated.indexSha256 = hash ;
		DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint(
										SESSION, mutated, input, OfficialDriverArchiveFormat::ZIP)) ;
		mutated				 = hint ;
		mutated.recordSha256 = hash ;
		DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint(
										SESSION, mutated, input, OfficialDriverArchiveFormat::ZIP)) ;
		mutated				  = hint ;
		mutated.archiveSha256 = hash ;
		DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint(
										SESSION, mutated, input, OfficialDriverArchiveFormat::ZIP)) ;
	}

	const std::array<std::uint64_t, 4> badSizes = {
		0, 2, MAXIMUM_BYTES + 1,
		std::numeric_limits<std::uint64_t>::max()} ;	// 有限範囲外または不一致
	// Sizeを単独で変えた場合は入力metadataの一致を認めない
	for( const std::uint64_t bytes : badSizes) {
		auto mutated		 = hint ;	// Size以外は基準を維持する
		mutated.archiveBytes = bytes ;
		DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint(
										SESSION, mutated, input, OfficialDriverArchiveFormat::ZIP)) ;
	}

	auto maximumHint		 = hint ;	// ちょうど上限を含む境界
	auto maximumInput		 = input ;	// 同じ上限の非I/O入力
	maximumHint.archiveBytes = MAXIMUM_BYTES ;
	maximumInput.byteCount	 = MAXIMUM_BYTES ;
	DRIVERCRATE_EXPECT( context,
					   matchesIndexedDriverArchiveHint( SESSION, maximumHint, maximumInput,
													   OfficialDriverArchiveFormat::SEVEN_ZIP_SFX)) ;
	DRIVERCRATE_EXPECT( context, matchesIndexedDriverArchiveHint( SESSION, maximumHint, maximumInput,
																OfficialDriverArchiveFormat::ZIP)) ;
	maximumInput.byteCount += 1 ;
	maximumHint.archiveBytes += 1U ;
	DRIVERCRATE_EXPECT(
		context, !matchesIndexedDriverArchiveHint( SESSION, maximumHint, maximumInput,
												  OfficialDriverArchiveFormat::SEVEN_ZIP_SFX)) ;
	maximumHint.archiveBytes -= 1U ;
	DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint( SESSION, maximumHint, maximumInput,
																 OfficialDriverArchiveFormat::ZIP)) ;
	const std::array<std::wstring, 7> badPaths = {L"", L"relative.zip", L"\\\\server\\a.zip",
												  L"C:/a.zip", L"C:\\a.zip:stream", L"1:\\a.zip",
												  // Network・ADS・NULを含む
												  std::wstring( L"C:\\a\0.zip", 10)} ;
	// Pathの構文不正を実I/Oの前に排除する
	for( const std::wstring &path : badPaths) {
		auto mutated		   = input ;	// 基準identityを保持してpathだけを変える
		mutated.inspectionPath = path ;
		DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint(
										SESSION, hint, mutated, OfficialDriverArchiveFormat::ZIP)) ;
	}

	auto mutated   = input ;	// Input側のhash不一致も拒否する
	mutated.sha256 = std::wstring( 64, L'0') ;
	DRIVERCRATE_EXPECT( context, !matchesIndexedDriverArchiveHint( SESSION, hint, mutated,
																 OfficialDriverArchiveFormat::ZIP)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 不正hint・事前取消し・callback例外でI/Oを始めないことを検証する
 * @param[in,out] context Assertionの所有者
 */
//------------------------------------------------------------------------------
void testEarlyTermination( TestContext &context)
{
	auto						   hint	 = hintFixture() ;	// 最初だけ不一致へ変えるhint
	const auto					   input = inputFixture() ;	// 実在しないためI/O開始も観測できる
	IndexedDriverPackageInspection result ;					// 各呼出しで前結果を破棄する
	unsigned int				   calls{} ;				// 同期callbackの呼出し回数
	// 借用するcallsは検査呼出し中だけ存在し、取消しを要求する
	const auto					   cancel = [&calls] {
		++calls ;
		return true ;
	} ;
	hint.archiveBytes = 2 ;
	DRIVERCRATE_EXPECT( context, inspectIndexedDriverPackage( SESSION, hint, input,
															OfficialDriverArchiveFormat::ZIP,
															result, cancel) != 0) ;
	DRIVERCRATE_EXPECT( context, calls == 0) ;
	DRIVERCRATE_EXPECT( context, result.state == IndexedDriverInspectionState::INPUT_REJECTED &&
									!result.inputBound) ;
	hint = hintFixture() ;
	DRIVERCRATE_EXPECT( context, inspectIndexedDriverPackage( SESSION, hint, input,
															OfficialDriverArchiveFormat::ZIP,
															result, cancel) ==
									static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED))) ;
	DRIVERCRATE_EXPECT( context, calls == 1 &&
									result.state == IndexedDriverInspectionState::CANCELLED &&
									!result.inputBound) ;
	DRIVERCRATE_EXPECT( context, result.inspection.infs.empty()) ;
	// Captureなしcallbackの例外をworker境界で診断へ変換する
	const auto throws = []() -> bool { throw std::runtime_error( "fixture") ; } ;
	DRIVERCRATE_EXPECT( context, inspectIndexedDriverPackage(
									SESSION, hint, input, OfficialDriverArchiveFormat::ZIP, result,
									throws) == static_cast<NativeError>( E_UNEXPECTED)) ;
	DRIVERCRATE_EXPECT( context, result.state == IndexedDriverInspectionState::INSPECTION_FAILED &&
									!result.inputBound && result.inspection.infs.empty()) ;
}

//------------------------------------------------------------------------------
/**
 * @brief ASUS機種別ZIPを元取得証拠に固定し、拒否・取消しでは保護結果を残さないことを検証する
 * @param[in,out] context Assertionの所有者
 * @param[in] input 同期中に借用する保護領域の架空3 byteです
 * @note 架空行で検査の入力境界だけを確認し、索引認証・署名合格は表しません
 */
//------------------------------------------------------------------------------
void testAsusModelZipInspection( TestContext &context, const DriverArchiveInput &input)
{
	const auto manifestSha256 =
		// 呼出し側が認証済みとする架空manifestのidentityです
		hintFixture().indexSha256 ;
	AsusModelZipIndexRecord row ;	// 取得物と結ぶ元行を模した所有値です
	row.originalBytes = "fixture row" ;
	row.recordId.assign( 64U, '2') ;
	row.acquisition.archiveBytes			   = input.byteCount ;
	row.acquisition.release.sha256			   = input.sha256 ;
	row.acquisition.release.publishedSha256	   = input.sha256 ;
	row.acquisition.nestedArchiveIdentity	   = L"bundle/inner.zip" ;
	row.acquisition.infIdentity				   = L"driver/Sample.inf" ;
	row.acquisition.catalogIdentity			   = L"driver/Sample.cat" ;
	row.acquisition.infSha256				   = FIXTURE_HASH ;
	row.acquisition.catalogSha256			   = FIXTURE_HASH ;
	row.acquisition.provider				   = L"Fixture Provider" ;
	row.acquisition.verifiedPublisher		   = L"Fixture Publisher" ;
	row.acquisition.modelsPlatform.buildNumber = 26100U ;
	row.acquisition.models = {{L"Models.NTamd64", {L"ROOT\\DRIVERCRATE_FIXTURE"}, {}}} ;
	unsigned int cancellationCalls{} ;	// 同期検査の取消し照会回数です
	// 各試行で以前の所有結果を模した値を置き、失敗時はこの値を引き継がないことを確かめます
	const auto	 inspect = [&context, &manifestSha256, &cancellationCalls](
							   const AsusModelZipIndexRecord &expected,
							   const DriverArchiveInput &observed, const bool cancel) {
		CommonInfInspection content ;	// 以前の呼出しから残った位置と領域の目印です
		content.scanSessionId	= SESSION ;
		content.infRelativePath = L"previous.inf" ;
		content.workspace		= std::make_shared<OfficialDownloadWorkspace>() ;
		cancellationCalls		= 0U ;
		// 検査中だけ元の回数を借り、設定された場合は事前に取り消します
		const auto cancellation = [&cancellationCalls, cancel] {
			++cancellationCalls ;
			return cancel ;
		} ;
		const auto error = inspectIndexedAsusModelZip( SESSION, manifestSha256, expected, observed,
													  content, cancellation) ;	// 元のHRESULTです
		DRIVERCRATE_EXPECT(
			context, content.scanSessionId == 0U && content.infRelativePath.empty() &&
						 content.nestedArchivePath.empty() && !content.workspace &&
						 content.closure.entries.empty() && content.closure.packages.empty() &&
						 content.requiredInfPackages.empty()) ;
		return error ;
	} ;

	const auto cancelled =
		// ZIPを開く前の取消しです
		static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_CANCELLED)) ;
	const auto mismatch = static_cast<NativeError>(
		// 元行と入力の不一致です
		HRESULT_FROM_WIN32( ERROR_REVISION_MISMATCH)) ;
	const auto digestError =
		// 保護fileの実バイトの不一致です
		static_cast<NativeError>( TRUST_E_BAD_DIGEST) ;
	// 元行の正規区切りをWindows相対位置へ変換できる場合は、ZIPを開く前の取消しへ進みます
	DRIVERCRATE_EXPECT( context, inspect( row, input, true) == cancelled && cancellationCalls == 1U) ;
	row.acquisition.nestedArchiveIdentity = L"../inner.zip" ;
	DRIVERCRATE_EXPECT( context, inspect( row, input, true) != 0 && cancellationCalls == 0U) ;
	row.acquisition.nestedArchiveIdentity = L"bundle/inner.zip" ;
	row.acquisition.infIdentity			  = L"driver/../Sample.inf" ;
	DRIVERCRATE_EXPECT( context, inspect( row, input, true) != 0 && cancellationCalls == 0U) ;
	row.acquisition.infIdentity = L"driver/Sample.inf" ;

	auto changedInput		   = input ;	// 同じ保護fileを示し、取得側の申告だけを変更します
	changedInput.scanSessionId = SESSION + 1U ;
	DRIVERCRATE_EXPECT( context,
					   inspect( row, changedInput, true) == static_cast<NativeError>( E_INVALIDARG) &&
						   cancellationCalls == 0U) ;
	changedInput				= input ;
	changedInput.inspectionPath = L"relative.zip" ;
	DRIVERCRATE_EXPECT( context,
					   inspect( row, changedInput, true) == static_cast<NativeError>( E_INVALIDARG) &&
						   cancellationCalls == 0U) ;
	changedInput = input ;
	changedInput.sha256.assign( 64U, L'0') ;
	DRIVERCRATE_EXPECT( context,
					   inspect( row, changedInput, true) == mismatch && cancellationCalls == 0U) ;
	row.acquisition.release.sha256			= changedInput.sha256 ;
	row.acquisition.release.publishedSha256 = changedInput.sha256 ;
	DRIVERCRATE_EXPECT( context, inspect( row, changedInput, false) == digestError) ;
	row.acquisition.release.sha256			= input.sha256 ;
	row.acquisition.release.publishedSha256 = input.sha256 ;
	changedInput							= input ;
	--changedInput.byteCount ;
	DRIVERCRATE_EXPECT( context,
					   inspect( row, changedInput, true) == mismatch && cancellationCalls == 0U) ;
	row.acquisition.archiveBytes = changedInput.byteCount ;
	DRIVERCRATE_EXPECT( context, inspect( row, changedInput, false) == digestError) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 架空3 byteを実照合し、不正ZIPと偽装hash・sizeを別段階で拒否する
 * @param[in,out] context Assertionの所有者
 */
//------------------------------------------------------------------------------
void testActualFixtureBytes( TestContext &context)
{
	OfficialDownloadWorkspace workspace ;	// Scope内だけの架空file所有者
	const NativeError		  initializeError =
		// 新規保護領域
		workspace.initialize( L"index-hint-fixture", SESSION) ;
	DRIVERCRATE_EXPECT( context, initializeError == 0) ;
	// Workspace失敗時に一般Tempへのfallbackを書かない
	if( initializeError != 0) {
		return ;
	}

	{
		FixtureHandle	  writer ;	// Write後に確実に閉じて読み取りを許可する
		const NativeError createError =
			// 追跡付き新規file
			workspace.createFile( L"archive.zip", writer.value) ;
		DRIVERCRATE_EXPECT( context, createError == 0) ;
		// 未作成fileへのWriteを避ける
		if( createError != 0) {
			return ;
		}

		DWORD written{} ;	// 実際の3 byteだけを確認する
		DRIVERCRATE_EXPECT( context, WriteFile( writer.value, "abc", 3, &written, nullptr) != FALSE &&
										written == 3) ;
	}
	auto hint			 = hintFixture() ;	// 架空byteに一致する期待値
	auto input			 = inputFixture() ;	// 保護fileだけへpathを差し替える
	input.inspectionPath = workspace.path( L"archive.zip") ;
	testAsusModelZipInspection( context, input) ;
	IndexedDriverPackageInspection result ;	// 失敗結果も毎回初期化される
	DRIVERCRATE_EXPECT( context,
					   inspectIndexedDriverPackage( SESSION, hint, input,
												   OfficialDriverArchiveFormat::ZIP, result) != 0) ;
	DRIVERCRATE_EXPECT( context,
					   result.inputBound &&
						   result.state == IndexedDriverInspectionState::INSPECTION_FAILED &&
						   result.inspection.infs.empty()) ;
	hint.archiveSha256 = std::wstring( 64, L'0') ;
	input.sha256	   = hint.archiveSha256 ;
	DRIVERCRATE_EXPECT( context, matchesIndexedDriverArchiveHint( SESSION, hint, input,
																OfficialDriverArchiveFormat::ZIP)) ;
	DRIVERCRATE_EXPECT( context,
					   inspectIndexedDriverPackage( SESSION, hint, input,
												   OfficialDriverArchiveFormat::ZIP, result) != 0) ;
	DRIVERCRATE_EXPECT( context, !result.inputBound &&
									result.state == IndexedDriverInspectionState::INPUT_REJECTED &&
									result.inspection.infs.empty()) ;
	hint				 = hintFixture() ;
	input				 = inputFixture() ;
	input.inspectionPath = workspace.path( L"archive.zip") ;
	hint.archiveBytes	 = 2 ;
	input.byteCount		 = 2 ;
	DRIVERCRATE_EXPECT( context,
					   inspectIndexedDriverPackage( SESSION, hint, input,
												   OfficialDriverArchiveFormat::ZIP, result) != 0) ;
	DRIVERCRATE_EXPECT( context, !result.inputBound &&
									result.state == IndexedDriverInspectionState::INPUT_REJECTED) ;
}

//------------------------------------------------------------------------------
/**
 * @brief INFのCAT宣言と署名索引の元CATの結合をファイル検査の前段で確認する
 * @param[in,out] context 試験結果を集計する所有者
 * @note 元INFのハッシュ境界で止める架空閉包を使い、実ファイルを開かない
 */
//------------------------------------------------------------------------------
void testScopedCatalogArchiveIdentity( TestContext &context)
{
	auto hint		   = hintFixture() ;	// 同じ元CABの長さと選択を保持する入力
	hint.archiveSha256 = std::wstring( 64U, L'0') ;
	hint.selectedInfs  = {{L"", L"driver\\sample.inf"}} ;
	signed_index_detail::CollectorScopedModelsEvidence proof ;	// 署名解析後を模した架空証拠
	proof.archiveBytes	  = hint.archiveBytes ;
	proof.infIdentity	  = "driver/sample.inf" ;
	proof.catalogIdentity = "driver/source.cat" ;
	proof.classGuid		  = "{4d36e972-e325-11ce-bfc1-08002be10318}" ;
	proof.models.platform.emplace() ;
	proof.models.sections.resize( 1U) ;
	proof.models.infSha256 = FIXTURE_HASH ;

	CollectorDriverPackageContent content ;	// 同じ元CABの架空保護閉包
	content.scanSessionId = SESSION ;
	content.archiveSha256 = hint.archiveSha256 ;
	content.archiveBytes  = hint.archiveBytes ;
	auto &inf			  = content.infs.emplace_back() ;	// 一件だけの選択INF
	inf.scanSessionId	  = SESSION ;
	inf.state			  = CommonInfInspectionState::VERIFIED ;
	inf.infRelativePath	  = hint.selectedInfs.front().infIdentity ;
	inf.workspace		  = std::make_shared<OfficialDownloadWorkspace>() ;
	inf.effects.resize( 1U) ;
	inf.effects.front().referenceCoverage = MaintenanceInfReferenceCoverage::COMPLETE ;
	auto &package = inf.closure.packages.emplace_back() ;	// INFによる宣言は元CATと大小文字だけ異なる
	package.role  = DriverPlanRole::BASE_DRIVER ;
	package.inspectionPurpose	= OfficialInfInspectionPurpose::COLLECTOR_CONTENT ;
	package.infRelativePath		= inf.infRelativePath ;
	package.catalogRelativePath = L"driver\\Source.cat" ;
	package.classGuid.assign( proof.classGuid.begin(), proof.classGuid.end()) ;
	package.scopedModels = proof.models ;
	inf.closure.entries	 = {{L"driver\\source.cat", 3U, hint.archiveSha256}} ;

	// CATが成立した時点の次段階は、実I/Oより前に欠落した架空INFのダイジェスト拒否です
	const auto missingInf  = static_cast<NativeError>( TRUST_E_BAD_DIGEST) ;
	const auto rejectedCat = static_cast<NativeError>( E_ACCESSDENIED) ;	// 署名索引とCATの結合拒否
	DRIVERCRATE_EXPECT( context, reverifyIndexedScopedDriverPackage( SESSION, hint, proof, content) ==
									missingInf) ;
	proof.catalogIdentity = "driver/Source.cat" ;
	DRIVERCRATE_EXPECT( context, reverifyIndexedScopedDriverPackage( SESSION, hint, proof, content) ==
									rejectedCat) ;
	proof.catalogIdentity			   = "driver/source.cat" ;
	inf.closure.entries.front().sha256 = FIXTURE_HASH ;
	DRIVERCRATE_EXPECT( context, reverifyIndexedScopedDriverPackage( SESSION, hint, proof, content) ==
									rejectedCat) ;
	inf.closure.entries.front().sha256 = hint.archiveSha256 ;
	package.catalogRelativePath		   = L"other\\Source.cat" ;
	DRIVERCRATE_EXPECT( context, reverifyIndexedScopedDriverPackage( SESSION, hint, proof, content) ==
									rejectedCat) ;
	package.catalogRelativePath = L"driver\\Source.cat" ;
	inf.closure.entries.push_back( {L"driver\\SOURCE.cat", 3U, hint.archiveSha256}) ;
	DRIVERCRATE_EXPECT( context, reverifyIndexedScopedDriverPackage( SESSION, hint, proof, content) ==
									rejectedCat) ;
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 索引hintのidentity・取消し・架空byte拒否を検証する
 * @param[in,out] context 呼出し側が所有するassertion集計
 */
//------------------------------------------------------------------------------
void runIndexedDriverPackageInspectionTests( TestContext &context)
{
	const auto acceptsUrl = []( const std::string_view url, const bool payload) {
		try {
			// 原payloadと原PAGEの用途を入れ替えず検査します
			if( payload) {
				signed_index_acquisition::requirePayloadUrl( url) ;
			} else {
				signed_index_acquisition::requireUrl( url, true) ;
			}

			return true ;
		} catch( const signed_index_json::Failure<IndexRecordsStatus> &) {
			return false ;
		}
	} ; // 共通URL codecの用途だけを確認する非通信fixtureです
	DRIVERCRATE_EXPECT( context, acceptsUrl( "https://vendor.example/page?id=12", false)) ;
	DRIVERCRATE_EXPECT( context, !acceptsUrl( "https://vendor.example/page?v=1af", false)) ;
	DRIVERCRATE_EXPECT( context, acceptsUrl( "https://vendor.example/file.zip?v=1af", true)) ;
	DRIVERCRATE_EXPECT( context, !acceptsUrl( "https://vendor.example/file.zip?id=12", true)) ;
	DRIVERCRATE_EXPECT( context,
					   !acceptsUrl( "https://vendor.example/file.zip?v=1af&token=fixture", true)) ;
	testHintIdentity( context) ;
	testEarlyTermination( context) ;
	testActualFixtureBytes( context) ;
	testScopedCatalogArchiveIdentity( context) ;
}

} // namespace drivercrate::test
