//------------------------------------------------------------------------------
/**
 * @file program_data_root.cpp
 * @brief 共有製品親の保護作成と検査を実装
 * @version 01.00.00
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
 * </pre>
 *
 * @note Windowsの同一オブジェクトを検査し、既存ACLを保持します
 * @see docs/adr/0616-preserve-shared-programdata-parent-publication-access.md
 */
//------------------------------------------------------------------------------

#include "platform/program_data_root.h"

#include <aclapi.h>
#include <sddl.h>

#include <array>
#include <cstddef>
#include <cwchar>
#include <memory>
#include <string_view>

namespace drivercrate {
namespace {

//------------------------------------------------------------------------------
// 定数定義
//------------------------------------------------------------------------------

// 元セットアップが付与する非継承の公開用読み取り権限
constexpr DWORD PUBLICATION_READ =
	READ_CONTROL | FILE_READ_ATTRIBUTES | FILE_TRAVERSE | SYNCHRONIZE ;
constexpr BYTE		  BASE_FLAGS = OBJECT_INHERIT_ACE | CONTAINER_INHERIT_ACE ;	// 元二ACEの継承範囲
constexpr std::size_t MAXIMUM_PATH = 32768U ;									// Win32の終端を含む上限

//------------------------------------------------------------------------------
// 内部処理
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/**
 * @brief ハンドルが通常ディレクトリを指し、最終パスが固定DOSパスと一致するか確認する
 * @param[in] directory 属性照会可能な借用ハンドル
 * @param[in] path 照会対象と一致すべき終端null付きDOSパス
 * @return パスの差替えや再解析を検出しなければ0、それ以外は元WindowsエラーのHRESULT
 */
//------------------------------------------------------------------------------
[[nodiscard]] NativeError validateDirectoryPath( HANDLE directory, const wchar_t *path) noexcept
{
	BY_HANDLE_FILE_INFORMATION info{} ;	// 同ハンドルの種別を確認する
	// 再解析点または異なる種別は保護領域として扱わない
	if( !GetFileInformationByHandle( directory, &info)) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	// 親への再解析点を辿って製品フォルダーを作らない
	if( (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
	   FILE_ATTRIBUTE_DIRECTORY) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_ACCESS_DENIED)) ;
	}

	std::array<wchar_t, MAXIMUM_PATH> final{} ;	// 実パスを有限の領域へ取得する
	const DWORD						  size =
		GetFinalPathNameByHandleW( directory, final.data(), static_cast<DWORD>( final.size()),
								  FILE_NAME_NORMALIZED | VOLUME_NAME_DOS) ;	// OSによる最終名
	// OSの照会エラーを保持する
	if( size == 0U) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	// 途中の再解析と名の切り詰めを拒否する
	if( size >= final.size() || !std::wstring_view( final.data(), size).starts_with( L"\\\\?\\") ||
	   CompareStringOrdinal( final.data() + 4, -1, path, -1, TRUE) != CSTR_EQUAL) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_ACCESS_DENIED)) ;
	}

	return 0 ;
}

//------------------------------------------------------------------------------
/**
 * @brief ACEのSIDが現プロセス利用者に一致するか確認する
 * @param[in] sid 検査済みACL内の借用SID
 * @return プロセスのTokenUserと一致する場合だけtrue
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool isProcessUser( PSID sid) noexcept
{
	HANDLE raw{} ;	// 照会だけを許可した所有トークン
	// 利用者を特定できない場合は公開用ACEを承認しない
	if( !OpenProcessToken( GetCurrentProcess(), TOKEN_QUERY, &raw)) {
		return false ;
	}

	const std::unique_ptr<void, decltype( &CloseHandle)> token( raw, &CloseHandle) ;	// トークン所有者
	alignas( TOKEN_USER) std::array<std::byte, sizeof( TOKEN_USER) + SECURITY_MAX_SID_SIZE>
		  buffer{} ;	// TOKEN_USERと可変長SIDを格納するOS受信領域
	DWORD size{} ;		// OSから返る実バイト数
	// 失敗または不完全な照会から利用者を推測しない
	if( !GetTokenInformation( token.get(), TokenUser, buffer.data(),
							static_cast<DWORD>( buffer.size()), &size) ||
	   size < sizeof( TOKEN_USER)) {
		return false ;
	}

	// Windowsが固定headerと同じbuffer内のSIDを返す
	const auto *user = reinterpret_cast<const TOKEN_USER *>( buffer.data()) ;	// 借用TokenUser
	return IsValidSid( user->User.Sid) && EqualSid( user->User.Sid, sid) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 既存の基準ACEと非継承の公開用ACEを閉集合として検査する
 * @param[in] acl GetSecurityInfoが返した借用ACL
 * @return 全ACEが規定に一致する場合だけtrue
 */
