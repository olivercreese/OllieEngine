#pragma once

#include <eng.h>

class TestObject : public eng::GameObject
{
    GAMEOBJECT(TestObject)
public:
    TestObject();

    void Update(float deltaTime) override;

private:

};