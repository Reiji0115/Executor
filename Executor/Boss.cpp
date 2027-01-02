#include<DxLib.h>
#include<cmath>
#include<algorithm>
#include"Boss.h"
#include"Application.h"
#include"Player.h"

//----- 大きさ -----
constexpr int sprite_width = 208;//スプライトの1コマの幅(px)
constexpr int sprite_height = 112;//スプライトの1コマの高さ(px。足元のすき間はなし)
constexpr double draw_scale = 2.0;//スプライトを描くときの拡大率
constexpr float body_half_width = 45.0f;//体の幅の半分(画面上。素材の45px×2倍÷2)
constexpr float body_height = 122.0f;//体の高さ(画面上。素材の61px×2倍)
constexpr float attack_reach = 90.0f;//斬りが体の前の端から届く距離(画面上。素材の45px×2倍)

//----- 動き -----
constexpr int boss_max_hp = 100;//ボスの最大HP
constexpr int wait_frame = 50;//待機する時間
constexpr float walk_speed = 2.0f;//歩く速さ
constexpr float run_speed = 4.0f;//走る速さ(プレイヤーの最高速度5.0より遅くして、逃げられるようにする)
constexpr float combo_start_distance = 130.0f;//プレイヤーとの距離がこれ以下になったら3連撃を始める
constexpr float run_start_distance = 600.0f;//プレイヤーとの距離がこれ以上なら走る
constexpr float jump_attack_min_distance = 350.0f;//プレイヤーとの距離がこれ以上なら、ジャンプ斬りをすることがある
constexpr float jump_land_distance = 100.0f;//ジャンプ斬りで、プレイヤーの何px手前に着地するか
constexpr float boss_gravity = 0.6f;//ジャンプ中に1フレームごとに下向きに加える速度
constexpr float boss_jump_power = -15.0f;//ジャンプした瞬間の上向きの速度
constexpr int jump_start_frame = 10;//ジャンプの踏み切りの時間(この間にプレイヤーは跳ぶと気づける)
constexpr int land_frame = 10;//着地の時間(この後すぐ3連撃)
constexpr int spear_windup_frame = 60;//槍の予告を出す時間(避けるための猶予)
constexpr int spear_attack_frame = 15;//槍が出ている時間
constexpr float spear_half_width = 40.0f;//槍の当たり判定の幅の半分
constexpr float spear_height = 60.0f;//槍の当たり判定の高さ(地面からこの高さまで出る)
constexpr int dead_frame = 90;//倒されてから、ゲームクリアに進むまでの時間(1.5秒)

//----- アニメーション -----
constexpr int idle_frame_num = 12;//待機のコマ数
constexpr int idle_anim_speed = 6;//待機の1コマを何フレーム表示するか
constexpr int walk_frame_num = 8;//歩きのコマ数
constexpr int walk_anim_speed = 6;//歩きの1コマを何フレーム表示するか
constexpr int run_frame_num = 8;//走りのコマ数
constexpr int run_anim_speed = 5;//走りの1コマを何フレーム表示するか
constexpr int combo_frame_num = 23;//3連撃のコマ数
constexpr int combo_frame_num_x = 14;//3連撃のスプライトシートの横のコマ数(1段目)
constexpr int combo_anim_speed = 10;//3連撃の1コマを何フレーム表示するか
constexpr int combo_hit1_first = 3;//1回目の斬りの判定が出る最初のコマ(0から数える。素材の4コマ目)
constexpr int combo_hit1_last = 4;//1回目の斬りの判定が出る最後のコマ(素材の5コマ目)
constexpr int combo_hit2_first = 8;//2回目の斬り(素材の9コマ目)
constexpr int combo_hit2_last = 9;//(素材の10コマ目)
constexpr int combo_hit3_first = 14;//3回目の斬り(素材の15コマ目)
constexpr int combo_hit3_last = 16;//(素材の17コマ目)
constexpr int jump_frame_num = 7;//ジャンプのコマ数
constexpr int jump_anim_speed = 5;//ジャンプの踏み切り・着地の1コマを何フレーム表示するか
constexpr int jump_up_index = 2;//ジャンプの上昇中に使うコマ(素材の3コマ目)
constexpr int jump_fall_index = 4;//ジャンプの落下中に使うコマ(素材の5コマ目)
constexpr int jump_land_index = 5;//ジャンプの着地の最初のコマ(素材の6コマ目)
constexpr int death_frame_num = 6;//倒れるのコマ数
constexpr int death_anim_speed = 8;//倒れるの1コマを何フレーム表示するか

