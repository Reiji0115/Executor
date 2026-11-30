#include"DxLib.h"
#include<cmath>
#include"Player.h"
#include"Application.h"
#include"Input.h"

namespace
{
	constexpr float kGravity = 0.5f;
	constexpr float kMaxMoveSpeed = 5.0f; // プレイヤーの横移動の最高速度
	constexpr float kMoveResponse = 0.2f; // 現在速度を目標速度へ近づける割合
	constexpr int kPlayerHalfSize = 25;
	constexpr int kParryDuration = 8; // 弾き状態を維持するフレーム数
	constexpr float kParryRadius = 40.0f; // 弾き判定の半径
	constexpr float kParryOffset = 45.0f; // プレイヤー中心から前方へずらす距離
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
	m_isParrying = false;
	m_parryTimer = 0;

	m_playerGraph = LoadGraph("sozai/image/player2.png");
}

void Player::End()
{
}
void Player::Update(Input& input)
{
	//弾きボタンを押した瞬間に弾き状態にする
	//(押しっぱなしで弾き続けられないよう、IsPressedではなくIsTriggeredを使う)
	if (input.IsTriggered("parry"))
	{
		m_isParrying = true;
		m_parryTimer = kParryDuration;
	}

	if (m_parryTimer > 0)
	{
		--m_parryTimer;
	}
	else
	{
		m_isParrying = false;
	}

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

	//スティックの傾きに応じた目標速度を計算する
	float targetVelocityX = moveInputX * kMaxMoveSpeed;

	//現在の速度を目標速度へ徐々に近づける
	m_playerVelocityX += (targetVelocityX - m_playerVelocityX) * kMoveResponse;

	//速度をプレイヤーのX座標へ反映する
	m_playerX += m_playerVelocityX;

	if (input.IsTriggered("jump"))
	{
		m_playerVelocityY = -10.0f;
	}

	m_playerVelocityY += kGravity;
	m_playerY += static_cast<int>(m_playerVelocityY);

	//床の高さ＝画面の下端からプレイヤーの半分の大きさだけ上
	const auto& wsize =
		Application::GetInstance().GetWindowSize();
	const float floorY = static_cast<float>(wsize.h -
		kPlayerHalfSize);
	if (m_playerY >= floorY)
	{
		m_playerY = static_cast<int>(floorY);
		m_playerVelocityY = 0.0f;
	}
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

	const Circle parryCircle = GetParryCollision(); // 前方にあるパリィ判定
	const int parryColor = m_isParrying
		? GetColor(0, 255, 255)
		: GetColor(100, 100, 100); // パリィ中かどうかによる判定表示色

	DrawCircle(
		static_cast<int>(parryCircle.x),
		static_cast<int>(parryCircle.y),
		static_cast<int>(GetParryRadius()),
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

bool Player::IsParrying() const
{
	return m_isParrying;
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
