// Entrada de un programa de ventanas: sin esto, al hacer doble clic se abre también una consola.
#include <windows.h>
#include <stdlib.h>

int main(int argc, char **argv);

int WINAPI WinMain(HINSTANCE a, HINSTANCE b, LPSTR c, int d) {
    (void)a; (void)b; (void)c; (void)d;
    return main(__argc, __argv);
}