void Boss::WaitUpdate(Input&)
{
	FacePlayer();
	if (--frame_ > 0) {
		return;
	}
	//待機が終わったら、プレイヤーとの距離で次の行動を決める
	const float distance = GetPlayerDistance();
	if (distance <= combo_start_distance) {
		//近ければ3連撃
		ChangeState(&Boss::ComboUpdate, 0);
	}
	else if (distance >= jump_attack_min_distance && GetRand(2) == 0) {
		//遠ければ、3回に1回はジャンプ斬り
		StartJumpAttack();
	}
	else if (GetRand(2) == 0) {
		//3回に1回は槍
		StartSpearAttack();
	}
	else if (distance >= run_start_distance) {
		//とても遠ければ走って近づく
		ChangeState(&Boss::RunUpdate, 0);
	}
	else {
		//それ以外は歩いて近づく
		ChangeState(&Boss::WalkUpdate, 0);
	}
}

void Boss::WalkUpdate(Input&)
{
	FacePlayer();
	posX_ += walk_speed * facingDir_;
	const float distance = GetPlayerDistance();
	if (distance <= combo_start_distance) {
		//3連撃が届く距離まで近づいたら、3連撃へ
		ChangeState(&Boss::ComboUpdate, 0);
	}
	else if (distance >= run_start_distance) {
		//プレイヤーに離されたら、走る
		ChangeState(&Boss::RunUpdate, 0);
	}
}

void Boss::RunUpdate(Input&)
{
	FacePlayer();
	posX_ += run_speed * facingDir_;
	if (GetPlayerDistance() <= combo_start_distance) {
		ChangeState(&Boss::ComboUpdate, 0);
	}
}

void Boss::ComboUpdate(Input&)
{
	//今何回目の斬りの判定が出ているかを調べる。次の斬りに変わったら「弾かれた」を元に戻す
	const int hit = GetComboHitNumber();
	if (hit != comboHit_) {
		comboHit_ = hit;
		isHitBlocked_ = false;
	}
	//最後まで再生したら、待機へ
	if (animFrame_ / combo_anim_speed >= combo_frame_num) {
		ChangeState(&Boss::WaitUpdate, wait_frame);
	}
}

void Boss::JumpStartUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	//踏み切りが終わったら、プレイヤーの少し手前に着地するように、横の速さを決めて跳ぶ
	float targetX = posX_;
	if (!player_.expired()) {
		const auto player = player_.lock();
		targetX = static_cast<float>(player->GetX()) - jump_land_distance * facingDir_;
	}
	//空中にいる時間 = 上に上がる時間 + 下に落ちる時間
	const float airFrame = -boss_jump_power * 2.0f / boss_gravity;
	velX_ = (targetX - posX_) / airFrame;
	velY_ = boss_jump_power;
	ChangeState(&Boss::JumpUpdate, 0);
}

void Boss::JumpUpdate(Input&)
{
	velY_ += boss_gravity;
	posX_ += velX_;
	posY_ += velY_;
	//床に着いたら、着地へ
	if (posY_ >= floorY_) {
		posY_ = floorY_;
		velX_ = 0.0f;
		velY_ = 0.0f;
		ChangeState(&Boss::LandUpdate, land_frame);
	}
}

void Boss::LandUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	//着地したら、すぐ3連撃へ
	FacePlayer();
	ChangeState(&Boss::ComboUpdate, 0);
}

void Boss::SpearWindupUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	ChangeState(&Boss::SpearAttackUpdate, spear_attack_frame);
}

void Boss::SpearAttackUpdate(Input&)
{
	if (--frame_ > 0) {
		return;
	}
	ChangeState(&Boss::WaitUpdate, wait_frame);
}

void Boss::DeadUpdate(Input&)
{
	//倒れる演出の時間を数えるだけ(0になったら止める)
	if (frame_ > 0) {
		--frame_;
	}
}

