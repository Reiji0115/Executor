#include<DxLib.h>
#include<memory>
#include"GameClearScene.h"
#include"SceneController.h"
#include"TitleScene.h"
#include"Input.h"

GameClearScene::GameClearScene(SceneController& controller) :Scene(controller)
{
}

void GameClearScene::Update(Input& input)
{
	if (input.IsTriggered("ok")) {
		controller_.ChangeScene(std::make_shared<TitleScene>(controller_));
		return;//ChangeSceneの後は自分が消えているので、すぐにreturnする
	}
}

void GameClearScene::Draw()
{
	DrawString(100, 100, "GAME CLEAR", GetColor(255, 255, 0));
	DrawString(100, 132, "Press Enter / Circle", GetColor(255, 255, 255));
}
