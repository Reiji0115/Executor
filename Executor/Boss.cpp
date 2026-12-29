#include<DxLib.h>
#include<cmath>
#include"Boss.h"
#include"Application.h"
#include"Player.h"

constexpr int wait_frame = 60;//待機する時間
constexpr int windup_frame = 40;//予備動作の時間(この間に予告を出す)
constexpr int attack_frame = 10;//攻撃判定が出ている時間
constexpr int recover_frame = 50;//攻撃後の硬直時間
constexpr float boss_half_size = 60.0f;//ボスの描画サイズの半分
constexpr float boss_start_x_rate = 0.75f;//画面の幅に対する、ボスの初期x座標の割合
constexpr float attack_radius = 50.0f;//攻撃判定の半径
constexpr float attack_offset = 100.0f;//ボスの中心から前方へずらす距離
constexpr float walk_speed = 2.0f;//歩く速さ(プレイヤーの最高速度5.0より遅くしときたい)
constexpr float attack_start_distance = 150.0f;//プレイヤーとの距離がこれ以下になったら攻撃を始める
constexpr int spear_windup_frame = 60;//槍の予告を出す時間(避けるための猶予)
constexpr int spear_attack_frame = 15;//槍が出ている時間
constexpr float spear_radius = 60.0f;//槍の当たり判定の半径(中心が地面なので、地面から60だけ上に出る)
constexpr int boss_max_hp = 100;//ボスの最大HP
constexpr int dead_frame = 90;//倒されてから、ゲームクリアに進むまでの時間(1.5秒)

void Boss::WaitUpdate(Input&)
{
	FacePlayer();
	if (--frame_ > 0) {
		return;
	}
	if (IsPlayerInRange()) {
		update_ = &Boss::WindupUpdate;
		frame_ = windup_frame;
	}
	else if (GetRand(1) == 0) {
		//遠ければ、半分の確率で槍を出す
		StartSpearAttack();
	}
	else {
		//残りの半分は、歩いて近づく
		update_ = &Boss::WalkUpdate;
	}
}

void Boss::WalkUpdate(Input&)
{
	FacePlayer();
	posX_ += walk_speed * facingDir_;
	//攻撃が届く距離まで近づいたら、攻撃の準備へ
	if (IsPlayerInRange()) {
		update_ = &Boss::WindupUpdate;
		frame_ = windup_frame;
	}
}

void Boss::WindupUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	update_ = &Boss::AttackUpdate;
	frame_ = attack_frame;
}

void Boss::AttackUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	update_ = &Boss::RecoverUpdate;
	frame_ = recover_frame;
}

void Boss::RecoverUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	update_ = &Boss::WaitUpdate;
	frame_ = wait_frame;
}

void Boss::SpearWindupUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	update_ = &Boss::SpearAttackUpdate;
	frame_ = spear_attack_frame;
}

void Boss::SpearAttackUpdate(Input& input)
{
	if (--frame_ > 0) {
		return;
	}
	update_ = &Boss::RecoverUpdate;
	frame_ = recover_frame;
}

void Boss::DeadUpdate(Input& input)
{
	//倒れる演出の時間を数えるだけ(0になったら止める)
	if (frame_ > 0)
	{
		--frame_;
	}
}

void Boss::FacePlayer()
{
	//プレイヤーがもう消えていたら、何もしない
	if (player_.expired()) {
		return;
	}
	//lock()で一時的にshared_ptrを借りる(使っている間はプレイヤーが消えない)
	const auto player = player_.lock();
	if (static_cast<float>(player->GetX()) < posX_) {
		facingDir_ = -1;//プレイヤーが左にいる
	}
	else {
		facingDir_ = 1;//プレイヤーが右にいる
	}
}

bool Boss::IsPlayerInRange() const
{
	//プレイヤーがいなければ、攻撃する相手もいない
	if (player_.expired()) {
		return false;
	}
	const auto player = player_.lock();
	//ボスとプレイヤーの横方向の距離(左右どちらにいても正の値になるようにabsを使う)
	const float distance = std::abs(static_cast<float>(player->GetX()) - posX_);
	return distance <= attack_start_distance;
}

void Boss::StartSpearAttack()
{
	//プレイヤーがいなければ、狙う場所もない
	if (player_.expired()) {
		return;
	}
	const auto player = player_.lock();
	//予告を出した瞬間のプレイヤーの位置を覚えておく(この後プレイヤーが動いていても、槍はここに出る)
	spearX_ = static_cast<float>(player->GetX());
	update_ = &Boss::SpearWindupUpdate;
	frame_ = spear_windup_frame;
}

Boss::Boss(const std::weak_ptr<Player>& player):
	player_(player)
{
}

