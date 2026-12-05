//------------------------------------------------------------------------------
/**
 * @file collector_shared_media.h
 * @brief 同じ収集中の二系列へ検証済み配布本体を受け渡す
 * @version 01.01.01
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
 * Ver.01.01.00 Shunji Ogawa  2026/12/02  元転送と元要求の結合を共有バイトと一緒に保持
 * Ver.01.01.01 Shunji Ogawa  2026/12/03  比較演算子の無名引数の型と方向を明記
 * </pre>
 *
 * @note 収集の実行管理が共有状態を所有し、全workerの終了まで保持する
 * @see docs/adr/0627-share-verified-nvidia-media-within-collection.md
 */
//------------------------------------------------------------------------------
#pragma once

#include "core/update_types.h"
#include "platform/official_http_client.h"

#include <Windows.h>
#include <condition_variable>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>

namespace drivercrate {

class OfficialDownloadWorkspace ;
class OfficialMappedFile ;

/**
 * @brief 同じ配布を確認した二系列間で一件の保護済み本体を共有する
 * @note 元取得の許可、実送信の確認、封印、各系列の内容検査は呼出し側が行う
 *       所有する実行管理は全workerを停止してから本体を解放する
 */
class CollectorSharedMedia final {
public:
	/**
	 * @brief 各系列で確認済みの配布条件を完全一致で比較する
	 */
	struct Key {
		/// 完全一致を要求する取得URL
		std::wstring	   url ;
		/// 取得時に許可した配布host
		std::wstring	   host ;
		/// 配布元が付けた掲載ID
		std::wstring	   releaseId ;
		/// 配布元が示す版
		std::wstring	   version ;
		/// 各系列が許可した取得byte数上限
		std::uint64_t	   maximumBytes{} ;

		/**
		 * @brief 全ての元配布条件が一致するか比較する
		 * @return 全fieldが一致した場合にtrue
		 * @note 第1引数（const Key&、in）は無名で、比較相手の元配布条件を参照する
		 */
		[[nodiscard]] bool operator==( const Key &) const = default ;
	} ;

	/**
	 * @brief 元配布を取得して封印した領域と読み取り専用viewを保持する
	 * @note 呼出し側は共有中の領域とviewを変更せず、最後の参照でviewを先に解放する
	 */
	struct Media {
		/// 元の封印済み配布を含む保護領域。fileより長く保持する
		std::shared_ptr<OfficialDownloadWorkspace> workspace ;
		/// 書込みと削除を共有しない元配布の読み取り専用view
		std::shared_ptr<OfficialMappedFile>		   file ;
		/// 元転送を担当した系列の識別子
		std::wstring							   familyId ;
		/// 元転送の確定した実SHA-256
		std::wstring							   sha256 ;
		/// 封印した元配布の正確なbyte数
		std::uint64_t							   byteCount{} ;
		/// 元転送を認可した要求のSHA-256です
		std::wstring							   requestSha256 ;
		/// 実HTTPの最終応答コードです
		std::uint32_t							   httpStatus{} ;
		/// 同じ実転送と封印が確定したUTCです
		std::chrono::sys_seconds				   transferredAtUtc{} ;
	} ;

	/**
	 * @brief 各系列が本体取得に進む方法を表す
	 */
	enum class Kind {
		/// 別の配布または同じ役割のため通常の独立取得に進む
		BYPASS,
		/// 同runの本体取得を担当する
		PRODUCER,
		/// 他系列の保護済み本体を自身の領域へ複写できる
		REUSED,
		/// 取消しまたは共有元の未成立により本体取得へ進めない
		REJECTED,
	} ;

	/**
	 * @brief 一系列の取得責務または保護済み本体の所有参照を保持する
	 * @note 取得責務を持つ間は元の実行管理より短い寿命で、使用は単一worker内に限る
	 */
	class Claim final {
	public:
		/**
		 * @brief 未報告の取得責務を送信状態不明として終了し、媒体参照を解放する
		 */
		~Claim() ;
		/**
		 * @brief 取得責務の複製を禁止する
		 */
		Claim( const Claim &) = delete ;
		/**
		 * @brief 取得責務の複製代入を禁止する
		 */
		Claim &operator=( const Claim &) = delete ;
		/**
		 * @brief 取得責務と媒体参照を引き継ぐ
		 * @param[in,out] other 移動元。移動後は責務と媒体参照を持たない
		 */
		Claim( Claim &&other) noexcept ;
		/**
		 * @brief 現在の未報告責務を終了して別の責務と媒体参照を引き継ぐ
		 * @param[in,out] other 移動元。自己代入以外は移動後に責務と媒体参照を持たない
		 * @return 代入先自身の参照
		 */
		Claim											 &operator=( Claim &&other) noexcept ;
		/**
		 * @brief この系列の取得区分を取得する
		 * @return claim時の区分。移動元はREJECTED
		 */
		[[nodiscard]] Kind								  kind() const noexcept ;
		/**
		 * @brief この系列が受け取った本体参照を借用する
		 * @return REUSEDのとき保持済みの本体参照。それ以外は空の参照
		 * @note 戻り値の参照はこのclaimの移動、代入または破棄まで有効
		 */
		[[nodiscard]] const std::shared_ptr<const Media> &media() const noexcept ;
		/**
		 * @brief 元転送で確定した保護済み本体を待機中の系列へ公開する
		 * @param[in] media 元配布の所有領域、固定view、実長を含む確定結果
		 * @pre 呼出し側で元転送と封印の全条件を照合済みであること
		 * @note 取得責務は一度だけ終了する。不正な媒体は共有を拒否する
		 */
		void publish( std::shared_ptr<const Media> media) ;
		/**
		 * @brief 共有可能な本体を持たずに取得責務を終了する
		 * @param[in] noRequest 送信が一切なかったと元の終端から確定した場合だけtrue
		 * @note 送信済みまたは不明の場合は他系列の即時再送を拒否する
		 */
		void finishWithoutMedia( bool noRequest) noexcept ;

