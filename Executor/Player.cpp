#include"DxLib.h"
#include"Player.h"
#include"Application.h"
#include"Input.h"
#include<algorithm>
#include<cmath>

constexpr float gravity = 0.5f;//1フレームごとに下向きに加える速度
constexpr float jump_power = -10.0f;//ジャンプした瞬間の上向きの速度
constexpr float max_move_speed = 5.0f;//プレイヤーの横移動の最高速度
constexpr float move_response = 0.2f;//現在速度を目標速度へ近づける割合
constexpr float guard_move_rate = 0.15f;//ガード中の移動速度の倍率(ガード中のループ素材は1枚で静止画だから、なるべく低くして違和感なくしたい)
constexpr int player_half_size = 25;//playerの描画サイズの半分
constexpr int just_guard_frame = 12;//ジャストガード受付中のフレーム数
constexpr int guard_frame = 30;//通常ガードが続く時間(0.5秒。これを過ぎるとガードは解除される)
constexpr int guard_break_frame = 30;//ガードを崩されて動けない時間(0.5秒)
constexpr float parry_radius = 40.0f;//弾き判定の半径
constexpr float parry_offset = 45.0f;//プレイヤー中心から前方へずらす距離
constexpr int gauge_max = 100;//必殺技ゲージの最大値
constexpr int just_guard_gauge = 25;//ジャストガード1回で増えるゲージ(4回で最大)
constexpr int iai_frame = 10;//居合切りの判定が出ている時間
constexpr float iai_radius = 70.0f;//居合切りの当たり判定の半径
constexpr float iai_offset = 70.0f;//プレイヤー中心から前方へずらす距離
constexpr int iai_slash_frame = 24;//居合の大技の判定が出ている時間
constexpr float iai_dash_speed = 15.0f;//居合切りを放った瞬間に、少し踏み込む速さ(見切りの受付中に動きすぎないように小さめ)
constexpr float iai_slash_dash_speed = 100.0f;//見切りに成功して大技を出した瞬間に、前に飛び出す速さ(だんだん遅くなって止まる)
constexpr int sprite_size = 64;//スプライトの1コマの幅と高さ(px)
constexpr int sprite_feet_margin = 12;//スプライトの1コマの、足元より下の隙間(px)
constexpr int idle_frame_num = 6;//待機アニメーションのコマ数
constexpr double draw_scale = 2.0;//スプライトを描く時の拡大率
constexpr int idle_anim_speed = 8;//待機アニメーションの1コマを何フレーム表示するか(数値が小さいほどすぐ切り替わる)
constexpr int run_frame_num = 8;//走りループのコマ数
constexpr int run_anim_speed = 5;//走りループの1コマを何フレーム表示するか
constexpr float run_anim_threshold = 1.0f;//横の速さがこれより大きいと、走りアニメーションにする
constexpr int to_run_anim_speed = 4;//走り始めの1コマを何フレーム表示するか
constexpr int to_run_frame_num = 3;//走り始めのコマ数
constexpr int break_run_anim_speed = 3;//走り終わりの1コマを何フレーム表示するか
constexpr int break_run_frame_num = 7;//走り終わりのコマ数
constexpr int turn_anim_speed = 6;//ターンの1コマを何フレーム表示するか
constexpr int turn_frame_num = 4;//ターンのコマ数
constexpr int jump_up_anim_speed = 8;//ジャンプ上昇中の1コマを何フレーム表示するか
constexpr int jump_up_frame_num = 3;//ジャンプ上昇中のコマ数
constexpr int fall_start_anim_speed = 7;//落ち始めの1コマを何フレーム表示するか
constexpr int fall_start_frame_num = 3;//落ち始めのコマ数
constexpr int jump_fall_anim_speed = 6;//下降中の1コマを何フレーム表示するか
constexpr int jump_fall_frame_num = 3;//下降中のコマ数
constexpr int land_anim_speed = 6;//着地の1コマを何フレーム表示するか
constexpr int land_frame_num = 5;//着地のコマ数
constexpr int to_block_anim_speed = 3;//構え始めの1コマを何フレーム表示するか(4コマ×3=12フレームで、ジャスト受付と同じ長さ)
constexpr int to_block_frame_num = 4;//構え始めのコマ数
constexpr int blocking_anim_speed = 8;//ガード中の1コマを何フレーム表示するか(どうせ1コマなので、何にして見た目は変わらないから適当)
constexpr int blocking_frame_num = 1;//ガード中のコマ数
constexpr int block_anim_speed = 5;//ガード成功の1コマを何フレーム表示するか
constexpr int block_frame_num = 4;//ガード成功のコマ数
constexpr int break_block_anim_speed = 4;//崩されたの1コマを何フレーム表示するか(7コマ×4=28フレームで、崩されている30フレームに収まる)
constexpr int break_block_frame_num = 7;//崩されたのコマ数
constexpr int break_block_width = 66;//崩されたの1コマの幅(ほかより2px広い)
constexpr int out_block_anim_speed = 5;//構え解除の1コマを何フレーム表示するか
constexpr int out_block_frame_num = 2;//構え解除のコマ数
constexpr int light_cut_width = 128;//居合のアニメーションの1コマの幅
constexpr int light_cut_height = 96;//居合のアニメーションの1コマの高さ
constexpr int light_cut_feet_margin = 30;//居合のアニメーションの、足元より下のすき間
constexpr int light_cut_body_offset_x = 8;//居合のアニメーションで、体の真ん中が画像の真ん中から右にずれている量(72-64)
constexpr int to_light_cut_anim_speed = 6;//居合の構え始めの1コマを何フレーム表示するか
constexpr int to_light_cut_frame_num = 10;//居合の構え始めのコマ数
constexpr int light_cut_charging_anim_speed = 6;//居合の構えのループの1コマを何フレーム表示するか
constexpr int light_cut_charging_frame_num = 8;//居合の構えのループのコマ数
constexpr int light_cut_anim_speed = 4;//居合切りの1コマを何フレーム表示するか
constexpr int light_cut_frame_num = 10;//居合切りのコマ数

