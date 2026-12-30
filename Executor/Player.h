#pragma once
#include"Actor.h"
#include"Collision.h"

class Input;

/// <summary>
/// プレイヤー
/// 通常攻撃は持たず、移動・ジャンプ・弾き(ジャストガード/通常ガード)で戦う
/// </summary>
class Player : public Actor
{
private:
	//プレイヤーのアニメーションの種類
	enum class Anim {
		idle,//待機
		run,//走りループ
		to_run,//走りはじめ
		break_run,//走り終わり
		turn,//ターン
		jump_up,//ジャンプ上昇中
		fall_start,//下降開始
		jump_fall,//ジャンプ下降中
		land,//着地
		to_block,//構え始め
		blocking,//ガード中のループ
		block,//ガード成功
		break_block,//ガードを崩された
		out_block,//構え解除
		to_light_cut,//居合の構え始め
		light_cut_charging,//居合の構え(チャージ)のループ
		light_cut,//居合切り
	};

	float posX_ = 0.0f;//プレイヤーのX座標
	float posY_ = 0.0f;//プレイヤーのY座標
	float velX_ = 0.0f;//プレイヤーのX方向の速度
	float velY_ = 0.0f;//プレイヤーのY方向の速度
	int facingDir_ = 1;//プレイヤーが向いている方向(右が1、左が-1)
	int idleHandles_[6] = {};//待機アニメーションの画像ハンドル(6コマ分)
	int runHandles_[8] = {};//走りループアニメーションの画像ハンドル(8コマ分)
	int toRunHandles_[3] = {};//走り始めアニメーションの画像ハンドル(3コマ分)
	int breakRunHandles_[7] = {};//走り終わりアニメーションの画像ハンドル(7コマ分)
	int turnHandles_[4] = {};//ターンアニメーションの画像ハンドル(4コマ分)
	int jumpUpHandles_[3] = {};//ジャンプ上昇中アニメーションの画像ハンドル(3コマ分)
	int fallStartHandles_[3] = {};//下降開始アニメーションの画像ハンドル(3コマ分)
	int jumpFallHandles_[3] = {};//下降中アニメーションの画像ハンドル(3コマ分)
	int landHandles_[5] = {};//着地アニメーションの画像ハンドル(5コマ分)
	int toBlockHandles_[4] = {};//構え始めアニメーションの画像ハンドル(4コマ分)
	int blockingHandles_[1] = {};//ガード中アニメーションの画像ハンドル(1コマ分)
	int blockHandles_[4] = {};//ガード成功アニメーションの画像ハンドル(4コマ分)
	int breakBlockHandles_[7] = {};//ガードを崩されたアニメーションの画像ハンドル(7コマ分)
	int outBlockHandles_[2] = {};//構え解除アニメーションの画像ハンドル(2コマ分)
	int toLightCutHandles_[10] = {};//居合の構え始めアニメーションの画像ハンドル(10コマ分)
	int lightCutChargingHandles_[8] = {};//居合の構えのループアニメーションの画像ハンドル(8コマ分)
	int lightCutHandles_[10] = {};//居合切りアニメーションの画像ハンドル(10コマ分)
	bool isGround_ = false;//床に立っているか
	int frame_ = 0;//状態ごとのフレームカウンタ
	int gauge_ = 0;//必殺技ゲージ(0~gauge_max)
	int animFrame_ = 0;//アニメーション用のフレームカウンタ(毎フレーム1ずつ増える)
	Anim anim_ = Anim::idle;//今再生しているアニメーション

	//「Playerのメンバ関数で、引数がInput&、戻り値がvoid」の関数をさすポインタの型
	using UpdateFunc_t = void (Player::*)(Input&);
	UpdateFunc_t update_ = &Player::NormalUpdate;//今の状態の更新関数をさすポインタ

	/// <summary>
	/// 通常状態(普通に動ける。弾きボタンでジャストガードへ)
	/// </summary>
	void NormalUpdate(Input& input);

	/// <summary>
	/// ジャストガード受付中(弾きボタンを押した直後の数フレーム)
	/// </summary>
	void JustGuardUpdate(Input& input);