//------------------------------------------------------------------------------
[[nodiscard]] bool matchesProductAcl( PACL acl) noexcept
{
	// Null ACL、壊れたACLと規定外の追加ACEを拒否する
	if( !acl || !IsValidAcl( acl) || (acl->AceCount != 2U && acl->AceCount != 3U)) {
		return false ;
	}

	bool system{} ;	// SYSTEM基準ACEを確認するとtrue
	bool admins{} ;	// Administrators基準ACEを確認するとtrue
	// 先頭二ACEと任意の公開用第三ACEを原順序のまま検査する
	for( DWORD index = 0U; index < acl->AceCount; ++index) {
		void *raw{} ;	// ACL内の借用ACE
		// 壊れたACEを許可として扱わない
		if( !GetAce( acl, index, &raw) || !raw) {
			return false ;
		}

		const auto *ace = static_cast<const ACCESS_ALLOWED_ACE *>( raw) ;	// Win32の標準許可ACE
		// 可変長SIDの最小領域とACEの種類を先に確認する
		if( ace->Header.AceType != ACCESS_ALLOWED_ACE_TYPE ||
		   ace->Header.AceSize <
			   offsetof( ACCESS_ALLOWED_ACE, SidStart) + GetSidLengthRequired( 0U)) {
			return false ;
		}

		PSID sid = const_cast<DWORD *>( &ace->SidStart) ;	// SID APIに渡す借用領域
		// SIDの宣言サイズが同じACE内に収まることを要求する
		if( GetSidLengthRequired( *GetSidSubAuthorityCount( sid)) >
			   ace->Header.AceSize - offsetof( ACCESS_ALLOWED_ACE, SidStart) ||
		   !IsValidSid( sid)) {
			return false ;
		}

		// 最終の一ACEだけを同じ利用者の限定読む権限として扱う
		if( index == 2U) {
			return system && admins && ace->Header.AceFlags == 0U &&
				   ace->Mask == PUBLICATION_READ && !IsWellKnownSid( sid, WinLocalSystemSid) &&
				   !IsWellKnownSid( sid, WinBuiltinAdministratorsSid) && isProcessUser( sid) ;
		}

		// 基準ACEの完全制御と継承範囲を保持する
		if( ace->Mask != FILE_ALL_ACCESS || ace->Header.AceFlags != BASE_FLAGS) {
			return false ;
		}

		system = system || IsWellKnownSid( sid, WinLocalSystemSid) ;
		admins = admins || IsWellKnownSid( sid, WinBuiltinAdministratorsSid) ;
	}

	return system && admins ;
}

} // namespace

//------------------------------------------------------------------------------
/**
 * @brief 同じ実ハンドルで共有製品親の種類・所有者・DACLを検査する
 *
 * @param[in] directory READ_CONTROLと属性照会権限を持つ借用ハンドル
 * @return 正規の二ACEまたは同じプロセス利用者の非継承公開用ACEを持つ三ACEなら0
 * @note 既存フォルダーへのACL書込みや付与は行わない
 */
//------------------------------------------------------------------------------
NativeError validateProgramDataRoot( HANDLE directory) noexcept
{
	BY_HANDLE_FILE_INFORMATION info{} ;	// 既存親と同じオブジェクトの属性
	// 属性照会に失敗した場合は元エラーを返す
	if( !GetFileInformationByHandle( directory, &info)) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	// 再解析点と通常ディレクトリ以外を共有親に使わない
	if( (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
	   FILE_ATTRIBUTE_DIRECTORY) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_ACCESS_DENIED)) ;
	}

	PSID				 owner{} ;	// 下記descriptor内の借用owner
	PSID				 group{} ;	// 下記descriptor内の借用primary group
	PACL				 acl{} ;	// 下記descriptor内の借用DACL
	PSECURITY_DESCRIPTOR raw{} ;	// LocalFreeで解放する実descriptor
	const DWORD			 code = GetSecurityInfo( directory, SE_FILE_OBJECT,
												OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION |
													DACL_SECURITY_INFORMATION,
												&owner, &group, &acl, nullptr, &raw) ;	// 実ハンドルの照会結果
	const std::unique_ptr<void, decltype( &LocalFree)> descriptor( raw,
																 &LocalFree) ;	// descriptor所有者
	// 保護情報が読めない場合は元エラーを保持する
	if( code != ERROR_SUCCESS) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( code)) ;
	}

	SECURITY_DESCRIPTOR_CONTROL control{} ;		// DACLの継承停止を含む実flags
	DWORD						revision{} ;	// OSが返すdescriptor版
	const bool					valid = owner && IsValidSid( owner) && group && IsValidSid( group) &&
					   (IsWellKnownSid( owner, WinLocalSystemSid) ||
						IsWellKnownSid( owner, WinBuiltinAdministratorsSid)) &&
					   GetSecurityDescriptorControl( descriptor.get(), &control, &revision) &&
					   (control & SE_DACL_PROTECTED) &&
					   // 元保護契約の照合結果
					   matchesProductAcl( acl) ;
	return valid ? 0 : static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_ACCESS_DENIED)) ;
}

