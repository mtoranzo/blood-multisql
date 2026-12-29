// Entry point of a windowed program: without it, a double click also opens a console.
#include <windows.h>
#include <stdlib.h>

int main(int argc, char **argv);

int WINAPI WinMain(HINSTANCE a, HINSTANCE b, LPSTR c, int d) {
    (void)a; (void)b; (void)c; (void)d;
    return main(__argc, __argv);
}
