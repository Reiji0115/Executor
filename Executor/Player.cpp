#include"DxLib.h"
#include<cmath>
#include"Player.h"
#include"Application.h"
#include"Input.h"

namespace
{
	constexpr float kGravity = 0.5f;//1フレームごとに下向きに加える速度
	constexpr float kJumpPower = -10.0f; // ジャンプした瞬間の上向きの速度
	constexpr float kMaxMoveSpeed = 5.0f; // プレイヤーの横移動の最高速度
	constexpr float kMoveResponse = 0.2f; // 現在速度を目標速度へ近づける割合
	constexpr float kGuardMoveRate = 0.3f; // ガード中の移動速度の倍率
	constexpr int kPlayerHalfSize = 25;
	constexpr int kJustGuardFrame = 7; // ジャストガード受付中のフレーム数
	constexpr float kParryRadius = 40.0f; // 弾き判定の半径
	constexpr float kParryOffset = 45.0f; // プレイヤー中心から前方へずらす距離
}

void Player::NormalUpdate(Input& input)
{
	Move(input, 1.0f);

	//弾きボタンを押した瞬間にジャストガード受付状態へ切り替える
	if (input.IsTriggered("parry"))
	{
		update_ = &Player::JustGuardUpdate;//次のフレームからJustGuardUpdateが呼ばれる
		frame_ = kJustGuardFrame;
	}
}

void Player::JustGuardUpdate(Input& input)
{
	Move(input, kGuardMoveRate);

	//受付時間が残っている間は、この状態のまま
	if (--frame_ > 0)
	{
		return;
	}

	//受付時間が終わったとき、ボタンを押し続けていれば通常ガードへ、離していれば通常状態へ
	if (input.IsPressed("parry"))
	{
		update_ = &Player::GuardUpdate;
	}
	else
	{
		update_ = &Player::NormalUpdate;
	}
}

void Player::GuardUpdate(Input& input)
{
	Move(input, kGuardMoveRate);

	//ボタンを話したら通常状態へ戻る
	if (!input.IsPressed("parry"))
	{
		update_ = &Player::NormalUpdate;
	}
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
		m_facingDirection = 1;
	}
	else if (moveInputX < 0.0f)
	{
		m_facingDirection = -1;
	}

	//スティックの傾きに応じた目標速度を計算する(ガード中はspeedRateで遅くなる)
	float targetVelocityX = moveInputX * kMaxMoveSpeed * speedRate;

	//現在の速度を目標速度へ徐々に近づける
	m_playerVelocityX += (targetVelocityX - m_playerVelocityX) * kMoveResponse;

	//速度をプレイヤーのX座標へ反映する
	m_playerX += m_playerVelocityX;

	//空中ジャンプを防ぐため、床に立っている時だけジャンプできるようにする
	if (isGround_ && input.IsTriggered("jump"))
	{
		m_playerVelocityY = kJumpPower;
	}

	m_playerVelocityY += kGravity;
	m_playerY += m_playerVelocityY;

	//床の高さ=画面の下端からプレイヤーの半分の大きさだけ上
	const auto& wsize =
		Application::GetInstance().GetWindowSize();
	const float floorY = static_cast<float>(wsize.h - kPlayerHalfSize);
	if (m_playerY >= floorY)
	{
		m_playerY = floorY;
		m_playerVelocityY = 0.0f;
		isGround_ = true;
	}
	else
	{
		isGround_ = false;
	}
}

void Player::Init()
{
	const auto& wsize =
		Application::GetInstance().GetWindowSize();
	m_playerX = static_cast<float>(wsize.w) / 2.0f; //画面の中央にプレイヤーを置く
	m_playerY = static_cast<float>(wsize.h) / 2.0f;
	m_playerVelocityX = 0.0f;
	m_playerVelocityY = 0.0f;
	m_facingDirection = 1;
	isGround_ = false;
	frame_ = 0;
	update_ = &Player::NormalUpdate;//最初は通常状態から
	
	m_playerGraph = LoadGraph("sozai/image/player2.png");
}

void Player::End()
{
}
void Player::Update(Input& input)
{
	//update_がさしている「今の状態の関数」を呼ぶ
	(this->*update_)(input);
}

void Player::Draw()
{
	if (m_playerGraph == -1)
	{
		DrawBox(
			static_cast<int>(m_playerX) - kPlayerHalfSize,
			static_cast<int>(m_playerY) - kPlayerHalfSize,
			static_cast<int>(m_playerX) + kPlayerHalfSize,
			static_cast<int>(m_playerY) + kPlayerHalfSize,
			GetColor(255, 0, 0),
			TRUE);
	}
	else
	{
		// プレイヤーの画像を描画
		DrawExtendGraph(
			static_cast<int>(m_playerX) - kPlayerHalfSize,
			static_cast<int>(m_playerY) - kPlayerHalfSize,
			static_cast<int>(m_playerX) + kPlayerHalfSize,
			static_cast<int>(m_playerY) + kPlayerHalfSize,
			m_playerGraph,
			TRUE);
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
}

int Player::GetX() const
{
	return static_cast<int>(m_playerX);
}

int Player::GetY() const
{
	return static_cast<int>(m_playerY);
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

	parryCollision.x = m_playerX; // 円の中心のX座標を設定
	parryCollision.y = m_playerY; // 円の中心のY座標を設定
	parryCollision.x += kParryOffset * m_facingDirection; // プレイヤーの前方へ判定を移動
	parryCollision.radius = kParryRadius; // 円の半径を設定

	return parryCollision;
}

float Player::GetParryRadius() const
{
	return kParryRadius;
}