void Player::NormalUpdate(Input& input)
{
	Move(input, 1.0f);

	//弾きボタンを押した瞬間にジャストガード受付状態へ切り替える
	if (input.IsTriggered("parry"))
	{
		update_ = &Player::JustGuardUpdate;//次のフレームからJustGuardUpdateが呼ばれる
		frame_ = just_guard_frame;
	}
	else if (input.IsTriggered("iai") && IsGaugeMax())
	{
		update_ = &Player::IaiStanceUpdate;
	}
}

void Player::JustGuardUpdate(Input& input)
{
	Move(input, guard_move_rate);

	//受付時間が残っている間は、この状態のまま
	if (--frame_ > 0)
	{
		return;
	}

	//受付時間が終わったとき、ボタンを押し続けていれば通常ガードへ、離していれば通常状態へ
	if (input.IsPressed("parry"))
	{
		update_ = &Player::GuardUpdate;
		frame_ = guard_frame;//通常ガードが続く時間をセット
	}
	else
	{
		update_ = &Player::NormalUpdate;
	}
}

void Player::GuardUpdate(Input& input)
{
	Move(input, guard_move_rate);

	//ボタンを離した、または通常ガードの時間が終わったら、通常状態へ戻る
	if (!input.IsPressed("parry") || --frame_ < 0)
	{
		update_ = &Player::NormalUpdate;
	}
}

void Player::GuardBreakUpdate(Input& input)
{
	//動けないが、重力や床の処理は必要なのでMoveは呼ぶ(速度の倍率を0にする)
	Move(input, 0.0f);

	//frame_が残っている間は、この状態のまま
	if (--frame_ > 0)
	{
		return;
	}
	//時間が終わったら通常状態へ戻る
	update_ = &Player::NormalUpdate;
}

void Player::IaiStanceUpdate(Input& input)
{
	Move(input, 0.0f);

	if (!input.IsPressed("iai"))
	{
		update_ = &Player::IaiUpdate;
		frame_ = iai_frame;
		velX_ = iai_dash_speed * facingDir_;//向いている方向に、一気に飛び出す
		gauge_ = 0;
	}
}

