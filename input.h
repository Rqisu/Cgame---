#ifndef INPUT_H
#define INPUT_H

enum class Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT,
    NONE,
    QUIT,
    STATUS
};

class Input {
public:
    static Direction getInput();
    static void waitForAnyKey();
};

#endif // INPUT_H

