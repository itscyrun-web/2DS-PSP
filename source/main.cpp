#include <3ds.h>
#include <dirent.h>
#include <cstdio>
#include <cstring>

static const char* PSP_FOLDER = "sdmc:/roms/psp";
static const int MAX_GAMES = 64;
static const int NAME_SIZE = 256;
static char games[MAX_GAMES][NAME_SIZE];
static int gameCount = 0;
static int selected = 0;
static bool folderAvailable = false;
static char statusMessage[NAME_SIZE] = "Put PSP files in sdmc:/roms/psp";

static bool isPspFile(const char* name)
{
    const char* dot = strrchr(name, '.');
    if (!dot) return false;

    char ext[8] = {};
    int i = 0;
    while (dot[i] && i < 7) {
        char c = dot[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        ext[i] = c;
        ++i;
    }

    return strcmp(ext, ".iso") == 0 ||
           strcmp(ext, ".cso") == 0 ||
           strcmp(ext, ".pbp") == 0;
}

static void scanPspFolder()
{
    gameCount = 0;
    selected = 0;
    folderAvailable = false;

    DIR* dir = opendir(PSP_FOLDER);
    if (!dir) {
        snprintf(statusMessage, sizeof(statusMessage),
                 "Folder missing. Create /roms/psp on SD card.");
        return;
    }

    folderAvailable = true;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && gameCount < MAX_GAMES) {
        if (entry->d_name[0] == '.') continue;
        if (!isPspFile(entry->d_name)) continue;

        strncpy(games[gameCount], entry->d_name, NAME_SIZE - 1);
        games[gameCount][NAME_SIZE - 1] = '\0';
        ++gameCount;
    }

    closedir(dir);

    if (gameCount == 0)
        snprintf(statusMessage, sizeof(statusMessage), "No .ISO, .CSO, or .PBP files found.");
    else
        snprintf(statusMessage, sizeof(statusMessage), "Found %d PSP file(s). Select one to inspect.", gameCount);
}

static void drawScreens()
{
    consoleSelect(NULL);
    consoleClear();

    printf("2DS-PSP  |  PSP FILE BROWSER\n");
    printf("--------------------------------\n");
    printf("Folder: /roms/psp\n\n");

    if (!folderAvailable) {
        printf("The PSP folder is not available yet.\n");
        printf("Create this folder on your SD card:\n\n");
        printf("  /roms/psp\n\n");
        printf("Then add your own PSP game files.\n");
    } else if (gameCount == 0) {
        printf("No supported files were found.\n\n");
        printf("Supported file types: ISO, CSO, PBP\n");
    } else {
        int first = (selected / 8) * 8;
        for (int i = first; i < gameCount && i < first + 8; ++i) {
            printf("%s %s\n", i == selected ? ">" : " ", games[i]);
        }
        printf("\nFile %d of %d\n", selected + 1, gameCount);
    }

    printf("\n%s\n", statusMessage);

    consoleSelect(NULL);
}

int main()
{
    gfxInitDefault();

    PrintConsole topScreen;
    PrintConsole bottomScreen;
    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    scanPspFolder();

    while (aptMainLoop()) {
        consoleSelect(&topScreen);
        consoleClear();
        printf("2DS-PSP  |  PSP FILE BROWSER\n");
        printf("--------------------------------\n");
        printf("Folder: /roms/psp\n\n");

        if (!folderAvailable) {
            printf("Create this folder on your SD card:\n\n");
            printf("  /roms/psp\n\n");
            printf("Then add your own PSP files.\n");
        } else if (gameCount == 0) {
            printf("No supported files found.\n\n");
            printf("Supported: .ISO  .CSO  .PBP\n");
        } else {
            int first = (selected / 8) * 8;
            for (int i = first; i < gameCount && i < first + 8; ++i)
                printf("%s %s\n", i == selected ? ">" : " ", games[i]);
            printf("\nFile %d of %d\n", selected + 1, gameCount);
        }

        printf("\n%s\n", statusMessage);

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("CONTROLS\n\n");
        printf("UP / DOWN  - Choose file\n");
        printf("A          - Select file\n");
        printf("Y          - Rescan folder\n");
        printf("START      - Exit\n\n");
        printf("NOTE\n");
        printf("Selecting a file does not run it yet.\n");
        printf("The PSP CPU and graphics emulator\n");
        printf("are still under development.\n");

        hidScanInput();
        const u32 keysDown = hidKeysDown;

        if ((keysDown & KEY_DOWN) && gameCount > 0 && selected < gameCount - 1)
            ++selected;
        if ((keysDown & KEY_UP) && gameCount > 0 && selected > 0)
            --selected;
        if (keysDown & KEY_Y)
            scanPspFolder();
        if ((keysDown & KEY_A) && gameCount > 0) {
            snprintf(statusMessage, sizeof(statusMessage),
                     "Selected: %.220s (loading is not implemented yet)", games[selected]);
        }
        if (keysDown & KEY_START)
            break;

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
