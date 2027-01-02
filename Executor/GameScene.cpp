#include<DxLib.h>
#include"GameScene.h"
#include"GameOverScene.h"
#include"GameClearScene.h"
#include"SceneController.h"
#include"Input.h"
#include"Player.h"
#include"Boss.h"
#include"Collision.h"

constexpr int guard_result_frame = 60;//ガード結果を表示するフレーム数(約1秒)
constexpr int gauge_x = 100;//ゲージの左上のX座標
constexpr int gauge_y = 100;//ゲージの左上のY座標
constexpr int gauge_width = 400;//ゲージの幅(最大までたまった時の長さ)
constexpr int gauge_height = 24;//ゲージの高さ
constexpr int hit_stop_frame = 20;//居合の大技が当たった時に、時間が止まる長さ(約0.3秒)
constexpr int iai_slash_damage = 100;//居合の大技のダメージ(ボスの最大HPと同じなので一撃で倒せる)


GameScene::GameScene(SceneController& controller) :
	Scene(controller),
	player_(std::make_shared<Player>()),
	boss_(std::make_shared<Boss>(player_))
{
	//シーンが作られた＝ゲーム開始なので、ここで初期化する
	player_->Init();
	boss_->Init();
}

GameScene::~GameScene()
{
	player_->End();
	boss_->End();
}

void GameScene::Update(Input& input)
{
	//シーン遷移の確認用。Gキーでゲームオーバー画面へ
	if (input.IsTriggered("debug_gameover")) {
		controller_.ChangeScene(std::make_shared<GameOverScene>(controller_));
		return;//ChangeSceneの後は自分が消えているので、すぐにreturnする
	}

	//ヒットストップ中は時間を止める(何も更新しない。描画は続くので、画面が止まって見える)
	if (hitStopFrame_ > 0) {
		--hitStopFrame_;
		return;
	}
	++frame_;
	player_->Update(input);
	boss_->Update(input);

	if (guardResultFrame_ > 0) {
		if (--guardResultFrame_ <= 0) {
			guardResult_ = GuardResult::none;
		}
	}

	//ボスを倒して、倒れる演出が終わったらゲームクリア
	if (boss_->IsDeadEnd()) {
		controller_.ChangeScene(std::make_shared<GameClearScene>(controller_));
		return;//ChangeSceneの後は自分が消えているので、すぐにreturnする
	}

	//居合の大技がボスの体に当たったら、大ダメージを与えて、ヒットストップをかける
	if (player_->IsIaiActive() && !boss_->IsDead() && Collision::IsCircleRectangleHit(player_->GetIaiCollision(), boss_->GetHitCollision())) {
		boss_->OnDamaged(iai_slash_damage);
		hitStopFrame_ = hit_stop_frame;
		return;
	}

	//ここから下は、ボスの攻撃判定が出ている時だけ処理する
	if (!boss_->IsAttacking()) {
		return;
	}
	const CollisionRectangle attack = boss_->GetAttackCollision();

	//見切りの受付中に、ボスの攻撃が体に当たったら、見切り成功(弾きや被弾より先に調べる)
	if (player_->IsIaiCounterWindow() && Collision::IsCircleRectangleHit(player_->GetHitCollision(), attack)) {
		player_->OnIaiCounter();//大技を出す
		boss_->OnAttackBlocked();//ボスの攻撃は無効になって、硬直する
		return;
	}

	//弾ける攻撃で、弾き判定に当たっていれば、ガード成功(体より先に調べる)
	if (boss_->IsParryableAttack() && Collision::IsCircleRectangleHit(player_->GetParryCollision(), attack)) {
		if (player_->IsJustGuarding()) {
			guardResult_ = GuardResult::just;
			guardResultFrame_ = guard_result_frame;
			player_->OnJustGuard();
			boss_->OnAttackBlocked();
			return;
		}
		if (player_->IsGuarding()) {
			guardResult_ = GuardResult::guard;
			guardResultFrame_ = guard_result_frame;
			player_->OnGuardBroken();//通常ガードで受けたので、崩されて少しの間動けなくなる
			boss_->OnAttackBlocked();
			return;
		}
	}
	//弾けずに体に当たったら、即ゲームオーバー
	if (Collision::IsCircleRectangleHit(player_->GetHitCollision(), attack)) {
		controller_.ChangeScene(std::make_shared<GameOverScene>(controller_));
		return;//ChangeSceneの後は自分が消えているので、すぐにreturnする
	}
}

void GameScene::Draw()
{
	DrawString(0, 0, "GameScene", GetColor(255, 255, 255));
	DrawFormatString(0, 16, GetColor(255, 255, 255), "FRAME:%d", frame_);
	DrawFormatString(0, 32, GetColor(255, 255, 255), "X:%d Y:%d", player_->GetX(), player_->GetY());
	DrawString(0, 48, "Z: Parry X: Iai G: GameOver", GetColor(255, 255, 255));

	switch (guardResult_) {
	case GuardResult::just:
		DrawString(0, 64, "[JUST GUARD]", GetColor(0, 255, 255));
		break;
	case GuardResult::guard:
		DrawString(0, 64, "[GUARD BREAK]", GetColor(0, 100, 255));
		break;
	default:

		break;
	}

	boss_->Draw();
	player_->Draw();

	//必殺技ゲージ:中身(溜まっている分)を塗りつぶして、その上に枠を描く
	const int fillWidth = static_cast<int>(gauge_width * player_->GetGaugeRate());
	unsigned int gaugeColor = GetColor(255, 200, 0);//溜まっている途中:黄色
	if (player_->IsGaugeMax()) {
		gaugeColor = GetColor(255, 60, 60);//最大:赤
		if ((frame_ / 10) % 2 == 0) {
			DrawString(gauge_x + gauge_width + 16, gauge_y + 4, "IAI READY!", GetColor(255, 60, 60));
		}
	}
	DrawString(gauge_x, gauge_y - 20, "IAI GAUGE", GetColor(255, 255, 255));
	DrawBox(gauge_x, gauge_y, gauge_x + fillWidth, gauge_y + gauge_height, gaugeColor, true);
	DrawBox(gauge_x, gauge_y, gauge_x + gauge_width, gauge_y + gauge_height,GetColor(255,255,255),false);
	
}