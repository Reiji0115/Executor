#pragma once
#include<memory>
#include"Actor.h"
#include"Collision.h"

class Input;
class Player;

/// <summary>
/// ボス
/// 待機→予備動作→攻撃→硬直を繰り返す
/// </summary>
class Boss : public Actor
{
private:
	float posX_ = 0.0f;//ボスのX座標
	float posY_ = 0.0f;//ボスのY座標
	int facingDir_ = -1;//ボスが向いている方向(右が1、左が-1)
	int frame_ = 0;//状態ごとのフレームカウンタ
	std::weak_ptr<Player>player_;//向きを決めるために見るプレイヤー(持ち主ではないのでweak_ptr)
	int hp_ = 0;//ボスの体力(0になったら倒れる)
	float spearX_ = 0.0f;//槍が出るX座標(予告を出した瞬間のプレイヤーの位置)

	//「Bossのメンバ関数で、引数がInput&、戻り値がvoid」の関数を指すポインタの型
	using UpdateFunc_t = void (Boss::*)(Input&);
	UpdateFunc_t update_ = &Boss::WaitUpdate;//今の状態の更新関数をさすポインタ

	/// <summary>
	/// 待機中(次の攻撃までの間)
	/// </summary>
	void WaitUpdate(Input& input);

	/// <summary>
	/// 歩行中(プレイヤーに近づいている)
	/// </summary>
	void WalkUpdate(Input& input);

	/// <summary>
	/// 予備動作中(攻撃の予告を出している)
	/// </summary>
	void WindupUpdate(Input& input);

	/// <summary>
	/// 攻撃中(攻撃判定が出ている)
	/// </summary>
	void AttackUpdate(Input& input);

	/// <summary>
	/// 硬直中(攻撃の後の隙)
	/// </summary>
	void RecoverUpdate(Input& input);

	/// <summary>
	/// 槍の予備動作中(槍が出る場所に予告マークを出している)
	/// </summary>
	void SpearWindupUpdate(Input& input);

	/// <summary>
	/// 槍の攻撃中(地面から槍が出ている。パリィ・ガード不可)
	/// </summary>
	void SpearAttackUpdate(Input& input);

	/// <summary>
	/// 倒された(倒れる演出をしている。何もしない)
	/// </summary>
	void DeadUpdate(Input& input);

	/// <summary>
	/// プレイヤーがいる方向を向く
	/// </summary>
	void FacePlayer();

	/// <summary>
	/// プレイヤーが攻撃を始める距離にいるか?
	/// </summary>
	/// <returns>攻撃を始める距離にいる / false:遠い(またはプレイヤーがいない)</returns>
	bool IsPlayerInRange()const;

	/// <summary>
	/// 槍攻撃を始める(今のプレイヤーの位置を狙って、予告を出す)
	/// </summary>
	void StartSpearAttack();

public:
	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">向きを決めるために見るプレイヤー</param>
	Boss(const std::weak_ptr<Player>& player);	

	void Init()override;
	void End()override;
	void Update(Input& input)override;
	void Draw()override;

	/// <summary>
	/// 攻撃判定が出ているか？
	/// </summary>
	/// <returns>true:攻撃中 / false:攻撃中ではない</returns>
	bool IsAttacking()const;

	/// <summary>
	/// 今出ている攻撃は、パリィ・ガードできる攻撃か？
	/// </summary>
	/// <returns>true:弾ける攻撃(斬り) / false:弾けない攻撃(槍)、または攻撃中ではない</returns>
	bool IsParryableAttack()const;

	/// <summary>
	/// 攻撃判定の円を返す(ボスの前方に出る)
	/// </summary>
	/// <returns>攻撃判定の円を返す(斬りはボスの前方、槍は覚えておいた地面の位置)</returns>
	Circle GetAttackCollision()const;

	/// <summary>
	/// やられ判定(体)の円を返す(居合切りが当たったかを調べるため)
	/// </summary>
	/// <returns>体の当たり判定の円</returns>
	Circle GetHitCollision()const;

	/// <summary>
	/// 攻撃がはじかれた・ガードされたときに呼ぶ
	/// 攻撃を終わらせて硬直状態にする(1回の攻撃で何度も判定されないように)
	/// </summary>
	void OnAttackBlocked();

	/// <summary>
	/// ダメージを受けた時に呼ぶ(HPが0になったら倒れる)
	/// </summary>
	/// <param name="damage">受けるダメージ</param>
	void OnDamaged(int damage);

	/// <summary>
	/// 倒されたか？
	/// </summary>
	/// <returns>true::倒された(倒されている途中も含む) / false:まだ生きている</returns>
	bool IsDead()const;

	/// <summary>
	/// 倒された演出が終わったか？(ゲームクリアに進んでいいか)
	/// </summary>
	/// <returns>true:演出が終わった / false:まだ途中、または生きている</returns>
	bool IsDeadEnd()const;
};

