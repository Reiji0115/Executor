#pragma once
#include<memory>
#include"Scene.h"

class Player;//shared_ptrでしか使わないので前方宣言
class Boss;

/// <summary>
/// ゲーム本編のシーン
/// </summary>
class GameScene : public Scene
{
private:
	//ガード結果の表示の種類
	enum class GuardResult {
		none,//表示なし
		just,//ジャストガード成功
		guard,//通常ガード
	};

	int frame_ = 0;//経過フレーム数
	std::shared_ptr<Player>player_;//プレイヤー
	std::shared_ptr<Boss>boss_;//ボス
	GuardResult guardResult_ = GuardResult::none;//直前のガード結果

	int guardResultFrame_ = 0;//ガード結果表示の残りフレーム数
	int hitStopFrame_ = 0;//ヒットストップの残りフレーム数(0より大きい間は時間が止まる)
public:
	GameScene(SceneController& controller);
	~GameScene();

	void Update(Input& input)override;
	void Draw()override;
};

