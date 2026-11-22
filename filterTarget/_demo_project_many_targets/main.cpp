#include <iostream>

// Every target of this project is built from this file; TARGET_NAME is set by CMakeLists.txt.
int main()
{
    std::cout << "I am the target '" << TARGET_NAME << "'\n";
    return 0;
}