	private:
		friend class CollectorSharedMedia ;
		/**
		 * @brief 取得区分と対応する責務または媒体参照を設定する
		 * @param[in] kind この系列の取得区分
		 * @param[in,out] owner PRODUCERのときだけ借用する元の実行内共有状態
		 * @param[in] media REUSEDのときだけ引き継ぐ検証済み本体の共有参照
		 */
		Claim( Kind kind, CollectorSharedMedia *owner = nullptr,
			  std::shared_ptr<const Media> media = {}) noexcept ;

		/// claim時の取得区分。移動後の元はREJECTED
		Kind						 kind_ ;
		/// 取得責務の借用先。解決済みまたは他区分ではnullptr
		CollectorSharedMedia		*owner_ ;
		/// REUSEDのときだけ保持する保護済み本体
		std::shared_ptr<const Media> media_ ;
	} ;

	/**
	 * @brief 先着を取得担当に決め、同じ配布を確認した別の役割には結果を待たせる
	 * @param[in] key 呼出し前に確認済みの配布条件。本呼出し内だけ借用する
	 * @param[in] copyInf 配置付きCopyINF側ならtrue、通常の音声側ならfalse
	 * @param[in] cancellation 対象の停止、期限、host待機を確認する任意の同期callback
	 * @return 取得または共有の区分を保持するclaim
	 * @note callbackはロック外で呼び出し、取得責務は実行管理の寿命内に終了する
	 */
	[[nodiscard]] Claim				 claim( const Key &key, bool copyInf,
										   const HttpCancellationCallback &cancellation) ;
	/**
	 * @brief 固定した読み取りviewから受取側の所有fileへ元byteを複写する
	 * @param[in] media 保護領域と正確な元配布長を保持する共有本体
	 * @param[in,out] output 受取側が新規作成した空の同期書込みhandle。閉じずに借用する
	 * @param[in] cancellation 対象の停止、期限、host待機を確認する任意の同期callback
	 * @return 複写と長さ照合が完了すれば0、失敗時はHRESULT
	 * @note 失敗時の部分fileは呼出し側が破棄する。hash再照合と封印も受取側が別途行う
	 */
	[[nodiscard]] static NativeError copyTo( const Media &media, HANDLE output,
											const HttpCancellationCallback &cancellation) ;

private:
	/**
	 * @brief 同じ配布条件に対する共有枠の状態を表す
	 */
	enum class Status {
		/// まだ取得中、または未割当てで初回claimを待つ
		ACTIVE,
		/// 先着の無送信が確定し、別の役割へ取得責務を渡せる
		RELEASED,
		/// 元転送と固定viewが成立し、別の役割へ共有できる
		READY,
		/// 送信状態不明、送信済み失敗または共有資格なしにより他系列への再送を拒否する
		FAILED,
	} ;

	/**
	 * @brief 唯一の取得責務を終え、待機側へ状態変化を通知する
	 * @param[in] media 固定viewを検査済みの本体。共有に失敗した場合は空
	 * @param[in] noRequest 送信が一切なかったと確定できた場合だけtrue
	 * @pre 現在の有効な取得責務から一度だけ呼び出す
	 */
	void					complete( std::shared_ptr<const Media> media, bool noRequest) noexcept ;

	/// 共有枠の取得条件、取得役割、状態、本体参照を保護するmutex
	std::mutex				mutex_ ;
	/// 取得状態の変化を待機側へ通知する
	std::condition_variable changed_ ;
	/// 先着が固定した配布条件。共有枠が未使用の場合は空
	std::optional<Key>		key_ ;
	/// 現在の取得担当が配置付きCopyINF側の場合はtrue。未割当て時は未使用
	bool					copyInf_{} ;
	/// 最初のclaimから同じ配布の共有状態を保持する
	Status					status_{Status::ACTIVE} ;
	/// READYの間だけ所有する元転送の固定viewと保護領域
	std::shared_ptr<const Media> media_ ;
} ;

} // namespace drivercrate
