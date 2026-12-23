//------------------------------------------------------------------------------
/**
 * @file test_main.cpp
 * @brief DriverCrate単体試験エントリーポイント
 * @version 01.60.00
 * @date 2026/11/11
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
 * Ver.0.1.0    Shunji Ogawa  2026/09/01  新規作成
 * Ver.0.1.0    Shunji Ogawa  2026/09/06  公式MSI stream試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  WinOF-2 driver閉包試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  WinOF-2内容・適用性監査試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  公式release端末内観測試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  公式release観測永続化試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/07  Local probe試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/08  Live検索ASCII診断試験を追加
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  承認済みコーディング書式へ統一
 * Ver.0.1.0    Shunji Ogawa  2026/09/10  段階別計測の非通信試験を追加
 * </pre>
 *
 * @par 更新履歴
 * <pre>
 * VerNo.       author        update      comment
 * Ver.01.00.00 Shunji Ogawa  2026/09/11  新規作成
 * Ver.01.00.01 Shunji Ogawa  2026/09/12  情報検索専用の型と拒否境界を追加
 * Ver.01.01.00 Shunji Ogawa  2026/09/14  非導入Local AIの有限境界試験を追加
 * Ver.01.02.00 Shunji Ogawa  2026/09/15  公式探索の固定評価集合fixtureを追加
 * Ver.01.03.00 Shunji Ogawa  2026/09/15  Record限定download grant試験を追加
 * Ver.01.04.00 Shunji Ogawa  2026/09/15  委譲取得と共通package検査の接続試験を追加
 * Ver.01.05.00 Shunji Ogawa  2026/09/15  公式record payload三方式のrouting試験を追加
 * Ver.01.06.00 Shunji Ogawa  2026/09/15  公式自動探索Core境界試験を追加
 * Ver.01.07.00 Shunji Ogawa  2026/09/15  公式自動探索固定root adapter試験を追加
 * Ver.01.08.00 Shunji Ogawa  2026/09/15  組み込み自動探索registration接続試験を追加
 * Ver.01.09.00 Shunji Ogawa  2026/09/15  自動探索EULA完全一致group試験を追加
 * Ver.01.10.00 Shunji Ogawa  2026/09/20  保存graph評価core試験を追加
 * Ver.01.11.00 Shunji Ogawa  2026/09/20  保存graph入力・GPU接続と非導入検証を追加
 * Ver.01.12.00 Shunji Ogawa  2026/09/20  AI選択と公式検査用取得の接続試験を追加
 * Ver.01.13.00 Shunji Ogawa  2026/09/21  目的照合offline再生codec試験を追加
 * Ver.01.14.00 Shunji Ogawa  2026/09/22  静的HTML正規化試験を追加
 * Ver.01.15.00 Shunji Ogawa  2026/09/22  Live HTML公式GETの非通信試験を追加
 * Ver.01.16.00 Shunji Ogawa  2026/09/23  Intel EXE取得専用parser試験を追加
 * Ver.01.17.00 Shunji Ogawa  2026/09/28  Intel製品identityの有限解析試験を追加
 * Ver.01.17.01 Shunji Ogawa  2026/10/02  AI依存を撤去し非AI共通処理と試験を維持
 * Ver.01.18.00 Shunji Ogawa  2026/10/05  保守専用PE内表の回帰を追加
 * Ver.01.19.00 Shunji Ogawa  2026/10/05  索引hintと通常検査の非導入結合回帰を追加
 * Ver.01.20.00 Shunji Ogawa  2026/10/11  原byte署名manifestの実CNG回帰を追加
 * Ver.01.21.00 Shunji Ogawa  2026/10/11  固定GZip asset byteの別native回帰groupを追加
 * Ver.01.22.00 Shunji Ogawa  2026/10/11  署名済み配布record schemaの独立回帰groupを追加
 * Ver.01.23.00 Shunji Ogawa  2026/10/11  隔離diskの署名索引保護保存groupを追加
 * Ver.01.24.00 Shunji Ogawa  2026/10/11  保存snapshot公開ID照合groupと限定実行を追加
 * Ver.01.25.00 Shunji Ogawa  2026/10/12  同署名索引候補の所有・表示・指定導入境界を接続
 * Ver.01.26.00 Shunji Ogawa  2026/10/12  変更module独立targetと通常全groupの分母を分離
 * Ver.01.27.00 Shunji Ogawa  2026/10/15  公式policy groupの限定再現引数を追加
 * Ver.01.27.01 Shunji Ogawa  2026/10/15  全体INF件数の正負再現groupを追加
 * Ver.01.27.02 Shunji Ogawa  2026/10/16  RAM manifest認証groupの限定実行入口を追加
 * Ver.01.28.00 Shunji Ogawa  2026/10/16  固定GitHub refreshの完全fake回帰入口を追加
 * Ver.01.29.00 Shunji Ogawa  2026/10/16  通常索引refreshと非通信worker/UI境界を接続
 * Ver.01.30.00 Shunji Ogawa  2026/10/17  署名索引のHTTP・実容量三group限定入口を追加
 * Ver.01.31.00 Shunji Ogawa  2026/10/19  保護storeと認証移動の限定回帰入口を追加
 * Ver.01.32.00 Shunji Ogawa  2026/10/23  共通record値codecの限定回帰入口を追加
 * Ver.01.33.00 Shunji Ogawa  2026/10/23  実producer原manifest/GZipから候補までの有限入口を追加
 * Ver.01.33.01 Shunji Ogawa  2026/10/24 現行仕様へ限定し旧版専用の入口・移動を整理
 * Ver.01.34.00 Shunji Ogawa  2026/10/24  同集合の未照合native一recordを保持するfixture入口
 * Ver.01.35.00 Shunji Ogawa  2026/10/24  元Intel archiveの明示historical一件試験入口を追加
 * Ver.01.36.00 Shunji Ogawa  2026/10/26  Ethernet公開hashの非通信関連回帰入口を追加
 * Ver.01.37.00 Shunji Ogawa  2026/10/26 新metadata生成索引の原byteを通常reader/候補adapterへ接続
 * Ver.01.38.00 Shunji Ogawa  2026/11/03  共通package内容の限定回帰入口を追加
 * Ver.01.39.00 Shunji Ogawa  2026/11/03  匿名CDNの同record二要求と有限予約を接続
 * Ver.01.40.00 Shunji Ogawa  2026/11/06  driver DATA通常経路の非対話局所入口を追加
 * Ver.01.41.00 Shunji Ogawa  2026/11/07  全体容量・所有stateと有限進行の契約へ整合
 * Ver.01.42.00 Shunji Ogawa  2026/11/09  導入後native対応の限定selectorを追加
 * Ver.01.43.00 Shunji Ogawa  2026/11/10  対象限定の完了更新と未処理所有・本体再検証を接続
 * Ver.01.44.00 Shunji Ogawa  2026/11/10  最新実確認の選択表示と日内復元保護の実在再利用を接続
 * Ver.01.44.01 Shunji Ogawa  2026/11/11  aggregate専用の二試験selectorを既分岐内に移動
 * Ver.01.44.02 Shunji Ogawa  2026/11/12  コメント末尾と初回履歴の表記を統一
 * Ver.01.44.03 Shunji Ogawa  2026/11/12  外側tupleの取得予約と開始拒否の原理由を接続
 * Ver.01.44.04 Shunji Ogawa  2026/11/13  bounded opaque PnP IDのrank照合と限定回帰を接続
 * Ver.01.45.00 Shunji Ogawa  2026/11/16  storage通常選択と完全native表の正負・原結果を検証
 * Ver.01.46.00 Shunji Ogawa  2026/11/17  所有workspace限定のMTD file I/Oを個別に実行
 * Ver.01.47.00 Shunji Ogawa  2026/11/17  MTD完全操作と旧通常controlを個別に実行
 * Ver.01.48.00 Shunji Ogawa  2026/11/18  限定registry-onlyの実reader/閉包と導入拒否を有限回帰
 * Ver.01.49.00 Shunji Ogawa  2026/11/19  正規Client26200条件の限定consumer selectorを追加
 * Ver.01.50.00 Shunji Ogawa  2026/11/19  24H2最低26100の独立回帰と旧条件を接続
 * Ver.01.51.00 Shunji Ogawa  2026/11/19  収集プロパティページの独立回帰を通常unitから実行
 * Ver.01.52.00 Shunji Ogawa  2026/11/19  索引追加欄の署名済み運搬試験を個別実行
 * Ver.01.53.00 Shunji Ogawa  2026/11/19  索引の原レコード検査を両試験targetから個別実行
 * Ver.01.54.00 Shunji Ogawa  2026/11/19  既存本文と追加索引を照合する私有試験入口を追加
 * Ver.01.55.00 Shunji Ogawa  2026/11/19  保存AWS原索引の通常取得計画を個別実行
 * Ver.01.56.00 Shunji Ogawa  2026/11/19  独自クラスの元署名・通常worker試験を個別実行
 * Ver.01.57.00 Shunji Ogawa  2026/11/22  保存した私有ZIP規約の通常取得試験を個別実行
 * Ver.01.58.00 Shunji Ogawa  2026/11/27  付随INF付きDisplay更新の個別回帰試験を追加
 * Ver.01.59.00 Shunji Ogawa  2026/12/23  取得元の選択と通信待ちの限定試験を追加
 * Ver.01.60.00 Shunji Ogawa  2026/12/23  取得元の限定試験を通常版だけに分離
 * </pre>
 *
 * @note 全unit test groupを順に実行し、process終了codeを返します
 */