void Player::IaiUpdate(Input& input)
{
	//動けないが、重力や床の処理は必要なのでMoveは呼ぶ(速度の倍率を0にする)
	Move(input, 0.0f);

	//判定が出ている時間が残っている間は、この状態のまま
	if (--frame_ > 0)
	{
		return;
	}
	//時間が終わったら通常状態へ戻る(ここに来た=ボスに当たらなかった=失敗)
	update_ = &Player::NormalUpdate;
}

void Player::IaiSlashUpdate(Input& input)
{
	//動けないが、重力や床の処理は必要なのでMoveは呼ぶ
	Move(input, 0.0f);

	//大技を出している時間が残っている間は、この状態のまま
	if (--frame_ > 0)
	{
		return;
	}
	update_ = &Player::NormalUpdate;
}

void Player::Move(Input& input, float speedRate)
{
	float moveInputX = 0.0f;//横方向の入力値(-1.0～1.0)

	//キーボードの矢印キー・パッドの十字キー(どちらもInputが"left""right"にまとめてくれる)
	if (input.IsPressed("left"))
	{
		moveInputX -= 1.0f;
	}
	if (input.IsPressed("right"))
	{
		moveInputX += 1.0f;
	}

	//スティックが倒されている場合は、スティック入力を優先する
	//(デッドゾーンの処理はInput側で済んでいるので、0かどうかを見るだけでよい)
	const float stickX = input.GetLeftStickX();
	if (stickX != 0.0f)
	{
		moveInputX = stickX;
	}

	//入力の向きにプレイヤーの向きを合わせる
	if (moveInputX > 0.0f)
	{
		facingDir_ = 1;
	}
	else if (moveInputX < 0.0f)
	{
		facingDir_ = -1;
	}

	//スティックの傾きに応じた目標速度を計算する(ガード中はspeedRateで遅くなる)
	float targetVelocityX = moveInputX * max_move_speed * speedRate;

	//現在の速度を目標速度へ徐々に近づける
	velX_ += (targetVelocityX - velX_) * move_response;

	//速度をプレイヤーのX座標へ反映する
	posX_ += velX_;

	//空中ジャンプを防ぐため、床に立っている時だけジャンプできるようにする
	if (isGround_ && input.IsTriggered("jump"))
	{
		velY_ = jump_power;
	}

	velY_ += gravity;
	posY_ += velY_;

	//床の高さ=画面の下端からプレイヤーの半分の大きさだけ上
	const auto& wsize =
		Application::GetInstance().GetWindowSize();
	const float floorY = static_cast<float>(wsize.h - player_half_size);
	if (posY_ >= floorY)
	{
		posY_ = floorY;
		velY_ = 0.0f;
		isGround_ = true;
	}
	else
	{
		isGround_ = false;
	}

	//プレイヤーが画面外に出ないようにする
	const float wallLeft = static_cast<float>(player_half_size);
	const float wallRight = static_cast<float>(wsize.w - player_half_size);
	if (posX_ < wallLeft)
	{
		posX_ = wallLeft;
		velX_ = 0.0f;
	}
	else if (posX_ > wallRight)
	{
		posX_ = wallRight;
		velX_ = 0.0f;
	}
}

bool Player::IsAnimEnd(int frameNum, int animSpeed) const
{
	if (animFrame_ / animSpeed >= frameNum)
	{
		return true;//最後まで再生した
	}
	return false;//まだ途中
}