//------------------------------------------------------------------------------
/**
 * @brief 共有製品親を作成または読み取り専用で再利用する
 *
 * @param[in] path OS既知フォルダーから組み立てた終端null付き製品親の絶対パス
 * @return 保護された通常ディレクトリを検査できた場合は0、その他は元Windowsエラーを含むHRESULT
 * @note 保護DACLは新規作成時にだけ指定し、既存親の検査失敗時はそのまま返す
 */
//------------------------------------------------------------------------------
NativeError ensureProgramDataRoot( const wchar_t *path) noexcept
{
	const wchar_t *separator = std::wcsrchr( path, L'\\') ;	// 共有親の直上の区切り
	// 既知フォルダーを固定できるパスだけを受け付ける
	if( !separator || separator - path < 3 ||
	   static_cast<std::size_t>( separator - path) >= MAXIMUM_PATH) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( ERROR_INVALID_NAME)) ;
	}

	std::array<wchar_t, MAXIMUM_PATH> ancestorPath{} ;	// 実パス照合用の終端付き直上パス
	std::wmemcpy( ancestorPath.data(), path, static_cast<std::size_t>( separator - path)) ;
	const HANDLE rawAncestor = CreateFileW(
		ancestorPath.data(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
		OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
		nullptr) ;	// 直上の置換を防ぐ
	// 直上パスを取得できない場合は作成も再利用も行わない
	if( rawAncestor == INVALID_HANDLE_VALUE) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	const std::unique_ptr<void, decltype( &CloseHandle)> ancestor( rawAncestor,
																 &CloseHandle) ;	// 直上の所有者
	const auto											ancestorError =
		// 直上の照合値
		validateDirectoryPath( ancestor.get(), ancestorPath.data()) ;
	// 不明な親の下を保護状態で作り直さない
	if( ancestorError != 0) {
		return ancestorError ;
	}

	PSECURITY_DESCRIPTOR raw{} ;	// 新規作成にだけ使う保護descriptor
	// 保護を付けられない場合は既定DACLによる作成へ進めない
	if( !ConvertStringSecurityDescriptorToSecurityDescriptorW(
		   L"O:BAD:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)", SDDL_REVISION_1, &raw, nullptr)) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	const std::unique_ptr<void, decltype( &LocalFree)> descriptor( raw,
																 &LocalFree) ;	// descriptor所有者
	SECURITY_ATTRIBUTES attributes{sizeof( SECURITY_ATTRIBUTES), raw, FALSE} ;	// 新規作成専用
	// 既存親は作成失敗と区別して、後続の読取り検査だけを行う
	if( !CreateDirectoryW( path, &attributes)) {
		const DWORD code = GetLastError() ;	// 作成時の元Windows値
		// 既存による失敗以外を隠さない
		if( code != ERROR_ALREADY_EXISTS) {
			return static_cast<NativeError>( HRESULT_FROM_WIN32( code)) ;
		}
	}

	const HANDLE rawDirectory = CreateFileW(
		path, READ_CONTROL | FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
		OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
		nullptr) ;	// 同じ実親を固定する
	// 親の実ハンドルを開けない場合は元の失敗を返す
	if( rawDirectory == INVALID_HANDLE_VALUE) {
		return static_cast<NativeError>( HRESULT_FROM_WIN32( GetLastError())) ;
	}

	const std::unique_ptr<void, decltype( &CloseHandle)> directory( rawDirectory,
																  &CloseHandle) ;	// 親所有者
	const auto pathError = validateDirectoryPath( directory.get(), path) ;			// 実親の固定名照合値
	return pathError == 0 ? validateProgramDataRoot( directory.get()) : pathError ;
}

} // namespace drivercrate