//------------------------------------------------------------------------------

#include "amd_catalog_parser_tests.h"
#include "asix_catalog_parser_tests.h"
#include "asrock_catalog_parser_tests.h"
#include "asrock_system_identity_tests.h"
#include "asus_catalog_parser_tests.h"
#include "asus_system_identity_tests.h"
#include "broadcom_official_provider_tests.h"
#include "candidate_audit_tests.h"
#include "official_workflow_evaluation_tests.h"
#include "candidate_selection_tests.h"
#include "candidate_source_group_tests.h"
#include "dell_catalog_parser_tests.h"
#include "dell_server_catalog_parser_tests.h"
#include "hp_catalog_parser_tests.h"
#include "intel_ethernet_server_page_parser_tests.h"
#include "intel_collector_identity_parser_tests.h"
#include "intel_wireless_package_tests.h"
#include "intel_wireless_page_parser_tests.h"
#include "intel_download_only_page_tests.h"
#include "lenovo_catalog_parser_tests.h"
#include "live_search_diagnostics_tests.h"
#include "local_coverage_tests.h"
#include "metadata_search_tests.h"
#include "metadata_search_runner_tests.h"
#include "metadata_search_budget_tests.h"
#include "metadata_search_http_tests.h"
#include "metadata_inventory_tests.h"
#include "nvidia_catalog_parser_tests.h"
#include "nvidia_winof2_catalog_parser_tests.h"
#include "nvidia_winof2_driver_audit_tests.h"
#include "nvidia_winof2_driver_package_tests.h"
#include "official_acquisition_tests.h"
#include "official_delegated_package_inspection_tests.h"
#include "official_discovery_tests.h"
#include "official_discovery_eula_tests.h"
#include "official_discovery_provider_adapter_tests.h"
#include "official_discovery_record_adapter_tests.h"
#include "official_download_grant_tests.h"
#include "official_driver_closure_tests.h"
#include "official_driver_package_tests.h"
#include "official_driver_rank_tests.h"
#include "official_gzip_tests.h"
#include "official_msi_tests.h"
#include "official_preparation_operation_tests.h"
#include "official_preparation_tests.h"
#include "official_prepared_acquisition_tests.h"
#include "official_record_payload_routing_tests.h"
#include "official_release_local_probe_tests.h"
#include "official_release_metadata_tests.h"
#include "official_release_observation_store_tests.h"
#include "official_release_observation_tests.h"
#include "official_seven_zip_tests.h"
#include "official_sfx_tests.h"
#include "maintenance_embedded_file_table_tests.h"
#include "indexed_driver_package_inspection_tests.h"
#include "official_source_policy_tests.h"
#include "official_validation_tests.h"
#include "official_zip_tests.h"
#include "openpgp_signature_verifier_tests.h"
#include "signed_index_manifest_tests.h"
#include "signed_index_refresh_tests.h"
#include "operation_controller_tests.h"
#include "package_selection_tests.h"
#include "platform/com_raii.h"
#include "prepared_audit_display_tests.h"
#include "prolific_official_provider_tests.h"
#include "prolific_serial_package_tests.h"
#include "protected_install_tests.h"
#include "provider_preparation_worker_tests.h"
#include "provider_registry_tests.h"
#include "scan_measurement_diagnostics_tests.h"
#include "scan_measurement_tests.h"
#include "silicon_labs_official_provider_tests.h"
#include "silicon_labs_serial_package_tests.h"
#include "test_framework.h"
#include "user_selected_inf_package_provider_tests.h"
#include "vaio_catalog_parser_tests.h"
#include "wch_official_provider_tests.h"
#include "wch_serial_package_tests.h"
#include "windows_update_provider_tests.h"