void Player::Init()
{
	const auto& wsize =
		Application::GetInstance().GetWindowSize();
	posX_ = static_cast<float>(wsize.w) / 2.0f; //画面の中央にプレイヤーを置く
	posY_ = static_cast<float>(wsize.h) / 2.0f;
	velX_ = 0.0f;
	velY_ = 0.0f;
	facingDir_ = 1;
	isGround_ = false;
	frame_ = 0;
	gauge_ = 0;
	animFrame_ = 0;
	anim_ = Anim::idle;
	update_ = &Player::NormalUpdate;//最初は通常状態から
	
	LoadDivGraph("sozai/image/player/idle.png", idle_frame_num, idle_frame_num, 1, sprite_size,sprite_size, idleHandles_);
	LoadDivGraph("sozai/image/player/running.png", run_frame_num, run_frame_num, 1, sprite_size,sprite_size, runHandles_);
	LoadDivGraph("sozai/image/player/to_run.png", to_run_frame_num, to_run_frame_num, 1, sprite_size,sprite_size, toRunHandles_);
	LoadDivGraph("sozai/image/player/break_run.png", break_run_frame_num, break_run_frame_num, 1, sprite_size, sprite_size, breakRunHandles_);
	LoadDivGraph("sozai/image/player/turn.png", turn_frame_num, turn_frame_num, 1, sprite_size, sprite_size, turnHandles_);
	LoadDivGraph("sozai/image/player/jump_up.png", jump_up_frame_num, jump_up_frame_num, 1, sprite_size, sprite_size, jumpUpHandles_);
	LoadDivGraph("sozai/image/player/fall_start.png", fall_start_frame_num, fall_start_frame_num, 1, sprite_size, sprite_size, fallStartHandles_);
	LoadDivGraph("sozai/image/player/jump_fall.png", jump_fall_frame_num, jump_fall_frame_num, 1, sprite_size, sprite_size, jumpFallHandles_);
	LoadDivGraph("sozai/image/player/land.png", land_frame_num, land_frame_num, 1, sprite_size, sprite_size, landHandles_);
	LoadDivGraph("sozai/image/player/to_block.png", to_block_frame_num, to_block_frame_num, 1, sprite_size, sprite_size, toBlockHandles_);
	LoadDivGraph("sozai/image/player/blocking.png", blocking_frame_num, blocking_frame_num, 1, sprite_size, sprite_size, blockingHandles_);
	LoadDivGraph("sozai/image/player/block.png", block_frame_num, block_frame_num, 1, sprite_size, sprite_size, blockHandles_);
	LoadDivGraph("sozai/image/player/break_block.png", break_block_frame_num, break_block_frame_num, 1, break_block_width, sprite_size, breakBlockHandles_);
	LoadDivGraph("sozai/image/player/out_block.png", out_block_frame_num, out_block_frame_num, 1, sprite_size, sprite_size, outBlockHandles_);
	LoadDivGraph("sozai/image/player/to_light_cut.png", to_light_cut_frame_num, to_light_cut_frame_num, 1, light_cut_width, light_cut_height, toLightCutHandles_);
	LoadDivGraph("sozai/image/player/light_cut_charging.png", light_cut_charging_frame_num, light_cut_charging_frame_num, 1, light_cut_width, light_cut_height, lightCutChargingHandles_);
	LoadDivGraph("sozai/image/player/light_cut.png", light_cut_frame_num, light_cut_frame_num, 1, light_cut_width, light_cut_height, lightCutHandles_);
}

void Player::End()
{
	//Initで読み込んだ画像を全部片付ける(片付けないと、遊ぶたびにメモリに溜まっていく)
	for (int handle : idleHandles_) { DeleteGraph(handle); }
	for (int handle : runHandles_) { DeleteGraph(handle); }
	for (int handle : toRunHandles_) { DeleteGraph(handle); }
	for (int handle : breakRunHandles_) { DeleteGraph(handle); }
	for (int handle : turnHandles_) { DeleteGraph(handle); }
	for (int handle : jumpUpHandles_) { DeleteGraph(handle); }
	for (int handle : fallStartHandles_) { DeleteGraph(handle); }
	for (int handle : jumpFallHandles_) { DeleteGraph(handle); }
	for (int handle : landHandles_) { DeleteGraph(handle); }
	for (int handle : toBlockHandles_) { DeleteGraph(handle); }
	for (int handle : blockingHandles_) { DeleteGraph(handle); }
	for (int handle : blockHandles_) { DeleteGraph(handle); }
	for (int handle : breakBlockHandles_) { DeleteGraph(handle); }
	for (int handle : outBlockHandles_) { DeleteGraph(handle); }
	for (int handle : toLightCutHandles_) { DeleteGraph(handle); }
	for (int handle : lightCutChargingHandles_) { DeleteGraph(handle); }
	for (int handle : lightCutHandles_) { DeleteGraph(handle); }
}

