//------------------------------------------------------------------------------
/**
 * @file signed_index_candidate_binding_tests.h
 * @brief 通常本体の真署名索引候補とfake指定導入試験を宣言します
 * @version 01.32.00
 * @date 2026/10/24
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
 * Ver.01.00.00 Shunji Ogawa  2026/10/12  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/10/12  全低位fakeを持つ内部unit構成へ試験宣言を限定
 * Ver.01.01.00 Shunji Ogawa  2026/10/12  実UIへ同workerと二deviceの固定低位fixtureを共有
 * Ver.01.02.00 Shunji Ogawa  2026/10/12  明示初回・共有・登録path拒否の完全低位条件を宣言
 * Ver.01.03.00 Shunji Ogawa  2026/10/12  元署名索引の同意・追加形式の安全境界を接続
 * Ver.01.04.00 Shunji Ogawa  2026/10/12  実CAT memberと低位署名期待hashの不一致条件を追加
 * Ver.01.05.00 Shunji Ogawa  2026/10/13  Class未確定初回の完全低位正常・拒否条件を追加
 * Ver.01.06.00 Shunji Ogawa  2026/10/13  必要構成のstageと親子指定APIの低位条件を宣言
 * Ver.01.07.00 Shunji Ogawa  2026/10/13  元detail節/完全path/全import拒否条件とpartial意味を定義
 * Ver.01.08.00 Shunji Ogawa  2026/10/13  必要service EXE署名/改変と子曖昧/親停止の低位条件を追加
 * Ver.01.09.00 Shunji Ogawa  2026/10/13  選択依存の拒否/文脈差/改変と独立低位観測を宣言
 * Ver.01.10.00 Shunji Ogawa  2026/10/14  取得commandのnative部分根拠と二node非一意を宣言
 * Ver.01.11.00 Shunji Ogawa  2026/10/15  R04の全present再列挙なしを独立低位counterで観測
 * Ver.01.12.00 Shunji Ogawa  2026/10/15  低位署名scope開始時の同worker観測登録を共有
 * Ver.01.13.00 Shunji Ogawa  2026/10/15  登録Extensionの変更権限probeと解放確認を共有
 * Ver.01.14.00 Shunji Ogawa  2026/10/15  fake復旧前の有限同期とjoin後の低位観測を共有
 * Ver.01.15.00 Shunji Ogawa  2026/10/16  索引通信結果の可視導線と同版publicationの画面受入を追加
 * Ver.01.16.00 Shunji Ogawa  2026/10/23 実producerの新ID/INFを既存低位fixtureへ渡す入口を追加
 * Ver.01.17.00 Shunji Ogawa  2026/10/24  現行nested member identityと原record完全tupleへ整合
 * Ver.01.18.00 Shunji Ogawa  2026/10/24  元Intel archiveとnative署名の非導入replayを宣言
 * Ver.01.19.00 Shunji Ogawa  2026/10/27  同ID完全初回二機能と第三node不足の低位条件を追加
 * Ver.01.20.00 Shunji Ogawa  2026/10/27  唯一最小full-rankと全列挙・直前winner差の低位条件を追加
 * Ver.01.21.00 Shunji Ogawa  2026/10/28  同ID二件batchで指定成功後の自己状態を個別に反映
 * Ver.01.22.00 Shunji Ogawa  2026/10/28  既検証WUA候補と未取得索引の明示混在fixtureを追加
 * Ver.01.23.00 Shunji Ogawa  2026/11/06  Windows-only driver DATAの通常worker試験を宣言
 * Ver.01.24.00 Shunji Ogawa  2026/11/06  代替Models集合の通常選択引継ぎ/拒否を追加
 * Ver.01.25.00 Shunji Ogawa  2026/11/10  対象限定の完了更新と未処理所有・本体再検証を接続
 * Ver.01.26.00 Shunji Ogawa  2026/11/10  最新実確認の選択表示と日内復元保護の実在再利用を接続
 * Ver.01.26.01 Shunji Ogawa  2026/11/11  宣言・定義の独立契約と参照省略禁止へコメントを整合
 * Ver.01.26.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.26.03 Shunji Ogawa  2026/11/12  導入前保護失敗に結合した一回の明示復元なし続行を接続
 * Ver.01.26.04 Shunji Ogawa  2026/11/13  元適用性errorへ固定失敗leafとcode由来だけを接続
 * Ver.01.26.05 Shunji Ogawa  2026/11/13  bounded opaque PnP IDのrank照合と限定回帰を接続
 * Ver.01.26.06 Shunji Ogawa  2026/11/13  Needs AddRegの元拒否leafを既匿名診断へ接続
 * Ver.01.26.07 Shunji Ogawa  2026/11/13  SYSTEM標準媒体登録の実parser正負経路を接続
 * Ver.01.26.08 Shunji Ogawa  2026/11/13  847p9の型付きSYSTEM全作用と全選択資格を接続
 * Ver.01.27.00 Shunji Ogawa  2026/11/16  storage通常選択と完全native表の正負・原結果を検証
 * Ver.01.28.00 Shunji Ogawa  2026/11/17  MTDの完全fake条件と部分観測を宣言
 * Ver.01.29.00 Shunji Ogawa  2026/11/17  必要子と祖先ACLの完全fake条件を宣言
 * Ver.01.30.00 Shunji Ogawa  2026/11/19  独自クラスの元行・登録状態・配置後の確認を通常workerで検証
 * Ver.01.31.00 Shunji Ogawa  2026/11/21  起動グループの欠落と登録後の変化を試験条件に追加
 * Ver.01.32.00 Shunji Ogawa  2026/12/02  独立SoftwareComponentの通常取得準備を検証する入口を追加
 * </pre>
 *
 * @note Worker内だけで直列使用し、公開設定から取得権限を生成しません
 * @see docs/adr/0331-signed-index-acquisition-descriptor.md
 */
