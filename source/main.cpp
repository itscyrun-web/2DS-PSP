#include <3ds.h>
#include <cstdio>

int main()
{
    gfxInitDefault();

    PrintConsole topScreen;
    PrintConsole bottomScreen;
    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    consoleSelect(&topScreen);
    printf("2DS-PSP\n");
    printf("Experimental PSP compatibility project\n\n");
    printf("Milestone 1: native 3DS app shell\n\n");
    printf("This is not an emulator yet.\n");
    printf("The next work is researching CPU,\n");
    printf("graphics, audio, and file support.\n\n");

    consoleSelect(&bottomScreen);
    printf("CONTROLS\n\n");
    printf("START  - Exit\n");
    printf("\nNew Nintendo 2DS XL\n");
    printf("Homebrew test build\n");

    while (aptMainLoop())
    {
        hidScanInput();
        const u32 keysDown = hidKeysDown();
        if (keysDown & KEY_START)
            break;
    }

    gfxExit();
    return 0;
}
