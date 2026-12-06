#include <3ds.h>
#include <dirent.h>
#include <cstdio>
#include <cstring>

static const char* PSP_FOLDER = "sdmc:/roms/psp";
static const char* HOMEBREW_FOLDER = "sdmc:/PSP/GAME";
static const int MAX_GAMES = 64;
static const int NAME_SIZE = 256;

static char games[MAX_GAMES][NAME_SIZE];
static char gamePaths[MAX_GAMES][NAME_SIZE];
static int gameCount = 0;
static int selected = 0;
static bool pspFolderAvailable = false;
static bool homebrewFolderAvailable = false;
static char statusMessage[NAME_SIZE] = "Put PSP files in /roms/psp or homebrew in /PSP/GAME";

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

static bool addGame(const char* displayName, const char* path)
{
    if (gameCount >= MAX_GAMES) return false;

    strncpy(games[gameCount], displayName, NAME_SIZE - 1);
    games[gameCount][NAME_SIZE - 1] = '\0';
    strncpy(gamePaths[gameCount], path, NAME_SIZE - 1);
    gamePaths[gameCount][NAME_SIZE - 1] = '\0';
    ++gameCount;
    return true;
}

static void scanLoosePspFiles()
{
    DIR* dir = opendir(PSP_FOLDER);
    if (!dir) return;

    pspFolderAvailable = true;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && gameCount < MAX_GAMES) {
        if (entry->d_name[0] == '.' || !isPspFile(entry->d_name))
            continue;

        char fullPath[NAME_SIZE];
        snprintf(fullPath, sizeof(fullPath), "%s/%s", PSP_FOLDER, entry->d_name);
        addGame(entry->d_name, fullPath);
    }

    closedir(dir);
}

static void scanPspHomebrew()
{
    DIR* dir = opendir(HOMEBREW_FOLDER);
    if (!dir) return;

    homebrewFolderAvailable = true;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL && gameCount < MAX_GAMES) {
        if (entry->d_name[0] == '.') continue;

        char gameDirectory[NAME_SIZE];
        char ebootPath[NAME_SIZE];
        snprintf(gameDirectory, sizeof(gameDirectory), "%s/%s", HOMEBREW_FOLDER, entry->d_name);

        DIR* gameDir = opendir(gameDirectory);
        if (!gameDir) continue;
        closedir(gameDir);

        snprintf(ebootPath, sizeof(ebootPath), "%s/EBOOT.PBP", gameDirectory);
        FILE* eboot = fopen(ebootPath, "rb");
        if (!eboot) continue;
        fclose(eboot);

        char displayName[NAME_SIZE];
        snprintf(displayName, sizeof(displayName), "%s [Homebrew]", entry->d_name);
        addGame(displayName, ebootPath);
    }

    closedir(dir);
}

static void scanPspFolders()
{
    gameCount = 0;
    selected = 0;
    pspFolderAvailable = false;
    homebrewFolderAvailable = false;

    scanLoosePspFiles();
    scanPspHomebrew();

    if (gameCount == 0) {
        snprintf(statusMessage, sizeof(statusMessage),
                 "No games found. Check /roms/psp and /PSP/GAME.");
    } else {
        snprintf(statusMessage, sizeof(statusMessage),
                 "Found %d PSP file(s) or homebrew app(s).", gameCount);
    }
}

int main()
{
    gfxInitDefault();

    PrintConsole topScreen;
    PrintConsole bottomScreen;
    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    scanPspFolders();

    while (aptMainLoop()) {
        consoleSelect(&topScreen);
        consoleClear();
        printf("2DS-PSP  |  GAME BROWSER\n");
        printf("--------------------------------\n");
        printf("Scanning two SD card locations:\n");
        printf(" /roms/psp (ISO / CSO / PBP)\n");
        printf(" /PSP/GAME/*/EBOOT.PBP\n\n");

        if (gameCount == 0) {
            printf("No supported games found.\n\n");
            printf("Add files to either folder above,\n");
            printf("then press Y to scan again.\n");
        } else {
            int first = (selected / 8) * 8;
            for (int i = first; i < gameCount && i < first + 8; ++i)
                printf("%s %s\n", i == selected ? ">" : " ", games[i]);
            printf("\nItem %d of %d\n", selected + 1, gameCount);
        }

        printf("\n%s\n", statusMessage);

        consoleSelect(&bottomScreen);
        consoleClear();
        printf("CONTROLS\n\n");
        printf("UP / DOWN  - Choose game\n");
        printf("A          - Select / inspect\n");
        printf("Y          - Rescan SD card\n");
        printf("START      - Exit\n\n");
        printf("SELECTED PATH\n");
        if (gameCount > 0)
            printf("%.230s\n", gamePaths[selected]);
        else
            printf("(none)\n");

        printf("\nEMULATOR STATUS\n");
        printf("Game launching is not implemented.\n");
        printf("This browser only finds files.\n");

        hidScanInput();
        const u32 keysDown = hidKeysDown;

        if ((keysDown & KEY_DOWN) && gameCount > 0 && selected < gameCount - 1)
            ++selected;
        if ((keysDown & KEY_UP) && gameCount > 0 && selected > 0)
            --selected;
        if (keysDown & KEY_Y)
            scanPspFolders();
        if ((keysDown & KEY_A) && gameCount > 0) {
            snprintf(statusMessage, sizeof(statusMessage),
                     "Selected: %.220s (emulation not implemented)", games[selected]);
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
