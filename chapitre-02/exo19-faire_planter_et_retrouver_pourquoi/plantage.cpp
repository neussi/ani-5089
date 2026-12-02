#include <iostream>

int declencher_plantage(int *ptr) {
    return *ptr; // lecture volontaire d'un pointeur nul (SIGSEGV)
}

int main() {
    std::cout << "Demarrage avant plantage volontaire..." << std::endl;
    int *p = nullptr;
    int valeur = declencher_plantage(p);
    std::cout << valeur << std::endl;
    return 0;
}