	/// <summary>
	/// 通常ガード中(ジャスト受付が終わっても弾きボタンを押し続けている)
	/// </summary>
	void GuardUpdate(Input& input);

	/// <summary>
	/// ガードを崩された(通常ガード中に攻撃を受けた。少しの間動けない)
	/// </summary>
	/// <param name="input"></param>
	void GuardBreakUpdate(Input& input);

	/// <summary>
	/// 居合の構え中(居合ボタンを押し続けている。動けない。話すと抜刀)
	/// </summary>
	void IaiStanceUpdate(Input& input);

	/// <summary>
	/// 抜刀中(見切りの受付中。この間にボスの攻撃が来たら見切り成功。動けない)
	/// </summary>
	void IaiUpdate(Input& input);

	/// <summary>
	/// 居合の大技中(見切りに成功した後、前方に大技の判定が出ている。動けない)
	/// </summary>
	void IaiSlashUpdate(Input& input);
	
	/// <summary>
	/// 移動・ジャンプ・重力・床の処理(どの状態でも共通)
	/// </summary>
	/// <param name="input">入力情報</param>
	/// <param name="speedRate">最高速度に掛ける倍率(ガード中は遅くするため)</param>
	void Move(Input& input, float speedRate);

	/// <summary>
	/// 今のアニメーション(1回だけ再生するもの)を、最後まで再生し終わったか？
	/// </summary>
	/// <param name="frameNum">そのアニメーションのコマ数</param>
	/// <param name="animSpeed">そのアニメーションの、1コマを何フレーム表示するか</param>
	/// <returns>true:最後まで再生した / false:まだ途中</returns>
	bool IsAnimEnd(int frameNum, int animSpeed)const;
public:
	void Init()override;
	void End()override;
	void Update(Input& input)override;
	void Draw()override;
	
	int GetX()const;
	int GetY()const;

	/// <summary>
	/// ジャストガード受付中か？
	/// </summary>
	/// <returns>true:ジャストガード受付中 / false:受付中ではない</returns>
	bool IsJustGuarding()const;
	bool IsGuarding()const;

	Circle GetParryCollision()const;//弾き用の円を返す
	float GetParryRadius()const;//弾き判定の半径を返す

	/// <summary>
	/// やられ判定(体)の円を返す
	/// </summary>
	/// <returns>体の当たり判定の円</returns>
	Circle GetHitCollision()const;

	/// <summary>
	/// ジャストガードに成功したときに呼ぶ(必殺技ゲージが溜まる)
	/// </summary>
	void OnJustGuard();

	/// <summary>
	/// 通常ガードで攻撃を受けた時に呼ぶ(ガードを崩されて、少しの間動けなくなる)
	/// </summary>
	void OnGuardBroken();

	/// <summary>
	/// 居合の見切りに成功したときに呼ぶ(大技を出す)
	/// </summary>
	void OnIaiCounter();

	/// <summary>
	/// 必殺技ゲージが最大か？
	/// </summary>
	/// <returns>最大(居合切りが使える) / false:まだ溜まっていない</returns>
	bool IsGaugeMax()const;

	/// <summary>
	/// 必殺技ゲージのたまり具合を返す(ゲージの表示用)
	/// </summary>
	/// <returns>0.0(空)～1.0(最大)</returns>
	float GetGaugeRate()const;

	/// <summary>
	/// 居合の大技を出しているか？
	/// </summary>
	/// <returns>true:大技の判定が出ている / false:出ていない</returns>
	bool IsIaiActive()const;

	/// <summary>
	/// 居合の見切りの受付中か？(この間にボスの攻撃が当たると、見切り成功)
	/// </summary>
	/// <returns>true:受付中 / false:受付中ではない</returns>
	bool IsIaiCounterWindow()const;

	/// <summary>
	/// 居合切りの当たり判定の円を返す(プレイヤーの前方に出る)
	/// </summary>
	/// <returns>居合切りの当たり判定の円</returns>
	Circle GetIaiCollision()const;
};
