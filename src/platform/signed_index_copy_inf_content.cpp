//------------------------------------------------------------------------------
/**
 * @file signed_index_copy_inf_content.cpp
 * @brief 元EXEの署名とCopyINFの全参照を非実行で端末内検査する
 * @version 01.01.00
 * @date 2026/12/02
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
 * Ver.01.00.00 Shunji Ogawa  2026/12/02  新規作成
 * Ver.01.01.00 Shunji Ogawa  2026/12/02  元節と現OSの別Modelsを同じ元INFへ結合
 * </pre>
 *
 * @note 同じworkerで元SFXを固定し、成功した場合だけ内容専用の保護閉包を引き渡す
 * @see docs/adr/0626-hash-bound-copyinf-source-placement.md
 */
//------------------------------------------------------------------------------
#include "platform/signed_index_copy_inf_content.h"

#include "platform/common_driver_package.h"
#include "platform/official_download_workspace.h"
#include "platform/official_driver_closure.h"
#include "platform/official_driver_package.h"
#include "platform/official_file_verifier.h"
#include "platform/official_mapped_file.h"
#include "platform/official_zip.h"
#include "platform/server_index_scope.h"
#include "platform/signed_index_manifest.h"
#include "platform/signed_index_records.h"
#include "platform/windows_product_type.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <new>
#include <string>
#include <string_view>
#include <utility>

