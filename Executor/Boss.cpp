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
	else {
		update_ = &Boss::WalkUpdate;
	}
}

void Boss::WalkUpdate(Input& input)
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
	//予備動作中は黄色、それ以外は紫で本体を描く
	unsigned int bodyColor = GetColor(150, 0, 200);
	if (update_ == &Boss::WindupUpdate) {
		bodyColor = GetColor(255, 255, 0);
	}
	DrawBox(static_cast<int>(posX_ - boss_half_size),
		static_cast<int>(posY_ - boss_half_size),
		static_cast<int>(posX_ + boss_half_size),
		static_cast<int>(posY_ + boss_half_size),
		bodyColor, true);

	const Circle attack = GetAttackCollision();
	if (update_ == &Boss::WindupUpdate) {
		//予告:攻撃が来る範囲を枠線だけで見せる
		DrawCircle(static_cast<int>(attack.x), static_cast<int>(attack.y),
			static_cast<int>(attack.radius), GetColor(255, 255, 0), false);
	}
	else if (IsAttacking()) {
		//攻撃判定:塗りつぶしで見せる
		DrawCircle(static_cast<int>(attack.x), static_cast<int>(attack.y),
			static_cast<int>(attack.radius), GetColor(255, 0, 0), true);
	}
}

bool Boss::IsAttacking() const
{
	return update_ == &Boss::AttackUpdate;
}

Circle Boss::GetAttackCollision() const
{
	return{ posX_ + attack_offset * facingDir_,posY_,attack_radius };
}

void Boss::OnAttackBlocked()
{
	update_ = &Boss::RecoverUpdate;
	frame_ = recover_frame;
}