void Boss::Init()
{
	const auto& wsize = Application::GetInstance().GetWindowSize();
	posX_ = static_cast<float>(wsize.w) * boss_start_x_rate;
	posY_ = static_cast<float>(wsize.h) - boss_half_size;//床の上に立たせる
	facingDir_ = -1;//プレイヤーがいる左を向く
	hp_ = boss_max_hp;//HPを満タンにする
	update_ = &Boss::WaitUpdate;
	frame_ = wait_frame;
}

void Boss::End()
{
}

void Boss::Update(Input& input)
{
	(this->*update_)(input);
}

void Boss::Draw()
{
	//倒されたら、灰色で点滅させる(あとで倒れるアニメーションに差し替える)
	if (IsDead())
	{
		if ((frame_ / 4) % 2 == 0)
		{
			DrawBox(static_cast<int>(posX_ - boss_half_size),
				static_cast<int>(posY_ - boss_half_size),
				static_cast<int>(posX_ + boss_half_size),
				static_cast<int>(posY_ + boss_half_size),
				GetColor(120, 120, 120), true);
		}
		return;//倒れているときは、攻撃の予告などは描かない
	}

	//予備動作中は本体の色を変える(斬り:黄色 / 槍:オレンジ)
	unsigned int bodyColor = GetColor(150, 0, 200);
	if (update_ == &Boss::WindupUpdate) {
		bodyColor = GetColor(255, 255, 0);
	}
	else if (update_ == &Boss::SpearWindupUpdate) {
		bodyColor = GetColor(255, 120, 0);
	}
	DrawBox(static_cast<int>(posX_ - boss_half_size),
		static_cast<int>(posY_ - boss_half_size),
		static_cast<int>(posX_ + boss_half_size),
		static_cast<int>(posY_ + boss_half_size),
		bodyColor, true);

	const Circle attack = GetAttackCollision();
	if (update_ == &Boss::WindupUpdate) {
		//斬りの予告:攻撃が来る範囲を枠線だけで見せる
		DrawCircle(static_cast<int>(attack.x), static_cast<int>(attack.y),
			static_cast<int>(attack.radius), GetColor(255, 255, 0), false);
	}
	else if (update_ == &Boss::SpearWindupUpdate) {
		//槍の予告マーク:槍が出る範囲を枠線で見せて、その上に「!」を点滅させる
		DrawCircle(static_cast<int>(attack.x), static_cast<int>(attack.y),
			static_cast<int>(attack.radius), GetColor(255, 120, 0), false);
		if ((frame_ / 5) % 2 == 0) {
			DrawString(static_cast<int>(attack.x) - 4,
				static_cast<int>(attack.y - attack.radius) - 24,
				"!", GetColor(255, 120, 0));
		}
	}
	else if (update_ == &Boss::SpearAttackUpdate) {
		//槍:地面から生えている(円の下半分は画面の外なので、上半分だけ見える)
		DrawCircle(static_cast<int>(attack.x), static_cast<int>(attack.y),
			static_cast<int>(attack.radius), GetColor(255, 120, 0), true);
	}
	else if (IsAttacking()) {
		//斬りの攻撃判定:塗りつぶしで見せる
		DrawCircle(static_cast<int>(attack.x), static_cast<int>(attack.y),
			static_cast<int>(attack.radius), GetColor(255, 0, 0), true);
	}
}

bool Boss::IsAttacking() const
{
	return update_ == &Boss::AttackUpdate || update_ == &Boss::SpearAttackUpdate;
}

bool Boss::IsParryableAttack() const
{
	//弾けるのは斬りだけ
	return update_ == &Boss::AttackUpdate;
}

Circle Boss::GetAttackCollision() const
{
	//槍:覚えておいた位置の、地面の高さに出す
	if (update_ == &Boss::SpearWindupUpdate || update_ == &Boss::SpearAttackUpdate) {
		return{ spearX_, posY_ + boss_half_size, spear_radius };
	}

	return{ posX_ + attack_offset * facingDir_,posY_,attack_radius };
}

Circle Boss::GetHitCollision() const
{
	return { posX_,posY_,boss_half_size };
}

void Boss::OnAttackBlocked()
{
	update_ = &Boss::RecoverUpdate;
	frame_ = recover_frame;
}

void Boss::OnDamaged(int damage)
{
	//もう倒れていたら、それ以上ダメージは受けない
	if (IsDead())
	{
		return;
	}
	hp_ -= damage;
	//HPが0以下になったら、倒れる状態へ
	if (hp_ <= 0)
	{
		hp_ = 0;
		update_ = &Boss::DeadUpdate;
		frame_ = dead_frame;
	}
}

bool Boss::IsDead() const
{
	return update_ == &Boss::DeadUpdate;
}

bool Boss::IsDeadEnd() const
{
	//倒されていて、演出の時間も終わった
	return IsDead() && frame_ <= 0;
}