namespace drivercrate {
namespace {

//------------------------------------------------------------------------------
// 定数定義
//------------------------------------------------------------------------------

constexpr NativeError INVALID_CONTENT =
	// 元記述又は内容の不整合
	HRESULT_FROM_WIN32( ERROR_INVALID_DATA) ;
constexpr NativeError BAD_DIGEST =
	// 元byte長又は原ハッシュの不一致
	static_cast<NativeError>( TRUST_E_BAD_DIGEST) ;
constexpr NativeError CANCELLED = HRESULT_FROM_WIN32( ERROR_CANCELLED) ;	// 同取得検査の協調停止

//------------------------------------------------------------------------------
// 内部関数定義
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief 不成立の元HRESULTを同じ検査操作の終端へ返す
 * @param[in] error 0なら次の検査へ進む。途中の内容は保持しない
 * @throws NativeError 0以外の元HRESULT
 */
//------------------------------------------------------------------------------
void				  check( const NativeError error)
{
	// 次の検査で元失敗を上書きしない
	if( error != 0) {
		throw error ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 同期検査の中間点で元操作の協調取消しを反映する
 * @param[in] cancellation 呼出し元が所有する非blocking照会。空を許す
 * @throws NativeError 停止要求を受けた場合の元HRESULT
 */
//------------------------------------------------------------------------------
void checkCancellation( const PreparationCancellation &cancellation)
{
	// 停止後の途中結果を引き渡さない
	if( cancellation && cancellation()) {
		throw CANCELLED ;
	}
}

//------------------------------------------------------------------------------
/**
 * @brief 署名索引の非空UTF-8文字列をWindowsの照合用UTF-16へ変換する
 * @param[in] value 埋込NULなしの元UTF-8。所有権は呼出し側に残る
 * @return 元文字列を保持するUTF-16の所有値
 * @throws NativeError 不正長、変換不能、又はWindows変換失敗時の診断
 * @throws std::bad_alloc 変換先を確保できない
 */
//------------------------------------------------------------------------------
[[nodiscard]] std::wstring widen( const std::string_view value)
{
	// 終端や文字種を補完せず、Windowsへ元の全byteを渡す
	if( value.empty() || value.find( '\0') != value.npos ||
	   value.size() > static_cast<std::size_t>( (std::numeric_limits<int>::max)())) {
		throw INVALID_CONTENT ;
	}

	const auto bytes = static_cast<int>( value.size()) ;	// 元の有限UTF-8 byte数
	const auto units = MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), bytes,
										   nullptr, 0) ;	// 必要なUTF-16要素数
	// 不正なUTF-8を代替文字で同じ発行者や識別値へ結び付けない
	if( units == 0) {
		throw static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	std::wstring result( static_cast<std::size_t>( units), L'\0') ;	// 全元文字の変換先
	// 結果を全て書けた場合だけ照合に使う
	if( MultiByteToWideChar( CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), bytes, result.data(),
						   units) != units) {
		throw static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	return result ;
}

//------------------------------------------------------------------------------
/**
 * @brief Windows側のSHA-256小文字hexを署名索引の32byte原ハッシュに照合する
 * @param[in] observed 元ファイルの小文字hex
 * @param[in] expected 署名索引が保持するSHA-256原byte
 * @return 全桁が対応する元値と一致する場合だけtrue
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool matchesDigest( const std::wstring_view	observed,
								 const IndexManifestSha256 &expected) noexcept
{
	// 短いハッシュや余分な桁を同じ元値として受理しない
	if( observed.size() != 2U * expected.size()) {
		return false ;
	}

	constexpr std::wstring_view DIGITS = L"0123456789abcdef" ;	// 4bitの小文字16進表記
	std::size_t					index{} ;						// 次に照合する上位桁の位置
	// 署名索引の全byteを元順で上位桁と下位桁へ照合する
	for( const auto byte : expected) {
		// 一致しない元byteを正常化しない
		if( observed[index] != DIGITS[byte >> 4U] || observed[index + 1U] != DIGITS[byte & 15U]) {
			return false ;
		}

		index += 2U ;
	}

	return true ;
}

//------------------------------------------------------------------------------
/**
 * @brief 一つのModels節の全IDを種別と元順で照合する
 * @param[in] expected 認証済み元行の種別付きPnP ID。同期中だけ借用する
 * @param[in] actual 同じINFの実Models節。同期中だけ借用する
 * @param[in] hardwareId 元INFのHardware欄で対象の現在機器に照合した完全ID
 * @param[in] cancellation 同操作の非blocking照会。空を許す
 * @return 元IDがすべて一致し、同節のHardware欄に対象IDがある場合だけtrue
 * @throws NativeError 元値の変換失敗又は取消し
 * @throws std::bad_alloc 元文字列の変換先を確保できない
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool matchesPublishedSection( const IndexPublishedIdentityEvidence	  &expected,
										   const OfficialInfPublishedModelSection &actual,
										   const std::wstring_view				   hardwareId,
										   const PreparationCancellation		  &cancellation)
{
	std::size_t index{} ;			// 元署名行で次に照合するID位置
	bool		exactHardware{} ;	// 同じ元Hardware欄で完全一致した場合だけtrue
	// 発行側と同じ順序でHardware欄、続いてCompatible欄の全IDを確かめる
	for( const auto kind : {IndexPnpIdKind::HARDWARE, IndexPnpIdKind::COMPATIBLE}) {
		const auto &ids = kind == IndexPnpIdKind::HARDWARE
							  ? actual.hardwareIds
							  : actual.compatibleIds ;	// 同じ役割の元ID群
		// 署名行の元種別と同じ順序の表記を実INFで確認する
		for( const auto &id : ids) {
			checkCancellation( cancellation) ;
			// 元証拠にないIDや異なる並びの節を同じ対象にしない
			if( index >= expected.pnpIds.size() || expected.pnpIds[index].kind != kind ||
			   id != widen( expected.pnpIds[index].value)) {
				return false ;
			}

			// INFのCompatible欄やワイルドカードを元選択の完全一致に置き換えない
			if( kind == IndexPnpIdKind::HARDWARE && id.size() == hardwareId.size() &&
			   CompareStringOrdinal( id.c_str(), static_cast<int>( id.size()), hardwareId.data(),
									static_cast<int>( hardwareId.size()), TRUE) == CSTR_EQUAL) {
				exactHardware = true ;
			}

			++index ;
		}
	}

	return exactHardware && index == expected.pnpIds.size() ;
}

//------------------------------------------------------------------------------
/**
 * @brief 現OSが選んだModelsと元収集のModelsを同じ署名付きINFに照合する
 * @param[in] expected 認証済み元行の節と種別付きPnP ID
 * @param[in] actual 同じ元INFから現在のWindowsで確定したModels
 * @param[in] workspace 収集用検査で全署名が成立した元INFの所有領域
 * @param[in] base 同じ元領域の基本INF
 * @param[in] target 署名行と現在のWindowsで確認済みのOS世代
 * @param[in] hardwareId 元INFのHardware欄で対象の現在機器に照合した完全ID
 * @param[in] cancellation 同操作の非blocking照会。空を許す
 * @throws NativeError 元クラス・節・対象または全IDの不一致、元節を再現できない場合、又は取消し
 * @throws std::bad_alloc 元文字列の変換先を確保できない
 */
//------------------------------------------------------------------------------
void checkPublishedModels( const IndexPublishedIdentityEvidence &expected,
						  const OfficialInfPublishedIdentity   &actual,
						  const OfficialDownloadWorkspace	   &workspace,
						  const OfficialInfPackage &base, const IndexTargetOs target,
						  const std::wstring_view		 hardwareId,
						  const PreparationCancellation &cancellation)
{
	const auto classGuid   = widen( expected.classGuid) ;		// 署名索引の原ClassGUID
	const auto sectionName = widen( expected.modelSection) ;	// 署名索引の元Models節名
	check( CompareStringOrdinal( actual.classGuid.c_str(), -1, classGuid.c_str(), -1, TRUE) ==
				  CSTR_EQUAL
			  ? 0
			  : INVALID_CONTENT) ;

	const auto modelMatches = [&]( const OfficialInfPublishedModelSection &section) {
		return matchesPublishedSection( expected, section, hardwareId, cancellation) ;
	} ; // 同じ検査中だけ元署名のIDと停止照会を借用する
	// 現在選ばれた節に元署名の節が含まれるか調べる
	const auto current = std::ranges::find( actual.models, sectionName,
										   &OfficialInfPublishedModelSection::modelSection) ;
	// 現在のWindowsが元の節を選んだときは、同じ節の全IDを直接確認する
	if( current != actual.models.end()) {
		check( modelMatches( *current) ? 0 : INVALID_CONTENT) ;
		return ;
	}

	// 別の節でも同じID群を持つ現WindowsのModelsが一意に成立するときだけ元節を再確認する
	check( target == IndexTargetOs::WINDOWS_11 &&
				  std::ranges::count_if( actual.models, modelMatches) == 1
			  ? 0
			  : INVALID_CONTENT) ;
	constexpr std::array SOURCE_BUILDS{26100U, 26200U} ;	// 共通読取りが扱うWindows 11の収集観測点
	// 同じ元INFとハッシュを使い、許可済みの観測点でだけ元署名の節を再現する
	for( const auto build : SOURCE_BUILDS) {
		checkCancellation( cancellation) ;
		OfficialInfModelsPlatform sourcePlatform ;	// 現在OSへ代替しない明示観測
		sourcePlatform.buildNumber = build ;
		OfficialInfPublishedIdentity source ;	// 同じ原バイトの明示Windows Models
		const auto					 error = readOfficialInfPublishedIdentityForPlatform(
			  workspace, base, sourcePlatform, actual.infSha256, source) ;	// 元INFを読取り専用で再確認
		// この観測点から元証拠を復元できない場合は次の観測点だけを試す
		if( error != 0 || source.classGuid != actual.classGuid) {
			continue ;
		}

		// 明示した観測点が実際に選んだ元節の位置
		const auto section = std::ranges::find( source.models, sectionName,
											   &OfficialInfPublishedModelSection::modelSection) ;
		// 元署名の節名と種別付きの全IDが揃った場合だけ現OSでの順位確認へ進む
		if( section != source.models.end() && modelMatches( *section)) {
			return ;
		}
	}

	throw INVALID_CONTENT ;
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 専用行と同一の元SFX、発行者、配置後の全閉包、基本INFと現OSのModelsを検査する
 * @param[in] original 認証済みCopyINF専用索引の元行。呼出し中だけ借用する
 * @param[in] input 元取得と封印が一致した保護SFX。呼出し側が元所有領域を保持する
 * @param[in] platform 同スキャンの完全なWindowsホスト観測
 * @param[in] hardwareId 元INFのHardware欄で同じ端末に照合した完全ID。端末内検査だけに使う
 * @param[in] cancellation 同操作の非blocking取消し照会。空は取消しなしで、例外を送出しない
 * @param[out] content 全成功時だけ所有する検査用保護領域と一件の基本INF閉包。失敗時は空
 * @return 成功0、原バイト、署名、閉包、現OSのModelsの照合又は取消しの失敗はHRESULT
 * @pre 呼出し側がCOM、元行と元取得の認証・有効性、同端末の許可された完全IDとクラスを確認する
 * @note EXEを実行せず、内容専用の検査として行う。端末のWindows順位と導入作用は返さない
 */
//------------------------------------------------------------------------------
NativeError inspectSignedIndexCopyInfContent( const IndexDistributionRecord &original,
											 const DriverArchiveInput	   &input,
											 const WindowsHostPlatform	   &platform,
											 const std::wstring_view		hardwareId,
											 const PreparationCancellation &cancellation,
											 CollectorInfContentInspection &content)
{
	content = {} ;
	try {
		checkCancellation( cancellation) ;
		const auto &evidence   = original.copyInfEvidence ;				// 専用署名域の配置とEXE発行者
		const auto &descriptor = original.acquisitionDescriptor ;		// 同じ元配布の形式とCAT署名者
		const auto &archive	   = original.packageEvidence ;				// 同じ元SFXのサイズと計算hash
		const auto &identity   = original.publishedIdentityEvidence ;	// 同じ基本INFと元Modelsの申告
		check( original.recordSchemaVersion == 2U && evidence && evidence->placement && descriptor &&
					  descriptor->state == IndexDescriptorState::KNOWN &&
					  descriptor->format == IndexPayloadFormat::SEVEN_ZIP_SFX &&
					  descriptor->publisher.value &&
					  original.acquisition.value == IndexAcquisitionKind::STANDARD_INF_ARCHIVE &&
					  identity.state == IndexEvidenceState::PUBLISHED &&
					  identity.kind == IndexIdentityEvidenceKind::INF && identity.evidenceSha256 &&
					  identity.nestedArchiveIdentity.empty() && archive.size.value &&
					  archive.calculatedHash.sha256 && original.version.value &&
					  input.scanSessionId != 0U && !input.inspectionPath.empty() &&
					  !input.resourceContent && !input.copyInfPlacement && !hardwareId.empty() &&
					  hardwareId.size() <=
						  static_cast<std::size_t>( (std::numeric_limits<int>::max)()) &&
					  hardwareId.find_first_of( L"*?") == hardwareId.npos &&
					  hardwareId.find( L'\0') == hardwareId.npos
				  ? 0
				  : INVALID_CONTENT) ;

		const auto host = classifyIndexHost(
			{WindowsHostObservationState::OBSERVED, platform}) ;	// 対応するWindows x64の原観測
		check( host.error) ;
		const auto target = platform.buildNumber < 22000U
								? IndexTargetOs::WINDOWS_10
								: IndexTargetOs::WINDOWS_11 ;	// 元Windows clientの世代
		check( platform.productType == VER_NT_WORKSTATION && original.targetOs.value == target &&
					  original.architecture.value == IndexArchitecture::X64
				  ? 0
				  : E_ACCESSDENIED) ;

		const auto &placement = *evidence->placement ;			// 専用行が元SFXへ固定した検査用配置
		auto		signedInf = widen( identity.infIdentity) ;	// 同じ元INFの署名索引表記
		std::ranges::replace( signedInf, L'/', L'\\') ;
		check( signedInf == placement.rootInf && !placement.members.empty() ? 0 : INVALID_CONTENT) ;
		check( input.byteCount != 0U && input.byteCount == *archive.size.value &&
					  input.byteCount == descriptor->maximumBytes &&
					  input.sha256 == placement.archiveSha256 &&
					  matchesDigest( input.sha256, *archive.calculatedHash.sha256)
				  ? 0
				  : BAD_DIGEST) ;

		OfficialMappedFile sealed ;	// 検査中の書換えや置換を拒否する元SFXの固定owner
		check( sealed.open( input.inspectionPath, input.byteCount)) ;
		check( sealed.bytes().size() == input.byteCount ? 0 : BAD_DIGEST) ;
		std::wstring archiveDigest ;	// 同じ開き方で固定した実ファイル全体のSHA-256
		check( computeOpenedFileSha256( sealed.readOnlyHandle(), archiveDigest, cancellation)) ;
		check( archiveDigest == input.sha256 ? 0 : BAD_DIGEST) ;
		checkCancellation( cancellation) ;
		const auto executablePublisher =
			// 外側EXEの期待発行者
			widen( evidence->executablePublisher) ;
		const std::array publishers{std::wstring_view{executablePublisher}} ;	// 署名者の完全一致一件
		check( verifyAuthenticodePublisher( input.inspectionPath, publishers)) ;
		checkCancellation( cancellation) ;

		DriverArchiveInput selected = input ;	// 同じ元SFXと新たな検査用展開領域の用途
		selected.copyInfPlacement	= evidence->placement ;
		selected.workspaceMode		= OfficialWorkspaceMode::CURRENT_USER_INSPECTION ;
		const std::array			  selectors{std::pair<std::wstring_view, std::wstring_view>{
			 {}, placement.rootInf}} ;				// 一段も介さず一件の元INFだけを選ぶ
		CollectorDriverPackageContent inspected ;	// 共通検査が所有する元配布と全参照
		check( inspectCollectorDriverPackageContent( selected,
												   OfficialDriverArchiveFormat::SEVEN_ZIP_SFX,
												   selectors, inspected, cancellation)) ;
		check( inspected.error) ;
		checkCancellation( cancellation) ;
		check( inspected.scanSessionId == input.scanSessionId &&
					  inspected.archiveBytes == input.byteCount &&
					  inspected.archiveSha256 == input.sha256 && inspected.infs.size() == 1U
				  ? 0
				  : INVALID_CONTENT) ;
		auto &root = inspected.infs.front() ;	// 単一の直接選択INFと同じ閉包に含まれる補助
		check( root.error) ;
		check( root.state == CommonInfInspectionState::VERIFIED && root.workspace &&
					  root.workspace->protectionMode() == selected.workspaceMode &&
					  root.scanSessionId == input.scanSessionId && root.nestedArchivePath.empty() &&
					  root.infRelativePath == placement.rootInf &&
					  root.closure.archiveDepth == 0U && root.closure.packages.size() == 1U &&
					  !root.requiredInfPackages.empty()
				  ? 0
				  : INVALID_CONTENT) ;
		const auto &base =
			// 非実行内容として元署名と参照を確認した基本INF
			root.closure.packages.front() ;
		check( base.infRelativePath == placement.rootInf && !base.requiredInfPaths.empty() &&
					  base.unresolvedCopyInfPaths.empty() &&
					  base.role == DriverPlanRole::BASE_DRIVER &&
					  base.inspectionPurpose == OfficialInfInspectionPurpose::COLLECTOR_CONTENT &&
					  base.driverVersion == widen( *original.version.value)
				  ? 0
				  : INVALID_CONTENT) ;
		check( std::ranges::all_of(
				  root.requiredInfPackages,
				  []( const auto &package) { return package.unresolvedCopyInfPaths.empty() ; })
				  ? 0
				  : INVALID_CONTENT) ;	// 到達した各補助の未解決参照から結果を発行しない

		const auto entry =
			std::ranges::find( root.closure.entries, signedInf,
							  &OfficialZipEntry::relativePath) ;	// 検証済み元INFの実member
		check( entry != root.closure.entries.end() &&
					  matchesDigest( entry->sha256, *identity.evidenceSha256)
				  ? 0
				  : BAD_DIGEST) ;
		OfficialInfPublishedIdentity models ;	// 現Windowsが同じ元バイトから選択したModelsとClassGUID
		check( readOfficialInfPublishedIdentity( *root.workspace, base, models)) ;
		check( models.infSha256 == entry->sha256 ? 0 : BAD_DIGEST) ;
		checkPublishedModels( identity, models, *root.workspace, base, target, hardwareId,
							 cancellation) ;
		checkCancellation( cancellation) ;

		std::wstring catalogPublisher ;	// 同じ保護INFとCATの全memberを照合した実署名者
		check( readWindowsInfPackagePublisher( *root.workspace, base, catalogPublisher)) ;
		check( catalogPublisher == widen( *descriptor->publisher.value)
				  ? 0
				  : static_cast<NativeError>( TRUST_E_SUBJECT_NOT_TRUSTED)) ;
		checkCancellation( cancellation) ;
		content = std::move( root) ;
		return 0 ;
	} catch( const NativeError error) {
		return error ;
	} catch( const std::bad_alloc &) {
		return static_cast<NativeError>( E_OUTOFMEMORY) ;
	}
}

} // namespace drivercrate