void Player::Update(Input& input)
{
	//状態の関数を呼ぶ前の向きを覚えておく(呼んだ後と比べて、振り向いたかを調べるため)
	const int prevFacingDir = facingDir_;

	//update_がさしている「今の状態の関数」を呼ぶ
	(this->*update_)(input);

	++animFrame_;//アニメーション用のカウンタは、状態に関係なく毎フレーム進める

	//今のアニメーションごとに、次に再生するアニメーションを決める
	const bool isMoving = std::abs(velX_) >= run_anim_threshold;//走るくらいの速さで動いているか
	const bool isTurned = facingDir_ != prevFacingDir;//このフレームで振り向いたか
	Anim nextAnim = anim_;//基本は、今のアニメーションのまま

	if (update_ == &Player::GuardBreakUpdate)
	{
		//ガードを崩されている間は、ずっと崩されるアニメーション
		nextAnim = Anim::break_block;
	}
	else if (update_ == &Player::IaiStanceUpdate)
	{
		//居合の構え始め → 最後まで再生したら、構えのループへ
		switch (anim_) {
		case Anim::to_light_cut:
			if (IsAnimEnd(to_light_cut_frame_num, to_light_cut_anim_speed))
			{
				nextAnim = Anim::light_cut_charging;
			}
			break;
		case Anim::light_cut_charging:
			//構えのループ → そのまま
			break;
		default:
			//それ以外(構え始めた瞬間) → 構え始めへ
			nextAnim = Anim::to_light_cut;
			break;
		}
	}
	else if (IsIaiCounterWindow() || IsIaiActive())
	{
		//抜刀(見切りの受付)から大技まで、居合切りを続けて再生する(途中で最初に戻さない)
		nextAnim = Anim::light_cut;
	}
	else if(IsJustGuarding() || IsGuarding())
	{
		//ガード中:今のアニメーションごとに決める
		switch (anim_) {
		case Anim::to_block:
			//構え始め → 最後まで再生したら、ガード中のループへ
			if (IsAnimEnd(to_block_frame_num, to_block_anim_speed))
			{
				nextAnim = Anim::blocking;
			}
			break;
		case Anim::block:
			//ガード成功 → 最後まで再生したら、ガード中のループへ
			if (IsAnimEnd(block_frame_num, block_anim_speed))
			{
				nextAnim = Anim::blocking;
			}
			break;
		case Anim::blocking:
			//ガード中のループ → そのまま
			break;
		default:
			//それ以外(ガードを始めた瞬間) → 構え始めへ
			nextAnim = Anim::to_block;
			break;
		}
	}
	else if (anim_ == Anim::block && !IsAnimEnd(block_frame_num, block_anim_speed))
	{
		//ガード成功の途中は、ガードをやめても最後まで再生する(何もしない=今のまま)
	}
	else if (anim_ == Anim::to_block || anim_ == Anim::blocking || anim_ == Anim::block)
	{
		//ガードをやめた(ボタンを離した、もしくは時間切れ) → 構え解除へ
		nextAnim = Anim::out_block;
	}
	else if (anim_ == Anim::break_block)
	{
		//崩された状態が終わった → 待機へ
		nextAnim = Anim::idle;
	}
	else if (anim_ == Anim::out_block)
	{
		//構え解除 → 最後まで再生したら、待機へ
		if (IsAnimEnd(out_block_frame_num, out_block_anim_speed))
		{
			nextAnim = Anim::idle;
		}
	}
	else if (anim_ == Anim::light_cut)
	{
		//居合切りの途中は、空振りで通常状態に戻っても最後まで再生する。終わったら待機へ
		if (IsAnimEnd(light_cut_frame_num, light_cut_anim_speed))
		{
			nextAnim = Anim::idle;
		}
	}
	else if (!isGround_)
	{
		//空中にいるとき
		if (velY_ < 0.0f)
		{
			//上がっている間は、ずっと上昇中
			nextAnim = Anim::jump_up;
		}
		else
		{
			//落ちているとき
			switch (anim_) {
			case Anim::jump_up:
				// 上昇中 → 落ち始めた瞬間なので、落ち始めへ
				nextAnim = Anim::fall_start;
				break;
			case Anim::fall_start:
				//落ち始め → 最後まで再生したら、下降中へ
				if (IsAnimEnd(fall_start_frame_num, fall_start_anim_speed))
				{
					nextAnim = Anim::jump_fall;
				}
				break;
			case Anim::jump_fall:
				//下降中 → そのまま
				break;
			default:
				//それ以外(地面のアニメのまま落ち始めた。ゲーム開始時など) → 下降中へ
				nextAnim = Anim::jump_fall;
				break;
			}
		}
	}
	else
	{
		switch (anim_) {
		case Anim::idle:
			//待機 → 動き出したら、走りはじめへ
			if (isMoving)
			{
				nextAnim = Anim::to_run;
			}
			break;
		case Anim::to_run:
			//走りはじめ → 振り向いたらターンへ、途中で止まったら走り終わりへ、最後まで再生したら走りループへ
			if (isTurned)
			{
				nextAnim = Anim::turn;
			}
			else if (!isMoving)
			{
				nextAnim = Anim::break_run;
			}
			else if (IsAnimEnd(to_run_frame_num, to_run_anim_speed))
			{
				nextAnim = Anim::run;
			}
			break;
		case Anim::run:
			//走りループ → 振り向いたらターンへ、止まったら走り終わりへ
			if (isTurned)
			{
				nextAnim = Anim::turn;
			}
			else if (!isMoving)
			{
				nextAnim = Anim::break_run;
			}
			break;
		case Anim::break_run:
			//走り終わり → 途中でまた動き出したら走りはじめへ、最後まで再生したら待機へ
			if (isMoving)
			{
				nextAnim = Anim::to_run;
			}
			else if (IsAnimEnd(break_run_frame_num, break_run_anim_speed))
			{
				nextAnim = Anim::idle;
			}
			break;
		case Anim::turn:
			//ターン → ターン中にまた振り向いたらanimFrame_を0に戻して最初から再生しなおす、途中で動きを止めたら走り終わりへ、最後まで再生したら走りループへ
			if (isTurned)
			{
				animFrame_ = 0;//もう一度、最初から振り向く
			}
			else if (IsAnimEnd(turn_frame_num, turn_anim_speed))
			{
				if (isMoving)
				{
					nextAnim = Anim::run;
				}
				else
				{
					nextAnim = Anim::break_run;
				}
			}
			break;
		case Anim::land:
			//着地 → 途中で動き出したら走りループへ、最後まで再生したらidleへ
			if (isMoving)
			{
				nextAnim = Anim::run;
			}
			else if (IsAnimEnd(land_frame_num, land_anim_speed))
			{
				nextAnim = Anim::idle;
			}
			break;
		case Anim::jump_up:
		case Anim::fall_start:
		case Anim::jump_fall:
			//空中のアニメーションのまま床についた → 着地へ
			nextAnim = Anim::land;
			break;
		}
	}
	
	//アニメーションが切り替わったら、1コマ目から再生しなおす
	if (nextAnim != anim_)
	{
		anim_ = nextAnim;
		animFrame_ = 0;
	}
}

