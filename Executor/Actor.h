#pragma once
class Input;

class Actor
{
public:
	virtual ~Actor() = default;

	virtual void Init() = 0;
	virtual void End() = 0;
	virtual void Update(Input& input) = 0;
	virtual void Draw() = 0;
};