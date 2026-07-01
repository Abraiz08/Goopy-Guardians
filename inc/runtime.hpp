#pragma once

struct GLFWwindow; // changed from class cuz compilation error

class Runtime
{
protected:
    GLFWwindow* window = nullptr;
    bool        isDone = false;

public:
    Runtime(GLFWwindow* _window)
        : window(_window)
        , isDone(false)
    {
    }

    virtual ~Runtime() = default;

    virtual void tick(double dt) = 0;
    virtual void render()        = 0;
    virtual void init() {};

    inline bool getRuntimeDone() { return isDone; }
};