void Player::Draw()
{
	if (idleHandles_[0] == -1)
	{
		DrawBox(
			static_cast<int>(posX_) - player_half_size,
			static_cast<int>(posY_) - player_half_size,
			static_cast<int>(posX_) + player_half_size,
			static_cast<int>(posY_) + player_half_size,
			GetColor(255, 0, 0),
			TRUE);
	}
	else
	{
		//今のアニメーションに合わせて、描く画像を選ぶ
		int handle = idleHandles_[0];
		bool isReverse = facingDir_ == -1;//基本は「左を向いていたら反転」
		int frameHeight = sprite_size;//1コマの高さ(大きさが違うアニメーションの時は、switchの中で変える)
		int feetMargin = sprite_feet_margin;//1コマの、足元より下の隙間
		int bodyOffsetX = 0;//体の真ん中が、画像の真ん中から右にずれている量(px)
		switch (anim_) {
		case Anim::idle:
			handle = idleHandles_[(animFrame_ / idle_anim_speed) % idle_frame_num];
			break;
		case Anim::run:
			handle = runHandles_[(animFrame_ / run_anim_speed) % run_frame_num];
			break;
		case Anim::to_run:
			//1回だけのアニメーションなので「%」は使わない。念のため最後のコマより先に行かないようにする
			handle = toRunHandles_[(std::min)(animFrame_ / to_run_anim_speed, to_run_frame_num - 1)];
			break;
		case Anim::break_run:
			//1回だけのアニメーションなので「%」は使わない。念のため最後のコマより先に行かないようにする
			handle = breakRunHandles_[(std::min)(animFrame_ / break_run_anim_speed, break_run_frame_num - 1)];
			break;
		case Anim::turn:
			handle = turnHandles_[(std::min)(animFrame_ / turn_anim_speed, turn_frame_num - 1)];
			isReverse = facingDir_ == 1;
			break;
		case Anim::jump_up:
			handle = jumpUpHandles_[(animFrame_ / jump_up_anim_speed) % jump_up_frame_num];
			break;
		case Anim::fall_start:
			handle = fallStartHandles_[(std::min)(animFrame_ / fall_start_anim_speed, fall_start_frame_num - 1)];
			break;
		case Anim::jump_fall:
			handle = jumpFallHandles_[(animFrame_ / jump_fall_anim_speed) % jump_fall_frame_num];
			break;
		case Anim::land:
			handle = landHandles_[(std::min)(animFrame_ / land_anim_speed, land_frame_num - 1)];
			break;
		case Anim::to_block:
			handle = toBlockHandles_[(std::min)(animFrame_ / to_block_anim_speed, to_block_frame_num - 1)];
			break;
		case Anim::blocking:
			handle = blockingHandles_[(animFrame_ / blocking_anim_speed) % blocking_frame_num];
			break;
		case Anim::block:
			handle = blockHandles_[(std::min)(animFrame_ / block_anim_speed, block_frame_num - 1)];
			break;
		case Anim::break_block:
			handle = breakBlockHandles_[(std::min)(animFrame_ / break_block_anim_speed, break_block_frame_num - 1)];
			break;
		case Anim::out_block:
			handle = outBlockHandles_[(std::min)(animFrame_ / out_block_anim_speed, out_block_frame_num - 1)];
			break;
		case Anim::to_light_cut:
			handle = toLightCutHandles_[(std::min)(animFrame_ / to_light_cut_anim_speed, to_light_cut_frame_num - 1)];
			frameHeight = light_cut_height;
			feetMargin = light_cut_feet_margin;
			bodyOffsetX = light_cut_body_offset_x;
			break;
		case Anim::light_cut_charging:
			handle = lightCutChargingHandles_[(animFrame_ / light_cut_charging_anim_speed) % light_cut_charging_frame_num];
			frameHeight = light_cut_height;
			feetMargin = light_cut_feet_margin;
			bodyOffsetX = light_cut_body_offset_x;
			break;
		case Anim::light_cut:
			handle = lightCutHandles_[(std::min)(animFrame_ / light_cut_anim_speed, light_cut_frame_num - 1)];
			frameHeight = light_cut_height;
			feetMargin = light_cut_feet_margin;
			bodyOffsetX = light_cut_body_offset_x;
			break;
		}

		//足元を床に合わせる(アニメーションごとの高さと足元のすき間で計算する)
		const float feetY = posY_ + player_half_size;//画面での足元のY
		const float centerToFeet = ((frameHeight - feetMargin) - frameHeight / 2) * draw_scale;//画面での、画像の真ん中から足元までの距離
		const float centerY = feetY - centerToFeet;//画像の真ん中のY(足元から上なので引く)
		//体が画像の真ん中からずれている分だけ、画像を逆にずらして描く(左向きのときは反転するので、ずらす向きも逆になる)
		const float centerX = posX_ - bodyOffsetX * draw_scale * facingDir_;

		// プレイヤーの画像を描画
		DrawRotaGraph(
			static_cast<int>(centerX),
			static_cast<int>(centerY),
			draw_scale,
			0.0,
			handle,
			TRUE,
			isReverse
		);
}

	//弾き判定の表示色を状態ごとに変える
	unsigned int parryColor = GetColor(100, 100, 100); // 通常状態の色:灰色
	if (IsJustGuarding())
	{
		parryColor = GetColor(0, 255, 255); // ジャストガード受付中の色:水色
	}
	else if (IsGuarding())
	{
		parryColor = GetColor(0, 100, 255); // 通常ガード中の色:青
	}

	const Circle parryCollision = GetParryCollision();//前方にあるパリィ判定
	DrawCircle(
		static_cast<int>(parryCollision.x),
		static_cast<int>(parryCollision.y),
		static_cast<int>(parryCollision.radius),
		parryColor,
		FALSE);

	//居合:構え中は届く範囲を枠線で、抜刀中は塗りつぶしで見せる
	const Circle iaiCollision = GetIaiCollision();
	if (update_ == &Player::IaiStanceUpdate || IsIaiCounterWindow())
	{
		DrawCircle(
			static_cast<int>(iaiCollision.x),
			static_cast<int>(iaiCollision.y),
			static_cast<int>(iaiCollision.radius),
			GetColor(255, 255, 255),
			FALSE);
	}
	else if (IsIaiActive())
	{
		DrawCircle(
			static_cast<int>(iaiCollision.x),
			static_cast<int>(iaiCollision.y),
			static_cast<int>(iaiCollision.radius),
			GetColor(255, 255, 255),
			TRUE);
	}
}

