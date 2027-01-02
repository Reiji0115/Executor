#pragma once
#include<memory>
#include"Actor.h"
#include"Collision.h"

class Input;
class Player;

/// <summary>
/// ボス(黒い騎士)
/// 歩く・走る・ジャンプでプレイヤーに近づき、3連撃や地面から生える槍で攻撃する
/// 攻撃を弾かれてもひるまない(スーパーアーマー)
/// </summary>
class Boss : public Actor
{
private:
	float posX_ = 0.0f;//ボスのX座標(体の真ん中)
	float posY_ = 0.0f;//ボスのY座標(足元)
	float velX_ = 0.0f;//X方向の速度(ジャンプ中に使う)
	float velY_ = 0.0f;//Y方向の速度(ジャンプ中に使う)
	float floorY_ = 0.0f;//床の高さ
	int facingDir_ = -1;//ボスが向いている方向(右が1、左が-1)
	int frame_ = 0;//状態ごとのフレームカウンタ(残り時間)
	int animFrame_ = 0;//アニメーション用のフレームカウンタ(状態が変わると0に戻る)
	int hp_ = 0;//ボスの体力(0になったら倒れる)
	int comboHit_ = 0;//今出ている連撃の番号(0:出ていない / 1～3:何回目の斬りか)
	bool isHitBlocked_ = false;//今の攻撃が、もう弾かれた(または見切られた)か
	float spearX_ = 0.0f;//槍が出るX座標(予告を出した瞬間のプレイヤーの位置)
	std::weak_ptr<Player>player_;//向きや距離を調べるために見るプレイヤー(持ち主ではないのでweak_ptr)

	int idleHandles_[12] = {};//待機アニメーションの画像ハンドル(12コマ分)
	int walkHandles_[8] = {};//歩きアニメーションの画像ハンドル(8コマ分)
	int runHandles_[8] = {};//走りアニメーションの画像ハンドル(8コマ分)
	int attackHandles_[23] = {};//3連撃アニメーションの画像ハンドル(23コマ分)
	int jumpHandles_[7] = {};//ジャンプアニメーションの画像ハンドル(7コマ分)
	int deathHandles_[6] = {};//倒れるアニメーションの画像ハンドル(6コマ分)

	//「Bossのメンバ関数で、引数がInput&、戻り値がvoid」の関数を指すポインタの型
	using UpdateFunc_t = void (Boss::*)(Input&);
	UpdateFunc_t update_ = &Boss::WaitUpdate;//今の状態の更新関数をさすポインタ

	/// <summary>
	/// 待機中(次の行動を決めるまでの間)
	/// </summary>
	void WaitUpdate(Input& input);

	/// <summary>
	/// 歩行中(プレイヤーに歩いて近づいている)
	/// </summary>
	void WalkUpdate(Input& input);

	/// <summary>
	/// 走行中(遠くにいるプレイヤーに走って近づいている)
	/// </summary>
	void RunUpdate(Input& input);

	/// <summary>
	/// 3連撃中(アニメーションのコマに合わせて、斬りの判定が3回出る)
	/// </summary>
	void ComboUpdate(Input& input);

	/// <summary>
	/// ジャンプの踏み切り中(床の上で、跳ぶ準備をしている)
	/// </summary>
	void JumpStartUpdate(Input& input);

	/// <summary>
	/// ジャンプ中(空中。プレイヤーの近くに向かって飛んでいる)
	/// </summary>
	void JumpUpdate(Input& input);

	/// <summary>
	/// 着地中(着地の後、すぐに3連撃へ)
	/// </summary>
	void LandUpdate(Input& input);

	/// <summary>
	/// 槍の予備動作中(槍が出る場所に予告マークを出している)
	/// </summary>
	void SpearWindupUpdate(Input& input);

	/// <summary>
	/// 槍の攻撃中(地面から槍が出ている。パリィ・ガード不可)
	/// </summary>
	void SpearAttackUpdate(Input& input);

	/// <summary>
	/// 倒された(倒れるアニメーションを再生している。何もしない)
	/// </summary>
	void DeadUpdate(Input& input);

	/// <summary>
	/// 状態を切り替える(状態の時間をセットして、アニメーションを最初から再生する)
	/// </summary>
	/// <param name="next">次の状態の関数</param>
	/// <param name="frame">次の状態の時間(時間を数えない状態なら0)</param>
	void ChangeState(UpdateFunc_t next, int frame);

	/// <summary>
	/// プレイヤーがいる方向を向く
	/// </summary>
	void FacePlayer();

	/// <summary>
	/// プレイヤーとの横方向の距離を返す
	/// </summary>
	/// <returns>距離(プレイヤーがいなければ0)</returns>
	float GetPlayerDistance()const;

	/// <summary>
	/// 槍攻撃を始める(今のプレイヤーの位置を狙って、予告を出す)
	/// </summary>
	void StartSpearAttack();

	/// <summary>
	/// ジャンプ斬りを始める(プレイヤーの近くに向かって跳ぶ準備をする)
	/// </summary>
	void StartJumpAttack();

	/// <summary>
	/// 3連撃の、今何回目の斬りの判定が出ているかを返す
	/// </summary>
	/// <returns>0:判定が出ていない / 1～3:何回目の斬りか</returns>
	int GetComboHitNumber()const;

public:
	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">向きや距離を調べるために見るプレイヤー</param>
	Boss(const std::weak_ptr<Player>& player);

	void Init()override;
	void End()override;
	void Update(Input& input)override;
	void Draw()override;

	/// <summary>
	/// 攻撃判定が出ているか？(もう弾かれた攻撃は、出ていないことにする)
	/// </summary>
	/// <returns>true:攻撃中 / false:攻撃中ではない</returns>
	bool IsAttacking()const;

	/// <summary>
	/// 今出ている攻撃は、パリィ・ガードできる攻撃か？
	/// </summary>
	/// <returns>true:弾ける攻撃(3連撃) / false:弾けない攻撃(槍)、または攻撃中ではない</returns>
	bool IsParryableAttack()const;

	/// <summary>
	/// 攻撃判定の四角を返す
	/// </summary>
	/// <returns>3連撃は体の前、槍は覚えておいた地面の位置</returns>
	CollisionRectangle GetAttackCollision()const;

	/// <summary>
	/// やられ判定(体)の四角を返す(居合切りが当たったかを調べるため)
	/// </summary>
	/// <returns>体の当たり判定の四角</returns>
	CollisionRectangle GetHitCollision()const;

	/// <summary>
	/// 攻撃が弾かれた・ガードされた・見切られたときに呼ぶ
	/// ボスはひるまない。同じ斬りで何度も判定されないように、その斬りの判定だけを消す
	/// </summary>
	void OnAttackBlocked();

	/// <summary>
	/// ダメージを受けたときに呼ぶ(HPが0になったら倒れる)
	/// </summary>
	/// <param name="damage">受けるダメージ</param>
	void OnDamaged(int damage);

	/// <summary>
	/// 倒されたか？
	/// </summary>
	/// <returns>true:倒された(倒れている途中も含む) / false:まだ生きている</returns>
	bool IsDead()const;

	/// <summary>
	/// 倒れる演出が終わったか？(ゲームクリアに進んでいいか)
	/// </summary>
	/// <returns>true:演出が終わった / false:まだ途中、または生きている</returns>
	bool IsDeadEnd()const;
};