#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    long long accX = 0;
    long long accY = 0;
    long long bugX = 0;
    long long bugY = 0;

    for (int i = 0; i < n; ++i) {
        std::string cmd;
        std::cin >> cmd;
        if (cmd == "bouge") {
            long long dx = 0;
            long long dy = 0;
            std::cin >> dx >> dy;
            accX += dx;
            accY += dy;
            bugX = dx;
            bugY = dy;
        } else if (cmd == "image") {
            std::cout << accX << ' ' << accY << ' ' << bugX << ' ' << bugY << '\n';
            accX = 0;
            accY = 0;
        }
    }

    return 0;
}