int Player::GetX() const
{
	return static_cast<int>(posX_);
}

int Player::GetY() const
{
	return static_cast<int>(posY_);
}

bool Player::IsJustGuarding() const
{
	//update_が「JustGuardUpdate住所」を指していれば、ジャストガード受付中
	return update_ == &Player::JustGuardUpdate;
}

bool Player::IsGuarding() const
{
	return update_ == &Player::GuardUpdate;
}

Circle Player::GetParryCollision() const
{
	Circle parryCollision; // プレイヤーの弾き判定

	parryCollision.x = posX_; // 円の中心のX座標を設定
	parryCollision.y = posY_; // 円の中心のY座標を設定
	parryCollision.x += parry_offset * facingDir_; // プレイヤーの前方へ判定を移動
	parryCollision.radius = parry_radius; // 円の半径を設定

	return parryCollision;
}

float Player::GetParryRadius() const
{
	return parry_radius;
}

Circle Player::GetHitCollision() const
{
	//体の当たり判定は、描画している四角に大体収まる大きさの円にする
	return{ posX_,posY_,static_cast<float>(player_half_size) };
}

void Player::OnJustGuard()
{
	//足した後の値と最大値の小さい方を入れる(最大値を超えないようにする)
	gauge_ = (std::min)(gauge_ + just_guard_gauge, gauge_max);
	anim_ = Anim::block;
	animFrame_ = 0;
}

void Player::OnGuardBroken()
{
	//ガードを崩された状態にして、動けない時間をセットする
	update_ = &Player::GuardBreakUpdate;
	frame_ = guard_break_frame;
}

void Player::OnIaiCounter()
{
	//見切りに成功したので、大技を出す
	update_ = &Player::IaiSlashUpdate;
	frame_ = iai_slash_frame;
	velX_ = iai_slash_dash_speed * facingDir_;//見切りに成功したので、一気に切り込む
}

bool Player::IsGaugeMax() const
{
	return gauge_ >= gauge_max;
}

float Player::GetGaugeRate() const
{
	return static_cast<float>(gauge_) / static_cast<float>(gauge_max);
}

bool Player::IsIaiActive() const
{
	//大技を出している間だけ、ボスにダメージを与える判定が出ている
	return update_ == &Player::IaiSlashUpdate;
}

bool Player::IsIaiCounterWindow() const
{
	return update_ == &Player::IaiUpdate;
}


Circle Player::GetIaiCollision() const
{
	//弾き判定と同じく、向いている方向の前方に出す
	return { posX_ + iai_offset * facingDir_,posY_,iai_radius };
}