void Boss::ChangeState(UpdateFunc_t next, int frame)
{
	update_ = next;
	frame_ = frame;
	animFrame_ = 0;//新しい状態のアニメーションを、最初から再生する
	comboHit_ = 0;//3連撃の途中で別の状態になっても、斬りの判定が残らないようにする
	isHitBlocked_ = false;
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

float Boss::GetPlayerDistance() const
{
	if (player_.expired()) {
		return 0.0f;
	}
	const auto player = player_.lock();
	//左右どちらにいても正の値になるようにabsを使う
	return std::abs(static_cast<float>(player->GetX()) - posX_);
}

void Boss::StartSpearAttack()
{
	//プレイヤーがいなければ、狙う場所もない
	if (player_.expired()) {
		return;
	}
	const auto player = player_.lock();
	//予告を出した瞬間のプレイヤーの位置を覚えておく(この後プレイヤーが動いても、槍はここに出る)
	spearX_ = static_cast<float>(player->GetX());
	ChangeState(&Boss::SpearWindupUpdate, spear_windup_frame);
}

void Boss::StartJumpAttack()
{
	FacePlayer();
	ChangeState(&Boss::JumpStartUpdate, jump_start_frame);
}

int Boss::GetComboHitNumber() const
{
	if (update_ != &Boss::ComboUpdate) {
		return 0;
	}
	//今表示しているコマが、どの斬りの範囲に入っているかを調べる
	const int index = animFrame_ / combo_anim_speed;
	if (index >= combo_hit1_first && index <= combo_hit1_last) {
		return 1;
	}
	if (index >= combo_hit2_first && index <= combo_hit2_last) {
		return 2;
	}
	if (index >= combo_hit3_first && index <= combo_hit3_last) {
		return 3;
	}
	return 0;
}

Boss::Boss(const std::weak_ptr<Player>& player) :
	player_(player)
{
}

void Boss::Init()
{
	const auto& wsize = Application::GetInstance().GetWindowSize();
	floorY_ = static_cast<float>(wsize.h);//床の高さ=画面の下端
	posX_ = static_cast<float>(wsize.w) * 0.75f;//画面の右寄りに置く
	posY_ = floorY_;//足元を床に合わせる
	velX_ = 0.0f;
	velY_ = 0.0f;
	facingDir_ = -1;//プレイヤーがいる左を向く
	hp_ = boss_max_hp;//HPを満タンにする
	ChangeState(&Boss::WaitUpdate, wait_frame);

	LoadDivGraph("sozai/image/boss/idle.png", idle_frame_num, idle_frame_num, 1, sprite_width, sprite_height, idleHandles_);
	LoadDivGraph("sozai/image/boss/walk.png", walk_frame_num, walk_frame_num, 1, sprite_width, sprite_height, walkHandles_);
	LoadDivGraph("sozai/image/boss/run.png", run_frame_num, run_frame_num, 1, sprite_width, sprite_height, runHandles_);
	LoadDivGraph("sozai/image/boss/light_attack.png", combo_frame_num, combo_frame_num_x, 2, sprite_width, sprite_height, attackHandles_);
	LoadDivGraph("sozai/image/boss/jump.png", jump_frame_num, jump_frame_num, 1, sprite_width, sprite_height, jumpHandles_);
	LoadDivGraph("sozai/image/boss/death.png", death_frame_num, death_frame_num, 1, sprite_width, sprite_height, deathHandles_);
}

void Boss::End()
{
	//Initで読み込んだ画像を全部片付ける(片付けないと、遊ぶたびにメモリに溜まっていく)
	for (int handle : idleHandles_) { DeleteGraph(handle); }
	for (int handle : walkHandles_) { DeleteGraph(handle); }
	for (int handle : runHandles_) { DeleteGraph(handle); }
	for (int handle : attackHandles_) { DeleteGraph(handle); }
	for (int handle : jumpHandles_) { DeleteGraph(handle); }
	for (int handle : deathHandles_) { DeleteGraph(handle); }
}

void Boss::Update(Input& input)
{
	++animFrame_;//アニメーション用のカウンタは、毎フレーム進める
	(this->*update_)(input);

	//画面の左右の端からはみ出さないようにする
	const auto& wsize = Application::GetInstance().GetWindowSize();
	posX_ = (std::clamp)(posX_, body_half_width, static_cast<float>(wsize.w) - body_half_width);
}

void Boss::Draw()
{
	//今の状態に合わせて、描く画像を選ぶ
	int handle = idleHandles_[(animFrame_ / idle_anim_speed) % idle_frame_num];//基本は待機(待機・槍の間もこれ)
	if (update_ == &Boss::WalkUpdate) {
		handle = walkHandles_[(animFrame_ / walk_anim_speed) % walk_frame_num];
	}
	else if (update_ == &Boss::RunUpdate) {
		handle = runHandles_[(animFrame_ / run_anim_speed) % run_frame_num];
	}
	else if (update_ == &Boss::ComboUpdate) {
		handle = attackHandles_[(std::min)(animFrame_ / combo_anim_speed, combo_frame_num - 1)];
	}
	else if (update_ == &Boss::JumpStartUpdate) {
		//踏み切り:素材の1～2コマ目
		handle = jumpHandles_[(std::min)(animFrame_ / jump_anim_speed, 1)];
	}
	else if (update_ == &Boss::JumpUpdate) {
		//空中:上がっている間は上昇のコマ、落ちている間は落下のコマ
		if (velY_ < 0.0f) {
			handle = jumpHandles_[jump_up_index];
		}
		else {
			handle = jumpHandles_[jump_fall_index];
		}
	}
	else if (update_ == &Boss::LandUpdate) {
		//着地:素材の6～7コマ目
		handle = jumpHandles_[jump_land_index + (std::min)(animFrame_ / jump_anim_speed, 1)];
	}
	else if (update_ == &Boss::DeadUpdate) {
		handle = deathHandles_[(std::min)(animFrame_ / death_anim_speed, death_frame_num - 1)];
	}

	if (idleHandles_[0] == -1) {
		//画像が読み込めなかったときは、体の当たり判定の四角を紫で描く
		const CollisionRectangle body = GetHitCollision();
		DrawBox(static_cast<int>(body.left), static_cast<int>(body.top),
			static_cast<int>(body.right), static_cast<int>(body.bottom), GetColor(150, 0, 200), true);
	}
	else {
		//足元のすき間がないので、画像の真ん中は足元から「画像の高さの半分」だけ上
		const float centerY = posY_ - sprite_height * static_cast<float>(draw_scale) / 2.0f;
		DrawRotaGraph(static_cast<int>(posX_), static_cast<int>(centerY),
			draw_scale, 0.0, handle, TRUE, facingDir_ == -1);
	}

	//槍の予告と槍
	const CollisionRectangle attack = GetAttackCollision();
	if (update_ == &Boss::SpearWindupUpdate) {
		//予告マーク:槍が出る範囲を枠線で見せて、その上に「!」を点滅させる
		DrawBox(static_cast<int>(attack.left), static_cast<int>(attack.top),
			static_cast<int>(attack.right), static_cast<int>(attack.bottom), GetColor(255, 120, 0), false);
		if ((frame_ / 5) % 2 == 0) {
			DrawString(static_cast<int>(spearX_) - 4, static_cast<int>(attack.top) - 24, "!", GetColor(255, 120, 0));
		}
	}
	else if (update_ == &Boss::SpearAttackUpdate) {
		//槍:地面から生えている(あとで槍の画像に差し替える)
		DrawBox(static_cast<int>(attack.left), static_cast<int>(attack.top),
			static_cast<int>(attack.right), static_cast<int>(attack.bottom), GetColor(255, 120, 0), true);
	}
	else if (IsAttacking()) {
		//確認用:3連撃の斬りの判定を、赤い枠で見せる(調整が終わったら消してOK)
		DrawBox(static_cast<int>(attack.left), static_cast<int>(attack.top),
			static_cast<int>(attack.right), static_cast<int>(attack.bottom), GetColor(255, 0, 0), false);
	}
}

bool Boss::IsAttacking() const
{
	//もう弾かれた攻撃は、判定が出ていないことにする(1回の斬りで何度も判定されないように)
	if (isHitBlocked_) {
		return false;
	}
	return comboHit_ != 0 || update_ == &Boss::SpearAttackUpdate;
}

bool Boss::IsParryableAttack() const
{
	//弾けるのは3連撃だけ
	return comboHit_ != 0;
}

CollisionRectangle Boss::GetAttackCollision() const
{
	//槍:覚えておいた位置の、地面から生える
	if (update_ == &Boss::SpearWindupUpdate || update_ == &Boss::SpearAttackUpdate) {
		return{ spearX_ - spear_half_width, floorY_ - spear_height, spearX_ + spear_half_width, floorY_ };
	}
	//3連撃:体の前の端から、attack_reachの距離まで。高さは頭から足元まで
	const float front = posX_ + body_half_width * facingDir_;//体の前の端
	const float tip = front + attack_reach * facingDir_;//剣の先
	return{ (std::min)(front, tip), posY_ - body_height, (std::max)(front, tip), posY_ };
}

CollisionRectangle Boss::GetHitCollision() const
{
	return{ posX_ - body_half_width, posY_ - body_height, posX_ + body_half_width, posY_ };
}

void Boss::OnAttackBlocked()
{
	//ボスはひるまない。この斬りの判定だけを消して、連撃はそのまま続ける
	isHitBlocked_ = true;
}

void Boss::OnDamaged(int damage)
{
	//もう倒れていたら、それ以上ダメージは受けない
	if (IsDead()) {
		return;
	}
	hp_ -= damage;
	//HPが0以下になったら、倒れる状態へ
	if (hp_ <= 0) {
		hp_ = 0;
		ChangeState(&Boss::DeadUpdate, dead_frame);
	}
}

bool Boss::IsDead() const
{
	return update_ == &Boss::DeadUpdate;
}

bool Boss::IsDeadEnd() const
{
	//倒れていて、演出の時間も終わった
	return IsDead() && frame_ <= 0;
}