//------------------------------------------------------------------------------
#pragma once
#include <Windows.h>
#include "platform/provider_worker_index_internal.h"
#include "platform/inf_dependency_native.h"
#include "test_framework.h"
#include <chrono>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>
namespace drivercrate::test {
struct OriginalSelectionBindingInput ;

/** @brief MTD同原物の低位fakeだけに与える独立条件です */
enum class MtdFixtureScenario {
	/// 共有DLLが両方不在です
	BOTH_ABSENT,
	/// 共有DLLが両方同byteで存在します
	BOTH_EXIST,
	/// 共有DLLが一方だけ同byteで存在します
	MIXED,
	/// 同登録INFの人工Store sourceです
	STORE_SOURCE,
	/// Store直親に非信頼のdirectory作成権があります
	STORE_PARENT_ADD_DIRECTORY,
	/// 祖先に非信頼のDELETE_CHILD権があります
	ANCESTOR_DELETE_CHILD,
	/// 祖先に非信頼のDELETE権があります
	ANCESTOR_DELETE,
	/// 祖先に非信頼のWRITE_DAC権があります
	ANCESTOR_WRITE_DAC,
	/// 祖先に非信頼のWRITE_OWNER権があります
	ANCESTOR_WRITE_OWNER,
	/// 祖先に非信頼のfile作成権があります
	ANCESTOR_WRITE_FILE,
	/// 限定許可の直後の既存childが未保護です
	ANCESTOR_UNPROTECTED_CHILD,
	/// 限定許可の直後の既存childに非信頼の書込権があります
	ANCESTOR_CHILD_WRITE,
	/// 配置直親に非信頼のdirectory作成権があります
	DESTINATION_PARENT_ADD_DIRECTORY,
	/// 共有targetに異byteが存在します
	FOREIGN_EXISTING,
	/// 競合側が異byteを先に作ります
	RACE_DIFFERENT,
	/// 競合側が同byteを先に作ります
	RACE_SAME,
	/// tempへのwriteが途中で失敗します
	PARTIAL_WRITE,
	/// targetの人工DACLを拒否します
	BAD_DACL,
	/// targetの人工ownerを拒否します
	BAD_OWNER,
	/// 既存writerがtargetを保持します
	EXISTING_WRITER,
	/// targetをreparseと観測します
	REPARSE_TARGET,
	/// 親をreparseと観測します
	REPARSE_PARENT,
	/// targetを複数linkと観測します
	HARDLINK_TARGET,
	/// 元fileの読取を失敗させます
	READ_FAILURE,
	/// temp作成を失敗させます
	TEMP_CREATE_FAILURE,
	/// temp flushを失敗させます
	FLUSH_FAILURE,
	/// 非置換renameを失敗させます
	RENAME_FAILURE,
	/// rename後の確認を失敗させます
	RENAME_VERIFY_FAILURE,
	/// 原queueからcopyを欠落させます
	QUEUE_MISSING,
	/// 原queueのcopyを重複させます
	QUEUE_DUPLICATE,
	/// 原queueへ未知copyを加えます
	QUEUE_EXTRA,
	/// 原queueへdeleteを加えます
	QUEUE_DELETE,
	/// 原queueのflagsを変えます
	QUEUE_FLAGS,
	/// 原queueのsourceを変えます
	QUEUE_SOURCE,
	/// 制御queueのflagsを変えます
	CONTROL_FLAGS,
	/// 未知handlerの存在を返します
	HANDLER_PRESENT,
	/// handler propertyの読取を拒否します
	HANDLER_DENIED,
	/// MTD専用低位表を空にします
	TABLE_EMPTY,
	/// stage後のhandler観測を変えます
	HANDLER_AFTER_STAGE,
	/// stage後のHW属性を変えます
	HW_AFTER_STAGE,
	/// 選択nodeを変えます
	SELECTED_NODE_CHANGED,
	/// file DIF後のparameterを変えます
	PARAMS_CHANGED_AFTER_FILES,
	/// commit後のrankを変えます
	RANK_AFTER_COMMIT,
	/// stage前に元recordを失効させます
	EXPIRED_BEFORE_STAGE,
	/// file DIF前に元recordを失効させます
	EXPIRED_BEFORE_FILE_DIF,
	/// 共有先充足前に元recordを失効させます
	EXPIRED_BEFORE_SHARED,
	/// 一件目rename前に元recordを失効させます
	EXPIRED_BEFORE_FIRST_RENAME,
	/// 二件目rename前に元recordを失効させます
	EXPIRED_BEFORE_SECOND_RENAME,
	/// commit前に元recordを失効させます
	EXPIRED_BEFORE_COMMIT,
	/// commit後の選択DIF前に元recordを失効させます
	EXPIRED_AFTER_COMMIT,
	/// 未知queue通知を返します
	UNKNOWN_CALLBACK,
	/// DLLの遅延通知を返します
	DLL_DELAYED,
	/// 選択DIFを失敗させます
	INSTALL_FAILURE,
	/// 選択DIF後の確認を失敗させます
	POST_DIF_VERIFY_FAILURE,
	/// parameter復旧を失敗させます
	PARAM_CLEANUP_FAILURE,
	/// SYSの遅延と再起動を返します
	SYSTEM_DELAYED,
} ;

//------------------------------------------------------------------------------
/**
 * @brief 同原人工ZIPから通常候補/明示選択/fakeNewDevと保護境界を検査します
 * @param[in,out] context 有限assertion集計先です
 * @param[in] services 真署名隔離storeと完全fake HTTP/costです
 * @param[in] zip 同取得と全内容期待hashへ固定する小さい原ZIPです
 * @note 実CAB検査とは別のB fixtureです。program実行や実Windows変更はありません
 */
//------------------------------------------------------------------------------
void runWindowsManagedDriverBindingTests( TestContext						   &context,
										 provider_worker_index_detail::Services services,
										 std::string_view						zip) ;
// 製品構成と独立取得targetには候補／導入fixtureの入口を宣言しない
#if defined( DRIVERCRATE_INTERNAL_INDEX_TESTS)
/** @brief 成功DTOを作らず原低位APIだけへ与える有限な状態変更です */
enum class SignedIndexBindingNativeCase {
	/// Extension登録後のbase stageと指定API内で実一byte書換を試みます
	EXTENSION_REGISTERED_WRITE_PROBE,
	/// 同地点でDELETE権限のopenだけを試み、実削除は行いません
	EXTENSION_REGISTERED_DELETE_PROBE,
	/// 現在版が候補と同版でも指定base APIを省略しないことを確認します
	EXTENSION_BASE_ALREADY_CURRENT,
	/// 他nodeのCompatible読取失敗を保持し、DriverStoreだけが既知positive根拠を発行します
	INDEX_VERIFIED_PARTIAL,
	/// 一つの公表IDを二つのpresent nodeへexact一致させ元非一意と個別投影を確認します
	INDEX_NON_UNIQUE,
	/// SYSTEM同名INFを二か所に観測する曖昧入力です
	DEPENDENCY_AMBIGUOUS,
	/// SYSTEM署名の独立検査を拒否します
	DEPENDENCY_SIGNATURE_REJECTED,
	/// SYSTEM既存宛先byteを対応Storeと異ならせます
	DEPENDENCY_PAYLOAD_CHANGED,
	/// 同runの終了OS文脈を変化させます
	DEPENDENCY_CONTEXT_CHANGED,
	/// 同runの終了native architectureだけを変化させます
	DEPENDENCY_ARCHITECTURE_CHANGED,
	/// 同runの終了client/serverだけを変化させます
	DEPENDENCY_SERVER_CHANGED,
	/// 同runの終了OS minor versionだけを変化させます
	DEPENDENCY_OS_CHANGED,
	/// 公表後の同保護component INF実byteを変更します
	DEPENDENCY_PACKAGE_CHANGED,
	/// 同元署名検査後のCAT/署名者arrayに有限NULがない応答です
	DEPENDENCY_SIGNER_UNTERMINATED,
	/// 同元署名検査後の署名者名だけを空にします
	DEPENDENCY_SIGNER_EMPTY,
	/// 同元rootの終端署名応答だけ全非NULにします
	DEPENDENCY_SIGNER_RECHECK_UNTERMINATED,
	/// 同元rootの終端署名応答だけ署名者空にします
	DEPENDENCY_SIGNER_RECHECK_EMPTY,
	/// OS観測を未充足にします
	DEPENDENCY_NOT_OBSERVED,
	/// 元索引に加えて明示fake WUA一件を同じCompositeへ混在させます
	MIXED_READY,
	/// 既知現在driverの通常指定導入です
	NORMAL,
	/// storageの原旧版を明示選択する現在新版です
	STORAGE_OLDER,
	/// 同名protected kernelが現在adapterに使われています
	STORAGE_EXISTING_SERVICE,
	/// 同kernelを別adapterが使う第二adapterの初回です
	STORAGE_SHARED_INITIAL,
	/// exact service listのpeerが別serviceを返します
	STORAGE_SHARED_WRONG_SERVICE,
	/// 同serviceのpeerに同原packageのcompatible nodeがありません
	STORAGE_SHARED_INCOMPATIBLE,
	/// 同peerの最良native nodeが同点です
	STORAGE_SHARED_AMBIGUOUS,
	/// 元公開後のservice configだけを変えます
	STORAGE_SERVICE_CHANGED,
	/// 必要null登録後のservice configだけを変えます
	STORAGE_SERVICE_CHANGED_AFTER_STAGE,
	/// storage exact SCM callbackだけが欠ける完全表です
	STORAGE_SERVICE_CALLBACK_MISSING,
	/// メディアチェンジャー用の起動順APIが存在しない条件
	STORAGE_LOAD_ORDER_MISSING,
	/// 登録が完了した直後に起動グループの順序が変わる条件
	STORAGE_LOAD_ORDER_AFTER_STAGE,
	/// 登録後に署名索引の取得記録が失効する条件
	STORAGE_RECORD_EXPIRES_AFTER_STAGE,
	/// Windowsが既存INF登録を返す同byte正例です
	STORAGE_STAGE_EXISTS,
	/// modern BootFlagsが非対応の原OS buildです
	STORAGE_OLD_BOOT_FLAGS_OS,
	/// 元helperのtrustだけを拒否します
	STORAGE_HELPER_REJECTED,
	/// 元helper proofを必要null登録後だけ変えます
	STORAGE_HELPER_CHANGED_AFTER_STAGE,
	/// API成功後の対象だけを非presentとして観測します
	STORAGE_POST_ABSENT,
	/// API成功後の版property照会だけを拒否します
	STORAGE_POST_READ_FAILURE,
	/// 公表後に元期限だけを超過させます
	STORAGE_EXPIRED,
	/// 必要roleの二番目stageだけを拒否します
	REQUIRED_STAGE_PARTIAL,
	/// 必要roleの選択base APIだけを拒否します
	REQUIRED_BASE_FAILURE,
	/// base指定APIのFALSEとGetLastError欠落を返し、成功への換算を拒否します
	REQUIRED_BASE_DIAGNOSTIC_MISSING,
	/// 元親へ結合した必要SWC子APIだけを拒否します
	REQUIRED_CHILD_FAILURE,
	/// 必要SWC子がWindowsへまだ列挙されない状態です
	REQUIRED_CHILD_PENDING,
	/// 同SWC IDの子が元選択親に属さない状態です
	REQUIRED_WRONG_PARENT,
	/// 同ID/同親のpresent必要子を二つ返し、一意選択を拒否します
	REQUIRED_CHILD_AMBIGUOUS,
	/// 必要子のClass GUIDを最初の観測後だけ変化させます
	REQUIRED_CHILD_CLASS_CHANGED,
	/// 必要子のCompatible IDを最初の観測後だけ変化させます
	REQUIRED_CHILD_ID_CHANGED,
	/// 必要子の選択節を最初の観測後だけ変化させます
	REQUIRED_CHILD_NODE_CHANGED,
	/// 必要子の候補rankを最初の観測後だけ変化させます
	REQUIRED_CHILD_RANK_CHANGED,
	/// 導出子identityと同名の既所有entryを一つ先に置きます
	REQUIRED_CHILD_IDENTITY_COLLISION,
	/// 基本指定API後の元親でDN_STARTEDだけを欠かします
	REQUIRED_PARENT_NOT_STARTED,
	/// 原サービスEXE byteを変えず完全署名期待hashだけを不一致にします
	SERVICE_EXE_MEMBER_FAILURE,
	/// 原EXE実hashを保ったまま別INF ownerへ結び、CAT member照合で拒否します
	SERVICE_EXE_OTHER_OWNER,
	/// 公表後に同保護閉包のサービスEXE実byteだけを変更します
	SERVICE_EXE_HASH_CHANGED,
	/// 二deviceとも成功する共有指定導入です
	SHARED_SUCCESS,
	/// 元compatible nodeの基本名を空にします
	SECTION_EMPTY,
	/// 元compatible nodeの基本名を安全な節文法外にします
	SECTION_INVALID,
	/// Modelsにはあるが実節がない基本名を返します
	SECTION_MISSING_FALLBACK,
	/// 同名INFを別の完全pathへ返します
	SECTION_OTHER_INF,
	/// 同deviceでWindowsが返す別Models基本名を選びます
	SECTION_OTHER_MODEL,
	/// 基本名ではなく装飾済み節を誤って返します
	SECTION_DECORATED,
	/// 別architectureのModels基本名だけを返します
	SECTION_OTHER_OS,
	/// 固定SectionName配列を範囲内NULなしへ変更します
	SECTION_UNTERMINATED,
	/// static detailを書込んでも可変IDの全取得をFALSEで拒否します
	SECTION_DETAIL_INCOMPLETE,
	/// 固定INF完全path配列を範囲内NULなしへ変更します
	SECTION_INF_UNTERMINATED,
	/// 公表後に元compatible nodeの基本名だけを変更します
	SECTION_CHANGED,
	/// 二deviceの異なる元基本名を同共有取得物へ結び両方成功します
	SHARED_SECTION_SUCCESS,
	/// import-only CATの原member hashだけを拒否します
	IMPORT_MEMBER_FAILURE,
	/// 公表後に同保護閉包のimport-only INF実byteを変更します
	IMPORT_HASH_CHANGED,
	/// Present/Code28/全現在属性欠損/installed node空です
	INITIAL,
	/// 現在nodeがあるのに版だけ欠損しています
	BLANK_CURRENT,
	/// Code28/属性欠損に反してinstalled nodeが存在します
	CONTRADICTORY_NODE,
	/// 公表後に現在driverが追加されます
	DRIVER_ADDED,
	/// 公表後にpresent状態を失います
	DISAPPEARED,
	/// Driver key読取が元ACCESS_DENIEDで失敗します
	PROPERTY_FAILURE,
	/// 候補rank読取が元NOT_FOUNDで失敗します
	MISSING_RANK,
	/// 正常byteをINF登録root外へ返します
	STAGE_EXTERNAL,
	/// 登録root内の返却byteを変更します
	STAGE_CHANGED,
	/// 登録後の指定node版を変更します
	STAGE_WRONG_NODE,
	/// 登録後の候補rankを変更します
	STAGE_WRONG_RANK,
	/// Stage返却長を終端と矛盾させます
	STAGE_BAD_LENGTH,
	/// 復旧終了だけ元ACCESS_DENIEDで失敗します
	RESTORE_END_FAILURE,
	/// 二番目INFだけWindows互換nodeがありません
	MULTI_NONAPPLICABLE,
	/// 二番目INFだけWindows観測が失敗します
	MULTI_UNKNOWN,
	/// 全INFにWindows互換nodeがありません
	MULTI_ALL_NONAPPLICABLE,
	/// 原installer署名だけを拒否します
	INSTALLER_SIGNATURE_FAILURE,
	/// 実CAT memberの元byteと完全署名fixture期待hashだけを異ならせます
	CAB_MEMBER_FAILURE,
	/// 原signerだけを期待publisherと異ならせます
	INSTALLER_PUBLISHER_FAILURE,
	/// 原CreateProcessWだけをACCESS_DENIEDで拒否します
	INSTALLER_LAUNCH_FAILURE,
	/// 正式Class不存在と完全な未導入証拠を返します
	INITIAL_CLASS_MISSING,
	/// 正式Unknown名/GUIDと完全な未導入証拠を返します
	INITIAL_CLASS_UNKNOWN,
	/// Scan後のClass読取だけをACCESS_DENIEDで拒否します
	CLASS_PROPERTY_FAILURE,
	/// Scan後のClassだけを不正なUINT32型へ変更します
	CLASS_PROPERTY_INVALID,
	/// Scan後のClass必要長だけを有限上限超過へ変更します
	CLASS_PROPERTY_LIMIT,
	/// Scan後のClassを正式不存在でなく空文字へ変更します
	CLASS_PROPERTY_EMPTY,
	/// Scan後の既知Class名と未知GUIDを矛盾させます
	CLASS_CONTRADICTORY,
	/// Scan後のCode28だけを別の問題へ変更します
	INITIAL_NOT_CODE28,
	/// Scan後にdriver keyだけを存在させます
	INITIAL_DRIVER_KEY_PRESENT,
	/// Scan後のinstalled-only一覧に実nodeを返します
	INITIAL_INSTALLED_NODE,
	/// Scan後のinstalled-only列挙だけをACCESS_DENIEDで拒否します
	INITIAL_ENUMERATION_FAILURE,
	/// Scan後に原PnP IDだけを別の人工IDへ変更します
	INITIAL_PNP_CHANGED,
	/// 元実INF読取の返却Class名を内容Classと異ならせます
	INF_CLASS_MISMATCH,
	/// 元単一INF一覧の返却ClassGUIDを実INFと異ならせます
	NATIVE_CLASS_MISMATCH,
	/// 公表後の元Class観測だけを既知Classへ変更します
	INITIAL_CLASS_CHANGED,
	/// 公表後に既知現在driverを追加します
	INITIAL_DRIVER_ADDED,
	/// 公表後にpresent属性だけを失います
	INITIAL_DISAPPEARED,
	/// Class未確定初回の復旧終了だけを拒否します
	INITIAL_RESTORE_END_FAILURE,
	/// Class未確定の二device共有で二番目指定導入だけ失敗します
	INITIAL_SHARED_PARTIAL,
	/// 同じHardware IDを持つ二つの完全NoDriver/未知Class nodeです
	INITIAL_SAME_ID,
	/// 同IDの完全初回二機能と、別の第三nodeの必要ID失敗を同時に観測します
	INITIAL_SAME_ID_OTHER_INCOMPLETE,
	/// Scan後の元Classを候補と異なる既知Netへ変更します
	KNOWN_CLASS_MISMATCH,
	/// Scan後のClassGUID読取だけをACCESS_DENIEDで拒否します
	CLASS_GUID_FAILURE,
	/// Class未確定の発行時状態をstage直後だけ変更します
	INITIAL_CLASS_AFTER_STAGE,
	/// 原record/INFと同じ1.0.0.0を現在版へ返す通常deviceです。初回条件ではありません
	NORMAL_SAME_VERSION,
	/// 最小rankの後により悪い同tuple nodeを返します
	RANK_BEST_FIRST,
	/// 最小rankを二番目に返し、先頭採用を検出します
	RANK_BEST_LAST,
	/// 元完全tuple内に最小rank同点二件を返します
	RANK_BEST_TIED,
	/// 同点二件の後により低rank一件を返します
	RANK_TIE_THEN_BETTER,
	/// より低rankでも別Providerのnodeは元tupleから除外します
	RANK_OTHER_PROVIDER,
	/// より低rankでも別packed版のnodeは元tupleから除外します
	RANK_OTHER_VERSION,
	/// 別日付の低rankによる前段監査と厳密bindingの不一致を拒否します
	RANK_OTHER_DATE,
	/// 別完全INF pathの低rankによる前段監査と厳密bindingの不一致を拒否します
	RANK_OTHER_INF,
	/// 二番目一致nodeのrankだけをACCESS_DENIEDで拒否します
	RANK_LATE_ERROR,
	/// 二番目nodeのdetailをREAD_FAULTで拒否します
	RANK_LATE_DETAIL_ERROR,
	/// 二件の後の列挙を正常終端ではなくIO_DEVICEで拒否します
	RANK_ENUMERATION_ERROR,
	/// 512件を返し正常終端の上限内確認を不成立にします
	RANK_ENUMERATION_LIMIT,
	/// 元単一INFの互換nodeを正式な空終端にします
	RANK_NO_CANDIDATE,
	/// 公表後だけ別nodeのrankを下げ、元winnerを失効させます
	RANK_WINNER_CHANGED,
	/// 公表後だけ最小rankを同点にします
	RANK_TIE_CHANGED,
	/// 登録先だけ別nodeをより低rankへ変更します
	RANK_STAGE_BETTER,
	/// 登録先だけ最小rankを同点にします
	RANK_STAGE_TIED,
	/// 復元BEGINの元service disabledだけを返す有限入力です
	RESTORE_DISABLED,
	/// 第二対象のINF Class APIだけを元13で拒否します
	DIAG_CLASS_API,
	/// 第二対象のINF Class応答だけを内部13へ変えます
	DIAG_CLASS_VALUE,
	/// 第二対象のdetail APIを元13で拒否します
	DIAG_DETAIL_API,
	/// 第二対象のdetail FALSE/LastError0を返します
	DIAG_DETAIL_ZERO,
	/// 第二対象の成功detailへ空metadataを返します
	DIAG_DETAIL_EMPTY,
	/// 第二対象の完全rank監査で現在Classの元13を返します
	DIAG_CURRENT_PROPERTY,
	/// 第二対象の候補rank APIを元13で拒否します
	DIAG_RANK_API,
	/// SYSTEM Needsの元AddRegへ未採用SDK flagsを与え、混在全件READY停止を確認します
	NEEDS_ADDREG_FLAGS,
	/// 検証済みSYSTEMの型付き媒体登録を実parserへ渡す正例です
	NEEDS_SYSTEM_MEDIA,
	/// 同原SYSTEMの固定Windows登録を実parser/私有計画へ通します
	NEEDS_SYSTEM_REGISTRATION,
	/// 未登録の独自クラスをCode 28の元端末へ初回指定します
	DECLARATIVE_INITIAL,
	/// 同じ独自クラスを持つ既存端末で作用がない登録を確認します
	DECLARATIVE_REGISTERED,
	/// 同一INFの空サービス行だけに一致する端末です
	DECLARATIVE_NULL_ROW,
	/// 復旧後の最初の配置権限照合で元署名recordを失効させます
	DECLARATIVE_EXPIRED_BEFORE_STAGE,
	/// 配置後の指定導入権限照合で元署名recordを失効させます
	DECLARATIVE_EXPIRED_AFTER_STAGE,
	/// 配置中に対象の独自クラスが登録されます
	DECLARATIVE_CLASS_AFTER_STAGE,
	/// 登録先nodeだけが元行のCompatible ID順を逆に返します
	DECLARATIVE_ROW_AFTER_STAGE,
	/// 同じ登録INFとSYSに対してCATだけが別byteです
	DECLARATIVE_OTHER_CATALOG,
	/// 同じ登録INFとCATに対してSYSだけが別byteです
	DECLARATIVE_OTHER_DRIVER,
} ;
/** @brief 第一指定成功後だけ第二の元低位条件を変える有限なbatch拒否入力です */
enum class SignedIndexBindingBatchFault {
	/// 第一自身の変化だけを反映し、第二は未変更です
	NONE,
	/// 第二の実問題codeだけを変えます
	SECOND_STATE_CHANGED,
	/// 第二の候補nodeを正式な空終端へ変えます
	SECOND_RANK_UNKNOWN,
	/// 第二の元完全tupleへ同最良rank二nodeを返します
	SECOND_RANK_TIED,
	/// 第二の指定APIだけが元ERROR_ACCESS_DENIEDを返します
	SECOND_API_DENIED,
	/// 次の原record照合前に同保護INFの実byteを変えます
	CONTENT_CHANGED,
	/// 次の原record照合前に信頼fake UTCを原期限後へ進めます
	RECORD_EXPIRED,
} ;
/** @brief 元workerの低位callを同operation終端後だけ読み取る有限観測です */
struct SignedIndexBindingObservation {
	/// 指定INFのfake stage回数
	std::uint32_t							 stages{} ;
	/// 非null指定driverのfake DiInstallDevice回数
	std::uint32_t							 installs{} ;
	/// Fake Windows検索handle生成数
	std::uint32_t							 opens{} ;
	/// 同handleの解放数
	std::uint32_t							 closes{} ;
	/// 復旧fake開始数
	std::uint32_t							 restoreBegins{} ;
	/// 復旧fake終了数
	std::uint32_t							 restoreCompletes{} ;
	/// 元stageのexact INF path、指定node、provider、版、flagsを一致させた場合trueです
	bool									 specifiedBindingMatches{} ;
	/// 同workerの署名wrapper呼出し数。停止前だけ観測します
	driver_package_signature_detail::Receipt signature ;
	/// 各元deviceの指定導入call数です。未選択deviceの0を別観測します
	std::array<std::uint32_t, 2U>			 deviceInstalls{} ;
	/// 空pathとinstalled-only flagsを低位fakeで照合した現在node照会回数です
	std::uint32_t							 installedOnlyQueries{} ;
	/// Windowsの完全rankを同元compatible nodeへ照会した低位call数です
	std::uint32_t							 rankCalls{} ;
	/// 同元PACKAGE必要INFへの独立署名観測回数です
	std::uint32_t							 dependencyPackageObservations{} ;
	/// SYSTEM必要節の実payloadと既存宛先の全CAT検査回数です
	std::uint32_t							 dependencySystemEffectChecks{} ;
	/// SYSTEM必要INFをstageしようとした低位call数です。正常SYSTEMでは0を要求します
	std::uint32_t							 dependencySystemStageCalls{} ;
	/// 完全低位表のOS versionへ到達した呼出し数です
	std::uint32_t							 dependencyVersionCalls{} ;
	/// PACKAGE/SYSTEMを問わず依存INF署名へ到達した呼出し数です
	std::uint32_t							 dependencyInfCalls{} ;
	/// 依存CATの独立署名へ到達した呼出し数です
	std::uint32_t							 dependencyCatalogCalls{} ;
	/// 完全低位表の隔離Windows起点照会回数です
	std::uint32_t							 dependencyWindowsDirectoryCalls{} ;
	/// SYSTEM INFの対応Storeを独立に再照会した回数です
	std::uint32_t							 dependencyDriverStoreCalls{} ;
	/// 元署名応答のCAT/署名者のarray内有限NULと非空条件が全callで成立した場合trueです
	bool									 dependencySignerResponsesValid{true} ;
	/// PACKAGE署名応答のCAT終端/署名者終端/非空二条件を各bitへ記録します
	std::uint32_t							 dependencySignerMask{} ;
	/// 指定device再確認と分ける全present inventory開始数です。自動全scanの増分を確認します
	std::uint32_t							 allPresentInventoryOpens{} ;
	/// 登録Extensionへの変更権限openを試みた回数です
	std::uint32_t							 registeredExtensionProbes{} ;
	/// 実file共有規則が変更権限openを拒否した回数です
	std::uint32_t							 registeredExtensionBlocked{} ;
	/// 最後の変更権限openの元Windows診断です
	DWORD									 registeredExtensionError{} ;
	/// 各probe前後の登録INF全byte hashが一致した場合trueです
	bool									 registeredExtensionBytesUnchanged{true} ;
	/// 元base現在版が候補1.0.0.0と同版に固定された場合trueです
	bool									 baseInitiallySameVersion{} ;
	/// 混在条件だけの明示fake WUA導入数です。実WUA APIは呼びません
	std::uint32_t							 managedInstalls{} ;
	/// MTDだけの元copy DIF、制御commit、選択DIFです
	std::uint32_t							 mtdFilesDifs{} ;
	/// MTD制御queueのcommit数です
	std::uint32_t							 mtdCommits{} ;
	/// MTD選択DIFの呼出し数です
	std::uint32_t							 mtdInstallDifs{} ;
	/// 低位fakeが所有領域外への操作を拒否した場合trueです
	bool									 mtdOutsideOwned{} ;
	/// 復旧成立前に共有先へ到達した場合trueです
	bool									 mtdBeforeRestoreAccess{} ;
	/// 旧DiInstallDevice fakeに到達した回数です
	std::uint32_t							 legacyInstalls{} ;
	/// 所有workspace内だけで独立に読んだtargetの存在と原byte一致です
	std::array<bool, 2U>					 mtdTargetExists{} ;
	/// 共有targetと原byteの一致です
	std::array<bool, 2U>					 mtdTargetMatches{} ;
	/// 既存共有targetの元file ID保持です
	std::array<bool, 2U>					 mtdTargetPriorIdPreserved{} ;
	/// 競合または既存の異byteが保持された場合trueです
	bool									 mtdForeignPreserved{} ;
	/// 所有workspace内SYSの新byte又は旧byteの観測です
	bool									 mtdSysMatches{} ;
	/// SYSが旧byteのままである観測です
	bool									 mtdSysOldMatches{} ;
	/// 実fake子scope中の元proofと独立拒否が成立したbit集合です
	std::uint32_t							 requiredChildProofChecks{} ;
	/// 同元proofを完全fake低位から観測した回数です
	std::uint32_t							 requiredChildProofRuns{} ;
	/// 必要SWC子に指定された個別fake API回数です
	std::array<std::uint32_t, 2U>			 requiredChildInstalls{} ;
	/// 衝突entryを同worker低位から再確認した回数です
	std::uint32_t							 requiredChildCollisionChecks{} ;
	/// 最後の確認で既存entryのidentityと内容が保持された場合trueです
	bool									 requiredChildCollisionPreserved{} ;
	/// 復旧成立後、最初のstageより前に登録guardがWindows rootを取得した回数です
	std::uint32_t							 declarativePreStageRootReads{} ;
	/// 元OEM INFとFileRepositoryの対応を照会した回数です
	std::uint32_t							 declarativeStoreReads{} ;
} ;
/** @brief 完全installer低位表の非機密観測です */
struct SignedIndexInstallerObservation {
	/// 実processを作らない低位fake呼出し数です
	std::uint32_t launches{} ;
	/// 同process/thread二handleのfake解放数です
	std::uint32_t closes{} ;
	/// 全原byte・policy・exact command条件を満たした場合trueです
	bool		  valid{true} ;
} ;
/** @brief 完全低位fakeと実command queueを所有する内部fixtureです */
struct SignedIndexBindingWorker {
	/// stage-only import→base→flags0指定の元呼出し列です。stop/join後だけ読みます
	std::function<std::vector<std::wstring>()>				observeStorageCalls ;
	/// 同workerの元file hash/節読取をstop/join後だけ参照します
	std::function<std::set<std::wstring>()>					observeOriginalSections ;
	/// 同期済みの実NativeLoader全成功結果だけを私有資格へcopyします
	std::function<std::vector<InfDependencyNativeResult>()> observeOriginalEffects ;
	/// 原caseでREADY後だけ安定service観測の差を注入します
	std::function<void()>									changeOriginalEvidence ;
	/// 原四deviceの指定callを同operation終端後だけ読む観測です
	std::function<std::array<std::uint32_t, 4U>()>			observeOriginalNative ;
	/// 同worker終端後だけ読む完全installer低位観測です
	std::function<SignedIndexInstallerObservation()>		observeInstaller ;
	/// Windowと同じ実worker。停止後は署名receiptを参照しません
	std::unique_ptr<ProviderWorker>							worker ;
	/// 同operation終端後かつworker停止前の同期観測関数
	std::function<SignedIndexBindingObservation()>			observe ;
	/// Workerをstop/joinした後だけ読む低位counterです。破棄済み署名scopeを参照しません
	std::function<SignedIndexBindingObservation()>			observeAfterStop ;
	/// Worker停止後に全固定集合と登録INFの変更非共有handle解放を確認します。署名pointerを参照しません
	std::function<bool()>									allNativeHandlesClosed ;
	/// 結果DTOに触れず、選択後の原native状態だけを変更します
	std::function<void()>									changeNativeState ;
} ;
//------------------------------------------------------------------------------
/**
 * @brief 二deviceまでの固定低位Windows境界を実workerへ結びます
 * @param[in] services 真署名隔離store・完全HTTP・固定UTCの所有callbackです
 * @param[in] zip 全member hashを固定する非空原ZIPです。欠損CAT負例は期待表だけを完全にします
 * @param[in] partial 二record/二deviceを作ります。共有正常条件以外では二番目指定導入だけを失敗させます
 * @param[in] restoreFailure 復旧開始を拒否しProviderへ到達させません
 * @param[in] stagingFailure SetupCopyOEMInfWだけを元ERROR_ACCESS_DENIEDで拒否します
 * @param[in] nativeCase 元Windows property/node/rank/登録先へ与える有限状態です
 * @param[in] installerPayload 原実byteを完全署名/起動fakeで確認する架空EXE/MSIです
 * @param[in] observeWorkerStart 低位署名scope開始時の同期観測です。空は何もしません。Worker停止まで所有し、callback自身が借用stateの寿命を保持
 *                   します。署名検証の返却値を変更しません
 * @param[in] beforeRestore fake復旧開始直前の有限な同期callbackです。空は何もしません。同workerだけが呼び、callbackは借用状態を所有します。例外は
 *                   fake復旧失敗へ変換します
 * @param[in] reflectOwnInstall 指定API成功後に当該deviceだけの現在状態を反映する場合trueです
 * @param[in] batchFault 第一指定成功後だけ第二または元byte/期限へ与える低位拒否入力です
 * @param[in] localDriverCandidates 同じ二nativeの互換Driver Store新版を発行する有限条件です
 * @param[in] noReboot この正常caseだけ再起動要求を返さない場合trueです
 * @param[in] opaqueCompatibleId 非空時はWindows側Compatible IDだけへ同じASCII literalを返します
 * @param[in] original 元公開record/原archiveの完全私有入力です。nullは既架空fixtureです
 * @param[in] mtdScenario MTD同原copyにだけ与える低位fake条件です
 * @return 実workerと非機密call観測。Native成功fallbackはありません
 */
//------------------------------------------------------------------------------
[[nodiscard]] SignedIndexBindingWorker makeSignedIndexBindingWorker(
	provider_worker_index_detail::Services services, std::string_view zip, bool partial = false,
	bool restoreFailure = false, bool stagingFailure = false,
	SignedIndexBindingNativeCase nativeCase = SignedIndexBindingNativeCase::NORMAL,
	std::string_view installerPayload = {}, std::function<void()> observeWorkerStart = {},
	std::function<void()> beforeRestore = {}, bool reflectOwnInstall = false,
	SignedIndexBindingBatchFault batchFault = SignedIndexBindingBatchFault::NONE,
	bool localDriverCandidates = false, bool noReboot = false, std::wstring opaqueCompatibleId = {},
	const OriginalSelectionBindingInput *original	 = nullptr,
	MtdFixtureScenario					 mtdScenario = MtdFixtureScenario::BOTH_ABSENT) ;
//------------------------------------------------------------------------------
/**
 * @brief 真署名reload・実HTTP fake・正常ZIPを通常本体へ接続します
 * @param[in,out] context Assertion正本です
 * @param[in] services 真署名store・固定UTC・完全HTTPの依存です
 * @param[in] zip 非空INF/SYS/CATの実原containerです
 * @param[in] network Net classの固定fixtureならtrueです
 */
//------------------------------------------------------------------------------
void						 runSignedIndexCandidateBindingTests( TestContext						   &context,
																 provider_worker_index_detail::Services services,
																 std::string_view zip, bool network = false) ;

//------------------------------------------------------------------------------
/**
 * @brief 現存する独立SoftwareComponentの通常更新準備と同版保留を確認します
 * @param[in,out] context 候補発行と低位呼出しを検証する集計先です
 * @param[in] store 同じ人工配布物に結合した署名済み索引です
 * @param[in] nowUtc 署名と取得許可の有効期間内に固定した時刻です
 * @param[in] zip 一つのSoftwareComponent INFに閉じた人工配布物です
 * @note 実際のWindows変更を行わず、取得準備完了までを完全fakeで確認します
 */
//------------------------------------------------------------------------------
void						 runIndependentComponentConsumerBinding( TestContext								&context,
																	const std::shared_ptr<SignedIndexStore> &store,
																	std::chrono::sys_seconds nowUtc, std::string_view zip) ;

// 同じ署名済み配布物を一度ずつ取得する独自クラス試験の分母です
inline constexpr std::size_t DECLARATIVE_BINDING_CASE_COUNT = 9U ;
//------------------------------------------------------------------------------
/**
 * @brief 独自クラスの元署名recordから端末照合と明示した指定導入を検証します
 * @param[in,out] context 各ケースの候補・同意・低位操作回数の集計先です
 * @param[in] services RAM署名store・固定時計・完全HTTP fakeを持つworker入力です
 * @param[in] zip 非実行の人工INF・CAT・SYSを含む元配布物です
 */
//------------------------------------------------------------------------------
void						 runDeclarativeClassBindingCases( TestContext						   &context,
															 provider_worker_index_detail::Services services,
															 std::string_view						zip) ;

/** @brief storage全native fakeの期待値だけです。製品の入力や許可へ渡しません */
struct StorageBindingTestInput {
	/// 低位Windows表へだけ注入する原状態です
	SignedIndexBindingNativeCase nativeCase{SignedIndexBindingNativeCase::NORMAL} ;
	/// 元通常publicationに期待する唯一候補です
	bool						 qualified{true} ;
	/// 既復旧開始だけを拒否する負例です
	bool						 restoreFailure{} ;
	/// 全stageを元ACCESS_DENIEDで拒否します
	bool						 stagingFailure{} ;
	/// 取得後に原低位状態だけを変更します
	bool						 changeNative{} ;
	/// 指定API成功後の自deviceだけを反映します
	bool						 reflectOwnInstall{true} ;
	/// 元native再起動値をFALSEへ固定します
	bool						 noReboot{} ;
	/// 元stageの期待呼出し数です
	std::size_t					 stages{1U} ;
	/// 元native指定導入の期待呼出し数です
	std::size_t					 installs{1U} ;
	/// 元選択で必要なstage-only import件数です
	std::size_t					 imports{} ;
	/// 元API/復旧を含む最終期待結果です
	bool						 succeeded{true} ;
	/// 拒否が別の早期素材失敗でないことを確認する元code/固定段階です
	std::optional<NativeError>	 rejectionError ;
	/// 元publicationの固定拒否段階です
	std::optional<std::uint32_t> rejectionStage ;
	/// 指定したstage/API失敗の元HRESULTです
	std::optional<NativeError>	 executionError ;
	/// 元Areca相当の全raw行と型を独立literalへ照合します
	bool						 arecaEquivalent{} ;
	/// MTDだけの独立した低位I/Oとqueue条件です
	MtdFixtureScenario			 mtdScenario{MtdFixtureScenario::BOTH_ABSENT} ;
	/// 内容検査の元失敗をpublication拒否と分けます
	std::optional<NativeError>	 contentError ;
} ;

//------------------------------------------------------------------------------
/**
 * @brief storageを通常索引/同意/復旧/登録guard/flags0指定と元結果まで通します
 * @param[in,out] context 有限assertion集計です
 * @param[in] services 真署名隔離storeと完全HTTPです
 * @param[in] zip 全原byteへ固定した人工driver archiveです
 * @param[in] expected 低位注入と独立した期待呼出し/結果です
 * @note 同deviceの元候補を使い、実driver install/復元/HTTPへfallbackしません
 */
//------------------------------------------------------------------------------
void runStorageDriverBindingCase( TestContext						   &context,
								 provider_worker_index_detail::Services services,
								 std::string_view zip, const StorageBindingTestInput &expected) ;

//------------------------------------------------------------------------------
/**
 * @brief 同原storage archiveを完全fake HTTPと通常workerへ接続します
 * @param[in,out] context 元assertion集計です
 * @param[in] store RAM署名/隔離保存済み元索引です
 * @param[in] nowUtc 元索引と同じ信頼時刻です
 * @param[in] zip 元期待hashと同じ人工原archiveです
 * @param[in] expected 低位注入と独立した期待値です
 * @note 製品authority、実通信、実導入を使いません
 */
//------------------------------------------------------------------------------
void runNormalStorageDriverBindingCase( TestContext						&context,
									   std::shared_ptr<SignedIndexStore> store,
									   std::chrono::sys_seconds nowUtc, const std::string &zip,
									   const StorageBindingTestInput &expected) ;
//------------------------------------------------------------------------------
/**
 * @brief 有効な同一storage原byteの内容型/用途偽造から導入資格が生じないことを検査します
 * @param[in,out] context 原assertion集計です
 * @param[in] zip 通常storage正例と同じ全原byteです
 * @note 隔離ADMIN内容と完全低位表だけを使い、登録/導入は常に0です
 */
//------------------------------------------------------------------------------
void runStorageAuthorizationBoundaryTests( TestContext &context, std::string_view zip) ;
//------------------------------------------------------------------------------
/**
 * @brief 既存完全fake HTTPを新正常候補fixtureへ結合します
 * @param[in,out] context Assertion正本です
 * @param[in] store 実commit/reload済み隔離索引storeです
 * @param[in] nowUtc 固定信頼UTCです
 * @param[in] zip 実原containerです
 * @param[in] network Net classの固定fixtureならtrueです
 * @param[in] declarative 独自クラスの実行行と空サービスを持つfixtureならtrueです
 */
//------------------------------------------------------------------------------
void runNormalSignedIndexCandidateBindingTests( TestContext						&context,
											   std::shared_ptr<SignedIndexStore> store,
											   std::chrono::sys_seconds			 nowUtc,
											   const std::string &zip, bool network = false,
											   bool declarative = false) ;

//------------------------------------------------------------------------------
/**
 * @brief 原recordと同owned INFの完全tupleを通常workerで非導入検証します
 * @param[in,out] context 元assertion集計先です
 * @param[in] store 原署名recordを保持する隔離storeです
 * @param[in] nowUtc 固定信頼UTCです
 * @param[in] zip 同実取得に返す人工archiveです
 * @param[in] references 元record/deviceへ結ばれる期待参照数です
 * @param[in] candidates 完全tuple一致後だけ発行される期待候補数です
 * @param[in] targets 同一既知payload共有後の期待取得数です
 * @param[in] resolution 指定時は元先頭参照の通常選択意図を解決し、この状態を確認します
 * @param[in] failure 0は通常、1はscan後の失効、2は原payload一byte改変です
 * @note 完全HTTP/署名/Windows低位fakeを使い、導入/復旧を呼びません
 */
//------------------------------------------------------------------------------
void runNormalIndexIdentityBindingCase(
	TestContext &context, std::shared_ptr<SignedIndexStore> store, std::chrono::sys_seconds nowUtc,
	const std::string &zip, std::size_t references, std::size_t candidates, std::size_t targets,
	std::optional<PreparedInstallResolutionState> resolution = std::nullopt, unsigned failure = 0U) ;

/** @brief 実producerが生成した公開identityを持つ架空local deviceです */
struct DistributionBindingDevice {
	/// 同じ原INFから生成した公開Hardware IDです
	std::wstring hardwareId ;
	/// 同じ原INFの完全相対名です
	std::wstring infIdentity ;
	/// 同じ原INFのModels節です
	std::wstring modelSection ;
	/// 同じ原INFから生成した公開driver版です。fake nodeは別に実本文を読みます
	std::wstring expectedVersion ;
	/// 元公開Class GUIDです。空は従来の人工Net/Portsです
	std::wstring classGuid ;
	/// 元INFのClass名です。空は従来の人工classです
	std::wstring className ;
} ;
/** @brief 原三archiveと四つの人工現在nodeを既低位表へ結ぶ有限設定です */
struct OriginalSelectionBindingInput {
	/// 四managedだけに元API失敗を返す部分実行の固定負例です
	bool															  managedFailure{} ;
	/// 両SYSTEM検索候補を明示不在にする負例の原basenameです。空は正常です
	std::wstring													  unavailableSystemInf ;
	/// 第一～第三だけを選択し第四は未選択に保つ人工nodeです
	std::vector<DistributionBindingDevice>							  devices ;
	/// 原INF hashと同原CAT位置のmetadata bootstrapです
	std::vector<driver_package_signature_detail::OriginalInfMetadata> infs ;
	/// 同原SYSTEM INF/必要copyを所有Storeへ配置する相対名とread-only原file対です
	std::vector<std::pair<std::wstring, std::wstring>>				  systemStoreFiles ;
	/// 不足する現提供位置だけのcanonical pathと同所有Store相対名です
	std::vector<std::pair<std::wstring, std::wstring>>				  providedProjection ;
} ;
//------------------------------------------------------------------------------
/**
 * @brief 実producerの原byteと三deviceを通常workerの候補publicationまで通します
 * @param[in,out] context 元assertion集計先です
 * @param[in] services RAM認証隔離store・完全HTTP・固定UTCの所有依存です
 * @param[in] zipA A二製品が共有する原archiveです
 * @param[in] zipB B一製品の別原archiveです
 * @param[in] devices 同じ認証recordから読んだ三identityです
 * @param[in] scenario 0は正常、1は初回、2はID、3はClass、4はINF path、5はrank、6はCAT hash、7は現在状態未知です
 */
//------------------------------------------------------------------------------
void runDistributionApplicationBindingTests( TestContext							  &context,
											provider_worker_index_detail::Services services,
											const std::string &zipA, const std::string &zipB,
											std::vector<DistributionBindingDevice> devices,
											unsigned							   scenario) ;
//------------------------------------------------------------------------------
/**
 * @brief 同じ原archiveを既存完全HTTP fixtureと通常workerへ固定します
 * @param[in,out] context 元assertion集計先です
 * @param[in] store 原producer manifest/GZipを認証・保存した隔離storeです
 * @param[in] nowUtc 信頼UTCです
 * @param[in] zipA A共通archiveの原byteです
 * @param[in] zipB B別archiveの原byteです
 * @param[in] devices 認証record由来の新しい架空local identityです
 */
//------------------------------------------------------------------------------
void runNormalDistributionApplicationTests( TestContext						&context,
										   std::shared_ptr<SignedIndexStore> store,
										   std::chrono::sys_seconds nowUtc, const std::string &zipA,
										   const std::string					 &zipB,
										   std::vector<DistributionBindingDevice> devices) ;
//------------------------------------------------------------------------------
/**
 * @brief 元Intel archiveを明示fake deviceと通常workerへ結び、native内容署名を検査します
 * @param[in,out] context 元assertion集計先です
 * @param[in] services RAM署名store・明示historical UTC・完全fake HTTPの所有依存です
 * @param[in] device 原公開tupleから明示した一架空deviceです。実端末ではありません
 * @param[in] scenario 0は正常、1は誤archive byte、2は同意欠落、3は原ID集合欠損の別copyです
 * @note 実Windows署名APIを使い、実導入/復旧/実inventoryは行いません
 */
//------------------------------------------------------------------------------
void runNativeIntelArchiveBindingCase( TestContext							&context,
									  provider_worker_index_detail::Services services,
									  DistributionBindingDevice device, unsigned scenario) ;
//------------------------------------------------------------------------------
/**
 * @brief 原archive/規約byteを既存完全fake HTTPへ固定します
 * @param[in,out] context 元assertion集計先です
 * @param[in] store 同原recordをRAM署名・隔離保存したownerです
 * @param[in] replayUtc 原publication秒の明示historical fake時刻です
 * @param[in] archive 元40477087Bの未変更archiveです
 * @param[in] terms 原HTTP bodyの未変更byteです
 * @param[in] device 元recordの一IDだけを持つ明示fake deviceです
 * @param[in] scenario 0正常、1誤byte、2同意欠落、3完全tuple拒否です
 */
//------------------------------------------------------------------------------
void runNormalNativeIntelArchiveCase( TestContext &context, std::shared_ptr<SignedIndexStore> store,
									 std::chrono::sys_seconds replayUtc, const std::string &archive,
									 const std::string &terms, DistributionBindingDevice device,
									 unsigned scenario) ;
#endif	// defined(DRIVERCRATE_INTERNAL_INDEX_TESTS)
}
