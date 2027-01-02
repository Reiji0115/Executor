#include"Collision.h"
#include<cmath>
#include<algorithm>

bool Collision::IsCircleHit(const Circle& first, const Circle& second)
{
	const float distanceX = first.x - second.x; // 二つの円の中心のX座標の差

	const float distanceY = first.y - second.y; // 二つの円の中心のY座標の差
	
	const float distanceSquared = distanceX * distanceX + distanceY * distanceY;
	
	const float radiusSum = first.radius + second.radius;
	
	return distanceSquared <= radiusSum * radiusSum;
}

bool Collision::IsRectangleHit(const CollisionRectangle& first, const CollisionRectangle& second)
{
	//横も縦も重なっていれば、当たっている
	return first.left < second.right && second.left < first.right &&
		first.top < second.bottom && second.top < first.bottom;
}

bool Collision::IsCircleRectangleHit(const Circle& circle, const CollisionRectangle& rectangle)
{
	//四角の中で、円の中心に一番近い点を探す(円の中心を、四角の範囲の中に押し込む)
	const float nearestX = (std::clamp)(circle.x, rectangle.left, rectangle.right);
	const float nearestY = (std::clamp)(circle.y, rectangle.top, rectangle.bottom);
	//その点と円の中心の距離が、半径以下なら当たっている
	const float distanceX = circle.x - nearestX;
	const float distanceY = circle.y - nearestY;
	return distanceX * distanceX + distanceY * distanceY <= circle.radius * circle.radius;
}