#include <exception>
#include <charconv>
#include <Windows.h>
#include <crtdbg.h>
#include <cstdlib>
#include <iostream>
#include <string_view>

//------------------------------------------------------------------------------
/**
 * @brief 全 unit test group を実行して process result を返す
 * @param[in] argc 引数数。限定group指定は2です
 * @param[in] argv Process寿命の引数。限定指定以外は全groupを実行します
 * @return 全 assertion 成功時は 0、それ以外は 1
 */
//------------------------------------------------------------------------------
int main( const int argc, const char *const argv[])
{
	_set_error_mode( _OUT_TO_STDERR) ;
	SetErrorMode( SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX) ;
	_set_abort_behavior( 0U, _WRITE_ABORT_MSG | _CALL_REPORTFAULT) ;
#if defined( _DEBUG)
	_CrtSetReportMode( _CRT_ERROR, _CRTDBG_MODE_FILE) ;
	_CrtSetReportFile( _CRT_ERROR, _CRTDBG_FILE_STDERR) ;
	_CrtSetReportMode( _CRT_ASSERT, _CRTDBG_MODE_FILE) ;
	_CrtSetReportFile( _CRT_ASSERT, _CRTDBG_FILE_STDERR) ;
#endif
	drivercrate::test::TestContext	context ;							// 全test groupのassertion集計先
	const drivercrate::ComApartment apartment( COINIT_MULTITHREADED) ;	// Test process全体のCOM MTA
	// COMが初期化できないthreadでは検証対象を呼び出さず、初期化失敗として試験を終了する
	if( FAILED( apartment.result())) {
		std::cerr << "COM initialization failed: " << apartment.result() << '\n' ;
		return 1 ;
	}

	try {
#if !defined( DRIVERCRATE_INDEX_BINDING_STANDALONE)
		// 新形式の実閉包だけを有限に実行し、default/旧別suiteへ進みません
		if( argc == 2 && std::string_view{argv[1]} == "--required-registry-system-content") {
			drivercrate::test::runRequiredRegistrySystemContentTests( context) ;
			std::cout << "RRS_CLOSURE_TOTAL assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realInstall=0\n" ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 通常の取得元と明示測定、同期受信上限を外部通信なしで照合する
		if( argc == 2 && std::string_view{argv[1]} == "--metadata-source-policy") {
			drivercrate::test::runProviderRegistryTests( context) ;
			drivercrate::test::runMetadataSearchRunnerTests( context) ;
			drivercrate::test::runScanMeasurementDiagnosticsTests( context) ;
			drivercrate::test::runMetadataSearchHttpTests( context) ;
			std::cout << "METADATA_SOURCE_POLICY assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << "\n" ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}
#endif
		// record数の独立境界だけを値codecへ渡し、実inventoryを起動しません
		if( argc == 2 && std::string_view{argv[1]} == "--index-capacity-records") {
			drivercrate::test::runIndexCapacityRecordCountTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 私有producer保存先だけをRAM認証と通常consumerへ接続します
		if( argc == 3 && std::string_view{argv[1]} == "--index-capacity-produced") {
			drivercrate::test::runIndexCapacityProducedConsumerTests(
				context, std::filesystem::path{argv[2]}) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 保持枠の独立fixtureだけを実行し、大規模生成を反復しません
		if( argc == 2 && std::string_view{argv[1]} == "--index-capacity-retained") {
			drivercrate::test::runIndexCapacityRetainedTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 容量fixtureの引数だけを閉検査し、誤指定から他suiteを起動しません
		if( argc > 1 && std::string_view{argv[1]} == "--index-capacity") {
			// 有限の明示入力/mode以外はnative処理を開始しません
			if( argc != 5) {
				return 2 ;
			}

			std::size_t			   count{} ;			// 元argvの有限公開ID件数です
			const std::string_view rawCount{argv[3]} ;	// 数字だけを許可する元引数です
			const auto parsed = std::from_chars( rawCount.data(), rawCount.data() + rawCount.size(),
												count) ;	// localeに依存しません
			const std::string_view mode{argv[4]} ;			// 機能時計と実時間を明示区分します
			// 正常/上限+1より大きい入力や未知modeを拒否します
			if( parsed.ec != std::errc{} || parsed.ptr != rawCount.data() + rawCount.size() ||
			   count > 1048577U ||
			   (mode != "functional" && mode != "real-small" && mode != "real-large" &&
				mode != "unknown-tail")) {
				return 2 ;
			}

			drivercrate::test::runIndexCapacityTests(
				context, std::filesystem::path{argv[2]}, count, mode == "real-large",
				mode == "real-small" || mode == "real-large", mode == "unknown-tail") ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 本変更の有限通常経路だけを既存全suiteから分離します
		if( argc == 2 && std::string_view( argv[1]) == "--windows-managed-driver-package") {
			drivercrate::test::runWindowsManagedDriverPackageFixtureTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 付随INFを持つ通常Display更新の受入を独立に実行します
		if( argc == 2 && std::string_view( argv[1]) == "--display-copyinf-binding") {
			drivercrate::test::runDisplayCopyInfBindingTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 取得だけの既存GET/form/grantを確認し、無関係なmetadata全体を再実行しない
		if( argc == 2 && std::string_view{argv[1]} == "--official-acquisition") {
			drivercrate::test::runOfficialDownloadGrantTests( context) ;
			drivercrate::test::runOfficialAcquisitionTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 通常workerと同じCOM-only MTAで匿名CDNの純粋codecだけを実行する
		if( argc == 2 && std::string_view{argv[1]} == "--asus-cdn-token") {
			drivercrate::test::runAsusCdnTokenTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 元Intel一件だけを明示historical/実署名adapterへ通し、実inventory/導入を呼びません
		if( argc == 7 && argv != nullptr &&
		   std::string_view{argv[1]} == "--distribution-application-native-archive-fixture" &&
		   (std::string_view{argv[6]} == "0" || std::string_view{argv[6]} == "1" ||
			std::string_view{argv[6]} == "2" || std::string_view{argv[6]} == "3")) {
			drivercrate::test::runNativeIntelArchiveFixtureTests(
				context, argv[2], argv[3], argv[4], argv[5],
				static_cast<unsigned>( argv[6][0] - '0')) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 同producerの原byteを指定する専用fixtureだけを全旧groupと分離して実行します
		if( argc == 5 && argv != nullptr &&
		   (std::string_view{argv[1]} == "--distribution-application-fixture" ||
			std::string_view{argv[1]} == "--distribution-application-native-merge-fixture" ||
			std::string_view{argv[1]} == "--metadata-bound-application-fixture")) {
			drivercrate::test::runDistributionApplicationFixtureTests(
				context, argv[2], argv[3], argv[4],
				std::string_view{argv[1]} == "--distribution-application-native-merge-fixture",
				std::string_view{argv[1]} == "--metadata-bound-application-fixture") ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 保存原取得に基づく追加索引だけを読み取る試験入口です
		if( argc == 5 && std::string_view{argv[1]} == "--signed-index-supplement-fixture") {
			drivercrate::test::runSignedIndexSupplementFixtureTests( context, argv[2], argv[3],
																	argv[4]) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 保存AWS原索引と取得計画を通常の実端末から隔離する試験入口です
		if( argc == 5 && std::string_view{argv[1]} == "--saved-aws-consumer-plan") {
			drivercrate::test::runSavedAwsConsumerPlanTests( context, argv[2], argv[3], argv[4]) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 共通record/descriptorの既存全条件と追加欄だけを実行します
		if( argc == 7 && std::string_view{argv[1]} == "--saved-archive-terms-consumer") {
			drivercrate::test::runSavedArchiveTermsConsumerTests( context, argv[2], argv[3], argv[4],
																 argv[5], argv[6]) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 共通record/descriptorの既存全条件と追加欄だけを実行します
		if( argc == 2 && std::string_view{argv[1]} == "--signed-index-records") {
			drivercrate::test::runSignedIndexRecordsTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 独立targetは変更moduleだけを固定順に実行し、通常aggregateと分離します
#if defined( DRIVERCRATE_INDEX_BINDING_STANDALONE)
		// 実署名とGZipを使用する既存のbyte検査だけを実行します
		if( argc == 2 && std::string_view{argv[1]} == "--signed-index-asset-bytes") {
			drivercrate::test::runSignedIndexAssetBytesTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 二十の26100入口と、製品変更前の旧項目拒否は別の閉modeです
		if( argc == 2 && (std::string_view{argv[1]} == "--client-24h2-consumer" ||
						 std::string_view{argv[1]} == "--client-24h2-old-consumer")) {
			drivercrate::test::runClientMinimumBuildConsumerTests(
				context, 26100U, std::string_view{argv[1]} == "--client-24h2-old-consumer") ;
			std::cout << "CLIENT24H2_CONSUMER assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realInstall=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 正規min-build条件だけを既知の別suiteから独立して実行します
		if( argc == 2 && std::string_view{argv[1]} == "--client-min-build-consumer") {
			drivercrate::test::runClientMinimumBuildConsumerTests( context) ;
			std::cout << "CLIENT_BUILD_CONSUMER assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realInstall=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 独自クラスの元署名から指定導入までを完全fakeで限定実行します
		if( argc == 2 && std::string_view{argv[1]} == "--declarative-class-binding") {
			drivercrate::test::runSignedIndexDeclarativeClassBindingTests( context) ;
			std::cout << "Declarative class binding assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 旧通常bindingのcontrolだけを明示的に実行します
		if( argc == 2 && std::string_view{argv[1]} == "--normal-binding-control") {
			drivercrate::test::runSignedIndexNormalBindingControl( context) ;
			std::cout << "NORMAL_BINDING_CONTROL assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realInstall=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// MTDの署名経路と低位操作fakeを独立して実行します
		if( argc == 2 && std::string_view{argv[1]} == "--mtd-operation") {
			drivercrate::test::runSignedIndexStorageQualificationTests( context, false, true) ;
			std::cout << "MTD_OPERATION assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << '\n' ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 所有workspaceのfile操作fixtureを独立して実行します
		if( argc == 2 && std::string_view{argv[1]} == "--mtd-file-io") {
			drivercrate::test::runSignedIndexStorageQualificationTests( context, true) ;
			std::cout << "MTD_FILE_IO assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realInstall=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// storageの通常入口だけを明示selectorで有限実行します
		if( argc == 2 && std::string_view{argv[1]} == "--storage-qualification") {
			drivercrate::test::runSignedIndexStorageQualificationTests( context) ;
			std::cout << "STORAGE_QUALIFICATION assertions=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realInstall=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 同じproduction評価器のopaque IDと既rank拒否だけを有限確認します
		if( argc == 2 && std::string_view{argv[1]} == "--opaque-rank") {
			drivercrate::test::runOfficialDriverRankTests( context) ;
			std::cout << "OPAQUE_RANK checks=" << context.assertionCount()
					  << " failures=" << context.failureCount() << " realOS=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 今回のouter予約と既controller/予算guardだけを有限実行します
		if( argc == 2 && std::string_view{argv[1]} == "--known-size-approval") {
			drivercrate::test::runSignedIndexKnownSizeApprovalTests( context) ;
			drivercrate::test::runOperationControllerTests( context) ;
			drivercrate::test::runOfficialPreparationTests( context) ;
			std::cout << "KNOWN_SIZE_APPROVAL checks=" << context.assertionCount()
					  << " failures=" << context.failureCount()
					  << " realHttp=0 driver=0 restore=0\n" ;
			return context.failureCount() == 0U ? 0 : 1 ;
		}

		// 独立processの分母を未知optionで変更しません
		if( argc != 1 || argv == nullptr) {
			return 2 ;
		}

		drivercrate::test::runSignedIndexRecordLookupTests( context) ;
		drivercrate::test::runOfficialPreparationTests( context) ;
		drivercrate::test::runOfficialPreparationOperationTests( context) ;
		drivercrate::test::runOfficialPreparedAcquisitionTests( context) ;
		drivercrate::test::runOfficialDriverRankTests( context) ;
		drivercrate::test::runCandidateAuditTests( context) ;
		// 通常aggregateは既存の全groupと限定optionをそのまま維持します
#else
		// 今回変更したcontroller/一回taskだけを既fixtureで有限確認します

		if( argc == 2 && std::string_view{argv[1]} == "--daily-restore") {
			drivercrate::test::runProtectedInstallTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 今回のcontrollerと同scan準備だけを既selectorで確認します
		if( argc == 2 && std::string_view{argv[1]} == "--target-only-guards") {
			drivercrate::test::runOperationControllerTests( context) ;
			drivercrate::test::runOfficialPreparationTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 実DPAPIの自作rootだけで現在のstoreとtrust domain境界を固定実行します
		if( argc == 2 && std::string_view{argv[1]} == "--signed-index-store") {
			drivercrate::test::runSignedIndexStoreTests( context) ;
			drivercrate::test::runSignedIndexStoreDomainTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// RAM暗号・実容量・完全fake HTTPの三groupだけを固定順で実行します
		if( argc == 2 && std::string_view{argv[1]} == "--signed-index-boundaries") {
			const int manifestAssertions = context.assertionCount() ;	// Manifest群前の原件数です
			const int manifestFailures	 = context.failureCount() ;		// Manifest群前の原失敗数です
			drivercrate::test::runSignedIndexManifestTests( context) ;
			std::cout << "Signed index boundary group manifest: assertions: "
					  << context.assertionCount() - manifestAssertions
					  << ", failures: " << context.failureCount() - manifestFailures << '\n' ;
			const int assetAssertions = context.assertionCount() ;	// Asset群前の原件数です
			const int assetFailures	  = context.failureCount() ;	// Asset群前の原失敗数です
			drivercrate::test::runSignedIndexAssetBytesTests( context) ;
			std::cout << "Signed index boundary group asset bytes: assertions: "
					  << context.assertionCount() - assetAssertions
					  << ", failures: " << context.failureCount() - assetFailures << '\n' ;
			const int refreshAssertions = context.assertionCount() ;	// Refresh群前の原件数です
			const int refreshFailures	= context.failureCount() ;		// Refresh群前の原失敗数です
			drivercrate::test::runSignedIndexRefreshTests( context) ;
			std::cout << "Signed index boundary group refresh: assertions: "
					  << context.assertionCount() - refreshAssertions
					  << ", failures: " << context.failureCount() - refreshFailures << '\n' ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 固定索引refreshの完全fake groupだけを実行します
		// 通常worker queueの非通信回帰を明示groupとして実到達へ結びます
		if( argc == 2 && std::string_view{argv[1]} == "--provider-preparation-worker") {
			drivercrate::test::runProviderPreparationWorkerTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// P4の元固定HTTP/codec/store glue回帰だけを実行します
		if( argc == 2 && std::string_view{argv[1]} == "--signed-index-refresh") {
			drivercrate::test::runSignedIndexRefreshTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 索引取得のURL用途/hint/取消しだけを確認し、他のpackage群を反復しません
		if( argc == 2 && std::string_view{argv[1]} == "--indexed-package-inspection") {
			drivercrate::test::runIndexedDriverPackageInspectionTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 二つの元所有者と署名・exportの非実行境界だけを回帰します
		if( argc == 2 && std::string_view{argv[1]} == "--collector-property-pages") {
			drivercrate::test::runCollectorPropertyPageTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// INF/SFX/閉包だけを実行し、署名索引のRAM署名fixtureを起動しません
		if( argc == 2 && std::string_view{argv[1]} == "--official-package-content") {
			drivercrate::test::runOfficialDriverPackageTests( context) ;
			drivercrate::test::runOfficialDriverClosureTests( context) ;
			drivercrate::test::runOfficialSfxTests( context) ;
			drivercrate::test::runOfficialSevenZipTests( context) ;
			drivercrate::test::runIndexedDriverPackageInspectionTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// RAM内のmanifest認証groupだけを実行し、保存や機器を扱うgroupへ進みません
		if( argc == 2 && std::string_view{argv[1]} == "--signed-index-manifest") {
			drivercrate::test::runSignedIndexManifestTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 全体INF件数の修正前後を同じ表示・delegated groupで再現します
		if( argc == 2 && std::string_view{argv[1]} == "--preparation-content-count") {
			drivercrate::test::runPreparedAuditDisplayTests( context) ;
			drivercrate::test::runOfficialDelegatedPackageInspectionTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 取得前のMIME回帰確認では既存公式policy groupだけを選択します
		if( argc == 2 && std::string_view{argv[1]} == "--official-source-policy") {
			drivercrate::test::runOfficialSourcePolicyTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 新しいseamの選択試験だけを実行し、旧成功済み全groupの反復を避ける
		if( argc == 2 && (std::string_view{argv[1]} == "--signed-index-record-lookup" ||
						 std::string_view{argv[1]} == "--index-candidate-binding")) {
			drivercrate::test::runSignedIndexRecordLookupTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		// 公開hash形式修正に必要なparser/record/grant/取得fakeだけを有限実行します
		if( argc == 2 && std::string_view{argv[1]} == "--intel-ethernet-metadata") {
			drivercrate::test::runIntelEthernetServerPageParserTests( context) ;
			drivercrate::test::runOfficialReleaseMetadataTests( context) ;
			drivercrate::test::runOfficialDownloadGrantTests( context) ;
			drivercrate::test::runOfficialAcquisitionTests( context) ;
			std::cout << "Assertions: " << context.assertionCount()
					  << ", failures: " << context.failureCount() << '\n' ;
			return context.failureCount() == 0 ? 0 : 1 ;
		}

		drivercrate::test::runOperationControllerTests( context) ;
		drivercrate::test::runCandidateAuditTests( context) ;
		drivercrate::test::runOfficialWorkflowEvaluationTests( context) ;
		drivercrate::test::runCandidateSelectionTests( context) ;
		drivercrate::test::runCandidateSourceGroupTests( context) ;
		drivercrate::test::runLocalCoverageTests( context) ;
		drivercrate::test::runMetadataSearchTests( context) ;
		drivercrate::test::runMetadataSearchRunnerTests( context) ;
		drivercrate::test::runMetadataSearchBudgetTests( context) ;
		drivercrate::test::runMetadataSearchHttpTests( context) ;
		drivercrate::test::runMetadataInventoryTests( context) ;
		drivercrate::test::runOfficialDiscoveryTests( context) ;
		drivercrate::test::runOfficialDiscoveryEulaTests( context) ;
		drivercrate::test::runOfficialDiscoveryProviderAdapterTests( context) ;
		drivercrate::test::runOfficialDiscoveryRecordAdapterTests( context) ;
		drivercrate::test::runScanMeasurementTests( context) ;
		drivercrate::test::runScanMeasurementDiagnosticsTests( context) ;
		drivercrate::test::runPackageSelectionTests( context) ;
		drivercrate::test::runProviderRegistryTests( context) ;
		drivercrate::test::runOfficialValidationTests( context) ;
		drivercrate::test::runLiveSearchDiagnosticsTests( context) ;
		drivercrate::test::runOfficialSourcePolicyTests( context) ;
		drivercrate::test::runOfficialAcquisitionTests( context) ;
		drivercrate::test::runOfficialDelegatedPackageInspectionTests( context) ;
		drivercrate::test::runOfficialDownloadGrantTests( context) ;
		drivercrate::test::runOfficialDriverClosureTests( context) ;
		drivercrate::test::runOfficialGzipTests( context) ;
		drivercrate::test::runOfficialMsiTests( context) ;
		drivercrate::test::runOfficialDriverPackageTests( context) ;
		drivercrate::test::runOfficialDriverRankTests( context) ;
		drivercrate::test::runOfficialRecordPayloadRoutingTests( context) ;
		drivercrate::test::runOfficialSevenZipTests( context) ;
		drivercrate::test::runOfficialSfxTests( context) ;
		drivercrate::test::runMaintenanceEmbeddedFileTableTests( context) ;
		drivercrate::test::runIndexedDriverPackageInspectionTests( context) ;
		drivercrate::test::runOfficialZipTests( context) ;
		drivercrate::test::runOpenpgpSignatureVerifierTests( context) ;
		drivercrate::test::runSignedIndexManifestTests( context) ;
		drivercrate::test::runSignedIndexAssetBytesTests( context) ;
		drivercrate::test::runSignedIndexRefreshTests( context) ;
		drivercrate::test::runSignedIndexRecordsTests( context) ;
		drivercrate::test::runSignedIndexStoreTests( context) ;
		drivercrate::test::runSignedIndexStoreDomainTests( context) ;
		drivercrate::test::runSignedIndexRecordLookupTests( context) ;
		drivercrate::test::runProtectedInstallTests( context) ;
		drivercrate::test::runNvidiaCatalogParserTests( context) ;
		drivercrate::test::runNvidiaWinof2CatalogParserTests( context) ;
		drivercrate::test::runNvidiaWinof2DriverAuditTests( context) ;
		drivercrate::test::runNvidiaWinof2DriverPackageTests( context) ;
		drivercrate::test::runAmdCatalogParserTests( context) ;
		drivercrate::test::runAsixCatalogParserTests( context) ;
		drivercrate::test::runAsrockCatalogParserTests( context) ;
		drivercrate::test::runAsrockSystemIdentityTests( context) ;
		drivercrate::test::runBroadcomOfficialProviderTests( context) ;
		drivercrate::test::runOfficialReleaseMetadataTests( context) ;
		drivercrate::test::runOfficialReleaseLocalProbeTests( context) ;
		drivercrate::test::runOfficialReleaseObservationTests( context) ;
		drivercrate::test::runOfficialReleaseObservationStoreTests( context) ;
		drivercrate::test::runOfficialPreparationTests( context) ;
		drivercrate::test::runOfficialPreparedAcquisitionTests( context) ;
		drivercrate::test::runOfficialPreparationOperationTests( context) ;
		drivercrate::test::runPreparedAuditDisplayTests( context) ;
		drivercrate::test::runProviderPreparationWorkerTests( context) ;
		drivercrate::test::runAsusCatalogParserTests( context) ;
		drivercrate::test::runAsusSystemIdentityTests( context) ;
		drivercrate::test::runDellCatalogParserTests( context) ;
		drivercrate::test::runDellServerCatalogParserTests( context) ;
		drivercrate::test::runLenovoCatalogParserTests( context) ;
		drivercrate::test::runHpCatalogParserTests( context) ;
		drivercrate::test::runIntelEthernetServerPageParserTests( context) ;
		drivercrate::test::runIntelCollectorIdentityParserTests( context) ;
		drivercrate::test::runIntelWirelessPackageTests( context) ;
		drivercrate::test::runProlificSerialPackageTests( context) ;
		drivercrate::test::runProlificOfficialProviderTests( context) ;
		drivercrate::test::runSiliconLabsOfficialProviderTests( context) ;
		drivercrate::test::runWchOfficialProviderTests( context) ;
		drivercrate::test::runSiliconLabsSerialPackageTests( context) ;
		drivercrate::test::runUserSelectedInfPackageProviderTests( context) ;
		drivercrate::test::runWchSerialPackageTests( context) ;
		drivercrate::test::runIntelWirelessPageParserTests( context) ;
		drivercrate::test::runIntelDownloadOnlyPageTests( context) ;
		drivercrate::test::runVaioCatalogParserTests( context) ;
		drivercrate::test::runWindowsUpdateProviderTests( context) ;
#endif
	} catch( const std::exception &error) {
		std::cerr << "Unhandled test exception: " << error.what() << '\n' ;
		return 1 ;
	} catch( ...) {
		// test process boundary で型不明例外を成功として扱わない
		std::cerr << "Unhandled non-standard test exception.\n" ;
		return 1 ;
	}

	std::cout << "Assertions: " << context.assertionCount()
			  << ", failures: " << context.failureCount() << '\n' ;
	return context.failureCount() == 0 ? 0 : 1 ;
}
